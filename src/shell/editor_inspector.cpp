#include "editor_interaction.hpp"
#include "editor_window.hpp"
#include "connector_panel.hpp"
#include "link_panel.hpp"
#include "background_panel.hpp"
#include "selection_summary.hpp"
#include "signal_status_panel.hpp"
#include "appearance_panel.hpp"
#include "road_behaviour_panel.hpp"
#include <QFileDialog>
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
// D862: the run status asks for its whole height but scrolls when the panel has less. In the panel's layout directly, two
// rings asked for 756 px of it, and starting a run made the window taller than the screen.
class StatusScroll : public QScrollArea {
public:
    StatusScroll(QWidget* content,QWidget* parent):QScrollArea(parent) {
        setObjectName("editorSignalStatusScroll");setWidgetResizable(true);setFrameShape(QFrame::NoFrame);setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Maximum);content->installEventFilter(this);setWidget(content);hide();
    }
    QSize sizeHint() const override {return {QScrollArea::sizeHint().width(),widget()->sizeHint().height()};}
    QSize minimumSizeHint() const override {return {0,4*editorDesign::controlHeight};}
    bool eventFilter(QObject* watched,QEvent* event) override {
        if(watched==widget()) {
            if(event->type()==QEvent::ShowToParent || event->type()==QEvent::HideToParent)setVisible(event->type()==QEvent::ShowToParent);
            if(event->type()==QEvent::LayoutRequest)updateGeometry();
        }
        return QScrollArea::eventFilter(watched,event);
    }
};
class SummaryScroll : public QScrollArea {
public:
    SummaryScroll(QWidget* content,QWidget* parent):QScrollArea(parent) {
        setWidget(content);content->installEventFilter(this);parent->installEventFilter(this);
    }
    QSize sizeHint() const override {
        auto size=QScrollArea::sizeHint();
        const int limit=std::max(120,parentWidget()->height()*2/5);
        // The owner's video ("แถบ Properties กระตุก"): measured at the current wrap, the summary line's
        // second line came with the scroll bar and went with it, so the height asked for flipped without
        // end. Measured at the width with no scroll bar, the height asked for cannot depend on the bar.
        const int room=width()-2*frameWidth();
        const int full=widget()->hasHeightForWidth()&&room>0?widget()->heightForWidth(room):widget()->sizeHint().height();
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
            [this](const QString& info){summary_->setInfo(info);}};
}
void EditorWindow::buildInspector() {
    auto* dock=new QDockWidget(this);dock->setObjectName("editorInspectorDock");texts_["editorInspector"]=dock;
    dock->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable|QDockWidget::DockWidgetClosable);
    auto* body=new QWidget(dock);auto* outer=new QVBoxLayout(body);
    outer->setContentsMargins(editorDesign::space2,editorDesign::space2,editorDesign::space2,editorDesign::space2);outer->setSpacing(editorDesign::space1);
    // M4.1 A3: shown only while a run has an actuated controller.
    signalStatus_=new SignalStatusPanel(body,[this](const char* key){return text(key);},[this]()->const ProjectDocument&{return history_.document();});
    outer->addWidget(new StatusScroll(signalStatus_,body));
    auto* summary=new QWidget(body);auto* layout=new QVBoxLayout(summary);
    auto* summaryScroll=new SummaryScroll(summary,body);summaryScroll->setObjectName("editorInspectorSummaryScroll");summaryScroll->setWidgetResizable(true);
    summaryScroll->setFrameShape(QFrame::NoFrame);summaryScroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);outer->addWidget(summaryScroll);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(editorDesign::space1);
    // D692: No., Name and the summary line every Properties page writes.
    summary_=new SelectionSummary(summary,objectTabContext(),[this](QFormLayout* form,const std::string& key,QWidget* field){label(form,key,field);});
    layout->addWidget(summary_);
    // D693: the Network and appearance section.
    appearance_=new AppearancePanel(summary,objectTabContext(),propertiesHooks(),AppearancePanelHooks{
        [this]()->const DisplayCatalog&{return displayCatalog_;},[this]{return language_->currentData().toString().toStdString();}});
    layout->addWidget(appearance_);
    // D695: the road behaviour type.
    roadBehaviour_=new RoadBehaviourPanel(summary,objectTabContext(),[this](QFormLayout* form,const std::string& key,QWidget* field){label(form,key,field);});
    layout->addWidget(roadBehaviour_);
    properties_=new QTabWidget(body);properties_->setObjectName("editorPropertyTabs");outer->addWidget(properties_,3);
    const auto addPage=[this](QWidget* page){
        auto* scroll=new QScrollArea(properties_);scroll->setWidgetResizable(true);
        scroll->setFrameShape(QFrame::NoFrame);scroll->setWidget(page);properties_->addTab(scroll,QString());
    };
    // D689: the Link page; the drawing preview stays this window's.
    const auto drawingLanes=[this](int lanes,double width){
        canvas_->setNewLinkLanes(lanes,width);
        if(streetSegments_&&streetSegments_->templateBox()->count()>0){streetSegments_->templateBox()->setItemText(0,defaultTemplateLabel());canvas_->redraw();}
    };
    linkPanel_=new LinkPanel(properties_,objectTabContext(),propertiesHooks(),LinkPanelHooks{drawingLanes});
    drawingLanes(linkPanel_->laneCount(),linkPanel_->defaultWidth());
    addPage(linkPanel_);
    addPage(buildConnectorPanel());
    // D691: the Background image page; the file dialog and the fit after an import stay this window's.
    backgroundPanel_=new BackgroundPanel(properties_,objectTabContext(),propertiesHooks(),BackgroundPanelHooks{
        [this]{return QFileDialog::getOpenFileName(this,text("editorImportImage"),{},text("editorImageFilter"));},
        [this]{canvas_->fitNetwork();}});
    addPage(backgroundPanel_);

    actions_["editorInspector"]=dock->toggleViewAction();
    actions_["editorInspector"]->setShortcut(QKeySequence("Ctrl+I"));
    dock->setWidget(body);addDockWidget(Qt::RightDockWidgetArea,dock);
    resizeDocks({dock},{325},Qt::Horizontal);
}
}
