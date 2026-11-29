#include "table_layout.hpp"
#include "table_grid.hpp"
#include "editor_window.hpp"
#include "network_tables.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QTabBar>
#include <QBoxLayout>
#include <QDockWidget>
#include <QHeaderView>
#include <QLabel>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QVBoxLayout>
#include <stdexcept>

namespace multra {
namespace {
// Task groups of the Objects dock (UI slice c, B16). Pages are named by their registered key;
// the in-group order is construction order, so no tab moves.
const std::pair<const char*,std::vector<std::string>> objectGroups[]={
    {"editorObjectGroupNetwork",{"editorLinkTable","editorConnectorTable","editorLinkTypeTable","editorStreetSegmentTable","editorCrossSectionTable"}},
    {"editorObjectGroupControl",{"editorSignalTable","editorProgramTable","editorConflictTable"}},
    {"editorObjectGroupDemand",{"editorRouteTable","editorInputTable","editorDecisionTable","editorSpeedDecisionTable","editorReducedSpeedAreaTable","editorZoneTable","editorOdTable","editorPeriodTable","editorModeTable"}},
    {"editorObjectGroupMeasurement",{"editorCounterTable","editorSectionTable","editorNodeTable"}},
    {"editorObjectGroupResults",{"editorResultsTable"}},
    {"editorObjectGroupProblems",{"editorProblemTable"}}};
}
namespace {
// The group picker is pinned to its own hint: the tab widget places its strip from that hint and
// never resizes a corner. The field-minimum rule (editor_interaction) restores the minimum it saw
// at the first Show, so the pin updates that too, or a language change keeps the old width and the
// picker covers the first tab.
void pinWidth(QComboBox* combo) {
    const int width=combo->sizeHint().width();
    combo->setProperty("editorOriginalMinimumWidth",width);combo->setFixedWidth(width);
}
}
ObjectTabContext EditorWindow::objectTabContext() {
    return {[this]()->const ProjectDocument&{return history_.document();},[this]{return history_.revision();},
            [this](const std::string& key){return text(key);},
            [this](const std::string& key,const std::function<void()>& run){return action(key,{},run);},
            [this](const std::string& name,const std::function<void(ProjectDocument&)>& change){return execute(name,change);},
            [this](const std::string& name,const std::function<void(ProjectDocument&)>& change){return commitChange(name,change);},
            [this]{refresh(false);},[this](QWidget* page){objects_->setCurrentWidget(page);},data_,
            [this]()->const std::vector<std::string>&{return canvas_->selection();},[this](const std::exception& e){showError(e);},&objectSelection_,
            [this](const std::string& name,const std::function<void(ProjectDocument&)>& change){return execute(name,change,true);}};
}
void EditorWindow::addObjectPage(QWidget* page,const std::string& key) {
    objectPages_.emplace(key,page);objects_->addTab(page,QString());
}
void EditorWindow::translateObjectPages() {
    for(const auto& [key,page]:objectPages_)objects_->setTabText(objects_->indexOf(page),text(key));
    if(!objectGroup_)return;
    objectGroup_->setAccessibleName(text("editorObjectGroup"));objectGroup_->setToolTip(text("editorObjectGroup"));
    for(int i=0;i<objectGroup_->count();++i)objectGroup_->setItemText(i,text(objectGroup_->itemData(i).toString().toStdString()));
    // The tab widget places the strip from the corner's hint but never resizes the corner itself.
    pinWidth(objectGroup_);
    updateObjectsHeader();
}
// D462: the dock is titled by its current task group, and a group with one page shows no tab
// strip -- the group picker already names that page (Results, Problems).
void EditorWindow::updateObjectsHeader() {
    if(!objectGroup_||!objects_)return;
    const auto group=objectGroup_->currentData().toString().toStdString();
    if(group.empty())return;
    int pages=0;for(const auto& [key,keys]:objectGroups)if(key==group)for(const auto& page:keys)pages+=objectPages_.count(page);
    // The picker lives in the strip's corner; with no strip Qt would leave it floating over the
    // page, so a one-page group gives it its own row above the page instead.
    auto* body=qobject_cast<QBoxLayout*>(objects_->parentWidget()->layout());
    if(pages>1 && objects_->cornerWidget(Qt::TopLeftCorner)!=objectGroup_) {
        if(body)body->removeWidget(objectGroup_);
        objects_->setCornerWidget(objectGroup_,Qt::TopLeftCorner);objectGroup_->show();objectGroup_->ensurePolished();
        // Back in the corner: re-pin its width to its hint, which places the strip, and lay out again.
        pinWidth(objectGroup_);
        QEvent relayout(QEvent::LayoutRequest);QApplication::sendEvent(objects_,&relayout);
    } else if(pages<=1 && body && objects_->cornerWidget(Qt::TopLeftCorner)==objectGroup_) {
        objects_->setCornerWidget(nullptr,Qt::TopLeftCorner);
        objectGroup_->setParent(objects_->parentWidget());body->insertWidget(body->indexOf(objects_),objectGroup_,0,Qt::AlignLeft);
        objectGroup_->show();
    }
    objects_->tabBar()->setVisible(pages>1);
    if(auto* dock=findChild<QDockWidget*>("editorObjectsDock")) {
        auto title=text(group);if(language_&&language_->currentData().toString()=="en")title=title.toUpper();
        dock->setWindowTitle(title);
    }
}
std::string EditorWindow::objectGroupOf(const QWidget* page) const {
    for(const auto& [group,keys]:objectGroups)for(const auto& key:keys)if(objectPages_.at(key)==page)return group;
    return {};
}
void EditorWindow::buildObjectGroups() {
    // A page outside every group could never be reached, so a new page must be listed above.
    std::size_t grouped=0;for(const auto& [group,keys]:objectGroups)for(const auto& key:keys)grouped+=objectPages_.count(key);
    if(grouped!=objectPages_.size())throw std::logic_error("An Objects page belongs to no task group");
    objectGroup_=new QComboBox(objects_);objectGroup_->setObjectName("editorObjectGroup");
    objectGroup_->setSizeAdjustPolicy(QComboBox::AdjustToContents);
    for(const auto& [group,keys]:objectGroups)objectGroup_->addItem(QString(),QString::fromLatin1(group));
    objects_->setCornerWidget(objectGroup_,Qt::TopLeftCorner);
    connect(objectGroup_,&QComboBox::currentIndexChanged,this,[this](int index){
        if(changingGroup_||index<0)return;
        const auto group=objectGroup_->itemData(index).toString().toStdString();
        QWidget* first=nullptr; // the group's leftmost page, by its current position
        for(int i=0;i<objects_->count()&&!first;++i)if(objectGroupOf(objects_->widget(i))==group)first=objects_->widget(i);
        showObjectPage(first);
    });
    connect(objects_,&QTabWidget::currentChanged,this,[this](int index){
        if(!changingGroup_&&index>=0)showObjectPage(objects_->widget(index));
    });
    translateObjectPages();
}
void EditorWindow::showObjectPage(QWidget* page) {
    // Show the target group before hiding the rest, so hiding never moves the current page.
    changingGroup_=true;
    const auto group=objectGroupOf(page);
    for(int i=0;i<objects_->count();++i)if(objectGroupOf(objects_->widget(i))==group)objects_->setTabVisible(i,true);
    objects_->setCurrentWidget(page);
    for(int i=0;i<objects_->count();++i)if(objectGroupOf(objects_->widget(i))!=group)objects_->setTabVisible(i,false);
    objectGroup_->setCurrentIndex(objectGroup_->findData(QString::fromStdString(group)));
    changingGroup_=false;updateObjectsHeader();sizeTabPages(objects_);
    if(!changingWorkspace_&&isVisible())setWorkspacePreset(group=="editorObjectGroupResults"?2:1);
}
void EditorWindow::revealObjectPage(QWidget* page) {
    auto* dock=findChild<QDockWidget*>("editorObjectsDock");
    dock->show();dock->raise(); // showing a panel exits focus mode (buildWorkspace)
    showObjectPage(page);
}
void EditorWindow::buildObjectTables() {
    auto* dock=new QDockWidget(this); dock->setObjectName("editorObjectsDock"); texts_["editorObjectsDock"]=dock;
    dock->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable|QDockWidget::DockWidgetClosable);
    auto* body=new QWidget(dock); auto* layout=new QVBoxLayout(body);
    layout->setContentsMargins(editorDesign::space1,editorDesign::space1,editorDesign::space1,editorDesign::space1);
    layout->setSpacing(editorDesign::space1);
    objects_=new QTabWidget(body); objects_->setObjectName("editorObjectTabs"); layout->addWidget(objects_);
    // D701: the network tables and their canvas selection sync are their own object.
    networkTables_=new NetworkTables(objects_,objectTabContext(),[this](const std::vector<std::string>& ids){
        canvas_->setSelection(ids);
        if (!ids.empty()) canvas_->frame(ids.back());
    });
    for (auto* view : {networkTables_->links(),networkTables_->connectors(),networkTables_->heads()}) addObjectPage(view,view->objectName().toStdString());
    buildDiagnostics();

    dock->setWidget(body); addDockWidget(Qt::BottomDockWidgetArea,dock);
    actions_["editorObjects"]=dock->toggleViewAction();
    actions_["editorObjects"]->setShortcut(QKeySequence("Ctrl+Shift+O"));
    resizeDocks({dock},{230},Qt::Vertical);
}
void EditorWindow::retranslateTables() {
    networkTables_->translate();
    const char* problemColumns[]={"editorColumnSeverity","editorColumnCode","editorColumnObject","editorColumnWhere"};
    QStringList labels;
    for (int i=0;i<problemTable_->columnCount();++i) labels<<text(problemColumns[i]);
    problemTable_->setHorizontalHeaderLabels(labels);
}
}
