#pragma once
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

// M4.1 (docs/reference/SIGNAL_ACTUATION.md; SIGNAL_RINGS.md for two rings): detectors and actuated controllers
// as the engine runs them, and the controller's state between ticks.
namespace multra {
// A presence detection zone [from, to] in metres along one compiled segment.
struct Detector {
    std::string id, segmentId; double from{}, to{};
    double delay{};    // seconds the zone must stay occupied before it calls a phase; it extends a green at once
    std::string whole; // an authored zone cut into parts: the id of its first, whose clock they share. Empty: its own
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
    // Two rings (docs/reference/SIGNAL_RINGS.md §2): which ring times it, and on which side of the barrier. Both 0 with one ring.
    std::uint8_t ring{}, side{};
    bool dualEntry{};              // shown at a crossing though its ring has no call
    bool simultaneousGapOut{true}; // at the barrier: must be ready when the other ring is, not only once before
    double secondMaxGreen{};       // D870 (SIGNAL_ACTUATION §14): instead of maxGreen at the controller's second-maximum times; 0: none
    bool operator==(const ActuatedPhase&) const = default;
};
// Clock seconds since midnight, [from, to), every day.
struct ClockSpan { double from{}, to{}; bool operator==(const ClockSpan&) const = default; };
// Each ring serves its phases one at a time, in this order, skipping those without a call.
struct ActuatedController {
    std::string id; std::vector<ActuatedPhase> phases;
    std::vector<ClockSpan> secondMaxTimes; double clockStart{}; // D870: when secondMaxGreen holds, and the clock at run time 0
    bool operator==(const ActuatedController&) const = default;
};
// `red`: the ring times nothing. It waits for the other ring's clearance, or its side has no phase to show.
enum class PhaseInterval : std::uint8_t { green, amber, allRed, red };
inline constexpr std::size_t noPhase = SIZE_MAX;
// All times are ticks. `phase` is the one timing `interval` since `since`; `next` follows it (noPhase: none does).
struct RingState {
    std::size_t phase{}, next{};
    PhaseInterval interval{PhaseInterval::green};
    std::uint64_t since{}, lastPresence{};
    std::optional<std::uint64_t> conflictSince;          // the running maximum-green timer
    bool maxedOut{};                                     // how the last green to end did: at its maximum, or gapped out
    bool ready{};                                        // committed to end at the barrier, without simultaneous gap-out
    bool operator==(const RingState&) const = default;
};
struct ActuatedState {
    std::vector<RingState> rings;
    std::vector<char> calls;                             // per phase
    std::vector<std::optional<std::uint64_t>> redSince;  // per phase; empty: red since before the run
    std::uint8_t side{};                                 // of the barrier; while crossing, the one being left
    bool crossing{};
    bool operator==(const ActuatedState&) const = default;
};
// Index rows: the phase a head shows (controller SIZE_MAX: a signal program), and a detector zone in
// route distances.
struct ActuatedHead { std::size_t controller{SIZE_MAX}, phase{}; };
struct RouteDetector { std::size_t detector{}; double from{}, to{}; };
}
