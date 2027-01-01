#include "connector_panel.hpp"
#include "confirm.hpp"
#include "editor_interaction.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/connector_commands.hpp"
#include <QAbstractButton>
#include <QAction>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyle>
#include <algorithm>
#include <cmath>

// D688: the Connector Properties page, moved off EditorWindow behind ObjectTabContext and
// PropertiesHooks (D689). Its behaviour is unchanged from editor_connectors.cpp.
namespace multra {
namespace {
LaneReference reference(const QComboBox* box) {
    if (box->currentData().toString().isEmpty()) throw std::invalid_argument("EDIT_CONNECTOR_LANES");
    return {box->currentData(Qt::UserRole+1).toString().toStdString(),box->currentData().toString().toStdString()};
}
// Comma-separated metres, blank meaning "none authored". Mirrors how editorLaneWidths is read for
// a Link, so the two fields behave the same way for an author who has used one of them.
std::vector<double> numbers(const QString& text) {
    std::vector<double> result;
    if(text.trimmed().isEmpty())return result;
    for(const auto& part:text.split(',',Qt::KeepEmptyParts)) {
        bool ok=false;const double value=part.trimmed().toDouble(&ok);
        if(!ok)throw std::invalid_argument("EDIT_LANES");
        result.push_back(value);
    }
    return result;
}
std::vector<MarkingType> markingTypes(const QString& text) {
    std::vector<MarkingType> result;
    if(text.trimmed().isEmpty())return result;
    for(const auto& part:text.split(',',Qt::KeepEmptyParts)) {
        const auto name=part.trimmed().toLower();
        result.push_back(markingFromName(name.toStdString()));
    }
    return result;
}
}
const Connector* ConnectorPanel::shown() const {
    const auto& selection=context_.selection();
    if(selection.empty())return nullptr;
    for(const auto& c:context_.document().network.connectors)if(c.id==selection.back())return &c;
    return nullptr;
}
ConnectorPanel::ConnectorPanel(QWidget* parent,ObjectTabContext context,PropertiesHooks hooks,std::function<std::string()> hintKey)
    : QWidget(parent),context_(std::move(context)),hooks_(std::move(hooks)),hintKey_(std::move(hintKey)) {
    attachments_=new PropertiesSection(this,context_.text,"editorAttachmentsHeading",true);auto* form=attachments_->form();auto* page=form->parentWidget();
    // The lanes name their roads, so their fields take the whole width, each under its label.
    auto* lanes=new QWidget(attachments_);lanes->setProperty("editorStackForm",true);laneForm_=propertiesForm(lanes);attachments_->body()->insertWidget(0,lanes);
    object_=new ElidedComboBox(page);hooks_.row(laneForm_,"editorConnectorObject",object_);
    from_=new ElidedComboBox(page);to_=new ElidedComboBox(page);
    for (auto* box : {object_,from_,to_}) {
        box->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
        box->setMinimumContentsLength(12);
    }
    hooks_.row(laneForm_,"editorConnectorFrom",from_);hooks_.row(laneForm_,"editorConnectorTo",to_);
    fromCount_=new QSpinBox(page);toCount_=new QSpinBox(page);
    fromCount_->setRange(1,12);toCount_->setRange(1,12);
    hooks_.row(form,"editorFromLaneCount",fromCount_);hooks_.row(form,"editorToLaneCount",toCount_);
    fromPosition_=new QDoubleSpinBox(page);toPosition_=new QDoubleSpinBox(page);
    // Metres from the link's start, like Vissim's Pos. The maximum is per link, so it is set
    // by refreshRanges alongside the lane-count maxima.
    for(auto* position:{fromPosition_,toPosition_}){position->setRange(0,1e6);position->setDecimals(3);position->setSuffix(" m");}
    hooks_.row(form,"editorFromPosition",fromPosition_);hooks_.row(form,"editorToPosition",toPosition_);
    shape_=new PropertiesSection(this,context_.text,"editorShapeHeading",true);form=shape_->form();page=form->parentWidget();
    // Vissim's Intermediate points: how many poly points shape the curve between the two
    // attachments. Changing it re-lays the Connector's own road, so a shape the author has bent
    // survives the change instead of snapping back to the default curve.
    points_=new QSpinBox(page);points_->setRange(0,40);hooks_.row(form,"editorConnectorPoints",points_);
    // Vissim's Lanes tab. Comma-separated metres, one per lane, and comma-separated marking names
    // for the interior dividers -- the same text shape the Link lane-width row uses, so an author
    // who has met one has met both. Empty means "derive it from the links", which is what every
    // Connector drawn before this field did.
    widths_=new QLineEdit(page);hooks_.row(form,"editorConnectorWidths",widths_);
    {
        auto* hint=new ReflowLabel(page);hint->setObjectName("editorConnectorWidthsRange");
        hint->setWordWrap(true);hint->setProperty("validationState","invalid");hint->hide();form->addRow(QString(),hint);
        const auto validate=[this,hint]{
            const auto parts=widths_->text().split(',',Qt::KeepEmptyParts);
            const bool empty=widths_->text().trimmed().isEmpty();
            const int expected=std::max(fromCount_->value(),toCount_->value());
            bool valid=empty||parts.size()==expected;
            for(const auto& part:parts){bool ok=false;const double value=part.trimmed().toDouble(&ok);valid=valid&&ok&&std::isfinite(value)&&value>0;}
            const bool invalid=!empty&&!valid;
            widths_->setProperty("validationState",invalid?QStringLiteral("invalid"):QStringLiteral("valid"));
            const auto range=context_.text("editorConnectorWidthsRange").arg(expected);
            hint->setText(range);hint->setVisible(invalid);widths_->setToolTip(range);widths_->setAccessibleDescription(range);
            widths_->style()->unpolish(widths_);widths_->style()->polish(widths_);widths_->update();
        };
        connect(widths_,&QLineEdit::textChanged,this,validate);
        connect(fromCount_,&QSpinBox::valueChanged,this,validate);
        connect(toCount_,&QSpinBox::valueChanged,this,validate);
        hooks_.validation(validate);validate();
    }
    markings_=new QLineEdit(page);hooks_.row(form,"editorConnectorMarkings",markings_);
    // M3.2.9c (D73): which side the one added or dropped lane is on. Its own undoable edit, like
    // the intermediate points; enabled only when the two ends differ by exactly one lane.
    laneSide_=new ElidedComboBox(page);hooks_.row(form,"editorConnectorLaneSide",laneSide_);
    connect(laneSide_,&QComboBox::currentIndexChanged,this,[this]{
        const auto* c=shown();if(!c)return;
        const auto value=laneSide_->currentData().toString();
        const std::optional<LaneSide> side=value=="left"?std::optional(LaneSide::left):
            value=="right"?std::optional(LaneSide::right):std::nullopt;
        if(c->laneChangeSide==side)return;
        const auto id=c->id;
        context_.execute("editorConnectorLaneSide",[&](auto& d){changeConnectorLaneSide(d,id,side);});
    });
    connect(points_,&QSpinBox::valueChanged,this,[this](int count){
        const auto* c=shown();
        if(!c || static_cast<int>(c->geometry.size())-2==count)return;
        const auto id=c->id;
        context_.execute("editorConnectorPoints",[&](auto& d){resampleConnectorPoints(d,id,count);});
    });
    connect(from_,&QComboBox::currentIndexChanged,this,[this]{refreshRanges();});
    connect(to_,&QComboBox::currentIndexChanged,this,[this]{refreshRanges();});
    connect(object_,&QComboBox::currentIndexChanged,this,[this]{
        hooks_.select(object_->currentData().toString().toStdString());
    });
    commands_=page=new QWidget(this);form=propertiesForm(page);
    auto button=[&](const std::string& key,const std::function<void()>& callback){actions_[key]=propertiesButton(form,context_,key,callback);};
    button("editorCreateConnector",[this]{
        try {create(positioned(true),positioned(false));}
        catch (const std::exception& e) {context_.showError(e);}
    });
    button("editorApplyConnector",[this]{
        try {
            const auto from=positioned(true), to=positioned(false);
            const auto* c=shown();if(!c)return;
            const auto id=c->id;
            const auto widths=numbers(widths_->text());
            const auto markings=markingTypes(markings_->text());
            const int fromCount=fromCount_->value(),toCount=toCount_->value();
            // One transaction, as before: endpoints, range and the Lanes tab commit or roll back
            // together. Ordered after the range change, because that is what decides how many
            // lanes there are for the widths to describe.
            context_.execute("editorApplyConnector",[&](auto& d){
                changeConnectorEndpoints(d,id,from,to);
                changeConnectorRange(d,id,fromCount,toCount);
                changeConnectorLanes(d,id,widths,markings);});
        } catch (const std::exception& e) {context_.showError(e);}
    });
    const auto onShown=[this](const char* key,bool straight){
        return [this,key,straight]{
            const auto* c=shown();if(!c)return;
            const auto id=c->id;
            context_.execute(key,[&](auto& d){resetConnectorCurve(d,id,straight);});
        };
    };
    button("editorResetCurve",onShown("editorResetCurve",false));
    button("editorStraightConnector",onShown("editorStraightConnector",true));
    button("editorDeleteConnector",[this]{
        const auto* c=shown();if(!c)return;
        const auto id=c->id;
        if(confirm(this,context_.text,"editorDeleteConnector",context_.text("editorDeleteConnectorWarning"))) context_.execute("editorDeleteConnector",[&](auto& d){deleteConnector(d,id);});
    });
    hint_=new ReflowLabel(page);hint_->setObjectName("editorConnectorHint");hint_->setWordWrap(true);form->addRow(hint_);
    auto* help=new ReflowLabel(page);help->setWordWrap(true);hooks_.translated(help,"editorConnectorHelp");form->addRow(help);
}
LaneReference ConnectorPanel::positioned(bool outgoing) const {
    auto ref=reference(outgoing?from_:to_);
    const auto& network=context_.document().network;
    const double metres=(outgoing?fromPosition_:toPosition_)->value();
    double length=0;
    for(const auto& l:network.links)if(l.id==ref.linkId)length=polylineLength(l.geometry);
    if(const auto* c=shown()) {
        const auto& old=outgoing?c->from:c->to;
        // An untouched Apply must not rewrite a stored value through the widget's decimals.
        if(old.linkId==ref.linkId && old.laneId==ref.laneId &&
           std::round(attachmentStation(network,old,outgoing)*1e3)/1e3==metres) {
            ref.station=old.station;return ref;
        }
    }
    // Within the box's 3-decimal rounding of the end, the value is the end itself: 50.000 shown
    // for a 49.9997 m Link must not become a station past it (D431 exposed this).
    if(std::abs(metres-(outgoing?length:0.))>=5e-4)ref.station=metres;
    return ref;
}
void ConnectorPanel::updateHint() { hint_->setText(context_.text(hintKey_())); }
void ConnectorPanel::create(const LaneReference& from,const LaneReference& to) {
    const auto count=[this](const LaneReference& ref,int requested) {
        for(const auto& l:context_.document().network.links)for(std::size_t i=0;i<l.lanes.size();++i)
            if(l.id==ref.linkId && l.lanes[i].id==ref.laneId)return std::min(requested,static_cast<int>(l.lanes.size()-i));
        return requested;
    };
    const int fromCount=count(from,fromCount_->value()),toCount=count(to,toCount_->value());
    std::string id;
    if (context_.execute("editorCreateConnector",[&](auto& d){id=addConnectorRange(d,from,to,fromCount,toCount);})) hooks_.select(id);
}
void ConnectorPanel::pickSource(const LaneReference& lane) {
    from_->setCurrentIndex(from_->findData(QString::fromStdString(lane.laneId)));
    fromPosition_->setValue(attachmentStation(context_.document().network,lane,true));
    // These boxes double as the creation form. A fresh pick starts at one lane, like the
    // drag dialog, instead of inheriting the width of whatever Connector was selected.
    fromCount_->setValue(1);toCount_->setValue(1);
}
void ConnectorPanel::refreshRanges() {
    for(auto trio:{std::tuple{from_,fromCount_,fromPosition_},std::tuple{to_,toCount_,toPosition_}}) {
        const auto& [box,count,position]=trio;
        int available=1;double length=0;
        for(const auto& l:context_.document().network.links)for(std::size_t i=0;i<l.lanes.size();++i)
            if(QString::fromStdString(l.lanes[i].id)==box->currentData().toString()) {
                available=static_cast<int>(l.lanes.size()-i);length=polylineLength(l.geometry);
            }
        count->setMaximum(available);
        // A station cannot name a place the link does not reach.
        position->setMaximum(length>0?length:1e6);
    }
}
void ConnectorPanel::refresh() {
    const auto& network=context_.document().network;
    widths_->setPlaceholderText(context_.text("editorConnectorWidthsBlank"));markings_->setPlaceholderText(context_.text("editorConnectorMarkingsBlank"));
    markings_->setToolTip(context_.text("editorLinkMarkingsHint"));markings_->setAccessibleDescription(context_.text("editorLinkMarkingsHint"));
    points_->setToolTip(context_.text("editorConnectorPathInfo"));
    points_->setAccessibleDescription(context_.text("editorConnectorPathInfo"));
    const auto* connector=shown();
    {
        const QSignalBlocker block(object_);object_->clear();
        object_->addItem(context_.text("editorChooseConnector"),QString());
        for (const auto& c : network.connectors)
            object_->addItem(QString::fromStdString(c.name.empty()?c.id:c.name),QString::fromStdString(c.id));
        object_->setCurrentIndex(connector?object_->findData(QString::fromStdString(connector->id)):0);
    }
    const auto laneName=context_.text("editorLaneNumber");
    for (auto* box : {from_,to_}) {
        const auto selected=connector?QString::fromStdString(box==from_?connector->from.laneId:connector->to.laneId):box->currentData().toString();
        const QSignalBlocker block(box);box->clear();box->addItem(context_.text("editorChooseLane"),QString());
        for (const auto& link : network.links) for (std::size_t i=0;i<link.lanes.size();++i) { // D863: named as on the canvas, not by id
            const auto& lane=link.lanes[i];
            box->addItem(QString::fromStdString(link.name.empty()?link.id:link.name)+" · "+laneName.arg(i+1),QString::fromStdString(lane.id));
            box->setItemData(box->count()-1,QString::fromStdString(link.id),Qt::UserRole+1);
        }
        const int index=box->findData(selected);box->setCurrentIndex(index<0?0:index);
    }
    for (const auto* key : {"editorApplyConnector","editorResetCurve","editorStraightConnector","editorDeleteConnector"})
        actions_.at(key)->setEnabled(connector);
    points_->setEnabled(connector!=nullptr);
    widths_->setEnabled(connector!=nullptr);markings_->setEnabled(connector!=nullptr);
    actions_.at("editorCreateConnector")->setEnabled(from_->count()>1);
    if(connector){
        refreshRanges();
        fromPosition_->setValue(attachmentStation(network,connector->from,true));
        toPosition_->setValue(attachmentStation(network,connector->to,false));
        fromCount_->setValue(connector->fromLaneCount);toCount_->setValue(connector->toLaneCount);
        QStringList widths;
        for(const double w:connector->laneWidths)widths<<QString::number(w,'g',10);
        widths_->setText(widths.join(", "));
        QStringList markings;
        for(const auto m:connector->laneMarkings)markings<<markingName(m);
        markings_->setText(markings.join(", "));
        const QSignalBlocker block(points_);
        points_->setValue(static_cast<int>(connector->geometry.size())-2);}
    // These boxes double as the creation form. Leaving a selected connector's counts behind
    // would make the next Create connector inherit a width the new gesture never asked for.
    else {fromCount_->setValue(1);toCount_->setValue(1);
          widths_->clear();markings_->clear();}
    {
        const QSignalBlocker block(laneSide_);laneSide_->clear();
        laneSide_->addItem(context_.text("editorLaneSideKerb"),QString());
        laneSide_->addItem(context_.text("editorLaneSideLeft"),QStringLiteral("left"));
        laneSide_->addItem(context_.text("editorLaneSideRight"),QStringLiteral("right"));
        const auto side=connector && connector->laneChangeSide?
            QString(*connector->laneChangeSide==LaneSide::left?"left":"right"):QString();
        laneSide_->setCurrentIndex(laneSide_->findData(side));
        laneSide_->setEnabled(connector && std::abs(connector->fromLaneCount-connector->toLaneCount)==1);
    }
    if (connector) {
        // Say how many lanes each end carries. A connector that drops or gains lanes is legal
        // to author, and seeing 3 -> 2 on the canvas is how the author notices it is a merge.
        hooks_.selectionInfo(context_.text("editorConnectorLength").arg(editorDesign::formatValue(polylineLength(connector->geometry),2))+" · "+
            context_.text("editorConnectorLanes").arg(connector->fromLaneCount).arg(connector->toLaneCount));
    }
    laneForm_->setRowVisible(object_,!connector);
    showPropertiesButton(actions_.at("editorCreateConnector"),!connector);
    for (const auto* key : {"editorApplyConnector","editorResetCurve","editorStraightConnector","editorDeleteConnector"})showPropertiesButton(actions_.at(key),connector);
    attachments_->setValue(connector?context_.text("editorConnectorLanes").arg(connector->fromLaneCount).arg(connector->toLaneCount):QString());
    shape_->setValue(connector?context_.text("editorPointCount").arg(connector->geometry.size()):QString());
    updateHint();
}
}
