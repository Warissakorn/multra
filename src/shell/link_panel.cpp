#include "link_panel.hpp"
#include "editor_interaction.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/network_commands.hpp"
#include <QAction>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QSpinBox>
#include <QStyle>
#include <cmath>
#include <stdexcept>

// D689: the Link Properties page, moved off EditorWindow (editor_inspector.cpp, editor_window.cpp's
// refresh) behind ObjectTabContext, PropertiesHooks and LinkPanelHooks. Its behaviour is unchanged.
namespace multra {
namespace {
QDoubleSpinBox* number(QWidget* page,double min,double max,double value,int decimals=2) {
    auto* s=new QDoubleSpinBox(page);s->setDecimals(decimals);s->setRange(min,max);s->setValue(value);return s;
}
}
const Link* LinkPanel::shown() const {
    const auto& selection=context_.selection();
    if(selection.empty())return nullptr;
    for(const auto& l:context_.document().network.links)if(l.id==selection.back())return &l;
    return nullptr;
}
int LinkPanel::laneCount() const { return count_->value(); }
double LinkPanel::defaultWidth() const { return width_->value(); }
void LinkPanel::setDrawingLanes(int lanes,double width) { count_->setValue(lanes);width_->setValue(width); }
void LinkPanel::onShown(const std::string& key,const std::function<std::string(ProjectDocument&,const std::string&)>& edit) {
    const auto* link=shown();if(!link)return;
    const auto id=link->id;std::string created;
    if(context_.execute(key,[&](auto& d){created=edit(d,id);}) && !created.empty())hooks_.select(created);
}
LinkPanel::LinkPanel(QWidget* parent,ObjectTabContext context,PropertiesHooks hooks,LinkPanelHooks linkHooks)
    : QWidget(parent),context_(std::move(context)),hooks_(std::move(hooks)),linkHooks_(std::move(linkHooks)) {
    auto* page=this;auto* form=propertiesForm(page);
    const auto heading=[&](const std::string& key){propertiesHeading(form,hooks_,key);};
    const auto button=[&](const std::string& key,const std::function<void()>& run){actions_[key]=propertiesButton(form,context_,key,run);};
    const auto onLink=[this](const char* key,std::function<void(ProjectDocument&,const std::string&)> edit){
        return [this,key,edit]{onShown(key,[edit](ProjectDocument& d,const std::string& id){edit(d,id);return std::string{};});};
    };
    heading("editorStreetSegmentProperties");
    count_=new QSpinBox(page);count_->setRange(1,12);count_->setValue(2);hooks_.row(form,"editorLaneCount",count_);
    width_=number(page,0.1,20,3.5);hooks_.row(form,"editorDefaultWidth",width_);
    // D433: a Link being drawn previews with these lanes. The window applies the first values itself,
    // once the page exists to read them back.
    const auto lanes=[this]{linkHooks_.drawingLanesChanged(count_->value(),width_->value());};
    connect(count_,&QSpinBox::valueChanged,this,lanes);connect(width_,&QDoubleSpinBox::valueChanged,this,lanes);
    widths_=new QLineEdit(page);hooks_.row(form,"editorLaneWidths",widths_);
    auto* widthsHint=new ReflowLabel(page);widthsHint->setObjectName("editorLaneWidthsRange");widthsHint->setWordWrap(true);
    widthsHint->setProperty("validationState","invalid");form->addRow(QString(),widthsHint);widthsHint->hide();
    const auto validateWidths=[this,widthsHint]{
        const auto parts=widths_->text().split(',',Qt::KeepEmptyParts);
        bool valid=parts.size()==1||parts.size()==count_->value();
        for(const auto& part:parts){bool ok=false;const double value=part.trimmed().toDouble(&ok);valid=valid&&ok&&std::isfinite(value)&&value>0;}
        const bool invalid=!widths_->text().trimmed().isEmpty()&&!valid;
        widths_->setProperty("validationState",invalid?QStringLiteral("invalid"):QStringLiteral("valid"));
        const auto range=context_.text("editorLaneWidthsRange").arg(count_->value());
        widthsHint->setText(range);widthsHint->setVisible(invalid);widths_->setToolTip(range);widths_->setAccessibleDescription(range);
        widths_->style()->unpolish(widths_);widths_->style()->polish(widths_);widths_->update();
    };
    connect(widths_,&QLineEdit::textChanged,this,validateWidths);
    connect(count_,&QSpinBox::valueChanged,this,validateWidths);hooks_.validation(validateWidths);
    button("editorApplyLanes",[this]{applyLanes();});
    linkHooks_.typeRows(form); // S2.4: the Link's Macro type
    markings_=new QLineEdit(page);hooks_.row(form,"editorLinkMarkings",markings_);
    // D463: the label stays short; the format is the field's placeholder and tooltip.
    widths_->setPlaceholderText(QStringLiteral("3.50, 3.50"));
    const auto markingsHint=[this]{
        markings_->setPlaceholderText(QStringLiteral("solid, dashed, solid"));
        markings_->setToolTip(context_.text("editorLinkMarkingsHint"));markings_->setAccessibleDescription(context_.text("editorLinkMarkingsHint"));
    };markingsHint();hooks_.validation(markingsHint);
    button("editorApplyLinkMarkings",[this]{applyMarkings();});
    heading("editorGeometryHeading");
    pointStation_=number(page,0,1000000,10,3);pointStation_->setSuffix(" m");
    hooks_.row(form,"editorLinkPointStation",pointStation_);
    button("editorInsertLinkPoint",onLink("editorInsertLinkPoint",[this](auto& d,const auto& id){insertLinkPoint(d,id,pointStation_->value());}));
    button("editorAddLinkPoint",onLink("editorAddLinkPoint",[](auto& d,const auto& id){addLinkIntermediatePoint(d,id);}));
    button("editorStraightLink",onLink("editorStraightLink",[](auto& d,const auto& id){straightenLink(d,id);}));
    button("editorReverseLink",onLink("editorReverseLink",[](auto& d,const auto& id){reverseLink(d,id);}));
    heading("editorSplitHeading");
    split_=number(page,0.21,100000,30);hooks_.row(form,"editorSplitDistance",split_);
    button("editorSplitHere",[this]{onShown("editorSplitHere",[this](auto& d,const auto& id){return splitLink(d,id,split_->value());});});
    button("editorPocket",[this]{onShown("editorPocket",[this](auto& d,const auto& id){return splitLink(d,id,split_->value(),true);});});
    gap_=number(page,0,100,2);hooks_.row(form,"editorMedianGap",gap_);
    button("editorOpposite",[this]{onShown("editorOpposite",[this](auto& d,const auto& id){return oppositeLink(d,id,gap_->value());});});
}
void LinkPanel::applyLanes() {
    const auto* link=shown();if(!link)return;
    const auto parts=widths_->text().split(',',Qt::KeepEmptyParts);std::vector<double> widths;
    for(const auto& part:parts){bool ok=false;const double w=part.trimmed().toDouble(&ok);if(!ok){context_.showError(std::runtime_error("EDIT_LANES"));return;}widths.push_back(w);}
    if(widths.size()==1) widths.resize(static_cast<std::size_t>(count_->value()),widths[0]);
    if(widths.size()!=static_cast<std::size_t>(count_->value())){context_.showError(std::runtime_error("EDIT_LANES"));return;}
    const auto id=link->id;
    context_.execute("editorApplyLanes",[&](auto& d){changeLanes(d,id,widths);});
}
void LinkPanel::applyMarkings() {
    const auto* link=shown();if(!link)return;
    try {
        std::vector<MarkingType> markings;
        if(!markings_->text().trimmed().isEmpty())
            for(const auto& part:markings_->text().split(',',Qt::KeepEmptyParts))
                markings.push_back(markingFromName(part.trimmed().toLower().toStdString()));
        const auto id=link->id;
        context_.execute("editorApplyLinkMarkings",[&](auto& d){changeLinkMarkings(d,id,markings);});
    } catch(const std::exception& e){context_.showError(e);}
}
void LinkPanel::refresh() {
    const auto* link=shown();
    widths_->setEnabled(link);markings_->setEnabled(link);pointStation_->setEnabled(link);
    for(const auto* key:{"editorApplyLanes","editorApplyLinkMarkings","editorInsertLinkPoint","editorAddLinkPoint",
                         "editorStraightLink","editorReverseLink","editorOpposite","editorPocket","editorSplitHere"})
        actions_.at(key)->setEnabled(link);
    QStringList markings;
    if(link)for(const auto m:link->boundaryMarkings)markings<<markingName(m);
    markings_->setText(markings.join(", "));
    if(link) {
        count_->setValue(static_cast<int>(link->lanes.size()));
        QStringList widths; for(const auto& lane:link->lanes) widths<<QString::number(lane.width,'g',10);
        widths_->setText(widths.join(", "));
        hooks_.selectionInfo(context_.text("editorLength").arg(editorDesign::formatValue(polylineLength(link->geometry),2)));
    } else {widths_->clear();hooks_.selectionInfo(context_.text("editorNoSelection"));}
}
}
