#include "network_tables.hpp"
#include "signal_head_editor.hpp"
#include "table_grid.hpp"
#include "table_layout.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/network/diagnostics.hpp"
#include <QApplication>
#include <QHeaderView>
#include <QSignalBlocker>
#include <QTableWidget>
#include <algorithm>

// D701: the Links, Connectors and Signal heads tables and their canvas selection sync, moved off
// EditorWindow (editor_tables.cpp) behind ObjectTabContext and the window's select-and-frame. Their
// behaviour is unchanged.
namespace multra {
namespace {
QTableWidget* table(QWidget* parent, const char* name, int columns) {
    auto* view=new QTableWidget(0,columns,parent); view->setObjectName(name);
    view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    view->setSelectionBehavior(QAbstractItemView::SelectRows);
    view->setSelectionMode(QAbstractItemView::ExtendedSelection);
    view->verticalHeader()->setVisible(false);
    view->horizontalHeader()->setStretchLastSection(true);
    return view;
}
void fill(QTableWidget* view,int row,const QStringList& values,const QString& id) {
    for (int column=0; column<values.size(); ++column) {
        auto* cell=new QTableWidgetItem(values[column]);
        if(column==0||column>=2)editorDesign::setNumericText(cell,column>=2);
        // Every row carries the object id it names; nothing reads a row back out of its text.
        cell->setData(Qt::UserRole,id);
        view->setItem(row,column,cell);
    }
}
QString metres(double value) { return editorDesign::formatValue(value,2); }
}
NetworkTables::NetworkTables(QWidget* parent,ObjectTabContext context,std::function<void(const std::vector<std::string>&)> select)
    : QObject(parent),context_(std::move(context)),select_(std::move(select)) {
    links_=table(parent,"editorLinkTable",5);
    connectors_=table(parent,"editorConnectorTable",5);
    heads_=table(parent,"editorSignalTable",5);
    // Selection flows one way at a time: the sync flag keeps the two views from echoing.
    for (auto* view : {links_,connectors_,heads_})
        connect(view,&QTableWidget::itemSelectionChanged,this,[this,view]{
            if (syncing_) return;
            std::vector<std::string> ids;
            if(QApplication::keyboardModifiers()&(Qt::ControlModifier|Qt::ShiftModifier)) {
                ids=context_.selection();
                for(int row=0;row<view->rowCount();++row) {
                    const auto id=selectableFor(context_.document().network,view->item(row,0)->data(Qt::UserRole).toString().toStdString());
                    std::erase(ids,id);
                }
            }
            // A row is chosen when any of its cells is selected (D490): a cell block picks its rows.
            for (const int row : selectedTableRows(view)) {
                const auto id=selectableFor(context_.document().network,view->item(row,0)->data(Qt::UserRole).toString().toStdString());
                if (!id.empty()) ids.push_back(id);
            }
            select_(ids);
        });
}
void NetworkTables::translate() {
    // Name sits next to ID, as it does in every Vissim list.
    const char* linkColumns[]={"editorColumnId","editorColumnName","editorColumnLanes","editorColumnLength","editorColumnHeads"};
    const char* connectorColumns[]={"editorColumnId","editorColumnName","editorColumnFrom","editorColumnTo","editorColumnLength"};
    const char* signalColumns[]={"editorColumnId","editorColumnName","editorColumnLane","editorColumnPosition","editorColumnProgram"};
    const std::pair<QTableWidget*,const char**> views[]={{links_,linkColumns},{connectors_,connectorColumns},{heads_,signalColumns}};
    for (const auto& [view,columns] : views) {
        QStringList labels;
        for (int i=0;i<view->columnCount();++i) labels<<context_.text(columns[i]);
        view->setHorizontalHeaderLabels(labels);
    }
}
std::string NetworkTables::selectedHead() const {
    const auto* cell=heads_->item(heads_->currentRow(),0);
    return cell && !heads_->selectedItems().isEmpty()?cell->data(Qt::UserRole).toString().toStdString():std::string{};
}
void NetworkTables::refresh(bool modelChanged) {
    const QSignalBlocker blockLinks(links_), blockConnectors(connectors_), blockSignals(heads_);
    const auto& network=context_.document().network;
    const auto isSelected=[this](const std::string& id){const auto& s=context_.selection();return std::find(s.begin(),s.end(),id)!=s.end();};
    if (modelChanged || context_.revision()!=revision_ || links_->rowCount()!=static_cast<int>(network.links.size())) {
        revision_=context_.revision();
        const auto laneOf=[&](const LaneReference& r){ return QString::fromStdString(r.linkId+" / "+r.laneId); };
        links_->setRowCount(static_cast<int>(network.links.size()));
        for (int row=0; row<links_->rowCount(); ++row) {
            const auto& link=network.links[static_cast<std::size_t>(row)];
            int heads=0;
            for (const auto& head : network.signalHeads) if (head.lane.linkId==link.id) ++heads;
            fill(links_,row,{QString::fromStdString(link.id),QString::fromStdString(link.name),QString::number(link.lanes.size()),
                metres(polylineLength(link.geometry)),QString::number(heads)},QString::fromStdString(link.id));
        }
        connectors_->setRowCount(static_cast<int>(network.connectors.size()));
        for (int row=0; row<connectors_->rowCount(); ++row) {
            const auto& c=network.connectors[static_cast<std::size_t>(row)];
            fill(connectors_,row,{QString::fromStdString(c.id),QString::fromStdString(c.name),laneOf(c.from),laneOf(c.to),
                metres(polylineLength(c.geometry))},QString::fromStdString(c.id));
        }
        heads_->setRowCount(static_cast<int>(network.signalHeads.size()));
        for (int row=0; row<heads_->rowCount(); ++row) {
            const auto& head=network.signalHeads[static_cast<std::size_t>(row)];
            fill(heads_,row,{QString::fromStdString(head.id),QString::fromStdString(head.name),head.connectorId.empty()?laneOf(head.lane):QString::fromStdString(head.connectorId),metres(head.position),
                signalLabel(context_.document(),[this](const char* key){return context_.text(key);},head.controllerId,head.groupNumber,head.programId)},QString::fromStdString(head.id));
        }
    }
    for (auto* view : {links_,connectors_,heads_}) fitTableColumns(view);
    syncing_=true;
    for (auto* view : {links_,connectors_,heads_}) {
        // A cell block that already covers exactly the canvas's rows stays as drawn (D490).
        std::vector<int> wanted;
        for (int row=0; row<view->rowCount(); ++row)
            if (const auto* cell=view->item(row,0); cell && isSelected(selectableFor(network,cell->data(Qt::UserRole).toString().toStdString()))) wanted.push_back(row);
        if (!wanted.empty() && selectedTableRows(view)==wanted) continue;
        view->clearSelection();
        for (int row=0; row<view->rowCount(); ++row) {
            const auto* cell=view->item(row,0);
            if (cell && isSelected(selectableFor(network,cell->data(Qt::UserRole).toString().toStdString())))
                view->selectionModel()->select(view->model()->index(row,0),QItemSelectionModel::Select|QItemSelectionModel::Rows);
        }
    }
    syncing_=false;
}
}
