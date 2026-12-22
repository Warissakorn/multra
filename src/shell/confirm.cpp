#include "confirm.hpp"
#include <QAbstractButton>
#include <QMessageBox>
namespace multra {
bool confirm(QWidget* parent, const std::function<QString(const std::string&)>& text, const std::string& title, const QString& question) {
    QMessageBox box(QMessageBox::Question, text(title), question, QMessageBox::Yes | QMessageBox::No, parent);
    box.button(QMessageBox::Yes)->setText(text("editorConfirm")); box.button(QMessageBox::No)->setText(text("editorCancel"));
    box.setDefaultButton(QMessageBox::No);
    return box.exec() == QMessageBox::Yes;
}
}
