#include "group_title.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QDockWidget>
#include <QHBoxLayout>
#include <QLabel>
#include <QMenu>
#include <QStyle>
#include <QToolButton>

namespace multra {
namespace {
QToolButton* titleButton(QWidget* parent, const char* name) {
    auto* button = new QToolButton(parent); button->setObjectName(name); button->setAutoRaise(true);
    button->setFocusPolicy(Qt::NoFocus); // as Qt's own title buttons: the pointer's, not a Tab stop
    return button;
}
}
GroupTitle::GroupTitle(QDockWidget* dock, std::function<std::vector<QDockWidget*>()> groups, std::function<void(QDockWidget*)> callUp)
    : QWidget(dock) {
    setObjectName("editorDockTitle");
    auto* row = new QHBoxLayout(this); row->setContentsMargins(editorDesign::space2, 0, editorDesign::space1, 0); row->setSpacing(editorDesign::space1);
    // The name ignores the mouse, so a press on it reaches the dock and drags it, as on Qt's own row.
    name_ = new QLabel(dock->windowTitle(), this); name_->setObjectName("editorDockTitleName");
    name_->setAttribute(Qt::WA_TransparentForMouseEvents);
    row->addWidget(name_); row->addStretch(1);
    callUp_ = titleButton(this, "editorDockCallUp"); callUp_->setText(QStringLiteral("+"));
    callUp_->setPopupMode(QToolButton::InstantPopup);
    auto* menu = new QMenu(callUp_); callUp_->setMenu(menu);
    QObject::connect(menu, &QMenu::aboutToShow, menu, [menu, groups, callUp] {
        menu->clear();
        for (auto* group : groups()) {
            auto* item = menu->addAction(group->windowTitle());
            item->setCheckable(true); item->setChecked(!group->isHidden()); // open groups are ticked
            QObject::connect(item, &QAction::triggered, menu, [group, callUp] { callUp(group); });
        }
    });
    float_ = titleButton(this, "editorDockFloat"); float_->setIcon(style()->standardIcon(QStyle::SP_TitleBarNormalButton));
    QObject::connect(float_, &QToolButton::clicked, dock, [dock] { dock->setFloating(!dock->isFloating()); });
    close_ = titleButton(this, "editorDockClose"); close_->setIcon(style()->standardIcon(QStyle::SP_TitleBarCloseButton));
    QObject::connect(close_, &QToolButton::clicked, dock, [dock] { dock->close(); });
    for (auto* button : {callUp_, float_, close_}) row->addWidget(button);
    QObject::connect(dock, &QWidget::windowTitleChanged, name_, &QLabel::setText);
}
void GroupTitle::translate(const QString& callUpTip, const QString& floatTip, const QString& closeTip) {
    callUp_->setToolTip(callUpTip); float_->setToolTip(floatTip); close_->setToolTip(closeTip);
}
}
