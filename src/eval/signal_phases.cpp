#include "signal_phases.hpp"
#include <algorithm>
#include <limits>

namespace multra {
namespace {
constexpr auto npos = std::numeric_limits<std::size_t>::max();
constexpr double slack = 1e-9;
}
SignalPhaseAccumulator::SignalPhaseAccumulator(std::vector<SignalPhaseSpec> controllers, double warmup, std::optional<double> end)
    : specs_(std::move(controllers)), warmup_(warmup), periodEnd_(end), slot_(specs_.size(), npos), last_(specs_.size()) {
    for (const auto& spec : specs_) {
        auto& rows = rows_.emplace_back();
        for (const auto& phase : spec.phases) rows.push_back({spec.name, phase});
        sum_.emplace_back(spec.phases.size()); inside_.emplace_back(spec.phases.size());
    }
}
double SignalPhaseAccumulator::inPeriod(double from, double to) const {
    return std::max(0.0, std::min(to, periodEnd_.value_or(to)) - std::max(from, warmup_));
}
void SignalPhaseAccumulator::observe(const SimState& state) {
    if (specs_.empty() || !state.scenario) return;
    if (bound_ != state.scenario.get()) {
        bound_ = state.scenario.get();
        const auto& controllers = bound_->actuatedControllers;
        for (std::size_t k = 0; k < specs_.size(); ++k) {
            slot_[k] = npos;
            for (std::size_t i = 0; i < controllers.size() && i < state.actuated.size(); ++i)
                if (controllers[i].id == specs_[k].controllerId && controllers[i].phases.size() == specs_[k].phases.size()) slot_[k] = i;
            if (slot_[k] != npos) last_[k] = state.actuated[slot_[k]];
        }
        return;
    }
    for (std::size_t k = 0; k < specs_.size(); ++k) {
        if (slot_[k] == npos) continue;
        const auto& now = state.actuated[slot_[k]];
        auto& last = last_[k];
        const auto& phases = bound_->actuatedControllers[slot_[k]].phases;
        const bool crosses = !last.crossing && (now.crossing || now.side != last.side); // without a clearance, already across
        // A green lasts at least one tick, so a ring ends at most one in each; without a clearance the next has begun.
        for (std::size_t r = 0; r < last.rings.size(); ++r) {
            const auto& was = last.rings[r]; const auto& is = now.rings[r];
            if (was.interval != PhaseInterval::green || is.since == was.since) continue;
            inside_[k][was.phase] += inPeriod(static_cast<double>(was.since) * bound_->timeStep, state.time);
            if (state.time < warmup_ - slack || (periodEnd_ && state.time > *periodEnd_ + slack)) continue;
            auto& row = rows_[k][was.phase];
            const double length = static_cast<double>(state.tick - was.since) * bound_->timeStep;
            ++row.greens; ++(is.maxedOut ? row.maxOuts : row.gapOuts);
            sum_[k][was.phase] += length;
            row.greenMin = std::min(row.greenMin.value_or(length), length);
            row.greenMax = std::max(row.greenMax.value_or(length), length);
            // One ring passes over what is listed between, round the list.
            const auto count = rows_[k].size();
            if (last.rings.size() == 1 && !crosses)
                for (auto p = (was.phase + 1) % count; p != is.next; p = (p + 1) % count) ++rows_[k][p].skipped;
            else if (!crosses)
                for (auto p = was.phase + 1; p < is.next; ++p) if (phases[p].ring == r && phases[p].side == last.side) ++rows_[k][p].skipped;
        }
        // SIGNAL_RINGS §4: at the barrier a ring passes what it had left on its side, and on the other what is listed
        // before the phase it enters -- all of it when it enters none.
        if (crosses && state.time >= warmup_ - slack && (!periodEnd_ || state.time <= *periodEnd_ + slack))
            for (std::size_t p = 0; p < phases.size(); ++p) {
                const auto& was = last.rings[phases[p].ring]; const auto entered = now.rings[phases[p].ring].next;
                if (phases[p].side == last.side ? was.phase != noPhase && p > was.phase : p < entered) ++rows_[k][p].skipped;
            }
        last = now;
    }
}
std::vector<SignalPhaseRow> SignalPhaseAccumulator::report(const SimState& end) const {
    std::vector<SignalPhaseRow> out;
    const double time = inPeriod(0, end.time);
    for (std::size_t k = 0; k < rows_.size(); ++k)
        for (std::size_t p = 0; p < rows_[k].size(); ++p) {
            auto row = rows_[k][p];
            if (row.greens) row.greenMean = sum_[k][p] / static_cast<double>(row.greens);
            if (time > slack && slot_[k] != npos) {
                double green = inside_[k][p];
                for (const auto& ring : last_[k].rings) if (ring.phase == p && ring.interval == PhaseInterval::green)
                    green += inPeriod(static_cast<double>(ring.since) * bound_->timeStep, end.time);
                row.greenShare = green / time;
            }
            out.push_back(std::move(row));
        }
    return out;
}
}
