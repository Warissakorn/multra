#pragma once
#include "../eval/movement.hpp"
#include <functional>
#include <stdexcept>

namespace multra {
// Multi-seed batches (M5.2). Independent seeds of one compiled scenario, each observed exactly as a
// single run, then aggregated in seed order so the result never depends on the order requested or
// on which thread ran what. NOT HCM control delay, NOT LOS, not validated (rule 4).
struct SeedRun {
    std::uint32_t seed{};
    MovementReport report;
    std::uint64_t generated{}; // identities, including initial parked vehicles; BATCH §1
    // More than maxPendingShare of generated still waiting at a source at the end: demand the
    // network did not take. Flagged, and kept in every mean (owner's choice, D131).
    bool overloaded{};
    bool operator==(const SeedRun&) const = default;
};
// One seed: createSimulation, observe, then step and observe until totalTicks -- the CLI's loop.
struct RunCancelled : std::runtime_error { RunCancelled() : std::runtime_error("Run cancelled") {} };
// Optional predicate is polled before setup, every 32 ticks and before reporting.
SeedRun runSeed(const Scenario&, const EvaluationSpec&, std::uint32_t seed, double maxPendingShare = 0.05,
                const std::function<bool()>& cancelled = {});
// Seeds in the order given. `progress` is called after each seed with the number done; returning
// false cancels, and a cancelled batch returns nothing rather than a partial result. Duplicate
// seeds throw: a repeated seed is the same run counted twice.
std::vector<SeedRun> runSeeds(const Scenario&, const EvaluationSpec&, const std::vector<std::uint32_t>& seeds,
                              const std::function<bool(std::size_t done)>& progress = {},
                              const std::function<bool()>& cancelled = {});

// One quantity across seeds: n values, their mean, sample SD (n - 1) and the half-width of the
// two-sided 95 % confidence interval of the mean, t(0.975, n - 1) * sd / sqrt(n). A seed without a
// value (no vehicle on the movement) is not in n. sd and halfWidth95 need n >= 2.
struct Estimate {
    std::size_t n{};
    std::optional<double> mean, sd, halfWidth95;
    // D526: every seed's value in the batch's seed order (empty: none), so a comparison can pair
    // them (BATCH §7). Not written to any output.
    std::vector<std::optional<double>> perSeed{};
    bool operator==(const Estimate&) const = default;
};
struct BatchMovementRow {
    std::string name; Estimate vehicles, meanDelay, meanTravelTime, unfinished;
    bool operator==(const BatchMovementRow&) const = default;
};
// M5.4: a movement row's four estimates; M5.5: the control type and approach the runs carry.
struct BatchSectionRow : BatchMovementRow {
    std::optional<std::string> controlType; std::string approach;
    bool operator==(const BatchSectionRow&) const = default;
};
struct BatchQueueRow {
    std::string name; Estimate meanLength, maxLength;
    bool operator==(const BatchQueueRow&) const = default;
};
// M8.5 (D160): a lot row's figures across seeds.
struct BatchLotRow {
    std::string name;
    Estimate occupancyEnd, occupancyMean, occupancyPeak, admitted, departed, gateWaitMean, gateWaitMax,
        waitedOverTick, endParked, endAtGate, endInExitQueue;
    bool operator==(const BatchLotRow&) const = default;
};
// S0.3 (D264): a Node's rows across seeds. A leg's or Node's delay is each seed's vehicle-weighted
// mean, then estimated over the seeds like any other row.
struct BatchNodeLegRow {
    std::string name; Estimate vehicles, delay, unfinished, queueMean, queueMax;
    bool operator==(const BatchNodeLegRow&) const = default;
};
struct BatchNodeRow {
    std::string name; std::optional<std::string> controlType; Estimate vehicles, delay, unfinished;
    std::vector<BatchNodeLegRow> legs; std::vector<BatchMovementRow> turns;
    std::vector<NodeConflictRow> conflicts; std::vector<std::string> issues;
    bool operator==(const BatchNodeRow&) const = default;
};
// M4.1 A4 (D856): an actuated phase's figures across seeds; greenMean is over the seeds' own means.
struct BatchSignalPhaseRow {
    std::string controller, phase;
    Estimate greens, greenMean, greenMin, greenMax, gapOuts, maxOuts, skipped, greenShare;
    bool operator==(const BatchSignalPhaseRow&) const = default;
};
struct BatchReport {
    std::vector<std::uint32_t> seeds, overloadedSeeds; // ascending
    std::vector<BatchMovementRow> movements;
    std::vector<BatchQueueRow> queues;
    std::vector<BatchSectionRow> sections; // M5.4
    std::optional<LosPack> los; // M5.5: the runs' pack
    Estimate meanDelay, completed, pending, safetyClamps;
    std::vector<BatchLotRow> lots; // M8.5; last, so existing brace-initialisations keep meaning
    std::optional<Estimate> redRunning; // B-9 (D238): only when the runs carry the keys
    std::optional<Estimate> diverted;   // D581: only when the runs carry missedExitAfter
    std::optional<Estimate> removed;    // D613: only when the runs carry diffusionTime
    std::vector<BatchNodeRow> nodes; // S0.3: one per Node; empty without any
    RandomStreams randomStreams{}; // INPUT_STREAMS §5 (IS8): every run's mapping
    std::vector<BatchSignalPhaseRow> signalPhases; // M4.1 A4; empty without an actuated controller
    bool operator==(const BatchReport&) const = default;
};
// Sorts by seed first, so any permutation of the same runs gives the same report, bit for bit.
// Throws on no runs, a duplicate seed, runs whose movement, approach or section rows differ, or
// runs under different random-stream mappings (IS8).
BatchReport aggregate(std::vector<SeedRun> runs);
// One quantity over seeds in seed order (an empty value is a seed without one): the Estimate above.
Estimate estimate(const std::vector<std::optional<double>>& values);
// Two-sided 95 % Student t quantile. Tabulated for df 1-30, 40, 60 and 120; between rows the
// lower df is used, which widens the interval rather than narrowing it.
double tQuantile975(std::size_t degreesOfFreedom);
// M5.3: movements whose mean unfinished trips exceed `share` of mean (completed + unfinished) --
// completed-trip delay reads low there, because the stuck vehicles never arrive.
std::vector<std::string> movementsWithUnfinished(const BatchReport&, double share = 0.05);
}
