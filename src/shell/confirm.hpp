#pragma once
#include <QString>
#include <functional>
#include <string>
class QWidget;
namespace multra {
// D851: the question before a delete that takes other objects with it. `title` is a locale key, the action's own;
// Cancel is the default button, so Enter deletes nothing. True when the author confirms.
bool confirm(QWidget* parent, const std::function<QString(const std::string&)>& text, const std::string& title, const QString& question);
}
