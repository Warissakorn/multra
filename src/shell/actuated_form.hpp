#pragma once
#include "lane_slots.hpp"
#include "../project/document.hpp"
#include <QStringList>
#include <QWidget>
#include <functional>
#include <map>
#include <utility>

class QLabel;
class QPushButton;
class QListWidget;
class QTableWidget;
class QTableWidgetItem;
namespace multra {
// M4.1 A3 (SIGNAL_ACTUATION §11.2): the actuated half of the controller dialog. One row is one phase, served in
// row order: its times, recall, lock and how many detectors it has; under it the chosen phase's detectors to
// tick and each phase's possible green. With two rings (SIGNAL_RINGS §4.2) the number places the phase: rows stay in
// number order, a number in use swaps, and the plan is drawn as two rings. A time nobody has given shows as "enter a value", never as a default.
class ActuatedForm final : public QWidget {
public:
    ActuatedForm(QWidget* parent, ShellText, const ProjectDocument&);
    // A group whose actuation holds no times yet takes what its fixed plan says (phaseSeed); the rest is blank.
    // `origins`: per group, the number its heads show, 0 for an added one; without them, each group's own number.
    void load(const SignalController&, const std::vector<int>& origins);
    // The rows as groups: numbers, names, ambers and actuations edited here, fixed green times as loaded. A phase
    // with a time still blank keeps only its detectors.
    std::vector<SignalGroup> groups() const;
    // One ring or two. Two for the first time proposes dual entry on phases 2, 4, 6 and 8.
    void setRings(int);
    void showSecondMaximum(bool); // the column of the second maximum greens: only when the controller has times for them
    std::vector<int> origins() const; // per row, as load() takes them: the fixed form carries them on (D866)
    QStringList missing() const;  // one line per phase with a blank time
    QStringList warnings() const; // allowed, but Run refuses or the plan changes meaning
    std::function<void()> changed;
private:
    struct Row { SignalGroup group; int origin{}; }; // `origin`: the number its heads show; 0 for an added phase
    void append(const SignalGroup&, bool drawn, int origin);
    std::vector<Row> rows() const;
    void rebuild(const std::vector<Row>&, int chosen); // every field shows exactly what it showed
    void placeAdded(bool ordered, std::size_t before); // the rows a paste added, from `before` on, to their number's place
    void numberChosen(QWidget* field, int number);
    void showRings(); void fitName();
    void showChosen(); // the chosen row in view, once the layout has settled
    bool eventFilter(QObject*,QEvent*) override;
    int numberAt(int row) const;
    std::map<int,int> renumbered() const; // the heads' numbers that moved with their phase: old to new
    const std::vector<std::pair<int,int>>& crossing() const;
    SignalGroup group(int row, bool blanks) const;
    void move(int by);
    void showDetectors();
    void refresh();
    QString phaseName(int row) const;
    int current() const;
    ShellText text_;
    const ProjectDocument& document_;
    QTableWidget* phases_{};
    QListWidget* detectors_{};
    QLabel* title_{};
    class PhaseRangeView* ranges_{};
    class RingPlanView* plan_{};
    QLabel *note_{}, *plans_{}, *partners_{};
    QPushButton *add_{}, *up_{}, *down_{};
    int rings_{1};
    std::string id_;
    mutable std::map<int,int> crossingFor_; mutable std::vector<std::pair<int,int>> crossing_; mutable bool crossingKnown_{};
    bool secondShown_{};
    bool loading_{}, overlap_{}, pasted_{};
};
}
