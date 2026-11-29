#include "signal_head_editor.hpp"
#include "form_values.hpp"
#include "../commands/demand_commands.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QPushButton>

// D700: the Signal head dialog, moved off EditorWindow (editor_control.cpp) behind ObjectTabContext and
// the controllers tab's "new controller". Its behaviour is unchanged.
namespace multra {
// What a head shows, in words: "Main · 2 East" for a signal group, "Legacy program p" otherwise.
QString signalLabel(const ProjectDocument& document,const std::function<QString(const char*)>& text,
                    const std::string& controllerId,int groupNumber,const std::string& programId) {
    if(controllerId.empty())return text("editorLegacyProgram").arg(QString::fromStdString(programId));
    QString controller=QString::fromStdString(controllerId),group;
    if(const auto& def=document.definition)for(const auto& c:def->signalControllers)if(c.id==controllerId) {
        if(!c.name.empty())controller=QString::fromStdString(c.name);
        for(const auto& g:c.groups)if(g.number==groupNumber)group=QString::fromStdString(g.name);
    }
    return controller+" \u00b7 "+QString::number(groupNumber)+(group.isEmpty()?QString():" "+group);
}
SignalHeadEditor::SignalHeadEditor(QWidget* parent,ObjectTabContext context,std::function<std::string()> newController)
    : parent_(parent),context_(std::move(context)),newController_(std::move(newController)) {}
QString SignalHeadEditor::text(const char* key) const { return context_.text(key); }
void SignalHeadEditor::edit(const std::string& id,const std::optional<HeadPlacement>& placed) {
    const auto& network=context_.document().network;
    NetworkSignalHead value{id,{},0,{}};
    for(const auto& h:network.signalHeads)if(h.id==id)value=h;
    if(placed){value.lane=placed->slot.lane;value.connectorId=placed->slot.connectorId;value.position=placed->station;}
    // A new head shows the group the last one placed showed: stop lines are placed approach by
    // approach, lane after lane, so the second click needs no choice at all.
    if(id.empty() && !last_.empty()) {
        const auto hash=last_.rfind('#');
        if(last_.rfind("c:",0)==0 && hash!=std::string::npos) {
            value.controllerId=last_.substr(2,hash-2);value.groupNumber=std::stoi(last_.substr(hash+1));
        } else if(last_.rfind("p:",0)==0) value.programId=last_.substr(2);
    }
    FormDialog dialog(parent_);dialog.setObjectName("editorHeadDialog");dialog.setWindowTitle(text("editorEditHead"));
    auto* form=new QFormLayout(&dialog);form->setContentsMargins(editorDesign::space3,editorDesign::space3,editorDesign::space3,editorDesign::space3);
    form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);
    auto* lane=new QComboBox(&dialog);lane->setObjectName("editorHeadLane");
    // Names first, the way the canvas shows them: "Main St · lane 2", never "link-4 / lane-9".
    // The station's upper bound is the chosen lane's own length, so a stop line cannot be typed
    // off the end of the road it holds.
    const auto addSlot=[&](const QString& label,const std::string& key,const std::string& linkId,const NetworkSignalHead& probe){
        const auto slot=headSlot(network,probe);
        lane->addItem(label,QString::fromStdString(key));
        lane->setItemData(lane->count()-1,QString::fromStdString(linkId),Qt::UserRole+1);
        lane->setItemData(lane->count()-1,slot?(slot->equation?slot->equation->arcStations.back():polylineLength(slot->geometry)):0.,Qt::UserRole+2);
    };
    for(const auto& link:network.links)for(std::size_t i=0;i<link.lanes.size();++i) {
        NetworkSignalHead probe;probe.lane={link.id,link.lanes[i].id};
        addSlot(QString::fromStdString(link.name.empty()?link.id:link.name)+" · "+text("editorLaneNumber").arg(i+1),link.lanes[i].id,link.id,probe);
    }
    for(const auto& c:network.connectors){const auto paths=connectorPaths(network,c);for(std::size_t i=0;i<paths.size();++i) {
        NetworkSignalHead probe;probe.connectorId=paths[i].id;
        addSlot(QString::fromStdString(c.name.empty()?c.id:c.name)+" · "+text("editorPathNumber").arg(i+1),paths[i].id,{},probe);
    }}
    if(!value.connectorId.empty())lane->setCurrentIndex(lane->findData(QString::fromStdString(value.connectorId)));
    if(!value.lane.laneId.empty())lane->setCurrentIndex(lane->findData(QString::fromStdString(value.lane.laneId)));
    // The signal group the head shows (M2.7b): every group of every controller, then any legacy
    // program. "New signal controller..." makes one without leaving the placement.
    auto* program=new QComboBox(&dialog);program->setObjectName("editorHeadSignal");
    const auto keyOf=[](const NetworkSignalHead& h){
        return h.controllerId.empty()?(h.programId.empty()?std::string{}:"p:"+h.programId)
                                     :"c:"+h.controllerId+"#"+std::to_string(h.groupNumber);
    };
    const auto label=[this](const std::string& c,int g,const std::string& p){return signalLabel(context_.document(),[this](const char* key){return text(key);},c,g,p);};
    std::function<void(const std::string&)> fill=[&](const std::string& selected){
        program->clear();
        if(const auto& def=context_.document().definition) {
            for(const auto& c:def->signalControllers)for(const auto& g:c.groups)
                program->addItem(label(c.id,g.number,{}),QString::fromStdString("c:"+c.id+"#"+std::to_string(g.number)));
            for(const auto& p:def->signalPrograms)program->addItem(label({},0,p.id),QString::fromStdString("p:"+p.id));
        }
        const int at=program->findData(QString::fromStdString(selected));
        if(at>=0)program->setCurrentIndex(at);
    };
    fill(keyOf(value));
    auto* create=new QPushButton(text("editorNewController"),&dialog);create->setObjectName("editorHeadNewController");
    auto* signalRow=new QWidget(&dialog);auto* signalLayout=new QHBoxLayout(signalRow);signalLayout->setContentsMargins(0,0,0,0);signalLayout->setSpacing(editorDesign::space1);
    signalLayout->addWidget(program,1);signalLayout->addWidget(create);
    auto* station=new QDoubleSpinBox(&dialog);station->setObjectName("editorHeadPosition");station->setDecimals(3);
    station->setRange(0,10000000);setFormNumber(station,value.position);
    const auto bound=[&]{
        const double length=lane->currentData(Qt::UserRole+2).toDouble();
        station->setMaximum(length>0?length:10000000);
    };
    bound();setFormNumber(station,value.position);
    QObject::connect(lane,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,bound);
    form->addRow(text("editorColumnLane"),lane);form->addRow(text("editorSignalGroup"),signalRow);
    form->addRow(text("editorStopLine"),station);
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);form->addRow(buttons);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    const auto enable=[&]{buttons->button(QDialogButtonBox::Ok)->setEnabled(lane->count()>0 && program->count()>0);};
    enable();
    QObject::connect(create,&QPushButton::clicked,&dialog,[&]{
        const auto made=newController_();
        if(made.empty())return;
        // The new controller's first group: the head is placed for it, so select it.
        std::string first;
        for(const auto& c:context_.document().definition->signalControllers)if(c.id==made && !c.groups.empty())
            first="c:"+made+"#"+std::to_string(c.groups.front().number);
        fill(first);enable();
    });
    validateDialog(dialog,buttons,[&]{
        auto candidate=value;
        candidate.lane={lane->currentData(Qt::UserRole+1).toString().toStdString(),lane->currentData().toString().toStdString()};
        candidate.connectorId.clear();
        if(candidate.lane.linkId.empty()){candidate.connectorId=candidate.lane.laneId;candidate.lane={};}
        candidate.position=formNumber(station);
        const double limit=lane->currentData(Qt::UserRole+2).toDouble();
        if(candidate.position>limit&&candidate.position-limit<0.0005)candidate.position=limit;
        const auto chosen=program->currentData().toString().toStdString();
        candidate.programId.clear();candidate.controllerId.clear();candidate.groupNumber=0;
        if(chosen.rfind("p:",0)==0)candidate.programId=chosen.substr(2);
        else {const auto hash=chosen.rfind('#');candidate.controllerId=chosen.substr(2,hash-2);candidate.groupNumber=std::stoi(chosen.substr(hash+1));}
        context_.commitChange("editorEditHead",[&](auto& d){putSignalHead(d,candidate);});last_=chosen;
    },[this](const char* key){return text(key);});
    dialog.exec();
}
}
