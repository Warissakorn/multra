#include "object_docks.hpp"
#include "table_layout.hpp"
#include "workspace_layout.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QDockWidget>
#include <QMainWindow>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <stdexcept>

namespace multra {
const std::vector<std::pair<std::string, std::vector<std::string>>>& ObjectDocks::groups() {
    // Task groups (UI slice c, B16); the in-group order is construction order, so no tab moves.
    static const std::vector<std::pair<std::string, std::vector<std::string>>> all{
        {"editorObjectGroupNetwork",{"editorLinkTable","editorConnectorTable","editorLinkTypeTable","editorStreetSegmentTable","editorCrossSectionTable"}},
        {"editorObjectGroupControl",{"editorSignalTable","editorProgramTable","editorConflictTable"}},
        {"editorObjectGroupDemand",{"editorRouteTable","editorInputTable","editorDecisionTable","editorSpeedDecisionTable","editorReducedSpeedAreaTable","editorZoneTable","editorOdTable","editorPeriodTable","editorModeTable"}},
        {"editorObjectGroupMeasurement",{"editorCounterTable","editorSectionTable","editorNodeTable"}},
        {"editorObjectGroupResults",{"editorResultsTable"}},
        {"editorObjectGroupProblems",{"editorProblemTable"}}};
    return all;
}
ObjectDocks::ObjectDocks(QMainWindow& window) : window_(window) {
    window.setTabPosition(Qt::BottomDockWidgetArea, QTabWidget::North); // the group names above the pages, as the strip was
    // D763: a group's tab drags that group out to float; Qt drags a tab out of a dock tab bar only with
    // GroupedDragging (the owner on #159 could not drag a group out).
    window.setDockOptions(window.dockOptions() | QMainWindow::GroupedDragging);
    for (const auto& [group, keys] : groups()) {
        auto* dock = new QDockWidget(&window);
        dock->setObjectName(QString::fromStdString(group + "Dock"));
        dock->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable|QDockWidget::DockWidgetClosable);
        auto* body = new QWidget(dock); auto* layout = new QVBoxLayout(body);
        layout->setContentsMargins(editorDesign::space1,editorDesign::space1,editorDesign::space1,editorDesign::space1);
        layout->setSpacing(editorDesign::space1);
        auto* strip = new QTabWidget(body); strip->setObjectName(QString::fromStdString(group + "Tabs"));
        strip->setDocumentMode(true); strip->setUsesScrollButtons(true); strip->setElideMode(Qt::ElideRight);
        strip->tabBar()->setVisible(keys.size() > 1); // D462: a one-page group needs no strip; the dock names it
        layout->addWidget(strip);
        // A group's contents scroll when the shared area is shorter than they need, so bringing a
        // group with a taller minimum (Results) forward never grows the area (D709).
        auto* scroll = new QScrollArea(dock); scroll->setObjectName(QString::fromStdString(group + "Scroll"));
        scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame); scroll->setWidget(body);
        dock->setWidget(scroll);
        connections_.push_back(QObject::connect(strip, &QTabWidget::currentChanged, strip, [this, strip](int index) {
            sizeTabPages(strip);
            if (index < 0) return;
            for (const auto& changed : changed_) changed(strip->widget(index));
        }));
        window.addDockWidget(Qt::BottomDockWidgetArea, dock);
        docks_.push_back(dock); strips_.emplace(group, strip);
        connections_.push_back(QObject::connect(dock, &QDockWidget::topLevelChanged, dock, [this, dock, strip](bool floating) {
            updateTitles();
            // Floated out from behind a tab, the dock comes on show with no visibilityChanged (D712).
            if (floating && dock->isVisible() && strip->currentWidget())
                for (const auto& changed : changed_) changed(strip->currentWidget());
        }));
        // Qt reports a tab picked or left in a dock tab group, and a dock shown or hidden, here.
        // Tracked first, so the slot below already reads the dock's new state (D712).
        trackInFront(dock);
        connections_.push_back(QObject::connect(dock, &QDockWidget::visibilityChanged, dock, [this, strip](bool front) {
            updateTitles(); // a dock opened or closed changes which of its group still has a tab
            if (front && strip->currentWidget())
                for (const auto& changed : changed_) changed(strip->currentWidget());
        }));
        connections_.push_back(QObject::connect(dock, &QDockWidget::dockLocationChanged, dock, [this] { updateTitles(); }));
    }
}
ObjectDocks::~ObjectDocks() { for (const auto& connection : connections_) QObject::disconnect(connection); }
QTabWidget* ObjectDocks::host(const std::string& key) const {
    for (const auto& [group, keys] : groups())
        for (const auto& candidate : keys) if (candidate == key) return strips_.at(group);
    throw std::logic_error("An Objects page belongs to no task group");
}
void ObjectDocks::add(QWidget* page, const std::string& key) {
    auto* strip = host(key);
    if (!pages_.emplace(key, page).second) throw std::logic_error("An Objects page was registered twice");
    strip->addTab(page, QString());
}
QWidget* ObjectDocks::page(const std::string& key) const { return pages_.at(key); }
QTabWidget* ObjectDocks::stripOf(const QWidget* page) const {
    for (const auto& [group, strip] : strips_) if (strip->indexOf(const_cast<QWidget*>(page)) >= 0) return strip;
    return nullptr;
}
QDockWidget* ObjectDocks::dockOf(const QWidget* page) const {
    auto* strip = stripOf(page);
    for (auto* dock : docks_) if (strip && dock->isAncestorOf(strip)) return dock;
    return nullptr;
}
QVBoxLayout* ObjectDocks::body(const QWidget* page) const {
    auto* strip = stripOf(page);
    return strip ? qobject_cast<QVBoxLayout*>(strip->parentWidget()->layout()) : nullptr;
}
void ObjectDocks::show(QWidget* page, bool reveal) {
    auto* strip = stripOf(page); auto* dock = dockOf(page);
    if (!strip || !dock) throw std::logic_error("An Objects page is in no dock");
    strip->setCurrentWidget(page);
    if (reveal && dock->isHidden()) dock->show();
    if (!dock->isHidden()) dock->raise();
}
bool ObjectDocks::isCurrent(const QWidget* page) const {
    auto* strip = stripOf(page);
    return strip && strip->currentWidget() == page;
}
bool ObjectDocks::isShown(const QWidget* page) const {
    auto* dock = dockOf(page);
    return dock && isCurrent(page) && dockInFront(dock);
}
QWidget* ObjectDocks::shownPage() const {
    for (std::size_t i = 0; i < docks_.size(); ++i)
        if (dockInFront(docks_[i])) return strips_.at(groups()[i].first)->currentWidget();
    return nullptr;
}
void ObjectDocks::onPageChanged(std::function<void(QWidget*)> changed) { changed_.push_back(std::move(changed)); }
QDockWidget* ObjectDocks::dock(const std::string& group) const {
    for (std::size_t i = 0; i < docks_.size(); ++i) if (groups()[i].first == group) return docks_[i];
    throw std::out_of_range("No task group " + group);
}
void ObjectDocks::bindOpenAction(QAction* action) {
    action->setCheckable(true); action->setChecked(anyOpen());
    connections_.push_back(QObject::connect(action, &QAction::toggled, action, [this](bool open) { if (open != anyOpen()) setOpen(open); }));
    for (auto* dock : docks_)
        connections_.push_back(QObject::connect(dock, &QDockWidget::visibilityChanged, action, [this, action] {
            const QSignalBlocker quiet(action); action->setChecked(anyOpen());
        }));
}
bool ObjectDocks::anyOpen() const {
    for (auto* dock : docks_) if (!dock->isHidden()) return true;
    return false;
}
void ObjectDocks::setOpen(bool open) {
    for (auto* dock : docks_) if (dockInFront(dock) && !dock->isFloating()) { shown_ = dock; break; } // the one to raise again
    auto* front = shown_ ? shown_ : docks_.front();
    // A dock shown into a tab group becomes its current tab, so the one to keep in front is shown last.
    for (auto* dock : docks_) if (dock != front) dock->setVisible(open);
    front->setVisible(open);
    if (open) front->raise();
}
void ObjectDocks::arrange() {
    for (auto* dock : docks_) { dock->setFloating(false); window_.removeDockWidget(dock); }
    window_.addDockWidget(Qt::BottomDockWidgetArea, docks_.front());
    for (std::size_t i = 1; i < docks_.size(); ++i) window_.tabifyDockWidget(docks_.front(), docks_[i]);
    for (auto it = docks_.rbegin(); it != docks_.rend(); ++it) (*it)->show(); // Network last: in front
    shown_ = docks_.front(); show(page("editorLinkTable"), false);
    updateTitles();
}
void ObjectDocks::updateTitles() {
    // In a tab group the tab names the dock and drags it out, so its own title row would only repeat
    // the name above the page strip; floating or alone, the dock has its title row back.
    for (auto* dock : docks_) {
        // Qt still lists a closed or floating dock as tabbed with the others; only an open docked one
        // gives this dock a tab (D711, D712).
        bool tabbed = false;
        if (!dock->isFloating())
            for (auto* other : window_.tabifiedDockWidgets(dock)) tabbed = tabbed || (!other->isHidden() && !other->isFloating());
        auto* bar = dock->titleBarWidget();
        if (tabbed && !bar) dock->setTitleBarWidget(new QWidget(dock));
        else if (!tabbed && bar) { dock->setTitleBarWidget(nullptr); bar->deleteLater(); }
    }
}
void ObjectDocks::translate(const std::function<QString(const std::string&)>& text) {
    for (const auto& [key, page] : pages_) {
        auto* strip = stripOf(page);
        strip->setTabText(strip->indexOf(page), text(key));
    }
}
}
