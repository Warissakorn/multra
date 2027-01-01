#include "selection_summary.hpp"
#include "editor_interaction.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/appearance_commands.hpp"
#include <QFormLayout>
#include <QLineEdit>
#include <QSignalBlocker>

// D692: the Properties summary block, moved off EditorWindow (editor_inspector.cpp and the window's
// refresh) behind ObjectTabContext and the window's row hook. Its behaviour is unchanged.
namespace multra {
SelectionSummary::SelectionSummary(QWidget* parent,ObjectTabContext context,std::function<void(QFormLayout*,const std::string&,QWidget*)> row)
    : QWidget(parent),context_(std::move(context)) {
    auto* common=new QFormLayout(this);common->setContentsMargins(editorDesign::space2,editorDesign::space2,editorDesign::space2,editorDesign::space1);
    common->setHorizontalSpacing(editorDesign::space2);common->setVerticalSpacing(editorDesign::space1);
    common->setRowWrapPolicy(QFormLayout::WrapLongRows);
    auto* info=new ReflowLabel(this);info->setObjectName("editorSelectionInfo");info->setWordWrap(true);common->addRow(info);info_=info; // first: what the panel is about
    id_=new QLineEdit(this);id_->setReadOnly(true);row(common,"editorId",id_);
    name_=new QLineEdit(this);name_->setMaxLength(400);row(common,"editorName",name_);
    connect(name_,&QLineEdit::editingFinished,this,[this]{
        const auto typed=name_->text().toStdString();
        const auto& selection=context_.selection();
        // editingFinished also fires on plain focus loss. Committing an unchanged name there
        // would put an empty entry on the undo stack for every click out of the field.
        if(selection.empty() || typed==shownName())return;
        const auto id=selection.back();
        context_.execute("editorName",[&](auto& d){renameObject(d,id,typed);});
    });
}
std::string SelectionSummary::shownName() const {
    const auto& selection=context_.selection();
    if(selection.empty())return {};
    const auto& network=context_.document().network;const auto& id=selection.back();
    for(const auto& l:network.links)if(l.id==id)return l.name;
    for(const auto& c:network.connectors)if(c.id==id)return c.name;
    for(const auto& h:network.signalHeads)if(h.id==id)return h.name;
    for(const auto& d:network.detectors)if(d.id==id)return d.name;
    return {};
}
void SelectionSummary::setInfo(const QString& text) { info_->setText(text); }
void SelectionSummary::showObject(bool shown) {
    auto* form=static_cast<QFormLayout*>(layout());form->setRowVisible(id_,shown);form->setRowVisible(name_,shown);
}
void SelectionSummary::refresh() {
    const auto& selection=context_.selection();
    const auto selected=selection.empty()?std::string{}:selection.back();
    id_->setText(QString::fromStdString(selected));
    name_->setEnabled(!selected.empty());
    const QSignalBlocker block(name_);name_->setText(QString::fromStdString(shownName()));if(!name_->hasFocus())name_->setCursorPosition(0);
}
}
