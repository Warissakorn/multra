#include "detectors_panel.hpp"
#include "form_values.hpp"
#include "editor_interaction.hpp"
#include "lane_slots.hpp"
#include "signal_head_editor.hpp"
#include "../commands/detector_commands.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/network/detectors.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <set>

namespace multra {
namespace {
constexpr int phaseGroupRole=Qt::UserRole+1;
constexpr double displayed=.0005; // half the last decimal a field shows
// Where a zone of this length ends at its lane's last stop line, or at the lane's end where there is none.
double beforeStopLine(const Network& n,const NetworkDetector& d,double end) {
    std::optional<double> line;
    for(const auto& h:n.signalHeads)
        if(h.connectorId==d.connectorId && (!d.connectorId.empty() || h.lane.laneId==d.lane.laneId) && h.position<=end+detectorTolerance && (!line || h.position>*line))line=h.position;
    return std::max(0.,line.value_or(end)-d.length);
}
}
DetectorsPanel::DetectorsPanel(QWidget* parent,ObjectTabContext context,DetectorsPanelHooks hooks)
    : ObjectTabPanel(parent,std::move(context)),hooks_(std::move(hooks)) {
    auto* layout=new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);layout->setSpacing(editorDesign::space1);
    auto* bar=new QToolBar(this);layout->addWidget(bar);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<NetworkDetector>& { return d.network.detectors; };
    ObjectTableModel model{
        {{"id", "editorColumnId", CellKind::id, {}, {}},
         {"name", "editorColumnName", CellKind::text, fieldEdit<NetworkDetector>(objects, [](auto& d, NetworkDetector x) { putDetector(d, std::move(x)); }, [](auto& x, const auto& v) { x.name = v.toStdString(); }), "editorEditDetector"},
         {"lane", "editorColumnLane", CellKind::text, {}, {}},
         {"position", "editorDetectorPosition", CellKind::number, {}, {}},
         {"length", "editorDetectorLength", CellKind::number, {}, {}},
         {"delay", "editorDetectorDelay", CellKind::number, fieldEdit<NetworkDetector>(objects, [](auto& d, NetworkDetector x) { putDetector(d, std::move(x)); }, [](auto& x, const auto& v) { x.delay = cellNumber(v, 0, 3600); }), "editorEditDetector"},
         {"phases", "editorDetectorPhases", CellKind::text, {}, {}}},
        [objects](const ProjectDocument& d) { return objects(d).size(); }, [this](const ProjectDocument&) { return tableRows(); }};
    layout->addWidget(objectTable("editorDetectorTable", std::move(model)));
    bar->addAction(action("editorAddDetector",[this]{add();}));
    bar->addAction(editAction("editorEditDetector",[this](const auto& id){edit(id);}));
    bar->addAction(deleteEach("editorDeleteDetector",[](auto& d,const auto& id){deleteDetector(d,id);}));
    connect(tab_.table,&QTableWidget::itemSelectionChanged,this,[this]{if(!syncing_ && hooks_.select)hooks_.select(selectedIds());});
}
void DetectorsPanel::translate() {
    objects_->translate();
}
std::vector<std::string> DetectorsPanel::namesOfPhases(const std::string& id) const {
    std::vector<std::string> names;
    if(const auto& def=context_.document().definition)
        for(const auto& c:def->signalControllers)for(const auto& g:c.groups)
            if(g.actuation && std::find(g.actuation->detectorIds.begin(),g.actuation->detectorIds.end(),id)!=g.actuation->detectorIds.end())
                names.push_back(signalLabel(context_.document(),[this](const char* key){return text(key);},c.id,g.number,{}).toStdString());
    return names;
}
std::vector<TableRow> DetectorsPanel::tableRows() const {
    const auto& n=context_.document().network;
    std::vector<TableRow> rows;
    for(const auto& d:n.detectors) {
        QStringList phases;for(const auto& name:namesOfPhases(d.id))phases<<QString::fromStdString(name);
        rows.push_back({d.id,{QString::fromStdString(d.id),QString::fromStdString(d.name),
            laneSlotLabel(n,d.lane,d.connectorId,[this](const char* key){return text(key);}),
            editorDesign::formatValue(d.position,2),editorDesign::formatValue(d.length,2),editorDesign::formatValue(d.delay,1),
            phases.isEmpty()?text("editorDetectorUnused"):phases.join(", ")}});
    }
    return rows;
}
void DetectorsPanel::refresh() {
    syncing_=true;
    refreshObjects();
    // The canvas selection is the selection.
    objects_->follow(context_.selection());
    syncing_=false;updateRowActions();
}
void DetectorsPanel::add() {
    // From the toolbar there is no pointer: the first lane, 2 m long and ending at its stop line, to be changed in the dialog.
    NetworkDetector value;value.length=2;
    for(const auto& l:context_.document().network.links)if(!l.lanes.empty()){value.lane={l.id,l.lanes.front().id};break;}
    if(const auto slot=detectorSlot(context_.document().network,value)) {
        value.length=std::min(value.length,slotLength(*slot));value.position=beforeStopLine(context_.document().network,value,slotLength(*slot));
    }
    open(value,false,false);
}
void DetectorsPanel::place(const NetworkDetector& value) { open(value,false,true); }
void DetectorsPanel::edit(const std::string& id) {
    for(const auto& d:context_.document().network.detectors)if(d.id==id){open(d,true,true);return;}
}
void DetectorsPanel::open(NetworkDetector value,bool existing,bool placed) {
    const auto& document=context_.document();const auto& network=document.network;
    const auto label=[this](const char* key){return text(key);};
    FormDialog dialog(this);dialog.setObjectName("editorDetectorDialog");dialog.setWindowTitle(text(existing?"editorEditDetector":"editorAddDetector"));
    auto* form=new QFormLayout(&dialog);form->setContentsMargins(editorDesign::space3,editorDesign::space3,editorDesign::space3,editorDesign::space3);
    form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);
    auto* name=new QLineEdit(QString::fromStdString(value.name),&dialog);name->setObjectName("editorDetectorName");
    auto* lane=new QComboBox(&dialog);lane->setObjectName("editorDetectorLane");
    addLaneSlots(lane,network,label);selectLaneSlot(lane,value.lane,value.connectorId);
    const auto metres=[&](const char* object,double initial) {
        auto* field=new QDoubleSpinBox(&dialog);field->setObjectName(object);field->setDecimals(3);field->setRange(0,10000000);
        setFormNumber(field,initial);return field;
    };
    auto* position=metres("editorDetectorPosition",value.position);auto* length=metres("editorDetectorLength",value.length);
    auto* delay=new QDoubleSpinBox(&dialog);delay->setObjectName("editorDetectorDelay");delay->setDecimals(1);delay->setRange(0,3600);
    setFormNumber(delay,value.delay);delay->setToolTip(text("editorDetectorDelayHelp"));
    auto* distance=new QLabel(&dialog);distance->setObjectName("editorDetectorDistance");
    auto* every=new QCheckBox(&dialog);every->setObjectName("editorDetectorEveryLane");
    form->addRow(text("editorColumnName"),name);form->addRow(text("editorColumnLane"),lane);
    form->addRow(text("editorDetectorPosition"),position);form->addRow(text("editorDetectorLength"),length);
    form->addRow(text("editorDetectorDelay"),delay);form->labelForField(delay)->setToolTip(delay->toolTip());
    form->addRow(QString(),distance);form->addRow(QString(),every);

    const AuthoringDefinition none;const auto& def=document.definition?*document.definition:none;
    auto* phases=new QListWidget(&dialog);phases->setObjectName("editorDetectorPhaseList");
    auto* title=new ReflowLabel(text("editorDetectorCalls"),&dialog);title->setWordWrap(true);title->setBuddy(phases);form->addRow(title);form->addRow(phases);
    const auto candidate=[&] {
        auto out=value;const auto chosen=chosenLaneSlot(lane);
        out.name=name->text().toStdString();out.lane=chosen.lane;out.connectorId=chosen.connectorId;
        out.position=formNumber(position);out.length=formNumber(length);out.delay=formNumber(delay);
        // The fields show millimetres: a zone typed to the lane's end may pass it by less than one.
        if(const double over=out.position+out.length-chosen.length;over>0 && over<2*displayed && out.length>over)out.length-=over;
        return out;
    };
    const auto refs=[](const QListWidget* list) {
        std::vector<PhaseRef> out;
        for(int i=0;i<list->count();++i)if(const auto* item=list->item(i);item->checkState()==Qt::Checked)
            out.push_back({item->data(Qt::UserRole).toString().toStdString(),item->data(phaseGroupRole).toInt()});
        return out;
    };
    bool touched=existing;
    // The phases of this place's controllers first, then every other controller's.
    const auto fill=[&](const std::vector<PhaseRef>& ticked) {
        const QSignalBlocker block(phases);phases->clear();
        std::set<std::string> near;for(const auto& p:phasesAtDetector(network,def,candidate()))near.insert(p.controllerId);
        for(const auto& p:ticked)near.insert(p.controllerId);
        for(const bool first:{true,false})for(const auto& c:def.signalControllers)if(near.contains(c.id)==first)for(const auto& g:c.groups) {
            auto* item=new QListWidgetItem(signalLabel(document,label,c.id,g.number,{}),phases);
            item->setData(Qt::UserRole,QString::fromStdString(c.id));item->setData(phaseGroupRole,g.number);
            item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable|Qt::ItemIsUserCheckable);
            item->setCheckState(std::find(ticked.begin(),ticked.end(),PhaseRef{c.id,g.number})!=ticked.end()?Qt::Checked:Qt::Unchecked);
        }
    };
    std::vector<PhaseRef> current;
    if(existing) {
        for(const auto& c:def.signalControllers)for(const auto& g:c.groups)
            if(g.actuation && std::find(g.actuation->detectorIds.begin(),g.actuation->detectorIds.end(),value.id)!=g.actuation->detectorIds.end())
                current.push_back({c.id,g.number});
    } else current=phasesAtDetector(network,def,candidate());
    fill(current);
    title->setVisible(phases->count()>0);phases->setVisible(phases->count()>0);
    phases->setMaximumHeight(8*(editorDesign::controlHeight));
    std::function<void()> update;connect(every,&QCheckBox::toggled,&dialog,[&]{update();});
    connect(phases,&QListWidget::itemChanged,&dialog,[&]{touched=true;update();});

    update=[&] {
        const auto d=candidate();
        std::optional<double> gap; // to the nearest stop line ahead on the same lane or path
        for(const auto& h:network.signalHeads)
            if(h.connectorId==d.connectorId && (!d.connectorId.empty() || h.lane.laneId==d.lane.laneId))
                if(const double ahead=h.position-d.position-d.length;ahead>=-detectorTolerance && (!gap || ahead<*gap))gap=ahead;
        distance->setText(gap?text("editorDetectorDistance").arg(editorDesign::formatValue(std::max(0.,*gap),1)):text("editorDetectorNoStopLine"));
        std::size_t lanes=0;for(const auto& l:network.links)if(l.id==d.lane.linkId)lanes=l.lanes.size();
        every->setText(text("editorDetectorEveryLane").arg(lanes));
        every->setVisible(!existing && lanes>1);
        // The list shows the chosen lane's phases; untouched, each lane gets its own (commit below).
        title->setText(text(!existing && lanes>1 && every->isChecked() && !touched?"editorDetectorCallsEach":"editorDetectorCalls"));
    };
    const auto bound=[&]{const double end=chosenLaneSlot(lane).length;for(auto* field:{position,length}){const QSignalBlocker block(field);field->setMaximum(end>0?end:10000000);}};
    bound();setFormNumber(position,value.position);setFormNumber(length,value.length);update();
    connect(lane,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[&]{
        bound();
        if(!placed) { // until a place is typed, the zone ends at the chosen lane's own stop line
            const QSignalBlocker block(position);const auto d=candidate();
            setFormNumber(position,beforeStopLine(network,d,chosenLaneSlot(lane).length));
        }
        if(!touched)fill(phasesAtDetector(network,def,candidate()));update();
    });
    connect(position,qOverload<double>(&QDoubleSpinBox::valueChanged),&dialog,[&]{placed=true;});
    for(auto* field:{position,length})connect(field,qOverload<double>(&QDoubleSpinBox::valueChanged),&dialog,[&]{update();});
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);form->addRow(buttons);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    buttons->button(QDialogButtonBox::Ok)->setEnabled(lane->count()>0);
    validateDialog(dialog,buttons,[&]{commit(candidate(),refs(phases),every->isVisible() && every->isChecked(),existing,!touched);},label);
    dialog.exec();
}
void DetectorsPanel::commit(const NetworkDetector& value,const std::vector<PhaseRef>& phases,bool everyLane,bool existing,bool proposed) {
    std::vector<std::string> made;
    context_.commitChange(existing?"editorEditDetector":"editorAddDetector",[&](ProjectDocument& d) {
        made.clear();std::vector<NetworkDetector> all{value};
        if(everyLane)if(const auto slot=detectorSlot(d.network,value)) {
            all.clear();const double back=slotLength(*slot)-value.position; // the same distance from every lane's end
            for(const auto& l:d.network.links)if(l.id==value.lane.linkId)for(std::size_t i=0;i<l.lanes.size();++i) {
                auto each=value;each.lane.laneId=l.lanes[i].id;
                if(!value.name.empty())each.name+=" "+std::to_string(i+1);
                each.position=std::max(0.,slotLength(detectorSlot(d.network,each).value())-back);
                all.push_back(std::move(each));
            }
        }
        for(auto& each:all) {
            // Ticks no one changed are a lane's own proposal, so each lane gets its own; a lane without one takes the chosen lane's.
            auto own=everyLane && proposed && d.definition?phasesAtDetector(d.network,*d.definition,each):phases;
            if(own.empty())own=phases;
            made.push_back(putDetector(d,std::move(each)));setDetectorPhases(d,made.back(),own);
        }
    });
    if(hooks_.lengthUsed)hooks_.lengthUsed(value.length);
    if(hooks_.select)hooks_.select(made);
    context_.show(this);
}
}
