#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "tab_page_helpers.hpp"
#include "../src/shell/workspace_layout.hpp"
#include "../src/model/network/right_of_way.hpp"
#include <nlohmann/json.hpp>
#include <QLabel>
#include <QTableView>
#include <QHeaderView>
#include <QAction>
#include <QApplication>
#include <QMouseEvent>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLineEdit>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QTest>
#include <QScrollArea>
#include <filesystem>
#include <iostream>
#include <set>
#include <vector>
using namespace multra;
// D709 (supersedes the single Objects dock of UI slice c, B16, and its group picker): each task
// group of object tables is its own dock with its own page strip. Bringing a group forward raises
// its dock and resizes nothing -- not the other panels, not the canvas.
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class T> T* item(QObject& root,const QString& name){auto* value=root.findChild<T*>(name);require(value,"Missing object-groups widget");return value;}
void settle(){QApplication::processEvents();QTest::qWait(20);}
void trigger(EditorWindow& window,const char* name){item<QAction>(window,name)->trigger();settle();}
QJsonObject catalog(const std::filesystem::path& data,int lang) {
    QFile file(QString::fromStdString((data/"locales"/(lang?"th.json":"en.json")).string()));
    require(file.open(QIODevice::ReadOnly),"Locale fixture missing");return QJsonDocument::fromJson(file.readAll()).object();
}
struct Group {const char* key;std::vector<const char*> pages;};
// Page contents by object name, in the spec's order (UI_PRESENTATION_SPEC §1).
const Group groups[]={
    {"editorObjectGroupNetwork",{"editorLinkTable","editorConnectorTable","editorLinkTypeTable","editorStreetSegmentTable","editorCrossSectionTable"}},
    {"editorObjectGroupControl",{"editorSignalTable","editorProgramTable","editorDetectorTable","editorConflictTable"}},
    {"editorObjectGroupDemand",{"editorRouteTable","editorInputTable","editorDecisionTable","editorSpeedDecisionTable","editorReducedSpeedAreaTable","editorZoneTable","editorOdTable","editorPeriodTable","editorModeTable"}},
    {"editorObjectGroupMeasurement",{"editorCounterTable","editorSectionTable","editorNodeTable"}},
    {"editorObjectGroupResults",{"editorResultsTabs"}},
    {"editorObjectGroupProblems",{"editorProblemTable"}}};
QDockWidget* dock(EditorWindow& window,const char* group){return item<QDockWidget>(window,QString::fromLatin1(group)+"Dock");}
QTabWidget* strip(EditorWindow& window,const char* group){return item<QTabWidget>(window,QString::fromLatin1(group)+"Tabs");}
// The dock of the group on screen; the others in its tab group are behind it.
const char* shownGroup(EditorWindow& window) {
    // Qt keeps a dock behind another tab "visible"; dockInFront says which one the user sees (D712).
    const char* shown=nullptr;
    for(const auto& group:groups) {
        auto* d=dock(window,group.key);
        if(dockInFront(d)&&!d->isFloating()){require(!shown,"Two tabbed groups on screen at once");shown=group.key;}
    }
    return shown;
}
// D764: a closed group is called up (stacked with the open ones) before it is raised, as "+" does.
void raise(EditorWindow& window,const char* group){auto* d=dock(window,group);if(d->isHidden())d->show();d->raise();settle();}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>=2,"Expected data directory");const std::filesystem::path data(argv[1]);
        EditorWindow window(data);window.resize(1360,860);window.show();settle();
        { // Owner on package 163: "ต้องการ 2 ครั้ง แท็ป Object ถึงแสดงขึ้นมา". One press opens the groups, one closes them.
            auto* objects=item<QAction>(window,"editorObjects");
            const auto anyShown=[&]{for(auto* d:window.findChildren<QDockWidget*>())if(d->objectName().startsWith("editorObjectGroup")&&d->isVisible())return true;return false;};
            const bool before=anyShown();objects->trigger();settle();
            require(anyShown()!=before&&objects->isChecked()==anyShown(),"One press of View → Objects did not turn the groups over");
            objects->trigger();settle();require(anyShown()==before&&objects->isChecked()==before,"A second press did not turn them back");
        }
        window.openFile(QString::fromStdString((data/"scenarios/crossing.json").string()));settle();
        { // Owner on package 163: "ต้องการให้ปรับขนาดให้แคปเท่าไหร่ก็ได้ ตามความต้องการของผู้ใช้" and "ต้องการให้แถบนี้ อยู่ติดกับ
          // อีกแถบเลย ไม่ต้องเลื่อนลงมาเพื่อหา": a group shrinks as far as it is dragged, its page tabs always in view.
            trigger(window,"editorWorkspaceTables");raise(window,"editorObjectGroupControl");
            auto* control=dock(window,"editorObjectGroupControl");auto* tabs=strip(window,"editorObjectGroupControl");
            auto* view=window.findChild<QDockWidget*>("editorCanvasDock");
            for(int pass=0;pass<4;++pass){window.resizeDocks({view,control},{view->height()+control->height()-100,100},Qt::Vertical);settle();}
            const int smallest=control->height();
            const QRect bar(tabs->tabBar()->mapTo(control,QPoint()),tabs->tabBar()->size());
            if(smallest>140||!control->rect().contains(bar)||!tabs->tabBar()->isVisible())
                std::cerr<<"Control dock "<<smallest<<" px, page tabs at "<<bar.y()<<"+"<<bar.height()<<std::endl;
            require(smallest<=140,"A task group cannot be made short");
            require(tabs->tabBar()->isVisible()&&control->rect().contains(bar),"A short task group hides its page tabs");
            trigger(window,"editorWorkspaceTables");
        }
        { // Owner on package 193: "panel object เมื่อขยายให้สูงขึ้น ไม่สามารถย่อกลับได้". The separator itself is dragged, up
          // and down again (D862): resizeDocks above always could, Qt's own drag only made a bottom dock taller.
            auto* network=dock(window,"editorObjectGroupNetwork");raise(window,"editorObjectGroupNetwork");
            auto* view=window.findChild<QDockWidget*>("editorCanvasDock");const int whole=window.height();
            const auto drag=[&](int by) {
                const QPoint from=network->mapTo(&window,QPoint(network->width()/2,-2));
                const auto move=[&](QEvent::Type type,QPoint at,Qt::MouseButton button,Qt::MouseButtons held) {
                    QMouseEvent e(type,QPointF(at),window.mapToGlobal(QPointF(at)),button,held,{});QApplication::sendEvent(&window,&e);};
                move(QEvent::MouseButtonPress,from,Qt::LeftButton,Qt::LeftButton);
                for(int i=1;i<=5;++i){move(QEvent::MouseMove,from+QPoint(0,by*i/5),Qt::NoButton,Qt::LeftButton);settle();}
                move(QEvent::MouseButtonRelease,from+QPoint(0,by),Qt::LeftButton,Qt::NoButton);settle();
            };
            const int first=network->height();drag(-120);const int tall=network->height();
            require(std::abs(tall-first-120)<=3,"The separator does not make the object panel taller");
            drag(60);require(std::abs(tall-60-network->height())<=3,"The separator does not make the object panel shorter");
            drag(2000);require(network->height()<=140&&window.height()==whole,"The object panel does not go as short as it can");
            const int low=network->height();drag(-100);
            require(std::abs(network->height()-low-100)<=8,"A short panel does not grow again");
            // The canvas alone gives and takes; a later window resize keeps the height chosen (D431).
            const int kept=network->height();window.resize(window.width(),whole-60);settle();
            require(std::abs(network->height()-kept)<=8&&view->height()>0,"A window resize lost the height dragged to");
            window.resize(window.width(),whole);settle();trigger(window,"editorWorkspaceTables");
        }
        auto* language=item<QComboBox>(window,"editorLanguage");auto* canvas=window.canvas();
        require(!window.findChild<QComboBox*>("editorObjectGroup")&&!window.findChild<QDockWidget*>("editorObjectsDock"),
                "The single Objects dock or its group picker is still built");
        // Inventory: six docks, each holding its group's pages in order; 23 pages in all.
        std::set<QWidget*> covered;
        for(const auto& group:groups) {
            auto* tabs=strip(window,group.key);
            require(dock(window,group.key)->isAncestorOf(tabs),"A group's strip is not in its own dock");
            require(tabs->count()==static_cast<int>(group.pages.size()),"A group holds the wrong number of pages");
            for(std::size_t i=0;i<group.pages.size();++i)
                require(tabs->widget(static_cast<int>(i))==test::tabPage(tabs,item<QWidget>(window,group.pages[i])),"A group's pages are out of order");
            // D462: a one-page group shows no strip; the dock title names it.
            require(tabs->tabBar()->isHidden()==(group.pages.size()==1),"A one-page group shows its strip, or a larger one lost it");
            for(int i=0;i<tabs->count();++i)covered.insert(tabs->widget(i));
        }
        require(covered.size()==23,"Object page inventory changed");
        // Titles and tab labels follow the language.
        for(int lang:{0,1}) {
            language->setCurrentIndex(lang);settle();const auto text=catalog(data,lang);
            for(const auto& group:groups) {
                require(!text.value(group.key).toString().isEmpty()&&dock(window,group.key)->windowTitle().compare(text.value(group.key).toString(),Qt::CaseInsensitive)==0,
                        "A dock is not titled by its group");
                auto* tabs=strip(window,group.key);
                for(int i=0;i<tabs->count();++i)require(!tabs->tabText(i).isEmpty(),"An untranslated page label");
            }
        }
        language->setCurrentIndex(0);settle();
        const auto revision=window.history().revision();const auto tick=window.runState().tick;
        // Tables workspace: the six docks share the bottom area as tabs, Network raised on Links.
        trigger(window,"editorWorkspaceTables");
        require(shownGroup(window)&&std::string(shownGroup(window))=="editorObjectGroupNetwork","Network is not the group on show");
        require(strip(window,"editorObjectGroupNetwork")->currentWidget()==test::tabPage(strip(window,"editorObjectGroupNetwork"),item<QWidget>(window,"editorLinkTable")),"Network does not open on Links");
        for(const auto& group:groups)
            require(window.dockWidgetArea(dock(window,group.key))==Qt::BottomDockWidgetArea&&!dock(window,group.key)->isFloating(),"A group dock is not in the bottom area");
        // The reason for D709: bringing any group forward, Results included, moves no panel and
        // resizes neither the bottom area nor the canvas.
        for(const auto& size:{QSize(1360,860),QSize(1024,768)}) {
            // D764: the group tabs appear once a second group is called up, so every group is called up first.
            for(const auto& group:groups)raise(window,group.key);
            window.resize(size);settle();raise(window,"editorObjectGroupNetwork");
            const auto view=canvas->viewport()->size();const int height=dock(window,"editorObjectGroupNetwork")->height();
            require(canvas->isVisible()&&view.width()>0,"Fixture: the canvas is not on show");
            for(int pass=0;pass<2;++pass)for(const auto& group:groups) {
                raise(window,group.key);
                require(shownGroup(window)&&std::string(shownGroup(window))==group.key,"Raising a group did not show it");
                require(dock(window,group.key)->height()==height,"Changing group resized the panel");
                require(canvas->isVisible()&&canvas->viewport()->size()==view,"Changing group resized or hid the canvas");
                require(window.width()<=size.width()&&window.height()<=size.height(),"A group forced the window larger");
                // ...and so does changing page inside it.
                auto* tabs=strip(window,group.key);
                for(int i=0;i<tabs->count();++i) {
                    tabs->setCurrentIndex(i);settle();
                    require(dock(window,group.key)->height()==height&&canvas->viewport()->size()==view,"Changing page resized a panel");
                }
                tabs->setCurrentIndex(0);settle();
            }
        }
        window.resize(1360,860);settle();
        // A jump to a page in a closed dock opens and raises that dock on that page (Recheck).
        trigger(window,"editorWorkspaceDrawing");require(!shownGroup(window),"Fixture: Drawing left a group on show");
        require(!item<QAction>(window,"editorObjects")->isChecked(),"The Objects button is lit with no group open");
        { // D888: a window that has only just opened, where docks hidden before the first show said nothing.
            EditorWindow fresh(data);fresh.resize(1360,860);fresh.show();settle();settle();
            require(item<QAction>(fresh,"editorObjects")->isChecked()==(shownGroup(fresh)!=nullptr),"The Objects button is lit at the start with no group open");
            // Moving a Link until a Connector's end leaves the road deletes the Connector (NETWORK_EDITOR_CONNECTORS), and says so.
            fresh.openFile(QString::fromStdString((data/"projects/four-leg-signalised.traffic.json").string()));settle();
            const auto before=documentJson(fresh.history().document());const auto count=fresh.history().document().network.connectors.size();auto* message=item<QLabel>(fresh,"editorError");
            fresh.canvas()->select("link-1");fresh.canvas()->hooks.translateRequested({.5,0});settle();
            require(fresh.history().document().network.connectors.size()==count&&message->text().isEmpty(),"A move that drops nothing gave a message");
            trigger(fresh,"editorUndo");fresh.canvas()->select("link-1");fresh.canvas()->hooks.translateRequested({0,-3.2});settle();
            require(fresh.history().document().network.connectors.size()<count,"Fixture: the move dropped no Connector");
            require(message->text().contains("West taper")&&message->text().contains("Ctrl+Z"),("A Connector was deleted without a word: "+message->text().toStdString()).c_str());
            trigger(fresh,"editorUndo");require(documentJson(fresh.history().document())==before,"One Undo did not bring all of it back");
            // A refused cell is told in words, not by its code and path.
            fresh.openFile(QString::fromStdString((data/"projects/study-area-consistency.traffic.json").string()));settle();
            auto* periods=item<QTableWidget>(fresh,"editorPeriodTable");require(periods->rowCount()>0,"Fixture: no study period");
            periods->item(0,periods->columnCount()-1)->setText("00:00:00");settle();
            require(message->text().contains("study period")&&!message->text().contains("PERIOD_INVALID"),"A refused period gave its code");
        }
        trigger(window,"editorRecheck");
        require(shownGroup(window)&&std::string(shownGroup(window))=="editorObjectGroupProblems","Recheck did not open Problems");
        // Tool navigation opens the tool's group on its page.
        for(const auto& [tool,key,content]:{std::tuple{9,"editorObjectGroupControl","editorConflictTable"},
                                            std::tuple{10,"editorObjectGroupMeasurement","editorCounterTable"},
                                            std::tuple{11,"editorObjectGroupMeasurement","editorSectionTable"},
                                            std::tuple{12,"editorObjectGroupDemand","editorZoneTable"},
                                            std::tuple{13,"editorObjectGroupMeasurement","editorNodeTable"},
                                            std::tuple{14,"editorObjectGroupNetwork","editorStreetSegmentTable"},
                                            std::tuple{16,"editorObjectGroupControl","editorDetectorTable"}}) {
            trigger(window,"editorWorkspaceTables");raise(window,"editorObjectGroupResults");
            item<QComboBox>(window,"editorTool")->setCurrentIndex(tool);settle();
            auto* page=item<QWidget>(window,content);
            require(shownGroup(window)&&std::string(shownGroup(window))==key&&test::objectStrip(page)->currentWidget()==test::tabPage(test::objectStrip(page),page),
                    "Tool navigation did not open its group");
        }
        item<QComboBox>(window,"editorTool")->setCurrentIndex(0);settle();
        // A failed Run opens Problems from a closed dock.
        auto* seed=item<QLineEdit>(window,"editorSeed");seed->setText("invalid");
        require(seed->text()=="invalid","Invalid-seed fixture was not set");
        trigger(window,"editorWorkspaceDrawing");require(!dock(window,"editorObjectGroupProblems")->isVisible(),"Dock hide fixture failed");
        trigger(window,"editorStep");
        require(shownGroup(window)&&std::string(shownGroup(window))=="editorObjectGroupProblems","Failed Run did not open Problems");
        seed->setText("42");
        // The Objects action closes and reopens every group dock, keeping the one on show.
        trigger(window,"editorWorkspaceTables");raise(window,"editorObjectGroupDemand");
        auto* objects=item<QAction>(window,"editorObjects");require(objects->isChecked(),"Objects action unchecked with docks open");
        objects->trigger();settle();
        require(!shownGroup(window)&&!objects->isChecked(),"The Objects action left a group dock open");
        for(const auto& group:groups)require(dock(window,group.key)->isHidden(),"The Objects action left a dock open behind a tab");
        objects->trigger();settle();
        require(objects->isChecked()&&std::string(shownGroup(window))=="editorObjectGroupDemand","Reopening forgot the group on show");
        // D764: Reset opens Network alone; every group has its own title row, alone or stacked.
        trigger(window,"editorResetLayout");trigger(window,"editorWorkspaceTables");
        for(const auto& group:groups)require(dock(window,group.key)->isHidden()==(std::string(group.key)!="editorObjectGroupNetwork"),"Reset did not leave Network alone open");
        for(const auto& group:groups)require(dock(window,group.key)->titleBarWidget()&&dock(window,group.key)->titleBarWidget()->objectName()=="editorDockTitle","A group has no title row of its own");
        require(dock(window,"editorObjectGroupNetwork")->titleBarWidget()->isVisible(),"The one open group's title row is hidden");
        raise(window,"editorObjectGroupDemand");
        require(dock(window,"editorObjectGroupNetwork")->titleBarWidget()->isVisible()||dock(window,"editorObjectGroupDemand")->titleBarWidget()->isVisible(),"A stacked group's title row is hidden");
        require(window.tabifiedDockWidgets(dock(window,"editorObjectGroupNetwork")).contains(dock(window,"editorObjectGroupDemand")),"A called-up group is not stacked");
        trigger(window,"editorWorkspaceTables");
        // Each group floats on its own, leaving the others where they were.
        auto* demand=dock(window,"editorObjectGroupDemand");demand->setFloating(true);settle();
        require(demand->isFloating()&&!dock(window,"editorObjectGroupNetwork")->isFloating(),"Floating one group floated another");
        require(demand->isVisible(),"A floated group closed");
        require(demand->titleBarWidget()->isVisible(),"A floating group lost its title row");
        // Focus keeps the groups; Reset returns them to the bottom with Network on Links.
        raise(window,"editorObjectGroupNetwork");
        trigger(window,"editorFocusCanvas");require(!dock(window,"editorObjectGroupNetwork")->isVisible(),"Focus fixture did not hide the docks");
        trigger(window,"editorFocusCanvas");
        require(dock(window,"editorObjectGroupNetwork")->isVisible()&&demand->isFloating(),"Focus forgot the docks");
        trigger(window,"editorResetLayout");trigger(window,"editorWorkspaceTables");
        require(!demand->isFloating()&&std::string(shownGroup(window))=="editorObjectGroupNetwork"&&
                strip(window,"editorObjectGroupNetwork")->currentWidget()==test::tabPage(strip(window,"editorObjectGroupNetwork"),item<QWidget>(window,"editorLinkTable")),"Reset did not return Network/Links");
        // Owner's check of package #202: a group opened from View on the drawing layout showed its title and half a button.
        for(const char* group:{"editorObjectGroupControl","editorObjectGroupResults"}) {
            trigger(window,"editorResetLayout");auto* opened=dock(window,group);opened->toggleViewAction()->trigger();settle();settle();
            QTableView* table=nullptr;for(auto* each:opened->findChildren<QTableView*>())if(each->isVisible()&&!table)table=each;
            require(table&&table->viewport()->height()>=4*table->verticalHeader()->defaultSectionSize()-4,"A group opened from View shows less than four rows");
        }
        // D891: closed and opened again, the area is as high as it was, with several groups in it too.
        trigger(window,"editorResetLayout");raise(window,"editorObjectGroupDemand");settle();settle();
        {
            auto* front=dock(window,"editorObjectGroupDemand");auto* objects=item<QAction>(window,"editorObjects");
            const int canvasHeight=item<QDockWidget>(window,"editorCanvasDock")->height();
            const int start=front->height();
            for(const int set:{start>230?start-60:start+60,start+canvasHeight-200}) { // the second taller than it opens by itself (D893)
                resizeDockHeight(window,item<QDockWidget>(window,"editorCanvasDock"),front,set);settle();
                const int height=front->height();require(std::abs(height-start)>20,"Fixture: the area did not change height");
                for(int round=0;round<3;++round) {
                    objects->trigger();settle();require(!front->isVisible(),"Fixture: the area did not close");
                    objects->trigger();settle();settle();
                    require(front->isVisible()&&std::abs(front->height()-height)<=5,"The Objects area reopened at another height");
                }
            }
        }
        trigger(window,"editorResetLayout");trigger(window,"editorWorkspaceTables");
        require(window.history().revision()==revision&&window.runState().tick==tick,"Group navigation changed the document or run");
        // Work done only for what is on show (review of D709). Qt keeps a dock behind another tab
        // "visible", so each check first proves its dock is behind, then that the work waited.
        {
            EditorWindow probe(data);probe.resize(1360,860);probe.show();settle();
            probe.openFile(QString::fromStdString((data/"projects/four-leg-signalised.traffic.json").string()));settle();
            trigger(probe,"editorWorkspaceTables");
            // (1) The Results tables are not rebuilt while Results is behind another group.
            auto* movements=item<QTableWidget>(probe,"editorMovementTable");
            raise(probe,"editorObjectGroupResults");raise(probe,"editorObjectGroupNetwork");
            require(shownGroup(probe)&&std::string(shownGroup(probe))=="editorObjectGroupNetwork","Fixture: Results is not behind Network");
            require(dock(probe,"editorObjectGroupResults")->isVisible(),"Fixture: Qt no longer keeps a tabbed-away dock visible");
            for(int i=0;i<200;++i)item<QAction>(probe,"editorStep")->trigger();
            settle();require(probe.runState().tick>0,"Fixture: the run did not step");
            require(movements->rowCount()==0,"The Results tables were rebuilt behind another tab");
            raise(probe,"editorObjectGroupResults");
            require(movements->rowCount()>0,"Bringing Results forward did not rebuild its tables");
            // (2) D68: the automatic conflict areas are derived only while their table is on show.
            require(!automaticConflicts(probe.history().document().network).empty(),"Fixture: the project has no automatic conflict areas");
            trigger(probe,"editorReset"); // a run in progress keeps the document read-only for some edits
            auto* conflicts=item<QTableWidget>(probe,"editorConflictTable");
            test::showObjectPage(conflicts);settle();
            require(shownGroup(probe)&&std::string(shownGroup(probe))=="editorObjectGroupControl","Fixture: Conflict areas is not on show");
            const int listed=conflicts->rowCount();
            raise(probe,"editorObjectGroupNetwork");
            require(dock(probe,"editorObjectGroupControl")->isVisible()&&test::objectStrip(conflicts)->currentWidget()==test::tabPage(test::objectStrip(conflicts),conflicts),
                    "Fixture: Conflict areas is no longer current behind its tab");
            probe.canvas()->select(probe.history().document().network.links.front().id);settle(); // any refresh
            require(conflicts->rowCount()<listed,"Automatic conflict areas were derived behind another tab (D68)");
            raise(probe,"editorObjectGroupControl");
            require(conflicts->rowCount()==listed,"Bringing Control forward did not list the automatic areas again");
        }
        if(argc>2) {
            language->setCurrentIndex(0);window.resize(1024,768);raise(window,"editorObjectGroupDemand");
            require(window.grab().save(QString::fromUtf8(argv[2])+"-en.png"),"English screenshot failed");
            language->setCurrentIndex(1);settle();
            require(window.grab().save(QString::fromUtf8(argv[2])+"-th.png"),"Thai screenshot failed");
        }
        std::cout<<"Object groups: six docks, inventory, stable sizes, on-show work, jumps, locales, focus and reset passed\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
