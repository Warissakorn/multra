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
class QLabel;
class QProgressBar;
class QTableWidget;
namespace multra {
// M4.1 A3 (SIGNAL_ACTUATION §11.3): what one actuated controller of the current run is doing -- its phase, the three
// timers that can end a green, why it will end and what follows, and each phase's call and occupied detectors. Hidden
// without such a controller. It reads the shown state and the document it was started from, and writes nothing.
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
    void setTimer(Timer&, double value, double limit, const QString& words);
    ShellText text_; std::function<const ProjectDocument&()> document_;
    QLabel *title_{}, *phase_{}, *why_{};
    QComboBox* controllers_{};
    Timer minimum_, passage_, maximum_;
    QTableWidget* phases_{};
    const Scenario* scenario_{};
    std::vector<EditorCanvas::RunPhaseTag> tags_;
};
}
