#include "table_layout.hpp"
#include "editor_interaction.hpp"
#include "editor_window.hpp"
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
            if(!syncing_&&chosen){const QSignalBlocker block(inputTable_);inputTable_->clearSelection();inputTable_->setCurrentItem(nullptr);}
            syncHighlightedRoute();
            if(!syncing_&&history_.document().definition&&chosen&&!ids.empty())canvas_->setSelection(ids);
        }});
    addObjectPage(routes_,"editorRouteTable");
    page(inputTable_,"editorInputTable","editorAddInput","editorEditInput","editorDeleteInput",
        [this](const auto& id){editInput(id);},"input");
    inputTable_->parentWidget()->findChild<QToolBar*>()->addAction(action("editorDemandPreview",{},[this]{showDemandPreview();}));
    inputTable_->parentWidget()->findChild<QToolBar*>()->addAction(action("editorDemandCatalog",{},[this]{editDemandCatalog();}));
    inputTable_->parentWidget()->findChild<QToolBar*>()->addAction(action("editorBehaviourLibrary",{},[this]{openBehaviourLibrary();}));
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
    connect(inputTable_,&QTableWidget::itemSelectionChanged,this,[this]{
        if(!syncing_&&inputTable_->selectionModel()->hasSelection())routes_->clearSelection();
        syncHighlightedRoute();
    });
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
    inputTable_->setHorizontalHeaderLabels({text("editorColumnId"),text("editorInputRoute"),text("editorInputVolume")});
    programTable_->setHorizontalHeaderLabels({text("editorColumnId"),text("editorColumnName"),text("editorControllerTiming")});
}
void EditorWindow::refreshDemand() {
    if (!routes_) return;
    routes_->refresh();
    const QSignalBlocker b(inputTable_), c(programTable_), e(decisionTable_);
    const auto inputId=selectedId(inputTable_),programId=selectedId(programTable_);
    const auto decisionId=selectedId(decisionTable_);
    inputTable_->setRowCount(0);programTable_->setRowCount(0);decisionTable_->setRowCount(0);
    if(history_.document().definition) {
        const auto& def=*history_.document().definition;
        for(const auto& i:def.inputs) {
            // The authored number is the Link total. What the run receives is that total divided
            // across the Link's lanes (M3.2.8b: a lane that cannot reach the end changes lanes), so
            // the row says both -- an author reading only the total would not know what each gets.
            // The split is laneSplit's, the compiler's own rule, so weights show as they are set.
            std::vector<std::size_t> chainLanes;std::size_t shareCount=0;
            for(const auto& r:def.routes)if(r.id==i.routeId) {
                for(const auto& c:routeLaneFamily(history_.document().network,r.segmentIds))if(!c.joined)chainLanes.push_back(c.lane); // D459
                shareCount=routeLaneShareCount(history_.document().network,r.segmentIds);
            }
            // M2.1.1: a routeless input names its Link, and splits across that Link's lanes.
            auto target=QString::fromStdString(i.routeId.empty()?i.routingDecisionId:i.routeId);
            if(!i.linkId.empty()) {
                target=text("editorInputLinkItem").arg(QString::fromStdString(i.linkId));
                chainLanes.clear();
                for(const auto& l:history_.document().network.links)if(l.id==i.linkId)
                    for(std::size_t k=0;k<l.lanes.size();++k)chainLanes.push_back(k);
                shareCount=chainLanes.size();
                // A decision placed on this Link chooses the lanes by destination, so no split to show.
                for(const auto& x:def.routingDecisions)if(x.linkId==i.linkId)chainLanes.clear();
            }
            auto volume=QString::number(i.vehiclesPerHour);
            // B-7 (D234): an owned type's kerbLanes limit, as the compiler applies it.
            const auto split=laneSplit(chainLanes,shareCount,i.laneShares,entryKerbLanes(history_.document().network,def,i));
            const auto lanes=split.fraction.size();
            if(lanes>1&&!split.weighted)volume+=" = "+QString::number(lanes)+QString::fromUtf8(" \u00d7 ")+
                editorDesign::formatValue(i.vehiclesPerHour/static_cast<double>(lanes),1);
            else if(lanes>1) {
                QStringList perLane;
                for(const double f:split.fraction)perLane<<editorDesign::formatValue(i.vehiclesPerHour*f,1);
                volume+=" = "+perLane.join(" + ");
            }
            const int n=inputTable_->rowCount();inputTable_->insertRow(n);
            // With counted intervals (M2.2) the figure is their mean over the span; say so.
            auto period=" ["+QString::number(i.startTime)+", "+QString::number(i.endTime)+"]";
            if(!i.intervals.empty())period+=" · "+text("editorInputIntervalCount").arg(static_cast<int>(i.intervals.size()));
            if(i.volumeFromCounts)period+=" · "+text("editorInputFromCountsTag"); // D142
            row(inputTable_,n,{QString::fromStdString(i.id),target,volume+period},i.id);
        }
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
    for(const auto& entry:std::vector<std::pair<QTableWidget*,std::string>>{{inputTable_,inputId},{programTable_,programId},{decisionTable_,decisionId}}) {
        auto* t=entry.first;
        for(int r=0;r<t->rowCount();++r)if(t->item(r,0)->data(Qt::UserRole).toString().toStdString()==entry.second)t->selectRow(r);
        fitTableColumns(t);
    }
}
void EditorWindow::selectDemand(const std::string& id) {
    for(auto* t=routes_->table();int r:std::views::iota(0,t->rowCount()))
        if(t->item(r,0)->data(Qt::UserRole).toString().toStdString()==id){revealObjectPage(routes_);t->selectRow(r);return;}
    for(auto* table:{inputTable_,programTable_,decisionTable_})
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
