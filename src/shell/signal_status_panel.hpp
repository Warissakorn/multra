#pragma once
#include "lane_slots.hpp"
#include "../core/types.hpp"
#include "../core/state_types.hpp"
#include "../editor/canvas.hpp"
#include "../project/document.hpp"
#include <QWidget>
#include <functional>
#include <string>
#include <vector>

class QComboBox;
class QGridLayout;
class QLabel;
class QProgressBar;
class QTableWidget;
namespace multra {
// M4.1 A3 (SIGNAL_ACTUATION §11.3): what one actuated controller of the current run is doing -- its phase, the three
// timers that can end a green, why it will end and what follows, and each phase's call and occupied detectors. Hidden
// without such a controller. Two rings (SIGNAL_RINGS §4.2): the timers and the reason once a ring, what follows across
// the barrier, and the phases as two rows of cells in place of the table. Every line has a fixed
// height, so a run moves nothing (D865). It reads the shown state and the document it was started from, and writes nothing.
class SignalStatusPanel final : public QWidget {
public:
    SignalStatusPanel(QWidget* parent, ShellText, std::function<const ProjectDocument&()>);
    void translate();
    // The state on show; an empty one (no scenario) hides the panel.
    void show(const SimState&);
    // The chosen controller's phases as words for the canvas, from the last show().
    std::vector<EditorCanvas::RunPhaseTag> tags() const { return tags_; }
    std::function<void()> chosen; // another controller was picked: show the state again
private:
    struct Timer { QLabel *name{}, *value{}; QProgressBar* bar{}; };
    struct Ring { QWidget* body{}; QLabel *phase{}, *state{}, *why{}; Timer minimum, passage, maximum; };
    void setTimer(Timer&, double value, double limit, const QString& words);
    Ring makeRing(const QString& name);
    // One ring's words and timers; `name` gives a phase its shown name.
    void showRing(Ring&, const SimState&, std::size_t controller, std::size_t ring, const std::function<QString(std::size_t)>& name);
    ShellText text_; std::function<const ProjectDocument&()> document_;
    QLabel* cross_{};
    QComboBox* controllers_{};
    Ring one_, two_[2];
    QTableWidget* phases_{};
    class RingPhaseGrid* grid_{};
    const Scenario* scenario_{};
    std::vector<EditorCanvas::RunPhaseTag> tags_;
};
}
