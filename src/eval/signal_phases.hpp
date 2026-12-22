#pragma once
#include "../core/types.hpp"
#include <optional>

namespace multra {
// M4.1 A4 (docs/reference/SIGNAL_ACTUATION.md §12): what each phase of an actuated controller did in one run,
// from SimState snapshots alone. A green belongs to the period [warmup, end] in which it ENDS, at its whole
// length; one still running at the report is in no count, only in the green share. NOT validated.
struct SignalPhaseSpec {
    std::string controllerId, name; std::vector<std::string> phases; // names, in the controller's order
    bool operator==(const SignalPhaseSpec&) const = default;
};
struct SignalPhaseRow {
    std::string controller, phase;
    std::uint64_t greens{}, gapOuts{}, maxOuts{}; // greens = gapOuts + maxOuts
    std::uint64_t skipped{};                      // passed over, without a call, when an earlier green ended
    std::optional<double> greenMean, greenMin, greenMax; // seconds; none without a finished green
    std::optional<double> greenShare; // of the period's time so far, running green included; none before it
    bool operator==(const SignalPhaseRow&) const = default;
};
class SignalPhaseAccumulator {
public:
    SignalPhaseAccumulator(std::vector<SignalPhaseSpec> controllers, double warmup, std::optional<double> end);
    // Once per state, as MovementAccumulator: a skipped one can lose a green.
    void observe(const SimState& state);
    std::vector<SignalPhaseRow> report(const SimState& end) const; // controllers, then phases, in spec order
private:
    double inPeriod(double from, double to) const; // seconds of [from, to] inside the period
    std::vector<SignalPhaseSpec> specs_;
    double warmup_{}; std::optional<double> periodEnd_;
    const Scenario* bound_{};
    std::vector<std::size_t> slot_; // spec -> scenario.actuatedControllers position (npos: not in the run)
    std::vector<ActuatedState> last_; // per spec
    std::vector<std::vector<SignalPhaseRow>> rows_;
    std::vector<std::vector<double>> sum_, inside_; // green seconds: of counted greens, and inside the period
};
}
