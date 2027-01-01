#include "../src/shell/object_docks.hpp"
#include "../src/shell/group_title.hpp"
#include <QMenu>
#include <QTimer>
#include <QToolButton>
#include "../src/shell/workspace_layout.hpp"
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QLabel>
#include <QMainWindow>
#include <QTabBar>
#include <QTabWidget>
#include <QTest>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <iostream>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>
using namespace multra;
// D712: ObjectDocks through its own interface, in a bare window -- no editor, no project. The
// editor's use of it (jumps, Results, conflict areas) stays in object-groups-ui.
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
void settle(){QApplication::processEvents();QTest::qWait(20);}
template<class E,class F> void requireThrows(F f,const char* message){
    try{f();}catch(const E&){return;}
    throw std::runtime_error(message);
}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    try {
        QMainWindow window;window.resize(1200,800);
        window.setCentralWidget(new QLabel("canvas",&window));
        ObjectDocks docks(window);
        const auto& groups=ObjectDocks::groups();
        require(groups.size()==6&&docks.docks().size()==6,"Not one dock per task group");
        // add/host/page: every page lands in its own group's strip, in order.
        std::map<std::string,QWidget*> pages;
        for(const auto& [group,keys]:groups)for(const auto& key:keys) {
            auto* page=new QLabel(QString::fromStdString(key),docks.host(key));
            docks.add(page,key);pages[key]=page;
        }
        for(std::size_t g=0;g<groups.size();++g) {
            auto* strip=docks.host(groups[g].second.front());
            require(docks.docks()[g]->isAncestorOf(strip),"A group's strip is not in its own dock");
            require(strip->count()==static_cast<int>(groups[g].second.size()),"A strip holds another group's pages");
            for(std::size_t i=0;i<groups[g].second.size();++i)
                require(strip->widget(static_cast<int>(i))==pages[groups[g].second[i]]&&docks.page(groups[g].second[i])==pages[groups[g].second[i]],"Pages out of order or unregistered");
            require(strip->tabBar()->isHidden()==(groups[g].second.size()==1),"A one-page group shows its strip (D462)");
            require(docks.dock(groups[g].first)==docks.docks()[g],"dock(group) names another group's dock");
        }
        // Errors are refused, not silently placed.
        requireThrows<std::logic_error>([&]{docks.host("editorNoSuchTable");},"An unknown key found a strip");
        requireThrows<std::logic_error>([&]{docks.add(new QLabel,"editorLinkTable");},"A key was registered twice");
        requireThrows<std::out_of_range>([&]{docks.page("editorNoSuchTable");},"An unknown page was found");
        requireThrows<std::out_of_range>([&]{docks.dock("editorObjectGroupNoSuch");},"An unknown group found a dock");
        // translate labels pages by key, whatever their position.
        docks.host("editorLinkTable")->tabBar()->moveTab(0,2);
        docks.translate([](const std::string& key){return QString::fromStdString(key)+"*";});
        for(const auto& [key,page]:pages) {
            auto* strip=docks.host(key);
            require(strip->tabText(strip->indexOf(page))==QString::fromStdString(key)+"*","A page labelled by position");
        }
        docks.host("editorLinkTable")->tabBar()->moveTab(2,0);
        // arrange (Reset): the six tabbed in the bottom area, only Network open, on Links (D764).
        window.show();docks.arrange();settle();
        for(auto* dock:docks.docks())
            require(window.dockWidgetArea(dock)==Qt::BottomDockWidgetArea&&!dock->isFloating()&&dock->isHidden()==(dock!=docks.docks().front()),"Reset did not leave Network alone open in the bottom area");
        require(window.tabifiedDockWidgets(docks.docks().front()).size()==5,"The six docks are not one tab group");
        auto* network=docks.docks()[0];auto* control=docks.docks()[1];auto* measurement=docks.docks()[3];
        // callUp: a closed group comes back stacked with the open one, in front (D764).
        docks.callUp(control);settle();
        require(!control->isHidden()&&dockInFront(control)&&window.dockWidgetArea(control)==Qt::BottomDockWidgetArea&&!control->isFloating(),"callUp did not stack the group in front");
        require(window.tabifiedDockWidgets(network).contains(control),"A called-up group is not stacked with the open one");
        network->raise();settle();
        require(docks.shownPage()==pages["editorLinkTable"],"Network is not in front on Links");
        // D896: so does one chosen from the View menu, and unticking it there still closes it.
        auto* demand=docks.docks()[2];demand->toggleViewAction()->trigger();settle();
        require(dockInFront(demand)&&!dockInFront(network),"A group chosen from the menu stayed behind the open one");
        demand->toggleViewAction()->trigger();settle();
        require(demand->isHidden(),"Unticking a group did not close it");network->raise();settle();
        // Why dockInFront exists: Qt keeps a dock behind a tab "visible".
        require(control->isVisible(),"Fixture: Qt no longer keeps a tabbed-away dock visible; dockInFront may be simpler now");
        require(dockInFront(network)&&!dockInFront(control),"dockInFront does not tell the front dock from the one behind");
        // isCurrent is the strip alone; isShown also needs the dock in front.
        auto* conflicts=pages["editorConflictTable"];
        std::vector<QWidget*> reported;docks.onPageChanged([&](QWidget* page){reported.push_back(page);});
        docks.host("editorConflictTable")->setCurrentWidget(conflicts);settle();
        require(docks.isCurrent(conflicts)&&!docks.isShown(conflicts),"A page behind another tab counts as shown");
        reported.clear();control->raise();settle();
        require(docks.isShown(conflicts)&&dockInFront(control)&&!dockInFront(network),"Raising a dock did not bring it in front");
        require(std::find(reported.begin(),reported.end(),conflicts)!=reported.end(),"Bringing a dock forward did not report its page");
        reported.clear();docks.host("editorSignalTable")->setCurrentWidget(pages["editorSignalTable"]);settle();
        require(!reported.empty()&&reported.back()==pages["editorSignalTable"],"A page change in front was not reported");
        // body: a page's toolbar goes in its dock, above the strip.
        auto* bar=new QToolBar(&window);docks.body(pages["editorSignalTable"])->insertWidget(0,bar);settle();
        require(control->isAncestorOf(bar)&&bar->isVisible(),"A page toolbar is not in its dock");
        // show: a closed dock stays closed without reveal, opens and comes in front with it.
        measurement->close();settle();require(measurement->isHidden(),"Fixture: Measurement did not close");
        docks.show(pages["editorSectionTable"],false);settle();
        require(measurement->isHidden()&&docks.isCurrent(pages["editorSectionTable"]),"show without reveal opened the dock, or did not pick the page");
        docks.show(pages["editorSectionTable"]);settle();
        require(!measurement->isHidden()&&docks.isShown(pages["editorSectionTable"]),"show did not open and raise the dock");
        // setOpen closes all six and reopens them with the same dock in front; the bound action follows,
        // and toggling it does the same.
        QAction open(&window);docks.bindOpenAction(&open);
        require(open.isCheckable()&&open.isChecked(),"The open action is not checked while docks are open");
        docks.setOpen(false);settle();
        require(!open.isChecked(),"The open action stayed checked with every dock closed");
        for(auto* dock:docks.docks())require(dock->isHidden()&&!dockInFront(dock),"A closed dock is in front");
        docks.setOpen(true);settle();
        require(open.isChecked()&&dockInFront(measurement)&&docks.shownPage()==pages["editorSectionTable"],"Reopening lost the dock in front");
        open.trigger();settle();
        for(auto* dock:docks.docks())require(dock->isHidden(),"Unchecking the action left a dock open");
        open.trigger();settle();
        require(open.isChecked()&&dockInFront(measurement),"Checking the action did not reopen the docks as they were");
        measurement->close();settle();
        require(open.isChecked(),"Closing one dock unchecked the action while others are open");
        measurement->show();settle();
        // D764: every group has its own title row (GroupTitle), tabbed, alone or floating: name, "+", float, close.
        for(std::size_t i=0;i<docks.docks().size();++i)docks.docks()[i]->setWindowTitle(QString("Group %1").arg(i));
        settle();
        for(auto* dock:docks.docks()) {
            auto* title=dynamic_cast<GroupTitle*>(dock->titleBarWidget());
            require(title&&title->objectName()=="editorDockTitle","A group has no title row of its own");
            require(title->findChild<QLabel*>("editorDockTitleName")->text()==dock->windowTitle(),"A title row does not name its group");
        }
        {
            auto* title=dynamic_cast<GroupTitle*>(measurement->titleBarWidget());
            require(title->isVisible(),"A tabbed group's title row is hidden");
            // "+" lists the six groups, the open ones ticked; picking a closed one calls it up stacked.
            auto* results=docks.dock("editorObjectGroupResults");results->close();settle();
            auto* menu=title->callUpButton()->menu();emit menu->aboutToShow();
            require(menu->actions().size()==6,"The + menu does not list the six groups");
            QAction* pick=nullptr;
            for(auto* entry:menu->actions()) {
                require(entry->isChecked()==!docks.dock("editorObjectGroupNetwork")->isHidden()||entry->text()!=network->windowTitle(),"The + menu ticks a group wrongly");
                if(entry->text()==results->windowTitle())pick=entry;
            }
            require(pick&&!pick->isChecked(),"The + menu ticks a closed group");
            pick->trigger();settle();
            require(!results->isHidden()&&dockInFront(results)&&window.tabifiedDockWidgets(measurement).contains(results),"+ did not call the group up stacked");
            // Close and float on the row.
            dynamic_cast<GroupTitle*>(results->titleBarWidget())->closeButton()->click();settle();
            require(results->isHidden(),"The title row's close did not close its group");
            measurement->raise();settle();
            title->floatButton()->click();settle();
            require(measurement->isFloating()&&measurement->titleBarWidget()->isVisible(),"The title row's float did not float its group, or lost its row");
            title->floatButton()->click();settle();
            require(!measurement->isFloating(),"The title row's float did not dock its group back");
        }
        // Floating a dock out from behind its tab brings it on show: no visibilityChanged comes, so
        // dockInFront and the page report must not wait for one.
        measurement->raise();settle();
        require(!dockInFront(network)&&network->isVisible(),"Fixture: Network is not behind Measurement");
        reported.clear();network->setFloating(true);settle();
        require(network->isFloating(),"The dock did not float");
        require(dockInFront(network)&&docks.isShown(pages["editorLinkTable"]),"A dock floated out from behind its tab is not in front");
        require(std::find(reported.begin(),reported.end(),pages["editorLinkTable"])!=reported.end(),"Floating a dock out did not report its page");
        network->setFloating(false);settle();
        require(!network->isFloating()&&!dockInFront(network),"Docked back behind its tab, a dock still counts as in front");
        // D763: a tab dragged out of the bar floats its dock alone (Qt does this only with GroupedDragging).
        {
            require(window.dockOptions().testFlag(QMainWindow::GroupedDragging),"The window does not drag dock groups");
            docks.arrange();for(auto* dock:docks.docks())docks.callUp(dock);settle();
            for(std::size_t i=0;i<docks.docks().size();++i)docks.docks()[i]->setWindowTitle(QString("Group %1").arg(i));
            settle();
            QTabBar* bar=nullptr;
            for(auto* candidate:window.findChildren<QTabBar*>())
                for(int i=0;i<candidate->count();++i)if(candidate->tabText(i)==network->windowTitle()&&candidate->count()>2)bar=candidate;
            require(bar,"Fixture: no tab bar holds the docks");
            int at=-1;for(int i=0;i<bar->count();++i)if(bar->tabText(i)==network->windowTitle())at=i;
            const QPoint from=bar->tabRect(at).center();
            QTest::mousePress(bar,Qt::LeftButton,{},from);
            for(int step=1;step<=30;++step) {
                const QPointF to(from+QPoint(step*3,-step*10));
                QMouseEvent move(QEvent::MouseMove,to,bar->mapToGlobal(to),Qt::NoButton,Qt::LeftButton,{});
                QApplication::sendEvent(bar,&move);QTest::qWait(5);
            }
            QTest::mouseRelease(bar,Qt::LeftButton,{},from+QPoint(90,-300));settle();
            require(network->isFloating(),"Dragging a tab out did not float its dock");
            int floating=0;for(auto* dock:docks.docks())floating+=dock->isFloating();
            require(floating==1,"Dragging one tab out floated other docks");
            docks.arrange();settle();
            for(auto* dock:docks.docks())require(!dock->isFloating()&&window.dockWidgetArea(dock)==Qt::BottomDockWidgetArea,"Reset left a dragged dock out");
        }
        // D764: a group splits into two sides -- Lanes (here Connectors) beside Links in one panel.
        {
            docks.arrange();settle();
            auto* links=pages["editorLinkTable"];auto* connectors=pages["editorConnectorTable"];auto* types=pages["editorLinkTypeTable"];
            auto* left=docks.host("editorLinkTable");auto* right=window.findChild<QTabWidget*>("editorObjectGroupNetworkBeside");
            require(right&&right->isHidden()&&network->isAncestorOf(right),"The right side is missing, outside its group, or shown empty");
            reported.clear();docks.showBeside(connectors);settle();
            require(docks.isBeside(connectors)&&right->isVisible()&&right->currentWidget()==connectors&&left->indexOf(connectors)<0,"Show beside did not move the page right");
            require(docks.isShown(links)&&docks.isShown(connectors),"Both sides are not shown at once");
            require(std::abs(right->width()-left->width())<=right->width()/4,"The right side did not open at half the group");
            require(std::find(reported.begin(),reported.end(),connectors)!=reported.end(),"A page shown beside was not reported");
            require(right->tabPosition()==QTabWidget::South&&left->tabPosition()==QTabWidget::South,"Page tabs are not below the table");
            // A jump to a right-side page picks it there; moving back restores its own place.
            docks.show(types);docks.show(connectors);settle();require(right->currentWidget()==connectors&&docks.isCurrent(connectors),"A jump did not find the page beside");
            docks.showBeside(types);settle();require(right->count()==2,"A second page did not join the right side");
            docks.moveBack(connectors);settle();
            require(left->indexOf(connectors)==1&&!docks.isBeside(connectors),"Move back did not restore the page's place");
            // The right side's close joins its pages back and hides it; so does Reset.
            qobject_cast<QToolButton*>(right->cornerWidget(Qt::BottomRightCorner))->click();settle();
            require(right->isHidden()&&right->count()==0&&left->count()==5&&left->indexOf(types)==2,"Closing the right side did not join its pages back in order");
            docks.showBeside(types);docks.arrange();settle();
            require(right->isHidden()&&left->count()==5,"Reset did not join the sides");
            // A side keeps at least one page: a one-page group cannot split.
            docks.showBeside(pages["editorProblemTable"]);settle();
            require(!docks.isBeside(pages["editorProblemTable"]),"The only page left its side");
            // The page tab's menu offers it; a tab dropped on the right half does it.
            QTimer::singleShot(0,[&]{
                auto* menu=qobject_cast<QMenu*>(QApplication::activePopupWidget());
                require(menu&&menu->actions().size()==1,"The page tab has no Show beside menu");
                menu->actions().front()->trigger();menu->close();
            });
            const auto tab=left->tabBar()->tabRect(left->indexOf(connectors)).center();
            emit left->tabBar()->customContextMenuRequested(tab);settle();
            require(docks.isBeside(connectors),"The tab menu did not show the page beside");
            docks.joinBeside("editorObjectGroupNetwork");settle();
            auto* sides=window.findChild<QWidget*>("editorObjectGroupNetworkSides");
            const auto from=left->tabBar()->tabRect(left->indexOf(types)).center();
            const auto drop=sides->mapToGlobal(QPoint(sides->width()*3/4,sides->height()/2));
            QTest::mousePress(left->tabBar(),Qt::LeftButton,{},from);
            QTest::mouseRelease(left->tabBar(),Qt::LeftButton,{},left->tabBar()->mapFromGlobal(drop));settle();
            require(docks.isBeside(types),"A tab dropped on the right half did not go beside");
            docks.arrange();settle();
        }
        // dockInFront on a dock nobody tracks is isVisible(); tracking twice changes nothing.
        auto* other=new QDockWidget(&window);window.addDockWidget(Qt::RightDockWidgetArea,other);other->show();settle();
        require(dockInFront(other),"An untracked visible dock is not in front");
        other->hide();settle();require(!dockInFront(other),"An untracked hidden dock is in front");
        trackInFront(other);trackInFront(other);other->show();settle();
        require(dockInFront(other),"Tracking twice broke the dock's state");
        std::cout<<"Object docks: placement, errors, labels, arrange, in front, shown, reports, show, open, action, titles passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
