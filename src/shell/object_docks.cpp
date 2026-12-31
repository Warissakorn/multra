#include "object_docks.hpp"
#include "group_title.hpp"
#include "table_layout.hpp"
#include "workspace_layout.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QApplication>
#include <QMenu>
#include <QMouseEvent>
#include <QSplitter>
#include <QStyle>
#include <QToolButton>
#include <QDockWidget>
#include <QMainWindow>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QTabBar>
#include <QTabWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <stdexcept>

namespace multra {
namespace {
// D764: a page tab dragged off its strip and dropped on the right half of its group calls `drop`.
class TabDrag : public QObject {
public:
    TabDrag(QTabBar* bar, std::function<void(int, QPoint)> drop) : QObject(bar), bar_(bar), drop_(std::move(drop)) { bar->installEventFilter(this); }
    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() == QEvent::MouseButtonPress) {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            pressed_ = mouse->button() == Qt::LeftButton ? bar_->tabAt(mouse->position().toPoint()) : -1; from_ = mouse->globalPosition().toPoint();
        } else if (event->type() == QEvent::MouseButtonRelease && pressed_ >= 0) {
            const auto* mouse = static_cast<QMouseEvent*>(event);
            const int index = pressed_; pressed_ = -1;
            const auto to = mouse->globalPosition().toPoint();
            if ((to - from_).manhattanLength() >= QApplication::startDragDistance() && !bar_->rect().contains(bar_->mapFromGlobal(to))) drop_(index, to);
        }
        return false;
    }
private:
    QTabBar* bar_; std::function<void(int, QPoint)> drop_; int pressed_{-1}; QPoint from_;
};
QTabWidget* sheetStrip(QWidget* parent, const QString& name) {
    auto* strip = new QTabWidget(parent); strip->setObjectName(name);
    strip->setDocumentMode(true); strip->setUsesScrollButtons(true); strip->setElideMode(Qt::ElideRight);
    strip->setTabPosition(QTabWidget::South); strip->setProperty("editorSheetTabs", true); // D764: below the table, small
    strip->tabBar()->setContextMenuPolicy(Qt::CustomContextMenu);
    return strip;
}
}
const std::vector<std::pair<std::string, std::vector<std::string>>>& ObjectDocks::groups() {
    // Task groups (UI slice c, B16); the in-group order is construction order, so no tab moves.
    static const std::vector<std::pair<std::string, std::vector<std::string>>> all{
        {"editorObjectGroupNetwork",{"editorLinkTable","editorConnectorTable","editorLinkTypeTable","editorStreetSegmentTable","editorCrossSectionTable"}},
        {"editorObjectGroupControl",{"editorSignalTable","editorProgramTable","editorDetectorTable","editorConflictTable"}},
        {"editorObjectGroupDemand",{"editorRouteTable","editorInputTable","editorDecisionTable","editorSpeedDecisionTable","editorReducedSpeedAreaTable","editorZoneTable","editorOdTable","editorPeriodTable","editorModeTable"}},
        {"editorObjectGroupMeasurement",{"editorCounterTable","editorSectionTable","editorNodeTable"}},
        {"editorObjectGroupResults",{"editorResultsTable"}},
        {"editorObjectGroupProblems",{"editorProblemTable"}}};
    return all;
}
ObjectDocks::ObjectDocks(QMainWindow& window) : window_(window) {
    // D764: the group tabs below the panel, small, like Excel's sheet tabs; the page tabs sit between them and the table.
    window.setTabPosition(Qt::BottomDockWidgetArea, QTabWidget::South);
    // D763: a group's tab drags that group out to float; Qt drags a tab out of a dock tab bar only with
    // GroupedDragging (the owner on #159 could not drag a group out). The title row drags the whole tab group.
    window.setDockOptions(window.dockOptions() | QMainWindow::GroupedDragging);
    for (const auto& [group, keys] : groups()) {
        auto* dock = new QDockWidget(&window);
        dock->setObjectName(QString::fromStdString(group + "Dock"));
        dock->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable|QDockWidget::DockWidgetClosable);
        // D764: every group keeps its title row, tabbed or alone: name, "+", float and close.
        auto* title = new GroupTitle(dock, [this] { return docks_; }, [this](QDockWidget* other) { callUp(other); });
        dock->setTitleBarWidget(title); titles_.push_back(title);
        // D896: a group chosen from the View menu comes to the front of the ones already open; Qt only adds its tab.
        connections_.push_back(QObject::connect(dock->toggleViewAction(), &QAction::triggered, dock, [this, dock](bool on) { if (on) callUp(dock); }));
        auto* body = new QWidget(dock); auto* layout = new QVBoxLayout(body);
        layout->setContentsMargins(editorDesign::space1,editorDesign::space1,editorDesign::space1,0);
        layout->setSpacing(editorDesign::space1);
        // D764: left and right sides of one group, two of its pages at once (Links beside Lanes).
        auto* sides = new QSplitter(Qt::Horizontal, body); sides->setObjectName(QString::fromStdString(group + "Sides"));
        sides->setChildrenCollapsible(false);
        auto* strip = sheetStrip(sides, QString::fromStdString(group + "Tabs"));
        strip->tabBar()->setVisible(keys.size() > 1); // D462: a one-page group needs no strip; the title names it
        auto* beside = sheetStrip(sides, QString::fromStdString(group + "Beside"));
        auto* join = new QToolButton(beside); join->setObjectName(QString::fromStdString(group + "BesideClose"));
        join->setAutoRaise(true); join->setIcon(join->style()->standardIcon(QStyle::SP_TitleBarCloseButton));
        beside->setCornerWidget(join, Qt::BottomRightCorner); beside->hide();
        sides->addWidget(strip); sides->addWidget(beside);
        layout->addWidget(sides);
        // A group's contents scroll when the shared area is shorter than they need, so bringing a
        // group with a taller minimum (Results) forward never grows the area (D709).
        auto* scroll = new QScrollArea(dock); scroll->setObjectName(QString::fromStdString(group + "Scroll"));
        scroll->setWidgetResizable(true); scroll->setFrameShape(QFrame::NoFrame); scroll->setWidget(body);
        dock->setWidget(scroll);
        const std::string key = group;
        connections_.push_back(QObject::connect(join, &QToolButton::clicked, join, [this, key] { joinBeside(key); }));
        for (auto* side : {strip, beside}) {
            connections_.push_back(QObject::connect(side, &QTabWidget::currentChanged, side, [this, side, scroll, body](int index) {
                sizeTabPages(side);
                // The group is never shorter than its tab bars need, so a short group still shows them whole.
                scroll->setMinimumHeight(body->minimumSizeHint().height());
                if (index < 0) return;
                for (const auto& changed : changed_) changed(side->widget(index));
            }));
            connections_.push_back(QObject::connect(side->tabBar(), &QWidget::customContextMenuRequested, side, [this, side](const QPoint& at) {
                const int index = side->tabBar()->tabAt(at); if (index < 0) return;
                QMenu menu; auto* page = side->widget(index);
                if (isBeside(page)) menu.addAction(text_("editorMoveBack"), [this, page] { moveBack(page); });
                else menu.addAction(text_("editorShowBeside"), [this, page] { showBeside(page); })->setEnabled(side->count() > 1);
                menu.exec(side->tabBar()->mapToGlobal(at));
            }));
        }
        new TabDrag(strip->tabBar(), [this, strip, sides](int index, QPoint to) {
            const auto at = sides->mapFromGlobal(to);
            if (sides->rect().contains(at) && at.x() > sides->width() / 2 && strip->count() > 1) showBeside(strip->widget(index));
        });
        window.addDockWidget(Qt::BottomDockWidgetArea, dock);
        docks_.push_back(dock); strips_.emplace(group, strip); beside_.emplace(group, beside); bodies_.emplace(group, layout);
        connections_.push_back(QObject::connect(dock, &QDockWidget::topLevelChanged, dock, [this, dock, key](bool floating) {
            // Floated out from behind a tab, the dock comes on show with no visibilityChanged (D712).
            if (floating && dock->isVisible()) reportShown(key);
        }));
        // Qt reports a tab picked or left in a dock tab group, and a dock shown or hidden, here.
        // Tracked first, so the slot below already reads the dock's new state (D712).
        trackInFront(dock);
        connections_.push_back(QObject::connect(dock, &QDockWidget::visibilityChanged, dock, [this, key](bool front) {
            if (front) reportShown(key);
        }));
    }
}
ObjectDocks::~ObjectDocks() { for (const auto& connection : connections_) QObject::disconnect(connection); }
void ObjectDocks::reportShown(const std::string& group) {
    for (auto* side : {strips_.at(group), beside_.at(group)})
        if (side->isVisibleTo(side->parentWidget()) && side->currentWidget())
            for (const auto& changed : changed_) changed(side->currentWidget());
}
QTabWidget* ObjectDocks::host(const std::string& key) const { return strips_.at(groupOfKey(key)); }
const std::string& ObjectDocks::groupOfKey(const std::string& key) {
    for (const auto& [group, keys] : groups())
        for (const auto& candidate : keys) if (candidate == key) return group;
    throw std::logic_error("An Objects page belongs to no task group");
}
void ObjectDocks::add(QWidget* page, const std::string& key) {
    auto* strip = host(key);
    if (!pages_.emplace(key, page).second) throw std::logic_error("An Objects page was registered twice");
    strip->addTab(page, QString());
    // Owner on package 163: "ต้องการให้ปรับขนาดให้แคปเท่าไหร่ก็ได้ ตามความต้องการของผู้ใช้", the page tabs in view. A page
    // gives way below its layout's minimum (its table shrinks, then clips); the tab bars below it stay. Its
    // size hint, and so the group's first height, is unchanged.
    page->setMinimumHeight(1);
}
QWidget* ObjectDocks::page(const std::string& key) const { return pages_.at(key); }
QTabWidget* ObjectDocks::stripOf(const QWidget* page) const {
    for (const auto* sides : {&strips_, &beside_})
        for (const auto& [group, strip] : *sides) if (strip->indexOf(const_cast<QWidget*>(page)) >= 0) return strip;
    return nullptr;
}
std::string ObjectDocks::groupOf(const QWidget* page) const {
    for (const auto& [key, candidate] : pages_) if (candidate == page) return groupOfKey(key);
    throw std::logic_error("An Objects page is in no group");
}
QDockWidget* ObjectDocks::dockOf(const QWidget* page) const {
    auto* strip = stripOf(page);
    for (auto* dock : docks_) if (strip && dock->isAncestorOf(strip)) return dock;
    return nullptr;
}
QVBoxLayout* ObjectDocks::body(const QWidget* page) const {
    return stripOf(page) ? bodies_.at(groupOf(page)) : nullptr;
}
void ObjectDocks::show(QWidget* page, bool reveal) {
    auto* strip = stripOf(page); auto* dock = dockOf(page);
    if (!strip || !dock) throw std::logic_error("An Objects page is in no dock");
    strip->setCurrentWidget(page);
    if (reveal && dock->isHidden()) dock->show();
    if (!dock->isHidden()) dock->raise();
}
void ObjectDocks::callUp(QDockWidget* dock) {
    if (dock->isHidden()) dock->show(); // a closed group comes back in its place: stacked with the others (D764)
    dock->raise();
}
bool ObjectDocks::isCurrent(const QWidget* page) const {
    auto* strip = stripOf(page);
    return strip && strip->currentWidget() == page;
}
bool ObjectDocks::isShown(const QWidget* page) const {
    auto* dock = dockOf(page);
    return dock && isCurrent(page) && dockInFront(dock) && stripOf(page)->isVisibleTo(dock);
}
QWidget* ObjectDocks::shownPage() const {
    for (std::size_t i = 0; i < docks_.size(); ++i)
        if (dockInFront(docks_[i])) return strips_.at(groups()[i].first)->currentWidget();
    return nullptr;
}
bool ObjectDocks::isBeside(const QWidget* page) const {
    for (const auto& [group, strip] : beside_) if (strip->indexOf(const_cast<QWidget*>(page)) >= 0) return true;
    return false;
}
void ObjectDocks::showBeside(QWidget* page) {
    auto* left = stripOf(page); const auto group = groupOf(page); auto* right = beside_.at(group);
    if (left != strips_.at(group) || left->count() < 2) return; // a side keeps at least one page
    const auto label = left->tabText(left->indexOf(page));
    left->removeTab(left->indexOf(page)); right->addTab(page, label);
    if (right->isHidden()) { // a side opening takes half the group
        right->show();
        if (auto* sides = qobject_cast<QSplitter*>(right->parentWidget())) { const int half = sides->width() / 2; sides->setSizes({half, sides->width() - half}); }
    }
    right->setCurrentWidget(page);
    for (const auto& changed : changed_) changed(page);
}
void ObjectDocks::moveBack(QWidget* page) {
    auto* right = stripOf(page); const auto group = groupOf(page); auto* left = strips_.at(group);
    if (right != beside_.at(group)) return;
    const auto label = right->tabText(right->indexOf(page)); right->removeTab(right->indexOf(page));
    // Back in its own place among the group's pages.
    int at = 0;
    for (const auto& key : [&]() -> const std::vector<std::string>& { for (const auto& [g, keys] : groups()) if (g == group) return keys; throw std::logic_error("No group"); }()) {
        if (pages_.at(key) == page) break;
        if (left->indexOf(pages_.at(key)) >= 0) ++at;
    }
    left->insertTab(at, page, label);
    if (right->count() == 0) right->hide();
}
void ObjectDocks::joinBeside(const std::string& group) {
    auto* right = beside_.at(group);
    while (right->count() > 0) moveBack(right->widget(0));
}
void ObjectDocks::onPageChanged(std::function<void(QWidget*)> changed) { changed_.push_back(std::move(changed)); }
QDockWidget* ObjectDocks::dock(const std::string& group) const {
    for (std::size_t i = 0; i < docks_.size(); ++i) if (groups()[i].first == group) return docks_[i];
    throw std::out_of_range("No task group " + group);
}
void ObjectDocks::bindOpenAction(QAction* action) {
    openAction_ = action; action->setCheckable(true); action->setChecked(anyOpen());
    // Owner on package 163: "ต้องการ 2 ครั้ง แท็ป Object ถึงแสดงขึ้นมา". Groups hidden before the window was shown
    // (a workspace preset at startup) send no visibilityChanged, so the tick could say open with none open and
    // the first press only cleared it. A press now turns what is on screen over, and the tick follows.
    connections_.push_back(QObject::connect(action, &QAction::toggled, action, [this, action] {
        setOpen(!anyOpen());
        const QSignalBlocker quiet(action); action->setChecked(anyOpen());
    }));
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
    changeOpen(open);
    if (openAction_) { const QSignalBlocker quiet(openAction_); openAction_->setChecked(anyOpen()); } // docks hidden before the window shows say nothing
}
void ObjectDocks::changeOpen(bool open) {
    if (!open) {
        // D764: the groups open now are the ones that come back.
        if (anyOpen()) {
            reopen_.clear();
            for (auto* dock : docks_) if (!dock->isHidden()) reopen_.push_back(dock);
            for (auto* dock : docks_) if (dockInFront(dock) && !dock->isFloating()) { shown_ = dock; break; } // the one to raise again
        }
        for (auto* dock : docks_) dock->hide();
        return;
    }
    if (reopen_.empty()) reopen_.push_back(docks_.front());
    auto* front = shown_ && std::find(reopen_.begin(), reopen_.end(), shown_) != reopen_.end() ? shown_ : reopen_.front();
    // A dock shown into a tab group becomes its current tab, so the one to keep in front is shown last.
    for (auto* dock : reopen_) if (dock != front) dock->show();
    front->show(); front->raise();
}
void ObjectDocks::arrange() {
    for (const auto& [group, keys] : groups()) joinBeside(group);
    for (auto* dock : docks_) { dock->setFloating(false); window_.removeDockWidget(dock); }
    window_.addDockWidget(Qt::BottomDockWidgetArea, docks_.front());
    for (std::size_t i = 1; i < docks_.size(); ++i) window_.tabifyDockWidget(docks_.front(), docks_[i]);
    // D764: one group open, Network on Links; the others come back stacked when called up.
    for (std::size_t i = 1; i < docks_.size(); ++i) docks_[i]->hide();
    docks_.front()->show(); docks_.front()->raise();
    shown_ = docks_.front(); reopen_ = {docks_.front()}; show(page("editorLinkTable"), false);
}
void ObjectDocks::translate(const std::function<QString(const std::string&)>& text) {
    text_ = text;
    for (const auto& [key, page] : pages_) {
        auto* strip = stripOf(page);
        strip->setTabText(strip->indexOf(page), text(key));
    }
    for (auto* title : titles_) title->translate(text("editorCallUpGroup"), text("editorFloatPanel"), text("editorClosePanel"));
    for (const auto& [group, beside] : beside_) beside->cornerWidget(Qt::BottomRightCorner)->setToolTip(text("editorCloseBeside"));
}
}
