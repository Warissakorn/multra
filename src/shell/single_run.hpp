#pragma once
#include "../eval/discharge.hpp"
#include "../eval/movement.hpp"
#include "../eval/summary.hpp"
#include "../project/export_marking.hpp"
#include "../project/run.hpp"
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace multra {
// The editor's single run (Run/Pause/Step/Reset, run-until, automation steps), D716: one seed of
// the compiled document, observed every tick exactly as the CLI observes it, with what its Results
// tabs and Export read. No Qt: the window owns the timer, the playback clock and the widgets, and
// calls this to start, advance and read the run (editor_run.cpp).
class SingleRun {
public:
    // Compiles the document, calls `check` on the snapshot (it may throw to refuse), then seeds the
    // run and observes tick 0: createSimulation can already emit events there.
    static SingleRun start(const ProjectDocument&, const std::filesystem::path& data, const StudyAreaSources&,
                           std::uint32_t seed, const std::function<void(const RunSnapshot&)>& check = {});
    std::uint64_t totalTicks() const;
    bool finished() const;
    // One tick, observed; nothing once finished.
    void step();
    // Steps until `targetTick` (capped at the end) or until `more` returns false, asked before
    // each step. Returns the steps taken.
    std::size_t advance(std::uint64_t targetTick, const std::function<bool()>& more = {});
    const RunSnapshot& snapshot() const { return snapshot_; }
    const SimState& state() const { return state_; }
    RunSummary summary() const { return summary_.summary(); }
    MovementReport report() const { return movements_.report(state_); }
    // D144: one row per SafetyClampEvent, read off the published vehicle (blank once it left).
    struct ClampRow { double time{}; std::uint64_t vehicleId{}; std::string typeId, routeId, segmentId; };
    const std::vector<ClampRow>& clamps() const { return clamps_; }
    // D144: queue discharge with the CLI's default spec, per head and lane: every green so far, how
    // many gave an estimate, the means over those, and why the others did not.
    struct DischargeRow {
        std::string head, lane; int greens{}, estimates{};
        std::optional<double> headway, rate, startup;
        std::map<std::string, int> reasons;
    };
    std::optional<std::vector<DischargeRow>> discharge() const; // none when it could not be set up
    const std::string& dischargeError() const { return dischargeError_; } // why, as a locale key
    // The CLI's movement CSV with the run's export marking; throws EDIT_CSV_UNFINISHED before the end.
    std::string csv() const;
private:
    SingleRun(RunSnapshot, SimState, const EvaluationSpec&, ExportMarking);
    void observe(); // every path that advances funnels through here: events hold the latest step only
    RunSnapshot snapshot_;
    ExportMarking marking_;
    SimState state_;
    SummaryAccumulator summary_;
    MovementAccumulator movements_;
    DischargeSpec dischargeSpec_;
    std::optional<DischargeAccumulator> discharge_;
    std::string dischargeError_;
    std::vector<ClampRow> clamps_;
};
}
