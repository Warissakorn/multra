#include "editor_interaction.hpp"
#include "editor_window.hpp"
#include "connector_panel.hpp"
#include "link_panel.hpp"
#include "street_segments_panel.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QFormLayout>
#include <QFrame>
#include <QLabel>
#include <QLineEdit>
#include <QScrollArea>
#include <QSpinBox>
#include <QToolButton>
#include <QTabWidget>
#include <QVBoxLayout>
#include <QStyle>
#include <algorithm>
#include <cmath>

namespace multra {
namespace {
class SummaryScroll : public QScrollArea {
public:
    SummaryScroll(QWidget* content,QWidget* parent):QScrollArea(parent) {
        setWidget(content);content->installEventFilter(this);parent->installEventFilter(this);
    }
    QSize sizeHint() const override {
        auto size=QScrollArea::sizeHint();
        const int limit=std::max(120,parentWidget()->height()*2/5);
        const int full=widget()->sizeHint().height();
        if(full<=limit){size.setHeight(full);return size;}
        // D463: a clipped summary ends on a whole row, never through the middle of a field.
        std::vector<QRect> rows;
        for(auto* child:widget()->findChildren<QWidget*>(QString(),Qt::FindDirectChildrenOnly))
            if(child->isVisibleTo(widget()))rows.push_back(child->geometry());
        int fit=0;
        for(const auto& r:rows) {
            const int cut=r.bottom()+1;
            if(cut>limit||cut<=fit)continue;
            if(std::none_of(rows.begin(),rows.end(),[&](const QRect& o){return o.top()<cut&&o.bottom()>=cut;}))fit=cut;
        }
        size.setHeight(fit>60?fit:limit);return size;
    }
protected:
    bool eventFilter(QObject* watched,QEvent* event) override {
        // D487: ask the dock to relayout only when the summary's wanted size moved. Every text
        // change inside it posts a LayoutRequest, so this ran on every Run Step.
        if(event->type()==QEvent::LayoutRequest||event->type()==QEvent::Resize)
            if(const auto wanted=sizeHint();wanted!=asked_){asked_=wanted;updateGeometry();}
        return QScrollArea::eventFilter(watched,event);
    }
private:
    QSize asked_;
};
}
void EditorWindow::label(QFormLayout* form,const std::string& key,QWidget* field) {
    auto* label=new ReflowLabel(this);label->setWordWrap(true);label->setBuddy(field);texts_[key]=label;
    field->setObjectName(QString::fromStdString(key));form->addRow(label,field);
    if(auto* spin=qobject_cast<QAbstractSpinBox*>(field)) {
        field->setFont(editorDesign::numericFont());field->setProperty("numeric",true);
        auto* hint=new ReflowLabel(field->parentWidget());hint->setObjectName("editorRangeHint");
        hint->setWordWrap(true);hint->setProperty("validationState","invalid");hint->hide();form->addRow(QString(),hint);
        if(auto* edit=field->findChild<QLineEdit*>()) {
            const auto update=[this,spin,hint,field]{
                // A disabled box (nothing selected) is not wrong; and only a change of state repolishes.
                const bool invalid=spin->isEnabled()&&!spin->hasAcceptableInput();QString validRange;
                if(auto* whole=qobject_cast<QSpinBox*>(spin))
                    validRange=text("editorValidRange").arg(whole->minimum()).arg(whole->maximum()).arg(whole->suffix());
                else if(auto* decimal=qobject_cast<QDoubleSpinBox*>(spin)) {
                    // Same locale and decimals as the field itself, so the range reads like its value.
                    const auto format=[decimal](double value){return decimal->locale().toString(value,'f',decimal->decimals());};
                    validRange=text("editorValidRange").arg(format(decimal->minimum())).arg(format(decimal->maximum())).arg(decimal->suffix());
                }
                hint->setText(validRange);hint->setVisible(invalid);
                field->setToolTip(validRange);field->setAccessibleDescription(validRange);
                const auto state=invalid?QStringLiteral("invalid"):QStringLiteral("valid");
                if(field->property("validationState").toString()==state)return;
                field->setProperty("validationState",state);
                field->style()->unpolish(field);field->style()->polish(field);field->update();
            };
            QObject::connect(edit,&QLineEdit::textChanged,field,update);validationRefresh_.push_back(update);update();
        }
    } else if(key=="editorId"||key=="editorConnectorObject"||key=="editorConnectorFrom"||
              key=="editorConnectorTo"||key=="editorVisibleLevel"||key.find("Widths")!=std::string::npos||
              key.find("Markings")!=std::string::npos) {
        field->setFont(editorDesign::numericFont());field->setProperty("numeric",true);
    }
}
// D688: the Connector Properties page, built over this window's form rows, texts and canvas.
QWidget* EditorWindow::buildConnectorPanel() {
    connectorPanel_=new ConnectorPanel(this,objectTabContext(),propertiesHooks(),[this]{
        return std::string(tool_->currentIndex()!=5?"editorConnectorCanvasHint":
                           canvas_->pickingConnectorTarget()?"editorPickTargetLane":"editorPickSourceLane");});
    return connectorPanel_;
}
// D689: what every Properties page needs from this window beyond objectTabContext().
PropertiesHooks EditorWindow::propertiesHooks() {
    return {[this](QFormLayout* form,const std::string& key,QWidget* field){label(form,key,field);},
            [this](QLabel* l,const std::string& key){texts_[key]=l;},
            [this](std::function<void()> validate){validationRefresh_.push_back(std::move(validate));},
            [this](const std::string& id){canvas_->select(id);},
            [this](const QString& info){selectionInfo_->setText(info);}};
}
void EditorWindow::buildInspector() {
    auto* dock=new QDockWidget(this);dock->setObjectName("editorInspectorDock");texts_["editorInspector"]=dock;
    dock->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable|QDockWidget::DockWidgetClosable);
    auto* body=new QWidget(dock);auto* outer=new QVBoxLayout(body);
    outer->setContentsMargins(editorDesign::space2,editorDesign::space2,editorDesign::space2,editorDesign::space2);outer->setSpacing(editorDesign::space1);
    auto* summary=new QWidget(body);auto* layout=new QVBoxLayout(summary);
    auto* summaryScroll=new SummaryScroll(summary,body);summaryScroll->setObjectName("editorInspectorSummaryScroll");summaryScroll->setWidgetResizable(true);
    summaryScroll->setFrameShape(QFrame::NoFrame);summaryScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);outer->addWidget(summaryScroll);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(editorDesign::space1);
    auto* common=new QFormLayout;common->setContentsMargins(0,0,0,0);
    common->setHorizontalSpacing(editorDesign::space2);common->setVerticalSpacing(editorDesign::space1);
    common->setRowWrapPolicy(QFormLayout::WrapLongRows);layout->addLayout(common);
    id_=new QLineEdit(body);id_->setReadOnly(true);label(common,"editorId",id_);
    // Vissim's Name sits beside No. on every object dialog, so it lives in the common section
    // rather than the Link tab: one field names a Link, a Connector or a signal head alike.
    name_=new QLineEdit(body);name_->setMaxLength(400);label(common,"editorName",name_);
    connect(name_,&QLineEdit::editingFinished,this,[this]{
        const auto typed=name_->text().toStdString();
        // editingFinished also fires on plain focus loss. Committing an unchanged name there
        // would put an empty entry on the undo stack for every click out of the field.
        if(canvas_->selected().empty() || typed==selectedName())return;
        const auto id=canvas_->selected();
        execute("editorName",[&](auto& d){renameObject(d,id,typed);});
    });
    selectionInfo_=new ReflowLabel(body);selectionInfo_->setWordWrap(true);common->addRow(selectionInfo_);
    auto* appearanceToggle=new ElidingToolButton(body);appearanceToggle->setObjectName("editorAppearanceToggle");
    appearanceToggle->setArrowType(Qt::RightArrow);appearanceToggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto* appearanceAction=action("editorAppearance",{},[]{});appearanceAction->setCheckable(true);
    appearanceToggle->setDefaultAction(appearanceAction);layout->addWidget(appearanceToggle);
    auto* appearance=new QWidget(body);auto* appearanceForm=new QFormLayout(appearance);
    appearanceForm->setContentsMargins(0,0,0,0);appearanceForm->setHorizontalSpacing(editorDesign::space2);
    appearanceForm->setVerticalSpacing(editorDesign::space1);appearanceForm->setRowWrapPolicy(QFormLayout::WrapLongRows);
    layout->addWidget(appearance);appearance->hide();
    connect(appearanceAction,&QAction::toggled,this,[appearance,appearanceToggle](bool open){
        appearance->setVisible(open);appearanceToggle->setArrowType(open?Qt::DownArrow:Qt::RightArrow);
    });
    side_=new QComboBox(body);side_->addItems({"",""});label(appearanceForm,"editorDrivingSide",side_);
    connect(side_,&QComboBox::currentIndexChanged,this,[this](int index){execute("editorDrivingSide",[&](auto& d){changeDrivingSide(d,index==0?DrivingSide::left:DrivingSide::right);});});
    // drivingSide commits on change; level and display wait for Apply, so a rule keeps them apart.
    auto* divider=new QFrame(appearance);divider->setObjectName("editorApplyDivider");
    divider->setFrameShape(QFrame::HLine);divider->setFrameShadow(QFrame::Plain);divider->setFixedHeight(editorDesign::space2+1);
    appearanceForm->addRow(divider);
    buildAppearance(appearanceForm);
    buildBehaviourInspector(layout);
    properties_=new QTabWidget(body);properties_->setObjectName("editorPropertyTabs");outer->addWidget(properties_,3);
    const auto addPage=[this](QWidget* page){
        auto* scroll=new QScrollArea(properties_);scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);scroll->setWidget(page);properties_->addTab(scroll,QString());
    };
    QFormLayout* form{};
    auto number=[&](double min,double max,double value,int decimals=2){
        auto* s=new QDoubleSpinBox(body);s->setDecimals(decimals);s->setRange(min,max);s->setValue(value);return s;
    };
    auto button=[&](const std::string& key,const std::function<void()>& callback){
        auto* b=new QToolButton(body);
        b->setToolButtonStyle(Qt::ToolButtonTextOnly);b->setDefaultAction(action(key,{},callback));form->addRow(b);
    };
    auto heading=[&](const std::string& key){auto* h=new ReflowLabel(body);h->setObjectName(QString::fromStdString(key));h->setProperty("editorEyebrow",true);texts_[key]=h;form->addRow(h);};
    // D689: the Link page; its Link type rows and the drawing preview stay this window's.
    const auto drawingLanes=[this](int lanes,double width){
        canvas_->setNewLinkLanes(lanes,width);
        if(streetSegments_&&streetSegments_->templateBox()->count()>0){streetSegments_->templateBox()->setItemText(0,defaultTemplateLabel());canvas_->redraw();}
    };
    linkPanel_=new LinkPanel(properties_,objectTabContext(),propertiesHooks(),LinkPanelHooks{[this](QFormLayout* f){buildLinkTypeField(f);},drawingLanes});
    drawingLanes(linkPanel_->laneCount(),linkPanel_->defaultWidth());
    addPage(linkPanel_);
    addPage(buildConnectorPanel());
    auto* imagePage=new QWidget(properties_);form=new QFormLayout(imagePage);
    form->setContentsMargins(editorDesign::space2,editorDesign::space2,editorDesign::space2,editorDesign::space2);
    form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);addPage(imagePage);
    heading("editorBackground");button("editorImportImage",[this]{importImage();});
    heading("editorPlacementHeading");
    bgX_=number(-1000000,1000000,0,4);label(form,"editorImageX",bgX_);
    bgY_=number(-1000000,1000000,0,4);label(form,"editorImageY",bgY_);
    bgScale_=number(0.000001,10000,1,6);label(form,"editorImageScale",bgScale_);
    bgAngle_=number(-360,360,0,4);label(form,"editorImageRotation",bgAngle_);
    bgOpacity_=number(0,1,0.5);bgOpacity_->setSingleStep(0.1);label(form,"editorImageOpacity",bgOpacity_);
    button("editorApplyImage",[this]{applyBackground();});
    button("editorRemoveImage",[this]{execute("editorRemoveImage",[](auto& d){d.background={};});});

    actions_["editorInspector"]=dock->toggleViewAction();
    actions_["editorInspector"]->setShortcut(QKeySequence("Ctrl+I"));
    dock->setWidget(body);addDockWidget(Qt::RightDockWidgetArea,dock);
    resizeDocks({dock},{325},Qt::Horizontal);
}
}
