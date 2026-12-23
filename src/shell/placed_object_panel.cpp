#include "placed_object_panel.hpp"
#include "editor_interaction.hpp"
#include "lane_slots.hpp"
#include "signal_head_editor.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QFormLayout>
#include <QStringList>
#include <QToolButton>
#include <algorithm>

namespace multra {
PlacedObjectPanel::PlacedObjectPanel(QWidget* parent,ObjectTabContext context,PropertiesHooks hooks,std::function<void(const std::string&)> edit)
    : QWidget(parent),context_(std::move(context)),hooks_(std::move(hooks)) {
    const auto value=[this](PropertiesSection* section,const char* key){
        auto* shown=new ReflowLabel(section->form()->parentWidget());shown->setWordWrap(true);shown->setTextInteractionFlags(Qt::TextSelectableByMouse);
        hooks_.row(section->form(),key,shown);return shown;
    };
    place_=new PropertiesSection(this,context_.text,"editorPlaceSection",true);
    lane_=value(place_,"editorPlacedLane");position_=value(place_,"editorPlacedPosition");length_=value(place_,"editorPlacedLength");
    signal_=new PropertiesSection(this,context_.text,"editorSignalSection",true);
    shows_=value(signal_,"editorPlacedSignal");
    edit_=new ElidingToolButton(signal_);edit_->setObjectName("editorEditPlacedObject");edit_->setToolButtonStyle(Qt::ToolButtonTextOnly);
    signal_->form()->addRow(edit_);
    connect(edit_,&QToolButton::clicked,this,[this,edit]{if(!context_.selection().empty())edit(context_.selection().back());});
}
bool PlacedObjectPanel::refresh() {
    const auto& document=context_.document();const auto& network=document.network;const auto& selection=context_.selection();
    const auto metres=[](double m){return editorDesign::formatValue(m,2)+" m";};
    const auto put=[&](const LaneReference& lane,const std::string& path,double position) {
        const auto where=laneSlotLabel(network,lane,path,context_.text);
        lane_->setText(where);position_->setText(metres(position));place_->setValue(metres(position));
    };
    if(selection.empty())return false;
    for(const auto& h:network.signalHeads)if(h.id==selection.back()) {
        put(h.lane,h.connectorId,h.position);place_->form()->setRowVisible(length_,false);
        const auto shown=signalLabel(document,context_.text,h.controllerId,h.groupNumber,h.programId);
        shows_->setText(shown);signal_->setValue(shown);edit_->setText(context_.text("editorEditHead")+QChar(0x2026));
        hooks_.selectionInfo(context_.text("editorKindHead"));return true;
    }
    for(const auto& d:network.detectors)if(d.id==selection.back()) {
        put(d.lane,d.connectorId,d.position);place_->form()->setRowVisible(length_,true);length_->setText(metres(d.length));
        QStringList phases;
        if(document.definition)for(const auto& c:document.definition->signalControllers)for(const auto& g:c.groups)
            if(g.actuation && std::find(g.actuation->detectorIds.begin(),g.actuation->detectorIds.end(),d.id)!=g.actuation->detectorIds.end())
                phases<<signalLabel(document,context_.text,c.id,g.number,{});
        const auto shown=phases.isEmpty()?context_.text("empty"):phases.join("\n");
        shows_->setText(shown);signal_->setValue(phases.size()==1?phases.front():QString());edit_->setText(context_.text("editorEditDetector")+QChar(0x2026));
        hooks_.selectionInfo(context_.text("editorKindDetector"));return true;
    }
    return false;
}
}
