#pragma once
#include <QWidget>
#include <functional>
class QDockWidget;
class QLabel;
class QToolButton;

namespace multra {
// D764: the title row of an object group's dock -- its name, a "+" that calls up another group, float and
// close. Dragging the row (the name or its empty space) moves the dock, and with GroupedDragging the whole
// tab group; a double-click floats it, as Qt's own title row does. Shown tabbed or alone.
class GroupTitle : public QWidget {
public:
    // `groups` lists the groups' docks for the "+" menu; picking one calls `callUp` with it.
    GroupTitle(QDockWidget* dock, std::function<std::vector<QDockWidget*>()> groups, std::function<void(QDockWidget*)> callUp);
    void translate(const QString& callUpTip, const QString& floatTip, const QString& closeTip);
    QToolButton* callUpButton() const { return callUp_; }
    QToolButton* floatButton() const { return float_; }
    QToolButton* closeButton() const { return close_; }
private:
    QLabel* name_{};
    QToolButton* callUp_{};
    QToolButton* float_{};
    QToolButton* close_{};
};
}
