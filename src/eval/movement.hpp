#pragma once
#include "summary.hpp"
#include "sections.hpp"
#include "los.hpp"
#include "lots.hpp"
#include "nodes.hpp"
#include "signal_phases.hpp"
#include <map>

namespace multra {
// Movement evaluation for one run (M2.5). Fed only by SimState snapshots and their events, so the
// engine does not know it exists. NOT HCM control delay, NOT LOS, not validated (rule 4).
struct QueueDefinition {
    // Vissim's queue-counter conditions, in SI units: a vehicle joins the queue below
    // beginSpeed, leaves it above endSpeed, and a clear gap over maxGap ends the queue.
    double beginSpeed{}, endSpeed{}, maxGap{};
};
// One approach (M3.2.6b): the lines its queue is measured from, each metres along one runtime
// segment -- a head's stop line, a waiting line or a point the author placed; one per lane. The
// counter reports the longest queue behind any of them. Where a line came from does not matter
// here, so a head-derived counter and an authored one are the same measurement.
struct QueueCounter { std::string name; std::vector<CounterLine> lines; };
struct EvaluationSpec {
    std::vector<std::string> movementNames;
    std::map<std::string, std::size_t> movementOfRoute; // runtime route id -> movement
    std::vector<QueueCounter> counters;
    QueueDefinition queue;
    // M5.3 (D132): rows count trips that END in [warmup, end] and queues average its ticks; no end
    // is the end of the run. Run totals in the report stay whole-run.
    double warmup{}; std::optional<double> end;
    // M5.9 (D146): with a cool-down the window selects trips by release (scheduledTime) instead of by
    // end, and only window vehicles left at the report are unfinished. `end` must then be set: the
    // run lasts longer than the window. Absent keeps every D132 rule.
    std::optional<double> cooldown;
    std::vector<SectionSpec> sections; // M5.4 (D133), in authored order
    std::optional<LosPack> los; // M5.5 (D134): read only when a section has a control type
    std::vector<LotSpec> lots; // M8.5 (D160): one row per lot; each gate also has a counter above
    // S0.3 (D264): measured as sections and counters after the authored ones; reported only as nodes.
    std::vector<NodeSpec> nodes;
    std::vector<SignalPhaseSpec> signalPhases; // M4.1 A4 (D856): one per actuated controller of the run
};
struct MovementRow {
    std::string name; std::uint64_t vehicles{};
    std::optional<double> meanDelay, meanTravelTime;
    std::uint64_t unfinished{}; // M5.3: active or pending on this movement when the report is taken
                                // (M5.9: with a cool-down, only those released in the window)
    // D581: vehicles counted on this movement that gave up its turn (MissedExitEvent in the period);
    // only when a behaviour carries missedExitAfter. Their trips count on the movement they arrive on.
    std::optional<std::uint64_t> diverted;
    bool operator==(const MovementRow&) const = default;
};
struct QueueRow {
    std::string name; double meanLength{}, maxLength{};
    bool operator==(const QueueRow&) const = default;
};
struct MovementReport {
    std::vector<MovementRow> movements;
    std::vector<QueueRow> queues;
    std::uint64_t completed{}, safetyClamps{}, unassigned{};
    std::optional<double> meanDelay;
    std::size_t pending{}, active{};
    double time{};
    std::uint64_t laneChanges{}; // M3.2.8b
    std::optional<std::uint64_t> redRunning; // B-9 (D238): only when a behaviour carries the keys
    std::optional<std::uint64_t> diverted;   // D581: whole run, only when a behaviour carries missedExitAfter
    std::optional<std::uint64_t> removed;    // D613: whole run, only when a behaviour carries diffusionTime
    double warmup{}, evaluationEnd{}; // M5.3: the period the rows and queues describe
    std::optional<double> cooldown; // M5.9: the spec's, so output can say how the window was read
    std::vector<SectionRow> sections; // M5.4: one per authored section; empty without any
    std::optional<LosPack> los; // M5.5: the spec's pack, so output can letter the rows
    std::vector<LotRow> lots; // M8.5: one per spec lot; empty without any
    std::size_t parked{};     // M8.5: in a lot, not yet released (released ones are pending)
    std::vector<NodeRow> nodes; // S0.3: one per Node; empty without any
    RandomStreams randomStreams{}; // INPUT_STREAMS §5 (IS8): the run's mapping, so output can state it
    std::vector<SignalPhaseRow> signalPhases; // M4.1 A4 (D856): one per phase; empty without an actuated controller
    bool operator==(const MovementReport&) const = default;
};
// Delay a completed trip contributes: the same term as the run summary, so movements add up.
double tripDelay(const ArrivedEvent& arrived);
// The queue behind one stop line: `upstream` is each vehicle's front distance before the line
// (negative = past it), sorted or not. Returns the length in metres to the last queued rear.
struct QueuedVehicle { double upstream{}, length{}; bool queued{}; };
double queueLength(std::vector<QueuedVehicle> vehicles, double maxGap);

class MovementAccumulator {
public:
    explicit MovementAccumulator(EvaluationSpec spec);
    // Once per state: after createSimulation and after every stepSimulation. Skipping one loses
    // that step's arrivals, as with SummaryAccumulator.
    void observe(const SimState& state);
    MovementReport report(const SimState& end) const;
private:
    void bind(const SimState& state);
    EvaluationSpec spec_;
    SummaryAccumulator summary_;
    const Scenario* bound_{};
    std::vector<std::size_t> movementOfSlot_;  // parallel to Scenario::routes; npos = none
    // Each counter line with its route distance on every route slot (NaN: the route misses it),
    // and the slots that do cross it, ascending.
    struct BoundLine { std::size_t counter{}; LinePlaces places; std::vector<std::size_t> routes; };
    std::vector<BoundLine> lines_;
    std::vector<std::uint64_t> count_, diverted_;
    std::vector<double> delay_, travel_;
    std::uint64_t unassigned_{}, observed_{};
    std::vector<double> queueSum_, queueMax_;
    // Last observed queue state, sorted by vehicle id: a vector, not a map, because it is rebuilt
    // every tick and a node per vehicle was most of observe()'s cost.
    std::vector<std::pair<std::uint64_t, bool>> queued_;
    // One line's candidates, reused across lines and ticks so observe() allocates nothing here.
    std::vector<QueuedVehicle> behind_;
    // The fleet's indices by route slot (a counting sort, fleet order within a slot) and one
    // line's gathered indices, reused across ticks for the same reason.
    std::vector<std::uint32_t> routeStart_, routeFill_, routeItems_, picked_;
    SectionAccumulator sections_;
    LotAccumulator lots_;
    SignalPhaseAccumulator signalPhases_;
};
}
