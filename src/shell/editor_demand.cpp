#include "table_layout.hpp"
#include "row_table.hpp"
#include "editor_interaction.hpp"
#include "editor_window.hpp"
#include "object_docks.hpp"
#include "controllers_panel.hpp"
#include "network_tables.hpp"
#include "signal_head_editor.hpp"
#include "decisions_panel.hpp"
#include "inputs_panel.hpp"
#include "routes_panel.hpp"
#include "../project/counted_volumes.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLabel>
#include <QMessageBox>
#include <QAbstractButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <ranges>
#include <memory>
#include <vector>

namespace multra {
void EditorWindow::buildDemandTables() {
    // D696: the Routes tab is its own panel; the window keeps what a route row means elsewhere.
    routes_=new RoutesPanel(objectDocks_->host("editorRouteTable"),objectTabContext(),{[this](const auto& ids){deleteDemand("route",ids);},
        [this](const std::vector<std::string>& ids,bool chosen){
            if(!networkTables_->syncing()&&chosen)inputs_->clearSelection();
            syncHighlightedRoute();
            if(!networkTables_->syncing()&&history_.document().definition&&chosen&&!ids.empty())canvas_->setSelection(ids);
        }});
    objectDocks_->add(routes_,"editorRouteTable");
    // D697: so is the Inputs tab; its toolbar also carries the window's preview, catalog and library.
    inputs_=new InputsPanel(objectDocks_->host("editorInputTable"),objectTabContext(),{[this](const auto& ids){deleteDemand("input",ids);},
        [this](bool chosen){if(!networkTables_->syncing()&&chosen)routes_->clearSelection();syncHighlightedRoute();}});
    objectDocks_->add(inputs_,"editorInputTable");
    inputs_->toolbar()->addAction(action("editorDemandPreview",{},[this]{showDemandPreview();}));
    inputs_->toolbar()->addAction(action("editorDemandCatalog",{},[this]{editDemandCatalog();}));
    inputs_->toolbar()->addAction(action("editorBehaviourLibrary",{},[this]{openBehaviourLibrary();}));
    // M2.7b: signal controllers, and below them any legacy program an older file still carries (D699).
    controllers_=new ControllersPanel(objectDocks_->host("editorProgramTable"),objectTabContext(),[this](const auto& ids){deleteDemand("signal",ids);});
    objectDocks_->add(controllers_,"editorProgramTable");
    // Preserve the existing presentation order; page identity does not depend on it.
    decisions_=new DecisionsPanel(objectDocks_->host("editorDecisionTable"),objectTabContext(),[this](const auto& ids){deleteDemand("decision",ids);}); // D698
    objectDocks_->add(decisions_,"editorDecisionTable");
    auto* bar=new QToolBar(this); // Head editing acts on the selected signal row.
    // D700: the head dialog, with the controllers tab's dialog as its "new controller".
    heads_=std::make_shared<SignalHeadEditor>(this,objectTabContext(),[this]{return controllers_->editController();});
    bar->addAction(action("editorAddHead",{},[this]{heads_->edit();}));
    bar->addAction(action("editorEditHead",{},[this]{const auto id=selectedRowId(networkTables_->heads());if(!id.empty())heads_->edit(id);}));
    bar->addAction(action("editorDeleteHead",{},[this]{const auto ids=selectedRowIds(networkTables_->heads());if(!ids.empty())deleteDemand("head",ids);}));
    // D849: the head's row as every object row; a Link's or Connector's row deletes as its shape on the canvas does.
    auto* headRows=networkTables_->heads();auto* editHead=actions_.at("editorEditHead");auto* deleteHead=actions_.at("editorDeleteHead");
    openRowOn(headRows,this,[editHead]{editHead->trigger();});deleteRowOn(headRows,deleteHead);
    for(auto* rows:{networkTables_->links(),networkTables_->connectors()})deleteRowOn(rows,actions_.at("editorDeleteSelected"));
    action("editorRunSettings",{},[this]{editRunSettings();});
    // The toolbar belongs to the containing dock layout, not the table viewport.
    objectDocks_->body(networkTables_->heads())->insertWidget(0,bar); // the Control dock (D709)
    bar->setVisible(objectDocks_->isCurrent(networkTables_->heads()));
    objectDocks_->onPageChanged([this,bar](QWidget*){bar->setVisible(objectDocks_->isCurrent(networkTables_->heads()));});
}
void EditorWindow::translateDemand() {
    routes_->translate();
    decisions_->translate();
    inputs_->translate();
    controllers_->translate();
}
void EditorWindow::refreshDemand() {
    if (!routes_) return;
    routes_->refresh();inputs_->refresh();controllers_->refresh();decisions_->refresh();
}
// The tab whose row has `id` comes forward with that row selected (D696–D699: each tab is a panel).
void EditorWindow::selectDemand(const std::string& id) {
    for(ObjectTabPanel* panel:std::initializer_list<ObjectTabPanel*>{routes_,inputs_,controllers_,decisions_})
        for(auto* t=panel->table();int r:std::views::iota(0,t->rowCount()))
            if(t->item(r,0)->data(Qt::UserRole).toString().toStdString()==id){showObjectPage(panel);selectOneRow(t, r);return;}
}
void EditorWindow::deleteDemand(const std::string& kind,const std::vector<std::string>& ids) {
    QMessageBox box(QMessageBox::Question,text("editorDeleteSelected"),text("editorDeleteDemandWarning").arg(ids.size()),
        QMessageBox::Yes|QMessageBox::No,this);
    box.button(QMessageBox::Yes)->setText(text("editorConfirm"));box.button(QMessageBox::No)->setText(text("editorCancel"));
    box.setDefaultButton(QMessageBox::No);if(box.exec()!=QMessageBox::Yes)return;
    execute("editorDeleteSelected",[&](auto& d){for(const auto& id:ids){
        if(kind=="route")deleteRoute(d,id);else if(kind=="input")deleteInput(d,id);
        else if(kind=="signal") {
            const auto& controllers=demand(d).signalControllers;
            if(std::any_of(controllers.begin(),controllers.end(),[&](const auto& c){return c.id==id;}))deleteSignalController(d,id);
            else deleteProgram(d,id);
        }else if(kind=="decision")deleteRoutingDecision(d,id);
        else deleteSignalHead(d,id);
    }});
}
}
