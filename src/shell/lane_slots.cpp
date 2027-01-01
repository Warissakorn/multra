#include "lane_slots.hpp"
#include "../model/network/detectors.hpp"
#include <QComboBox>

namespace multra {
namespace {
QString named(const std::string& name,const std::string& id) { return QString::fromStdString(name.empty()?id:name); }
}
QString laneSlotLabel(const Network& n,const LaneReference& lane,const std::string& connectorId,const ShellText& text) {
    if(connectorId.empty()) {
        for(const auto& l:n.links)if(l.id==lane.linkId)for(std::size_t i=0;i<l.lanes.size();++i)if(l.lanes[i].id==lane.laneId)
            return named(l.name,l.id)+" · "+text("editorLaneNumber").arg(i+1);
    } else for(const auto& c:n.connectors)for(int i=0;i<std::max(c.fromLaneCount,c.toLaneCount);++i)if(connectorPathId(c,i)==connectorId)
        return named(c.name,c.id)+" · "+text("editorPathNumber").arg(i+1);
    return QString::fromStdString(connectorId.empty()?lane.linkId+" / "+lane.laneId:connectorId);
}
void addLaneSlots(QComboBox* box,const Network& n,const ShellText& text) {
    const auto add=[&](const QString& label,const std::string& key,const std::string& linkId,const NetworkSignalHead& probe){
        const auto slot=headSlot(n,probe);
        box->addItem(label,QString::fromStdString(key));
        box->setItemData(box->count()-1,QString::fromStdString(linkId),Qt::UserRole+1);
        box->setItemData(box->count()-1,slot?slotLength(*slot):0.,Qt::UserRole+2);
    };
    for(const auto& l:n.links)for(std::size_t i=0;i<l.lanes.size();++i) {
        NetworkSignalHead probe;probe.lane={l.id,l.lanes[i].id};
        add(named(l.name,l.id)+" · "+text("editorLaneNumber").arg(i+1),l.lanes[i].id,l.id,probe);
    }
    for(const auto& c:n.connectors){const auto paths=connectorPaths(n,c);for(std::size_t i=0;i<paths.size();++i) {
        NetworkSignalHead probe;probe.connectorId=paths[i].id;
        add(named(c.name,c.id)+" · "+text("editorPathNumber").arg(i+1),paths[i].id,{},probe);
    }}
}
void selectLaneSlot(QComboBox* box,const LaneReference& lane,const std::string& connectorId) {
    const auto& key=connectorId.empty()?lane.laneId:connectorId;
    if(!key.empty())box->setCurrentIndex(box->findData(QString::fromStdString(key)));
}
LaneSlotChoice chosenLaneSlot(const QComboBox* box) {
    const auto link=box->currentData(Qt::UserRole+1).toString().toStdString(),key=box->currentData().toString().toStdString();
    const double length=box->currentData(Qt::UserRole+2).toDouble();
    if(link.empty())return {{},key,length};
    return {{link,key},{},length};
}
}
