#include "single_run.hpp"
#include "../core/routes.hpp"
#include "../core/simulation.hpp"
#include "../project/evaluation.hpp"
#include <algorithm>
#include <stdexcept>
#include <variant>

namespace multra {
SingleRun SingleRun::start(const ProjectDocument& document, const std::filesystem::path& data, const StudyAreaSources& sources,
                           std::uint32_t seed, const std::function<void(const RunSnapshot&)>& check) {
    auto snapshot = compileDocument(document, data, nullptr, &sources);
    if (check) check(snapshot);
    auto marking = exportMarking(document, snapshot.studyArea); // S5.5b
    auto state = createSimulation(snapshot.scenario, seed);
    const auto evaluation = evaluationSpec(document, snapshot, data);
    return SingleRun(std::move(snapshot), std::move(state), evaluation, std::move(marking));
}
SingleRun::SingleRun(RunSnapshot snapshot, SimState state, const EvaluationSpec& evaluation, ExportMarking marking)
    : snapshot_(std::move(snapshot)), marking_(std::move(marking)), state_(std::move(state)),
      movements_(evaluation) {
    // The CLI's --discharge defaults: the whole run, no warmup, ranks 3-5 steady and 1-2 startup.
    try {
        dischargeSpec_.windowEnd = snapshot_.scenario.duration; validateDischargeSpec(dischargeSpec_);
        discharge_.emplace(dischargeSpec_, evaluation.queue);
    } catch (const std::exception& e) { discharge_.reset(); dischargeError_ = e.what(); }
    observe();
}
std::uint64_t SingleRun::totalTicks() const { return multra::totalTicks(snapshot_.scenario); }
bool SingleRun::finished() const { return state_.tick >= totalTicks(); }
void SingleRun::step() {
    if (finished()) return;
    state_ = stepSimulation(std::move(state_)); observe();
}
std::size_t SingleRun::advance(std::uint64_t targetTick, const std::function<bool()>& more) {
    std::size_t steps = 0;
    while (!finished() && state_.tick < targetTick && (!more || more())) { step(); ++steps; }
    return steps;
}
void SingleRun::observe() {
    for (const auto& event : state_.events) {
        summary_.add(event);
        if (const auto* clamp = std::get_if<SafetyClampEvent>(&event)) {
            ClampRow row{clamp->time, clamp->vehicleId, {}, {}, {}};
            const auto& vehicles = state_.vehicles; // sorted by id
            const auto v = std::lower_bound(vehicles.begin(), vehicles.end(), clamp->vehicleId,
                                            [](const auto& x, std::uint64_t id) { return x.id < id; });
            if (v != vehicles.end() && v->id == clamp->vehicleId) {
                const auto& scenario = *state_.scenario;
                row.typeId = scenario.vehicleTypes[v->typeIndex].id; row.routeId = scenario.routes[v->routeIndex].id;
                row.segmentId = locateVehicle(scenario, *v, *state_.index).segmentId;
            }
            clamps_.push_back(std::move(row));
        }
    }
    movements_.observe(state_);
    if (discharge_) discharge_->observe(state_);
}
std::optional<std::vector<SingleRun::DischargeRow>> SingleRun::discharge() const {
    if (!discharge_) return std::nullopt;
    struct Sum { DischargeRow row; double headway{}, rate{}, startup{}; int startups{}; };
    std::vector<Sum> sums;
    for (const auto& cycle : discharge_->report()) {
        auto at = std::find_if(sums.begin(), sums.end(), [&](const Sum& s) { return s.row.head == cycle.headId && s.row.lane == cycle.laneId; });
        if (at == sums.end()) { sums.push_back({{cycle.headId, cycle.laneId}}); at = sums.end() - 1; }
        const auto e = estimateDischarge(cycle, dischargeSpec_); ++at->row.greens;
        if (e.meanHeadway) { ++at->row.estimates; at->headway += *e.meanHeadway; at->rate += e.dischargeVehiclesPerHour.value_or(0); }
        else ++at->row.reasons[e.reason.empty() ? "unavailable" : e.reason];
        if (e.startupLostTime) { ++at->startups; at->startup += *e.startupLostTime; }
    }
    std::vector<DischargeRow> rows;
    const auto mean = [](double sum, int n) { return n ? std::optional(sum / n) : std::nullopt; };
    for (auto& s : sums) {
        s.row.headway = mean(s.headway, s.row.estimates); s.row.rate = mean(s.rate, s.row.estimates);
        s.row.startup = mean(s.startup, s.startups); rows.push_back(std::move(s.row));
    }
    return rows;
}
std::string SingleRun::csv() const {
    if (!finished()) throw std::runtime_error("EDIT_CSV_UNFINISHED");
    return markedCsv(movementCsv(report()), marking_, snapshot_.studyArea);
}
}
