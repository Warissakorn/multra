#pragma once
#include <QString>
#include <functional>
class QWidget;
namespace multra {
// Help -> About MULTRA (D844): version and build, the program's licence (GPL-3.0-or-later) and the
// third-party notices, both compiled in as Qt resources so every build shows them. Modal; returns on close.
void showAboutDialog(QWidget* parent, const std::function<QString(const char*)>& text);
}
