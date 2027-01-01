#pragma once
#include "line_passage.hpp"
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace multra {
// A place on one runtime segment, metres along it: a queue counter's line, or one lane of a
// travel-time section's line.
// M5.4 (D133, docs/reference/TRAVEL_TIME_SECTIONS.md): one section, its lines as the places on
// every lane they cross. NOT HCM control delay, NOT LOS, not validated (rule 4).
struct SectionSpec {
    std::string name; std::vector<CounterLine> start, end;
    // M5.5 (D134): carried to the row for LOS -- the pack's control type and the approach (start
    // Link) the section is grouped under. Neither changes what is measured.
    std::optional<std::string> controlType; std::string approach;
};
struct SectionRow {
    std::string name; std::uint64_t vehicles{};
    std::optional<double> meanTravelTime, meanDelay;
    std::uint64_t unfinished{};
    std::optional<std::string> controlType; std::string approach; // M5.5, from the spec
    bool operator==(const SectionRow&) const = default;
};
// Section crossings from SimState snapshots alone; MovementAccumulator owns one and calls it once
// per observed state, after it has applied that state's events.
class SectionAccumulator {
public:
    // A trip counts when its end crossing lies in [warmup, end] (no end: the end of the run). With
    // `byRelease` (M5.9 cool-down, D146) it counts when its vehicle was released in [warmup, end],
    // whenever the end crossing falls, and only such vehicles are unfinished; `end` must be set.
    SectionAccumulator(std::vector<SectionSpec> sections, double warmup, std::optional<double> end, bool byRelease = false);
    void observe(const SimState& state);
    std::vector<SectionRow> report() const;
private:
    struct Track {
        std::uint64_t id{}; std::uint32_t route{}; double distance{}, speed{}, time{}, desiredSpeed{};
        std::vector<double> open; // per section: the start crossing time, NaN when no trip is open
        double scheduledTime{}; // M5.9: when the vehicle's input released it
        double travelled{};
        std::vector<double> openedAtDistance;
        std::uint32_t type{};
        // B-6 (SPEED_DECISIONS §4, D223): free-flow seconds at `travelled`, at the speed in force.
        double freeFlowAt{}; std::vector<double> openedAtFreeFlow;
    };
    void bind(const SimState& state);
    void close(std::size_t k, Track& track, double time, double travelled, double freeFlowAt);
    bool inPeriod(double time) const;
    std::vector<SectionSpec> sections_;
    double warmup_{}; std::optional<double> periodEnd_; bool byRelease_{};
    const Scenario* bound_{};
    bool piecewise_{}; // the bound scenario has speed decisions
    // Per section: where each route meets its lines, once per pass (D846).
    std::vector<LinePlaces> start_, finish_;
    // Per route slot: the sections, ascending, with a start or end line on it. A section with
    // neither cannot open or close for a vehicle on that route, so observe() skips it (D279).
    std::vector<std::vector<std::size_t>> sectionsOfRoute_;
    std::vector<std::vector<double>> placesOfRoute_; // per route slot: every line of its sections, ascending
    std::map<std::string, std::size_t> slotOfRoute_; // Scenario::routes by id (D882)
    std::vector<double> routeLength_;
    std::vector<Track> tracks_; // sorted by vehicle id
    std::vector<Track> added_;  // one tick's new tracks, reused across ticks
    std::vector<char> seen_;    // per track: its vehicle is in the observed fleet
    std::vector<std::uint64_t> count_;
    std::vector<double> travel_, delay_;
};
}
