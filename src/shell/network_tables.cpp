#include "network_tables.hpp"
#include "signal_head_editor.hpp"
#include "row_table.hpp"
#include "table_grid.hpp"
#include "object_table.hpp"
#include "../commands/appearance_commands.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/network/diagnostics.hpp"
#include <QApplication>
#include <QTableWidget>
#include <algorithm>
#include <unordered_map>

// D701: the Links, Connectors and Signal heads tables and their canvas selection sync, moved off
// EditorWindow (editor_tables.cpp) behind ObjectTabContext and the window's select-and-frame. D890: each
// is an ObjectTable.
namespace multra {
namespace {
QString metres(double value) { return editorDesign::formatValue(value,2); }
QString string(const std::string& value) { return QString::fromStdString(value); }
QString laneOf(const LaneReference& r) { return string(r.linkId+" / "+r.laneId); }
// Id, name (edited in its cell, as in Properties) and three columns read off the object.
ObjectTableModel model(std::vector<std::pair<const char*,const char*>> derived,std::function<std::size_t(const ProjectDocument&)> count,
                       std::function<std::vector<TableRow>(const ProjectDocument&)> rows) {
    ObjectTableModel out{{{"id","editorColumnId",CellKind::id,{},{}},
        {"name","editorColumnName",CellKind::text,[](auto& d,const auto& id,const auto& v){renameObject(d,id,v.toStdString());},"editorName"}},std::move(count),std::move(rows)};
    for(const auto& [key,header]:derived)out.columns.push_back({key,header,CellKind::number,{},{}});
    return out;
}
}
NetworkTables::NetworkTables(QWidget* parent,ObjectTabContext context,std::function<void(const std::vector<std::string>&)> select)
    : QObject(parent),context_(std::move(context)),select_(std::move(select)) {
    links_=new ObjectTable(parent,context_,model({{"lanes","editorColumnLanes"},{"length","editorColumnLength"},{"heads","editorColumnHeads"}},
        [](const ProjectDocument& d){return d.network.links.size();},[](const ProjectDocument& d){
            std::unordered_map<std::string,int> heads;for(const auto& head:d.network.signalHeads)++heads[head.lane.linkId];
            std::vector<TableRow> rows;rows.reserve(d.network.links.size());
            for(const auto& link:d.network.links) {
                const auto at=heads.find(link.id);
                rows.push_back({link.id,{string(link.id),string(link.name),QString::number(link.lanes.size()),metres(polylineLength(link.geometry)),
                    QString::number(at==heads.end()?0:at->second)}});
            }
            return rows;
        }),"editorLinkTable");
    connectors_=new ObjectTable(parent,context_,model({{"from","editorColumnFrom"},{"to","editorColumnTo"},{"length","editorColumnLength"}},
        [](const ProjectDocument& d){return d.network.connectors.size();},[](const ProjectDocument& d){
            std::vector<TableRow> rows;rows.reserve(d.network.connectors.size());
            for(const auto& c:d.network.connectors)rows.push_back({c.id,{string(c.id),string(c.name),laneOf(c.from),laneOf(c.to),metres(polylineLength(c.geometry))}});
            return rows;
        }),"editorConnectorTable");
    heads_=new ObjectTable(parent,context_,model({{"lane","editorColumnLane"},{"position","editorColumnPosition"},{"program","editorColumnProgram"}},
        [](const ProjectDocument& d){return d.network.signalHeads.size();},[this](const ProjectDocument& d){
            std::vector<TableRow> rows;rows.reserve(d.network.signalHeads.size());
            for(const auto& head:d.network.signalHeads)rows.push_back({head.id,{string(head.id),string(head.name),
                head.connectorId.empty()?laneOf(head.lane):string(head.connectorId),metres(head.position),
                headLabel(d,[this](const char* key){return context_.text(key);},head)}});
            return rows;
        }),"editorSignalTable");
    // Selection flows one way at a time: the sync flag keeps the two views from echoing.
    for (auto* view : {links(),connectors(),heads()})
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
void NetworkTables::translate() { for(auto* page:pages())page->translate(); }
void NetworkTables::invalidate() { for(auto* page:pages())page->invalidate(); }
void NetworkTables::refresh(bool modelChanged) {
    syncing_=true;
    for(auto* page:pages()) {
        if(modelChanged)page->invalidate();
        page->refresh();page->follow(context_.selection());
    }
    syncing_=false;
}
}
