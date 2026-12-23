#include "properties_page.hpp"
#include "object_tab_context.hpp"
#include "editor_interaction.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QFormLayout>
#include <QToolButton>

namespace multra {
QFormLayout* propertiesForm(QWidget* page) {
    auto* form=new QFormLayout(page);
    form->setContentsMargins(editorDesign::space2,editorDesign::space2,editorDesign::space2,editorDesign::space2);
    form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);
    form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    return form;
}
void propertiesHeading(QFormLayout* form,const PropertiesHooks& hooks,const std::string& key) {
    auto* h=new ReflowLabel(form->parentWidget());h->setObjectName(QString::fromStdString(key));h->setProperty("editorEyebrow",true);
    hooks.translated(h,key);form->addRow(h);
}
QAction* propertiesButton(QFormLayout* form,ObjectTabContext& context,const std::string& key,const std::function<void()>& run) {
    auto* b=new QToolButton(form->parentWidget());b->setToolButtonStyle(Qt::ToolButtonTextOnly);
    auto* a=context.action(key,run);b->setDefaultAction(a);form->addRow(b);
    return a;
}
void showPropertiesButton(QAction* a,bool shown) {
    for(auto* object:a->associatedObjects())if(auto* b=qobject_cast<QToolButton*>(object))
        if(auto* form=b->parentWidget()?qobject_cast<QFormLayout*>(b->parentWidget()->layout()):nullptr;form&&form->indexOf(b)>=0)form->setRowVisible(b,shown);
}
}
