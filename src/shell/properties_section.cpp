#include "properties_section.hpp"
#include "properties_page.hpp"
#include "editor_interaction.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QFormLayout>
#include <QStyleOptionToolButton>
#include <QStylePainter>
#include <QVBoxLayout>
#include <algorithm>

namespace multra {
class SectionHeader final : public ElidingToolButton {
public:
    using ElidingToolButton::ElidingToolButton;
    void setValue(const QString& value) {
        if(value==value_)return;
        value_=value;setAccessibleDescription(value);update();
    }
    const QString& value() const { return value_; }
protected:
    void paintEvent(QPaintEvent*) override {
        QStylePainter painter(this);QStyleOptionToolButton option;initStyleOption(&option);
        const auto title=option.text;option.text.clear();option.arrowType=Qt::NoArrow;option.icon={};
        option.state&=~QStyle::State_On;painter.drawComplexControl(QStyle::CC_ToolButton,option);
        const auto metrics=fontMetrics();const int arrow=metrics.height()/2;
        QRect room=rect().adjusted(editorDesign::space2,0,-editorDesign::space2,0);
        QStyleOption mark;mark.initFrom(this);mark.rect=QRect(room.left(),room.center().y()-arrow/2,arrow,arrow);
        painter.drawPrimitive(isChecked()?QStyle::PE_IndicatorArrowDown:QStyle::PE_IndicatorArrowRight,mark);
        room.setLeft(room.left()+arrow+editorDesign::space2);
        // The title comes first: the value takes what is left, and goes when that is no more than an ellipsis.
        QFont bold=font();bold.setWeight(QFont::DemiBold);const QFontMetrics wide(bold);
        const auto shown=wide.elidedText(title,Qt::ElideRight,room.width());
        painter.setFont(bold);painter.setPen(editorDesign::role(QPalette::Text));painter.drawText(room,Qt::AlignLeft|Qt::AlignVCenter,shown);
        const int left=room.width()-wide.horizontalAdvance(shown)-editorDesign::space4;
        if(value_.isEmpty()||left<4*editorDesign::space2)return;
        painter.setFont(font());painter.setPen(editorDesign::role(QPalette::WindowText));
        painter.drawText(room,Qt::AlignRight|Qt::AlignVCenter,metrics.elidedText(value_,Qt::ElideRight,left));
    }
private:
    QString value_;
};
PropertiesSection::PropertiesSection(QWidget* parent,std::function<QString(const std::string&)> text,const std::string& key,bool open)
    : QWidget(parent),text_(std::move(text)),key_(key) {
    auto* layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);layout->setSpacing(0);
    const auto name=QString::fromStdString(key);setObjectName(name+"Section");
    open_=new QAction(this);open_->setObjectName(name);open_->setCheckable(true);open_->setChecked(open);
    header_=new SectionHeader(this);header_->setObjectName(name+"Toggle");header_->setProperty("editorSectionHeader",true);
    header_->setToolButtonStyle(Qt::ToolButtonTextOnly);header_->setDefaultAction(open_);
    auto policy=header_->sizePolicy();policy.setHorizontalPolicy(QSizePolicy::Expanding);header_->setSizePolicy(policy);layout->addWidget(header_);
    host_=new QWidget(this);body_=new QVBoxLayout(host_);body_->setContentsMargins(0,0,0,0);body_->setSpacing(0);
    auto* rows=new QWidget(host_);form_=propertiesForm(rows);body_->addWidget(rows);layout->addWidget(host_);host_->setVisible(open);
    connect(open_,&QAction::toggled,host_,&QWidget::setVisible);
}
void PropertiesSection::setValue(const std::string& titleKey,const QString& value) {
    if(const auto title=text_(titleKey);title!=open_->text()){open_->setText(title);open_->setToolTip(title);}
    header_->setValue(value);
}
void PropertiesSection::setOpen(bool open) { open_->setChecked(open); }
}
