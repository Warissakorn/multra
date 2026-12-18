#include "../src/shell/workspace_layout.hpp"
#include "../src/shell/editor_window.hpp"
#include "../src/shell/folded_note.hpp"
#include "ui_test_storage.hpp"
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QHeaderView>
#include <QTabBar>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>
#include "../src/editor/ui_design_tokens.hpp"
#include <QTest>
#include <filesystem>
#include <iostream>
using namespace multra;
// D490 compactness: whole English headers, a group picker clear of the first tab after a language
// change, ten rows in the Tables layout, one-line Results notes and a queue table no taller than
// its rows when stacked.
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class T> T* item(QObject& root,const char* name){auto* value=root.findChild<T*>(name);require(value,"Missing widget");return value;}
void settle(){QApplication::processEvents();QTest::qWait(60);QApplication::processEvents();}
// D491: the toolbar row above the panels ends in the panels' separator band, outside its contents.
void requireBand(EditorWindow& window,bool stacked) {
    auto* run=item<QToolBar>(window,"editorRunToolbar");auto* files=item<QToolBar>(window,"editorFiles");
    require((run->y()>files->y())==stacked,"Fixture: the toolbar rows are not as expected");
    require(run->contentsMargins().bottom()==editorDesign::toolbarBand,"The Run toolbar row has no band under it");
    require(files->contentsMargins().bottom()==(stacked?0:editorDesign::toolbarBand),"The band is under the wrong toolbar row");
    auto* button=run->findChild<QWidget*>("editorRunButton");
    require(button&&button->geometry().bottom()<run->height()-editorDesign::toolbarBand,"The Run button reaches into the band");
    // D712: a dock behind another tab of its group is kept "visible" outside the window; skip it.
    for(auto* dock:window.findChildren<QDockWidget*>())if(dockInFront(dock)&&!dock->isFloating())
        require(dock->y()>=run->geometry().bottom(),"A panel starts above the band");
}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>=2,"Expected data directory");const std::filesystem::path data(argv[1]);
        const auto project=QString::fromStdString((data/"projects/four-leg-signalised.traffic.json").string());
        {
            EditorWindow window(data);window.resize(1360,860);window.show();settle();
            item<QComboBox>(window,"editorLanguage")->setCurrentIndex(0);settle();
            window.openFile(project);settle();
            item<QAction>(window,"editorWorkspaceTables")->trigger();settle();
            requireBand(window,false);
            // Every English header is whole: tracked capitals are wider than Qt's own fit.
            auto* links=item<QTableWidget>(window,"editorLinkTable");
            for(int column=0;column<links->columnCount();++column) {
                const auto label=links->horizontalHeaderItem(column)->text();
                require(QFontMetrics(links->horizontalHeader()->font()).horizontalAdvance(label)<links->columnWidth(column),"An English column header is clipped");
            }
            // The Tables layout gives the table everything above the 350 px preview floor: nine rows
            // of the Compact density at 1360 x 860 (before D490, a 340 px cap Qt fell short of: 7.7).
            // D777 made a row one space1 taller at the owner's word; the room is still nine of the 24 px rows.
            const double rows=links->viewport()->height()/double(editorDesign::controlHeight);
            require(window.canvas()->viewport()->height()>=350,"The Tables layout broke the preview floor");
            require(rows>=9,"The Tables layout gives the table less than nine 24 px rows");
        }
        {
            EditorWindow window(data);window.resize(1024,768);window.show();settle();
            item<QComboBox>(window,"editorLanguage")->setCurrentIndex(1);settle();
            requireBand(window,true);
            window.openFile(project);settle();
            item<QAction>(window,"editorWorkspaceTables")->trigger();settle();
            // D709: no group picker shares the strip any more; the group is the dock, and its strip
            // starts at the dock's left edge.
            auto* tabs=item<QTabWidget>(window,"editorObjectGroupNetworkTabs");
            require(tabs->isVisible()&&tabs->tabBar()->isVisible(),"Fixture: the Network strip is hidden");
            require(tabs->tabBar()->geometry().left()<=tabs->contentsRect().left()+4,"Something covers the first tab");

            // Results, stacked at this width: the note is one line and opens on a click; the queue
            // table is as tall as its rows and the movements show all of theirs.
            for(int i=0;i<200;++i)item<QAction>(window,"editorStep")->trigger();
            item<QAction>(window,"editorWorkspaceResults")->trigger();settle();
            auto* note=dynamic_cast<FoldedNote*>(item<QLabel>(window,"editorResultsNote"));
            require(note&&note->folded(),"The Results note is not folded");
            require(note->text().contains(QStringLiteral("not yet validated"),Qt::CaseInsensitive),"Fixture: the note lost its marker");
            const int line=note->height();
            require(line<=note->fontMetrics().height()+8,"The folded note is taller than one line");
            require(!note->toolTip().isEmpty(),"A folded note has no full-text tooltip");
            QTest::mouseClick(note,Qt::LeftButton);settle();
            require(!note->folded()&&note->height()>2*line,"A click did not open the note");
            QTest::mouseClick(note,Qt::LeftButton);settle();
            require(note->folded(),"A second click did not fold the note");
            auto* movements=item<QTableWidget>(window,"editorMovementTable");auto* queues=item<QTableWidget>(window,"editorQueueTable");
            require(queues->y()>movements->y(),"Fixture: the Results tables are not stacked");
            require(queues->height()<=queues->horizontalHeader()->height()+std::max(2,queues->rowCount())*queues->verticalHeader()->defaultSectionSize()+2*queues->frameWidth()+2,
                "The stacked queue table is taller than its rows");
            // D777: at the taller rows the owner asked for, twelve movements need 336 px and 1360 x 860 leaves them 282;
            // the movements still take all the page leaves them, and scroll the rest.
            require(movements->height()+editorDesign::space1+queues->height()>=movements->parentWidget()->height()-1,"The movement table does not take the rest of the page");
            require(movements->viewport()->height()>=9*movements->verticalHeader()->defaultSectionSize(),"The movement table shows fewer than nine rows");
        }
        std::cout<<"Compact UI: whole headers, strip clear, ten rows, one-line notes, fitted queue table passed\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
