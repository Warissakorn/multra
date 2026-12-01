#include "table_layout.hpp"
#include "table_grid.hpp"
#include "editor_window.hpp"
#include "network_tables.hpp"
#include "object_docks.hpp"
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
ObjectTabContext EditorWindow::objectTabContext() {
    return {[this]()->const ProjectDocument&{return history_.document();},[this]{return history_.revision();},
            [this](const std::string& key){return text(key);},
            [this](const std::string& key,const std::function<void()>& run){return action(key,{},run);},
            [this](const std::string& name,const std::function<void(ProjectDocument&)>& change){return execute(name,change);},
            [this](const std::string& name,const std::function<void(ProjectDocument&)>& change){return commitChange(name,change);},
            [this]{refresh(false);},[this](QWidget* page){showObjectPage(page);},data_,
            [this]()->const std::vector<std::string>&{return canvas_->selection();},[this](const std::exception& e){showError(e);},&objectSelection_,
            [this](const std::string& name,const std::function<void(ProjectDocument&)>& change){return execute(name,change,true);}};
}
QWidget* EditorWindow::objectPage(const std::string& key) const { return objectDocks_->page(key); }
void EditorWindow::translateObjectPages() { objectDocks_->translate([this](const std::string& key){return text(key);}); }
void EditorWindow::showObjectPage(QWidget* page) { objectDocks_->show(page); } // showing a panel exits focus mode (buildWorkspace)
void EditorWindow::buildObjectTables() {
    // D709: each task group is its own dock, titled by its group (D462) and sized on its own.
    objectDocks_=std::make_unique<ObjectDocks>(*this);
    for(const auto& [group,keys]:ObjectDocks::groups())texts_[group]=objectDocks_->dock(group); // titled by the window's translate
    // D701: the network tables and their canvas selection sync are their own object.
    networkTables_=new NetworkTables(objectDocks_->host("editorLinkTable"),objectTabContext(),[this](const std::vector<std::string>& ids){
        canvas_->setSelection(ids);
        if (!ids.empty()) canvas_->frame(ids.back());
    });
    for (auto* view : {networkTables_->links(),networkTables_->connectors(),networkTables_->heads()}) objectDocks_->add(view,view->objectName().toStdString());
    buildDiagnostics();
    // The Objects action opens or closes every group's dock together; each dock keeps its own
    // close button and View > Objects and problems entry.
    objectDocks_->bindOpenAction(action("editorObjects",QKeySequence("Ctrl+Shift+O"),[]{}));
}
void EditorWindow::retranslateTables() {
    networkTables_->translate();
    const char* problemColumns[]={"editorColumnSeverity","editorColumnCode","editorColumnObject","editorColumnWhere"};
    QStringList labels;
    for (int i=0;i<problemTable_->columnCount();++i) labels<<text(problemColumns[i]);
    problemTable_->setHorizontalHeaderLabels(labels);
}
}
