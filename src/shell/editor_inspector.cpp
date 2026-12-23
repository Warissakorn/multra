#include "editor_interaction.hpp"
#include "editor_window.hpp"
#include "connector_panel.hpp"
#include "link_panel.hpp"
#include "background_panel.hpp"
#include "selection_summary.hpp"
#include "signal_status_panel.hpp"
#include "appearance_panel.hpp"
#include "road_behaviour_panel.hpp"
#include "placed_object_panel.hpp"
#include "editor_run_state.hpp"
#include "signal_head_editor.hpp"
#include "detectors_panel.hpp"
#include "workspace_layout.hpp"
#include <QFileDialog>
#include "street_segments_panel.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QApplication>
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
#include <QVBoxLayout>
#include <QStyle>
#include <algorithm>
#include <utility>
#include <cmath>
#include <initializer_list>
#include <map>

namespace multra {
namespace {
// D862/D863: the run status in its own panel. It asks for its whole height but scrolls when the panel has less: two rings
// ask for 756 px, which in a layout directly made the window taller than the screen.
class StatusScroll : public QScrollArea {
public:
    StatusScroll(QWidget* content,QWidget* parent):QScrollArea(parent) {
        setObjectName("editorSignalStatusScroll");setWidgetResizable(true);setFrameShape(QFrame::NoFrame);setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);setWidget(content);
    }
    QSize sizeHint() const override {return {QScrollArea::sizeHint().width(),widget()->sizeHint().height()};}
    QSize minimumSizeHint() const override {return {0,4*editorDesign::controlHeight};}
};
}
void EditorWindow::label(QFormLayout* form,const std::string& key,QWidget* field) {
    auto* label=new ReflowLabel(this);label->setWordWrap(true);label->setBuddy(field);texts_[key]=label;
    // D863: the words are the author's; what the project file calls the value is the label's tooltip.
    static const std::map<std::string,const char*> fileKeys{{"editorName","name"},{"editorDisplayType","displayType"},{"editorObjectLevel","level"},
        {"editorConnectorFrom","from"},{"editorConnectorTo","to"},{"editorFromLaneCount","fromLaneCount"},{"editorToLaneCount","toLaneCount"},
        {"editorFromPosition","from.station"},{"editorToPosition","to.station"},{"editorConnectorLaneSide","laneChangeSide"},
        {"editorConnectorWidths","laneWidths"},{"editorConnectorMarkings","laneMarkings"},{"editorLinkMarkings","boundaryMarkings"}};
    if(const auto at=fileKeys.find(key);at!=fileKeys.end())label->setToolTip(QString::fromLatin1(at->second));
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
    // D863: one scroll for the selected object alone, under headings that fold. Each page's class keeps its sections; the
    // order here is the panel's, and showProperties() shows the ones the selection has.
    auto* scroll=new QScrollArea(dock);scroll->setObjectName("editorPropertiesScroll");scroll->setWidgetResizable(true);scroll->setFrameShape(QFrame::NoFrame);
    auto* body=new QWidget(scroll);auto* outer=new QVBoxLayout(body);
    outer->setContentsMargins(0,0,0,editorDesign::space2);outer->setSpacing(editorDesign::space1);
    const auto fields=[this](QFormLayout* form,const std::string& key,QWidget* field){label(form,key,field);};
    // D692: No., Name and the line saying what is selected.
    summary_=new SelectionSummary(body,objectTabContext(),fields);
    // D693: the display section; D695: the road behaviour type.
    appearance_=new AppearancePanel(body,objectTabContext(),propertiesHooks(),AppearancePanelHooks{
        [this]()->const DisplayCatalog&{return displayCatalog_;},[this]{return language_->currentData().toString().toStdString();}});
    roadBehaviour_=new RoadBehaviourPanel(body,objectTabContext(),fields);
    // D689: the Link page; the drawing preview stays this window's.
    const auto drawingLanes=[this](int lanes,double width){
        canvas_->setNewLinkLanes(lanes,width);
        if(streetSegments_&&streetSegments_->templateBox()->count()>0){streetSegments_->templateBox()->setItemText(0,defaultTemplateLabel());canvas_->redraw();}
    };
    linkPanel_=new LinkPanel(body,objectTabContext(),propertiesHooks(),LinkPanelHooks{drawingLanes});
    drawingLanes(linkPanel_->laneCount(),linkPanel_->defaultWidth());
    // D688: the Connector page, over this window's canvas gesture.
    connectorPanel_=new ConnectorPanel(body,objectTabContext(),propertiesHooks(),[this]{
        return std::string(tool_->currentIndex()!=5?"editorConnectorCanvasHint":
                           canvas_->pickingConnectorTarget()?"editorPickTargetLane":"editorPickSourceLane");});
    placed_=new PlacedObjectPanel(body,objectTabContext(),propertiesHooks(),[this](const std::string& id){
        const auto& heads=history_.document().network.signalHeads;
        if(std::any_of(heads.begin(),heads.end(),[&](const auto& h){return h.id==id;}))heads_->edit(id);else detectors_->edit(id);});
    // D691: the background image; the file dialog and the fit after an import stay this window's.
    backgroundPanel_=new BackgroundPanel(body,objectTabContext(),propertiesHooks(),BackgroundPanelHooks{
        [this]{return QFileDialog::getOpenFileName(this,text("editorImportImage"),{},text("editorImageFilter"));},
        [this]{canvas_->fitNetwork();}});
    for(auto* page:std::initializer_list<QWidget*>{appearance_,roadBehaviour_,linkPanel_,connectorPanel_,placed_,backgroundPanel_})page->hide(); // their sections are set below
    appearance_->section()->body()->insertWidget(0,linkPanel_->markings());
    for(auto* part:std::initializer_list<QWidget*>{summary_,placed_->place(),placed_->signal(),connectorPanel_->attachments(),connectorPanel_->shape(),connectorPanel_->commands(),
        linkPanel_->lanes(),linkPanel_->type(),roadBehaviour_->section(),linkPanel_->geometry(),linkPanel_->split(),appearance_->section(),backgroundPanel_->section()})outer->addWidget(part);
    outer->addStretch(1);scroll->setWidget(body);

    actions_["editorInspector"]=dock->toggleViewAction();
    actions_["editorInspector"]->setShortcut(QKeySequence("Ctrl+I"));
    dock->setWidget(scroll);addDockWidget(Qt::RightDockWidgetArea,dock);
    resizeDocks({dock},{325},Qt::Horizontal);
    buildSignalStatus();
}
void EditorWindow::showProperties() {
    if(!placed_)return;
    const int tool=tool_->currentIndex();const auto& n=history_.document().network;const auto selected=canvas_->selected();
    const bool placed=placed_->refresh(),connector=canvas_->selectedConnector(),drawing=!connector&&tool==5; // the tool's form for a new one
    const bool link=!connector&&!drawing&&std::any_of(n.links.begin(),n.links.end(),[&](const auto& l){return l.id==selected;});
    const bool none=canvas_->selection().empty()&&!drawing;
    const auto show=[](std::initializer_list<QWidget*> parts,bool on){for(auto* part:parts)part->setVisible(on);};
    show({placed_->place(),placed_->signal()},placed&&!drawing);
    show({connectorPanel_->attachments(),connectorPanel_->commands()},connector||drawing);show({connectorPanel_->shape()},connector);
    show({linkPanel_->lanes()},link||none);show({linkPanel_->type(),linkPanel_->geometry(),linkPanel_->split(),linkPanel_->markings()},link);
    show({roadBehaviour_->section()},link||connector);show({appearance_->section()},link||connector||none);
    show({backgroundPanel_->section()},none||tool==4);if(tool==4)backgroundPanel_->section()->setOpen(true);
    summary_->showObject(!canvas_->selection().empty()&&!drawing);
    if(drawing)summary_->setInfo(text("editorNewConnector"));
    // Rows shown and hidden ask for their height through nested layouts, a round of events each, and showed squeezed
    // meanwhile. Laid out now from the innermost out, the panel is drawn once.
    auto* body=findChild<QScrollArea*>("editorPropertiesScroll")->widget();
    if(!body->isVisible())return;
    const auto inner=body->findChildren<QWidget*>();
    for(auto at=inner.rbegin();at!=inner.rend();++at)if((*at)->layout())(*at)->layout()->activate();
    QEvent request(QEvent::LayoutRequest);QApplication::sendEvent(body,&request); // the scroll area takes the new height
}
// M4.1 A3, D863: what a run's actuated controller does, in a panel of its own above Properties. The run opens and closes
// it; closed by hand it stays closed until View opens it again.
void EditorWindow::buildSignalStatus() {
    auto* dock=new QDockWidget(this);dock->setObjectName("editorSignalStatusDock");texts_["editorSignalStatus"]=dock;
    signalStatus_=new SignalStatusPanel(dock,[this](const char* key){return text(key);},[this]()->const ProjectDocument&{return history_.document();});
    dock->setWidget(new StatusScroll(signalStatus_,dock));addDockWidget(Qt::RightDockWidgetArea,dock);dock->hide();
    auto* view=dock->toggleViewAction();actions_["editorSignalStatus"]=view;view->setEnabled(false);
    connect(view,&QAction::triggered,this,[this](bool open){statusClosed_=!open;statusOpened_=open;placeSignalStatus();});
    connect(dock,&QDockWidget::visibilityChanged,this,[this,dock]{ // the title bar's close button, not a layout change of ours
        if(dock->isHidden()&&!changingWorkspace_&&signalStatusOn_)statusClosed_=true;});
}
void EditorWindow::placeSignalStatus() {
    auto* dock=findChild<QDockWidget*>("editorSignalStatusDock",Qt::FindDirectChildrenOnly); // every Step passes here
    signalStatusOn_=runSession_->run&&!runSession_->run->state().actuated.empty();
    actions_.at("editorSignalStatus")->setEnabled(signalStatusOn_);
    const bool shown=signalStatusOn_&&!statusClosed_&&(statusOpened_||(!actions_.at("editorFocusCanvas")->isChecked()&&property("editorWorkspacePreset").toInt()!=2));
    if(shown!=dock->isHidden())return;
    const bool changing=std::exchange(changingWorkspace_,true);setProperty("editorApplyingLayout",true);
    dock->setVisible(shown);
    auto* below=findChild<QDockWidget*>("editorInspectorDock");
    if(shown&&!dock->isFloating()&&dockInFront(below)&&!below->isFloating()&&below->x()==dock->x()) {
        layout()->activate(); // both have their place first; then the status takes what it needs, up to three fifths
        const int room=dock->height()+below->height(),wanted=std::min(dock->minimumHeight()+dock->sizeHint().height(),room*3/5);
        resizeDocks({dock,below},{wanted,room-wanted},Qt::Vertical);
    }
    setProperty("editorApplyingLayout",false);changingWorkspace_=changing;
}
}
