#pragma once
#include "lane_slots.hpp"
#include "../project/document.hpp"
#include <QStringList>
#include <QWidget>
#include <functional>

class QLabel;
class QListWidget;
class QTableWidget;
class QTableWidgetItem;
namespace multra {
// M4.1 A3 (SIGNAL_ACTUATION §11.2): the actuated half of the controller dialog. One row is one phase, served in
// row order: its times, recall, lock and how many detectors it has; under it the chosen phase's detectors to
// tick and each phase's possible green. A time nobody has given shows as "enter a value", never as a default.
class ActuatedForm final : public QWidget {
public:
    ActuatedForm(QWidget* parent, ShellText, const ProjectDocument&);
    // A group whose actuation holds no times yet takes what its fixed plan says (phaseSeed); the rest is blank.
    void load(const SignalController&);
    // The rows as groups: numbers, names, ambers and actuations edited here, fixed green times as loaded. A phase
    // with a time still blank keeps only its detectors.
    std::vector<SignalGroup> groups() const;
    QStringList missing() const;  // one line per phase with a blank time
    QStringList warnings() const; // allowed, but Run refuses or the plan changes meaning
    std::function<void()> changed;
private:
    void append(const SignalGroup&, bool drawn);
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
    bool loading_{}, overlap_{};
};
}
