#include "../src/shell/editor_window.hpp"
#include "../src/shell/results_csv_source.hpp"
#include "ui_test_storage.hpp"
#include <QApplication>
#include <QFile>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
using namespace multra;
// D714: Results → Export and Copy ask the tab on show through ResultsCsvSource. Every tab with its
// own CSV is reached that way and exports exactly its own CSV; every other tab keeps the window's
// export; each refuses to write over the project with its own code.
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
// What a call returns, or the code it throws, so a refusal compares like a result.
template<class F> std::string outcome(F f){try{return "ok:"+f();}catch(const std::exception& e){return std::string("threw:")+e.what();}}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>=2,"Expected data directory");const std::filesystem::path data(argv[1]);
        QTemporaryDir temp;require(temp.isValid(),"Temporary directory unavailable");
        const auto project=temp.filePath("csv-source.traffic.json");
        require(QFile::copy(QString::fromStdString((data/"projects/four-leg-signalised.traffic.json").string()),project),"Fixture copy failed");
        QFile::setPermissions(project,QFileDevice::ReadOwner|QFileDevice::WriteOwner);
        EditorWindow w(data);w.show();QTest::qWait(30);
        w.openFile(project);QApplication::processEvents();
        auto* inner=w.findChild<QTabWidget*>("editorResultsTabs");require(inner,"No Results tabs");
        // The tabs that export their own CSV, by their page's object name.
        const std::set<std::string> sources{"editorConsistencyPanel","editorDynamicPanel","editorModeChoicePanel","editorNodeAnalysisPanel",
                                            "editorProcedurePanel","editorTripDistributionPanel","editorTripGenerationPanel"};
        std::set<std::string> reached;int others=0;
        for(int i=0;i<inner->count();++i) {
            inner->setTabVisible(i,true);inner->setCurrentIndex(i);QApplication::processEvents();
            require(inner->currentIndex()==i,"Fixture: a Results tab could not be made current");
            auto* page=inner->currentWidget();const auto name=page->objectName().toStdString();
            const auto* source=w.resultsCsvSource();
            if(!sources.count(name)) {
                // Movements, Macro, Meso and the rest keep the window's export, and its refusal.
                require(!source,"A tab without its own CSV is treated as one");
                require(outcome([&]{w.exportResults(project);return std::string();})=="threw:EDIT_EXPORT_PROJECT","A window-export tab refuses the project with another code");
                ++others;continue;
            }
            require(source&&dynamic_cast<const QWidget*>(source)==page,"A tab with its own CSV is not reached through ResultsCsvSource");
            reached.insert(name);
            // Export and Copy write exactly the tab's own CSV -- or refuse exactly as it does.
            require(outcome([&]{return w.resultsCsv();})==outcome([&]{return source->csv();}),"resultsCsv is not the tab's own CSV");
            const std::string code=name=="editorNodeAnalysisPanel"?"EDIT_ANALYSIS_EXPORT_PROTECTED":"EDIT_EXPORT_PROJECT";
            require(source->protectedExportCode()==code,"A tab names the wrong refusal for the project file");
            require(outcome([&]{w.exportResults(project);return std::string();})=="threw:"+code,"Export over the project is not refused with the tab's code");
        }
        require(reached==sources,"Not every tab with its own CSV was found among the Results tabs");
        require(others>0,"Fixture: no tab with the window's export");
        std::cout<<"Results CSV sources: "<<reached.size()<<" tabs export their own CSV, "<<others<<" the window's; refusals passed\n";
        return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
