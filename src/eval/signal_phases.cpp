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
        // A green lasts at least one tick, so at most one ends in each; without a clearance the next has begun.
        if (last.interval == PhaseInterval::green && now.since != last.since) {
            const double from = static_cast<double>(last.since) * bound_->timeStep;
            inside_[k][last.phase] += inPeriod(from, state.time);
            if (state.time >= warmup_ - slack && (!periodEnd_ || state.time <= *periodEnd_ + slack)) {
                auto& row = rows_[k][last.phase];
                const double length = static_cast<double>(state.tick - last.since) * bound_->timeStep;
                ++row.greens; ++(now.maxedOut ? row.maxOuts : row.gapOuts);
                sum_[k][last.phase] += length;
                row.greenMin = std::min(row.greenMin.value_or(length), length);
                row.greenMax = std::max(row.greenMax.value_or(length), length);
                const auto count = rows_[k].size();
                for (auto p = (last.phase + 1) % count; p != now.next; p = (p + 1) % count) ++rows_[k][p].skipped;
            }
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
                if (last_[k].phase == p && last_[k].interval == PhaseInterval::green)
                    green += inPeriod(static_cast<double>(last_[k].since) * bound_->timeStep, end.time);
                row.greenShare = green / time;
            }
            out.push_back(std::move(row));
        }
    return out;
}
}
