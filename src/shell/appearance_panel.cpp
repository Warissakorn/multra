#include "appearance_panel.hpp"
#include "editor_interaction.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/appearance_commands.hpp"
#include "../commands/network_commands.hpp"
#include <QAction>
#include <QComboBox>
#include <QFormLayout>
#include <QFrame>
#include <QSignalBlocker>
#include <QVBoxLayout>

// D693: the Network and appearance section, moved off EditorWindow (editor_inspector.cpp,
// editor_palette.cpp and the window's refresh and translation) behind ObjectTabContext,
// PropertiesHooks and AppearancePanelHooks. Its behaviour is unchanged.
namespace multra {
AppearancePanel::AppearancePanel(QWidget* parent,ObjectTabContext context,PropertiesHooks hooks,AppearancePanelHooks appearanceHooks)
    : QWidget(parent),context_(std::move(context)),hooks_(std::move(hooks)),appearanceHooks_(std::move(appearanceHooks)) {
    auto* layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);layout->setSpacing(editorDesign::space1);
    auto* toggle=new ElidingToolButton(this);toggle->setObjectName("editorAppearanceToggle");
    toggle->setArrowType(Qt::RightArrow);toggle->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto* open=context_.action("editorAppearance",[]{});open->setCheckable(true);
    toggle->setDefaultAction(open);layout->addWidget(toggle);
    auto* body=new QWidget(this);auto* form=new QFormLayout(body);
    form->setContentsMargins(0,0,0,0);form->setHorizontalSpacing(editorDesign::space2);
    form->setVerticalSpacing(editorDesign::space1);form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    layout->addWidget(body);body->hide();
    connect(open,&QAction::toggled,this,[body,toggle](bool shown){
        body->setVisible(shown);toggle->setArrowType(shown?Qt::DownArrow:Qt::RightArrow);
    });
    side_=new QComboBox(this);side_->addItems({"",""});hooks_.row(form,"editorDrivingSide",side_);
    connect(side_,&QComboBox::currentIndexChanged,this,[this](int index){
        context_.execute("editorDrivingSide",[&](auto& d){changeDrivingSide(d,index==0?DrivingSide::left:DrivingSide::right);});
    });
    // drivingSide commits on change; level and display wait for Apply, so a rule keeps them apart.
    auto* divider=new QFrame(body);divider->setObjectName("editorApplyDivider");
    divider->setFrameShape(QFrame::HLine);divider->setFrameShadow(QFrame::Plain);divider->setFixedHeight(editorDesign::space2+1);
    form->addRow(divider);
    level_=new QComboBox(this);display_=new QComboBox(this);
    hooks_.row(form,"editorObjectLevel",level_);hooks_.row(form,"editorDisplayType",display_);
    for(auto* combo:{level_,display_,side_}) {
        combo->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);combo->setMinimumContentsLength(10);
    }
    auto* apply=new ElidingToolButton(this);
    apply_=context_.action("editorApplyDisplay",[this]{
        const auto& selection=context_.selection();if(selection.empty())return;
        const auto id=selection.back();const int level=this->level();const auto type=displayType();
        context_.execute("editorApplyDisplay",[&](auto& d){changeAppearance(d,id,level,type);});
    });
    apply->setDefaultAction(apply_);form->addRow(apply);
}
int AppearancePanel::level() const { return level_->currentData().toInt(); }
std::string AppearancePanel::displayType() const { return display_->currentData().toString().toStdString(); }
void AppearancePanel::translate() {
    side_->setItemText(0,context_.text("editorLeft"));side_->setItemText(1,context_.text("editorRight"));
}
void AppearancePanel::refresh() {
    const auto& document=context_.document();
    {const QSignalBlocker block(side_);side_->setCurrentIndex(document.network.drivingSide==DrivingSide::left?0:1);}
    int level=level_->currentData().isValid()?level_->currentData().toInt():0;
    auto type=display_->currentData().isValid()?display_->currentData().toString().toStdString():std::string("default");
    bool chosen=false;
    const auto& selection=context_.selection();
    const auto selected=selection.empty()?std::string{}:selection.back();
    for(const auto& l:document.network.links)if(l.id==selected){level=l.level;type=l.displayType;chosen=true;}
    for(const auto& c:document.network.connectors)if(c.id==selected){level=c.level;type=c.displayType;chosen=true;}
    const QSignalBlocker a(level_),b(display_);level_->clear();display_->clear();
    const auto lang=appearanceHooks_.language();
    const auto& catalog=appearanceHooks_.catalog();
    for(const auto& l:catalog.levels)level_->addItem(QString::number(l.order)+" · "+QString::fromStdString(l.name.at(lang)),l.order);
    if(level_->findData(level)<0)level_->addItem(QString::number(level),level);
    level_->setCurrentIndex(level_->findData(level));
    for(const auto& t:catalog.types)display_->addItem(QString::fromStdString(t.name.at(lang)),QString::fromStdString(t.id));
    if(display_->findData(QString::fromStdString(type))<0)
        display_->addItem(QString::fromStdString(type)+" "+context_.text("editorMissingStyle"),QString::fromStdString(type));
    display_->setCurrentIndex(display_->findData(QString::fromStdString(type)));
    apply_->setEnabled(chosen);
}
}
