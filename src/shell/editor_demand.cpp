#include "table_layout.hpp"
#include "editor_interaction.hpp"
#include "editor_window.hpp"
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
namespace {
std::string selectedId(QTableWidget* table) {
    const auto* cell=table->item(table->currentRow(),0);
    return cell && !table->selectedItems().isEmpty()?cell->data(Qt::UserRole).toString().toStdString():std::string{};
}
void row(QTableWidget* t,int r,const QStringList& values,const std::string& id) {
    for (int c=0;c<values.size();++c) {
        auto* cell=new QTableWidgetItem(values[c]); cell->setData(Qt::UserRole,QString::fromStdString(id));
        if(c==0||c==2)editorDesign::setNumericText(cell,c==2);
        t->setItem(r,c,cell);
    }
}
}
void EditorWindow::buildDemandTables() {
    const auto page=[&](QTableWidget*& view,const char* name,const char* add,const char* edit,const char* remove,
                        const std::function<void(const std::string&)>& open,const char* kind) {
        auto* body=new QWidget(objects_); auto* layout=new QVBoxLayout(body);
        layout->setContentsMargins(0,0,0,0);layout->setSpacing(editorDesign::space1);
        auto* bar=new QToolBar(body); layout->addWidget(bar);
        view=new QTableWidget(0,3,body); view->setObjectName(name);
        view->setEditTriggers(QAbstractItemView::NoEditTriggers);
        view->setSelectionBehavior(QAbstractItemView::SelectRows);
        view->setSelectionMode(QAbstractItemView::SingleSelection);
        view->horizontalHeader()->setStretchLastSection(true); view->verticalHeader()->hide();
        layout->addWidget(view); addObjectPage(body,name);
        auto* table=view;
        bar->addAction(action(add,{},[open]{open({});}));
        bar->addAction(action(edit,{},[table,open]{const auto id=selectedId(table); if(!id.empty()) open(id);}));
        bar->addAction(action(remove,{},[this,table,kind]{const auto id=selectedId(table); if(!id.empty()) deleteDemand(kind,id);}));
        connect(table,&QTableWidget::cellDoubleClicked,this,[table,open](int,int){open(selectedId(table));});
    };
    // D696: the Routes tab is its own panel; the window keeps what a route row means elsewhere.
    routes_=new RoutesPanel(objects_,objectTabContext(),{[this](const auto& id){deleteDemand("route",id);},
        [this](const std::vector<std::string>& ids,bool chosen){
            if(!syncing_&&chosen)inputs_->clearSelection();
            syncHighlightedRoute();
            if(!syncing_&&history_.document().definition&&chosen&&!ids.empty())canvas_->setSelection(ids);
        }});
    addObjectPage(routes_,"editorRouteTable");
    // D697: so is the Inputs tab; its toolbar also carries the window's preview, catalog and library.
    inputs_=new InputsPanel(objects_,objectTabContext(),{[this](const auto& id){deleteDemand("input",id);},
        [this](bool chosen){if(!syncing_&&chosen)routes_->clearSelection();syncHighlightedRoute();}});
    addObjectPage(inputs_,"editorInputTable");
    inputs_->toolbar()->addAction(action("editorDemandPreview",{},[this]{showDemandPreview();}));
    inputs_->toolbar()->addAction(action("editorDemandCatalog",{},[this]{editDemandCatalog();}));
    inputs_->toolbar()->addAction(action("editorBehaviourLibrary",{},[this]{openBehaviourLibrary();}));
    // M2.7b: signal controllers, and below them any legacy program an older file still carries.
    page(programTable_,"editorProgramTable","editorAddController","editorEditController","editorDeleteController",
        [this](const auto& id){
            const auto& def=history_.document().definition;
            if(!id.empty() && def && std::any_of(def->signalPrograms.begin(),def->signalPrograms.end(),[&](const auto& p){return p.id==id;}))
                editProgram(id);
            else editController(id);
        },"signal");
    // Preserve the existing presentation order; page identity does not depend on it.
    page(decisionTable_,"editorDecisionTable","editorAddDecision","editorEditDecision","editorDeleteDecision",
        [this](const auto& id){editDecision(id);},"decision");
    auto* bar=new QToolBar(objects_); // Head editing acts on the selected signal row.
    bar->addAction(action("editorAddHead",{},[this]{editHead();}));
    bar->addAction(action("editorEditHead",{},[this]{auto id=selectedId(signalTable_);if(!id.empty())editHead(id);}));
    bar->addAction(action("editorDeleteHead",{},[this]{auto id=selectedId(signalTable_);if(!id.empty())deleteDemand("head",id);}));
    action("editorRunSettings",{},[this]{editRunSettings();});
    // The toolbar belongs to the containing dock layout, not the table viewport.
    qobject_cast<QVBoxLayout*>(objects_->parentWidget()->layout())->insertWidget(0,bar);
    bar->setVisible(objects_->currentWidget()==signalTable_);
    connect(objects_,&QTabWidget::currentChanged,bar,[this,bar](int index){bar->setVisible(objects_->widget(index)==signalTable_);});
}
void EditorWindow::translateDemand() {
    routes_->translate();
    decisionTable_->setHorizontalHeaderLabels({text("editorColumnId"),text("editorDecisionName"),text("editorDecisionRoutes")});
    inputs_->translate();
    programTable_->setHorizontalHeaderLabels({text("editorColumnId"),text("editorColumnName"),text("editorControllerTiming")});
}
void EditorWindow::refreshDemand() {
    if (!routes_) return;
    routes_->refresh();inputs_->refresh();
    const QSignalBlocker c(programTable_), e(decisionTable_);
    const auto programId=selectedId(programTable_);
    const auto decisionId=selectedId(decisionTable_);
    programTable_->setRowCount(0);decisionTable_->setRowCount(0);
    if(history_.document().definition) {
        const auto& def=*history_.document().definition;
        for(const auto& x:def.routingDecisions) {
            QStringList flows;
            for(const auto& r:x.routes)flows<<QString::fromStdString(r.destinationLinkId.empty()?r.routeId:"\u2192 "+r.destinationLinkId)
                +" \u00d7 "+QString::number(r.relativeFlow);
            // A placed decision (M2.1.1) says where it sits.
            if(!x.linkId.empty())flows.prepend(text("editorDecisionAtLink").arg(QString::fromStdString(x.linkId)));
            if(!x.intervals.empty())flows<<text("editorDecisionIntervalCount").arg(static_cast<int>(x.intervals.size())); // M2.1.2
            // D142: these counts are also the volume of every input that takes it from them.
            const auto feeds=std::count_if(def.inputs.begin(),def.inputs.end(),[&](const auto& i){
                const auto* counted=i.volumeFromCounts?countedDecision(def,i):nullptr;return counted&&counted->id==x.id;});
            if(feeds>0)flows<<text("editorDecisionFeedsVolume").arg(static_cast<int>(feeds));
            const int n=decisionTable_->rowCount();decisionTable_->insertRow(n);
            row(decisionTable_,n,{QString::fromStdString(x.id),QString::fromStdString(x.name),flows.join(", ")},x.id);
        }
        for(const auto& c:def.signalControllers) {
            const int n=programTable_->rowCount();programTable_->insertRow(n);
            row(programTable_,n,{QString::fromStdString(c.id),QString::fromStdString(c.name),
                text("editorControllerSummary").arg(c.cycle).arg(c.offset).arg(static_cast<int>(c.groups.size()))},c.id);
        }
        for(const auto& p:def.signalPrograms) {
            double cycle=0;for(const auto& f:p.phases)cycle+=f.duration;
            const int n=programTable_->rowCount();programTable_->insertRow(n);
            row(programTable_,n,{QString::fromStdString(p.id),text("editorLegacyProgram").arg(QString::fromStdString(p.id)),
                text("editorControllerSummary").arg(cycle).arg(p.offset).arg(1)},p.id);
        }
    }
    for(const auto& entry:std::vector<std::pair<QTableWidget*,std::string>>{{programTable_,programId},{decisionTable_,decisionId}}) {
        auto* t=entry.first;
        for(int r=0;r<t->rowCount();++r)if(t->item(r,0)->data(Qt::UserRole).toString().toStdString()==entry.second)t->selectRow(r);
        fitTableColumns(t);
    }
}
void EditorWindow::selectDemand(const std::string& id) {
    for(ObjectTabPanel* panel:std::initializer_list<ObjectTabPanel*>{routes_,inputs_})
        for(auto* t=panel->table();int r:std::views::iota(0,t->rowCount()))
            if(t->item(r,0)->data(Qt::UserRole).toString().toStdString()==id){revealObjectPage(panel);t->selectRow(r);return;}
    for(auto* table:{programTable_,decisionTable_})
        for(int r=0;r<table->rowCount();++r)if(table->item(r,0)->data(Qt::UserRole).toString().toStdString()==id) {
            revealObjectPage(objectPages_.at(table->objectName().toStdString()));table->selectRow(r);return;
        }
}
void EditorWindow::deleteDemand(const std::string& kind,const std::string& id) {
    QMessageBox box(QMessageBox::Question,text("editorDeleteSelected"),text("editorDeleteDemandWarning"),
        QMessageBox::Yes|QMessageBox::No,this);
    box.button(QMessageBox::Yes)->setText(text("editorConfirm"));box.button(QMessageBox::No)->setText(text("editorCancel"));
    box.setDefaultButton(QMessageBox::No);if(box.exec()!=QMessageBox::Yes)return;
    execute("editorDeleteSelected",[&](auto& d){
        if(kind=="route")deleteRoute(d,id);else if(kind=="input")deleteInput(d,id);
        else if(kind=="signal") {
            const auto& controllers=demand(d).signalControllers;
            if(std::any_of(controllers.begin(),controllers.end(),[&](const auto& c){return c.id==id;}))deleteSignalController(d,id);
            else deleteProgram(d,id);
        }else if(kind=="decision")deleteRoutingDecision(d,id);
        else deleteSignalHead(d,id);
    });
}
}
