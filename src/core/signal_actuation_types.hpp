#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// M4.1 slice 1 (docs/reference/SIGNAL_ACTUATION.md): detectors and single-ring actuated controllers as
// the engine runs them, and the controller's state between ticks.
namespace multra {
// A presence detection zone [from, to] in metres along one compiled segment.
struct Detector {
    std::string id, segmentId; double from{}, to{};
    bool operator==(const Detector&) const = default;
};
// HCM 7 Ch. 19 "Phase Recall": a call placed for the phase whenever it is not green.
enum class PhaseRecall : std::uint8_t { none, minimum, maximum };
// One phase, shown by every signal head whose programId is `id`. Seconds, on the time grid.
struct ActuatedPhase {
    std::string id;
    double minGreen{}, maxGreen{}, passage{}, amber{}, allRed{};
    PhaseRecall recall{PhaseRecall::none};
    std::vector<std::string> detectorIds;
    bool lockCalls{true}; // a call made while not green is kept until the phase is served
    bool operator==(const ActuatedPhase&) const = default;
};
// Phases are served one at a time, in this order, skipping those without a call.
struct ActuatedController {
    std::string id; std::vector<ActuatedPhase> phases;
    bool operator==(const ActuatedController&) const = default;
};
enum class PhaseInterval : std::uint8_t { green, amber, allRed };
// All times are ticks. `phase` is the one timing `interval` since `since`; `next` follows it.
struct ActuatedState {
    std::size_t phase{}, next{};
    PhaseInterval interval{PhaseInterval::green};
    std::uint64_t since{}, lastPresence{};
    std::optional<std::uint64_t> conflictSince;          // the running maximum-green timer
    std::vector<char> calls;                             // per phase
    std::vector<std::optional<std::uint64_t>> redSince;  // per phase; empty: red since before the run
    bool maxedOut{};                                     // how the last green to end did: at its maximum, or gapped out
    bool operator==(const ActuatedState&) const = default;
};
// Index rows: the phase a head shows (controller SIZE_MAX: a signal program), and a detector zone in
// route distances.
struct ActuatedHead { std::size_t controller{SIZE_MAX}, phase{}; };
struct RouteDetector { std::size_t detector{}; double from{}, to{}; };
}
