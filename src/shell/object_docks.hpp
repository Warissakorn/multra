#pragma once
#include <QMetaObject>
#include <QString>
#include <functional>
#include <map>
#include <string>
#include <vector>
class QAction;
class QDockWidget;
class QMainWindow;
class QTabWidget;
class QVBoxLayout;
class QWidget;

namespace multra {
// D709: the object tables, one dock per task group (Network, Control, Demand, Measurement, Results,
// Problems), each with its own page strip. D764: one group open after Reset, others called up stacked; page
// and group tabs small, below the table; a title row on every group; a group splits into two sides. A dock keeps its own size and place: bringing a page
// forward raises its dock and never resizes or hides another panel. The docks are direct children of
// the window, so focus mode, Reset and the remembered panel sizes (D431) treat each like any other.
class ObjectDocks {
public:
    // Turns on the window's GroupedDragging (D763): a dock's tab drags that dock out of its tab group, and
    // its title row (GroupTitle, D764) the whole group.
    explicit ObjectDocks(QMainWindow& window);
    // The docks are the window's children and outlive this; their strips stop calling back here.
    ~ObjectDocks();
    // The group order and each group's page keys, in strip order.
    static const std::vector<std::pair<std::string, std::vector<std::string>>>& groups();
    // The page strip a page with this key is placed in: a parent for a page, or for widgets that become
    // pages, while they are built. Any parent will do; add places the page by its key alone.
    QTabWidget* host(const std::string& key) const;
    // Places the page in its group's strip under its key. Throws std::logic_error for a key in no group.
    void add(QWidget* page, const std::string& key);
    QWidget* page(const std::string& key) const; // throws std::out_of_range for an unregistered key
    // Makes the page current in its strip and raises its dock; with `reveal` a closed dock opens first.
    void show(QWidget* page, bool reveal = true);
    bool isCurrent(const QWidget* page) const; // the current page of its own strip
    // Current in its strip and its dock in front (dockInFront, D712), where the user can see it. This,
    // not isVisible(), gates work done only for what is on show (the Results tables, the automatic
    // conflict areas, D68).
    bool isShown(const QWidget* page) const;
    QWidget* shownPage() const; // the current left-side page of the first dock in front (dockInFront), or null
    // Called with a page whenever it may have come on show: its strip changed to it, or its dock came
    // to the front (a tab picked, the dock opened or floated).
    void onPageChanged(std::function<void(QWidget*)> changed);
    QVBoxLayout* body(const QWidget* page) const; // the dock's column above its sides, for a page's toolbar
    const std::vector<QDockWidget*>& docks() const { return docks_; } // in groups() order
    QDockWidget* dock(const std::string& group) const; // by group key; throws std::out_of_range
    // Closing remembers which groups were open and which was raised; opening brings those back (Network
    // alone after Reset, D764).
    void setOpen(bool open);
    void callUp(QDockWidget* dock); // opens a closed group stacked with the open ones and raises it
    // D764: a page moves to its group's right side (a side keeps at least one page), and back to its own
    // place on the left; joinBeside moves every right-side page back and hides the side.
    void showBeside(QWidget* page);
    void moveBack(QWidget* page);
    void joinBeside(const std::string& group);
    bool isBeside(const QWidget* page) const;
    // The window's Objects action (Ctrl+Shift+O): checkable, checked while any dock is open, even behind
    // another tab; toggling it opens or closes all six. Call once.
    void bindOpenAction(QAction* action);
    // Every dock in the bottom area, tabbed together, sides joined, only Network open, on Links (Reset).
    void arrange();
    // Tab texts by page key; the dock titles are the window's texts (their keys are the group keys).
    void translate(const std::function<QString(const std::string&)>& text);
private:
    QMainWindow& window_;
    std::vector<QDockWidget*> docks_;
    QAction* openAction_{};
    void changeOpen(bool open);
    QDockWidget* shown_{}; // the dock on show when they were last closed together
    std::vector<QDockWidget*> reopen_; // the groups open when they were last closed together
    std::vector<class GroupTitle*> titles_;
    std::map<std::string, QTabWidget*> beside_; // the right side of each group, by group key
    std::map<std::string, QVBoxLayout*> bodies_; // each group's column above its sides
    std::function<QString(const std::string&)> text_{[](const std::string& key) { return QString::fromStdString(key); }};
    std::map<std::string, QTabWidget*> strips_; // by group key
    std::map<std::string, QWidget*> pages_;     // by page key
    std::vector<std::function<void(QWidget*)>> changed_;
    std::vector<QMetaObject::Connection> connections_;
    QTabWidget* stripOf(const QWidget* page) const; // the side holding the page
    std::string groupOf(const QWidget* page) const;
    static const std::string& groupOfKey(const std::string& key);
    void reportShown(const std::string& group); // the current pages of a group that came on show
    QDockWidget* dockOf(const QWidget* page) const;
    bool anyOpen() const; // a dock that is not closed, even behind another tab
};
}
