#include "signal_head_editor.hpp"
#include "lane_slots.hpp"
#include "form_values.hpp"
#include "../commands/demand_commands.hpp"
#include "../commands/right_of_way_commands.hpp"
#include "../model/network/turn_on_red.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QCheckBox>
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
QString headLabel(const ProjectDocument& document,const std::function<QString(const char*)>& text,const NetworkSignalHead& h) {
    const auto own=signalLabel(document,text,h.controllerId,h.groupNumber,h.programId);
    const auto shown=h.permittedGroup?text("editorHeadAlso").arg(own).arg(h.permittedGroup):own;
    return h.turnOnRed>0?text("editorHeadOnRed").arg(shown):shown;
}
SignalHeadEditor::SignalHeadEditor(QWidget* parent,ObjectTabContext context,std::function<std::string()> newController,std::function<PriorityDefaults()> priorityDefaults,double turnOnRedGap)
    : parent_(parent),context_(std::move(context)),newController_(std::move(newController)),priorityDefaults_(std::move(priorityDefaults)),turnOnRedGap_(turnOnRedGap) {}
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
    // The station's upper bound is the chosen lane's own length, so a stop line cannot be typed
    // off the end of the road it holds.
    addLaneSlots(lane,network,[this](const char* key){return text(key);});
    selectLaneSlot(lane,value.lane,value.connectorId);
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
    // PERMITTED_TURNS §6 (D869): a second phase of the same controller, and the give-way it needs, in one step.
    auto* also=new QComboBox(&dialog);also->setObjectName("editorHeadPermitted");also->setToolTip(text("editorHeadPermittedTip"));
    auto* yield=new QCheckBox(text("editorHeadYields"),&dialog);yield->setObjectName("editorHeadYields");yield->setChecked(true);
    const auto fillAlso=[&](int selected) {
        also->clear();also->addItem(text("editorHeadPermittedNone"),0);
        const auto shown=program->currentData().toString().toStdString();
        if(const auto& def=context_.document().definition)for(const auto& c:def->signalControllers)if(shown.rfind("c:"+c.id+"#",0)==0)
            for(const auto& g:c.groups)if(shown!="c:"+c.id+"#"+std::to_string(g.number))also->addItem(label(c.id,g.number,{}),g.number);
        also->setCurrentIndex(std::max(0,also->findData(selected)));also->setEnabled(also->count()>1);
    };
    // TURN_ON_RED §6 (D905): the kerb-side turn may go on red after a stop, into a gap of this many seconds.
    auto* onRed=new QCheckBox(text(network.drivingSide==DrivingSide::left?"editorHeadLeftOnRed":"editorHeadRightOnRed"),&dialog);
    onRed->setObjectName("editorHeadTurnOnRed");onRed->setToolTip(text("editorHeadTurnOnRedTip"));onRed->setChecked(value.turnOnRed>0);
    auto* redGap=new QDoubleSpinBox(&dialog);redGap->setObjectName("editorHeadRedGap");redGap->setDecimals(1);redGap->setRange(0.1,kMaxTurnOnRedGap);
    redGap->setToolTip(text("editorHeadRedGapTip"));setFormNumber(redGap,value.turnOnRed>0?value.turnOnRed:turnOnRedGap_);
    auto* station=new QDoubleSpinBox(&dialog);station->setObjectName("editorHeadPosition");station->setDecimals(3);
    station->setRange(0,10000000);setFormNumber(station,value.position);
    const auto bound=[&]{
        const double length=chosenLaneSlot(lane).length;
        station->setMaximum(length>0?length:10000000);
    };
    bound();setFormNumber(station,value.position);
    QObject::connect(lane,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,bound);
    form->addRow(text("editorColumnLane"),lane);form->addRow(text("editorSignalGroup"),signalRow);
    form->addRow(text("editorHeadPermitted"),also);form->addRow(QString(),yield);
    form->addRow(QString(),onRed);form->addRow(text("editorHeadRedGap"),redGap);
    form->addRow(text("editorStopLine"),station);
    const auto needsGap=[&]{form->setRowVisible(redGap,onRed->isChecked());};needsGap();
    QObject::connect(onRed,&QCheckBox::toggled,&dialog,needsGap);
    const auto needsYield=[&]{form->setRowVisible(yield,also->currentData().toInt()!=0);};
    fillAlso(value.permittedGroup);needsYield();
    QObject::connect(program,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[&]{fillAlso(also->currentData().toInt());});
    QObject::connect(also,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,needsYield);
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
        const auto chosenLane=chosenLaneSlot(lane);
        candidate.lane=chosenLane.lane;candidate.connectorId=chosenLane.connectorId;
        candidate.position=formNumber(station);
        const double limit=chosenLane.length;
        if(candidate.position>limit&&candidate.position-limit<0.0005)candidate.position=limit;
        const auto chosen=program->currentData().toString().toStdString();
        candidate.programId.clear();candidate.controllerId.clear();candidate.groupNumber=0;
        if(chosen.rfind("p:",0)==0)candidate.programId=chosen.substr(2);
        else {const auto hash=chosen.rfind('#');candidate.controllerId=chosen.substr(2,hash-2);candidate.groupNumber=std::stoi(chosen.substr(hash+1));}
        candidate.permittedGroup=also->currentData().toInt();candidate.turnOnRed=onRed->isChecked()?formNumber(redGap):0;
        context_.commitChange("editorEditHead",[&](auto& d){
            const auto placedId=putSignalHead(d,candidate);
            if(candidate.permittedGroup && yield->isChecked())yieldPermittedTurn(d,placedId,priorityDefaults_());
        });last_=chosen;
    },[this](const char* key){return text(key);});
    dialog.exec();
}
}
