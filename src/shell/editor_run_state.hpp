#pragma once
#include "run_identity.hpp"
#include "single_run.hpp"
#include <QElapsedTimer>
#include <QTimer>
#include <optional>

namespace multra {
// The editor's single run (Run/Pause/Step/Reset, src/shell/editor_run.cpp), D517: the window's side
// of it, moved out of EditorWindow as the second step of its split (D505, after D514's BatchSession).
// D716: the run itself -- snapshot, state, its observers and what Results and Export read -- is a
// SingleRun (single_run.hpp, no Qt); this keeps the identity, the playback timer and clock.
struct RunSession {
    RunIdentity identity;
    QTimer timer;
    QElapsedTimer elapsed;
    double credit{};
    std::optional<SingleRun> run; // empty until Run, Step or run-until prepares one
};
}
