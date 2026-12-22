#include "signal_actuation.hpp"
#include "red_running.hpp"
#include "simulation.hpp"
#include "text.hpp"
#include "validate.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <map>
#include <set>

namespace multra {
namespace {
std::uint64_t ticksOf(double seconds, double timeStep) { return static_cast<std::uint64_t>(std::llround(seconds / timeStep)); }
bool called(const ActuatedController& c, const ActuatedState& s, std::size_t phase) {
    return s.calls[phase] || c.phases[phase].recall != PhaseRecall::none;
}
void occupy(const std::vector<RouteDetector>& zones, double front, double rear, std::vector<char>& occupied) {
    for (const auto& zone : zones)
        if (front > zone.from + 1e-9 && rear < zone.to - 1e-9) occupied[zone.detector] = 1;
}
}
std::size_t nextCalled(const ActuatedController& c, const ActuatedState& s) {
    for (std::size_t step = 1; step < c.phases.size(); ++step) {
        const auto p = (s.phase + step) % c.phases.size();
        if (called(c, s, p)) return p;
    }
    return s.phase;
}
std::vector<ValidationIssue> actuationIssues(const Scenario& s) {
    std::vector<ValidationIssue> issues;
    const auto add = [&](const char* code, std::string path) { issues.push_back({code, std::move(path)}); };
    std::map<std::string, const Segment*> segments;
    for (const auto& segment : s.segments) segments.emplace(segment.id, &segment);
    std::set<std::string> detectors, controllers, phases;
    for (const auto& program : s.signalPrograms) phases.insert(program.id); // a head names either: one namespace
    for (std::size_t i = 0; i < s.detectors.size(); ++i) {
        const auto& d = s.detectors[i];
        const auto p = "detectors[" + std::to_string(i) + "]";
        if (isBlank(d.id)) add("INVALID_ID", p + ".id");
        else if (!detectors.insert(d.id).second) add("DUPLICATE_ID", p + ".id");
        const auto segment = segments.find(d.segmentId);
        if (segment == segments.end()) { add("UNKNOWN_SEGMENT", p + ".segmentId"); continue; }
        if (!std::isfinite(d.from) || !std::isfinite(d.to) || d.from < 0 || d.to <= d.from || d.to > segment->second->length)
            add("INVALID_POSITION", p);
    }
    for (std::size_t i = 0; i < s.actuatedControllers.size(); ++i) {
        const auto& c = s.actuatedControllers[i];
        const auto p = "actuatedControllers[" + std::to_string(i) + "]";
        if (isBlank(c.id)) add("INVALID_ID", p + ".id");
        else if (!controllers.insert(c.id).second) add("DUPLICATE_ID", p + ".id");
        if (c.phases.empty()) add("EMPTY_SIGNAL_CONTROLLER", p + ".phases");
        for (std::size_t j = 0; j < c.phases.size(); ++j) {
            const auto& phase = c.phases[j];
            const auto q = p + ".phases[" + std::to_string(j) + "]";
            if (isBlank(phase.id)) add("INVALID_ID", q + ".id");
            else if (!phases.insert(phase.id).second) add("DUPLICATE_ID", q + ".id");
            const auto seconds = [&](double value, double least, const char* key) {
                if (!std::isfinite(value) || value < least || !onTimeGrid(value, s.timeStep)) add("INVALID_SIGNAL_TIMING", q + key);
            };
            seconds(phase.minGreen, s.timeStep, ".minGreen"); seconds(phase.maxGreen, phase.minGreen, ".maxGreen");
            seconds(phase.passage, 0, ".passage"); seconds(phase.amber, 0, ".amber"); seconds(phase.allRed, 0, ".allRed");
            std::set<std::string> own;
            for (const auto& id : phase.detectorIds) {
                if (!detectors.contains(id)) add("UNKNOWN_DETECTOR", q + ".detectorIds");
                if (!own.insert(id).second) add("DUPLICATE_ID", q + ".detectorIds");
            }
            // Nothing could ever call it, so its traffic would wait for the whole run.
            if (phase.detectorIds.empty() && phase.recall == PhaseRecall::none) add("UNCALLED_SIGNAL_PHASE", q);
        }
    }
    return issues;
}
void indexActuation(const Scenario& s, ScenarioIndex& index) {
    if (s.actuatedControllers.empty()) return;
    index.actuatedOfHead.resize(s.signalHeads.size());
    for (std::size_t h = 0; h < s.signalHeads.size(); ++h)
        for (std::size_t c = 0; c < s.actuatedControllers.size(); ++c)
            for (std::size_t p = 0; p < s.actuatedControllers[c].phases.size(); ++p)
                if (s.actuatedControllers[c].phases[p].id == s.signalHeads[h].programId) index.actuatedOfHead[h] = {c, p};
    index.routeDetectors.resize(s.routes.size());
    // Once per pass over the segment, as a head is, and behind a joined route's start for its rear.
    for (std::size_t r = 0; r < s.routes.size(); ++r)
        for (const auto* parts : {&index.parts[r], index.feedersOfRoute.empty() ? nullptr : &index.feedersOfRoute[r]})
            if (parts) for (const auto& part : *parts)
                for (std::size_t d = 0; d < s.detectors.size(); ++d)
                    if (s.detectors[d].segmentId == part.segmentId)
                        index.routeDetectors[r].push_back({d, part.start + s.detectors[d].from, part.start + s.detectors[d].to});
}
ActuatedState startActuated(const ActuatedController& c) {
    ActuatedState s;
    s.calls.resize(c.phases.size());
    s.redSince.resize(c.phases.size());
    if (!c.phases.empty() && nextCalled(c, s) != s.phase) s.conflictSince = 0; // a recall calls from the start
    return s;
}
void advanceActuated(const ActuatedController& c, double timeStep, const std::vector<char>& present,
                     std::uint64_t tick, ActuatedState& s) {
    const auto ticks = [&](double seconds) { return ticksOf(seconds, timeStep); };
    for (std::size_t p = 0; p < c.phases.size(); ++p) {
        if (p == s.phase && s.interval == PhaseInterval::green) { if (present[p]) s.lastPresence = tick; }
        else s.calls[p] = present[p] || (c.phases[p].lockCalls && s.calls[p]);
    }
    // An interval of 0 s passes within the tick; a green lasts at least one, so this ends.
    for (;;) {
        const auto& phase = c.phases[s.phase];
        const auto elapsed = tick - s.since;
        if (s.interval == PhaseInterval::green) {
            const auto next = nextCalled(c, s);
            if (next == s.phase) { s.conflictSince.reset(); return; } // rests in green
            if (!s.conflictSince) s.conflictSince = tick;
            if (elapsed < ticks(phase.minGreen)) return;
            const bool gapOut = phase.recall != PhaseRecall::maximum && tick - s.lastPresence >= ticks(phase.passage);
            if (!gapOut && tick - *s.conflictSince < ticks(phase.maxGreen)) return;
            // Maxed out with vehicles still extending it: they keep their call for the next cycle.
            if (!gapOut && phase.lockCalls && phase.recall != PhaseRecall::maximum) s.calls[s.phase] = 1;
            s.next = next;
            s.maxedOut = !gapOut;
            s.interval = PhaseInterval::amber;
        } else if (s.interval == PhaseInterval::amber) {
            if (elapsed < ticks(phase.amber)) return;
            s.redSince[s.phase] = tick;
            s.interval = PhaseInterval::allRed;
        } else {
            if (elapsed < ticks(phase.allRed)) return;
            s.phase = s.next;
            s.calls[s.phase] = 0;
            s.lastPresence = tick;
            s.conflictSince.reset();
            s.interval = PhaseInterval::green;
        }
        s.since = tick;
    }
}
std::vector<char> occupiedDetectors(const SimState& state) {
    if (!state.scenario || !state.index || state.index->routeDetectors.empty()) return {};
    std::vector<char> occupied(state.scenario->detectors.size());
    for (const auto& v : state.vehicles)
        occupy(state.index->routeDetectors[v.routeIndex], v.distance, v.distance - state.scenario->vehicleTypes[v.typeIndex].length, occupied);
    return occupied;
}
void advanceControllers(const Scenario& s, const ScenarioIndex& index, const std::vector<Vehicle>& vehicles,
                        const std::vector<VehicleRefs>& refs, const std::vector<detail::Move>& moves,
                        std::uint64_t tick, std::vector<ActuatedState>& states) {
    std::vector<char> occupied(s.detectors.size());
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        const double front = vehicles[v].distance + moves[v].distance;
        const double rear = vehicles[v].distance - s.vehicleTypes[refs[v].type].length;
        occupy(index.routeDetectors[refs[v].route], front, rear, occupied);
    }
    for (std::size_t c = 0; c < states.size(); ++c) {
        const auto& controller = s.actuatedControllers[c];
        std::vector<char> present(controller.phases.size());
        for (std::size_t d = 0; d < s.detectors.size(); ++d)
            if (occupied[d])
                for (std::size_t p = 0; p < controller.phases.size(); ++p) {
                    const auto& ids = controller.phases[p].detectorIds;
                    if (std::find(ids.begin(), ids.end(), s.detectors[d].id) != ids.end()) present[p] = 1;
                }
        advanceActuated(controller, s.timeStep, present, tick, states[c]);
    }
}
SignalColor phaseColor(const ActuatedState& s, std::size_t phase) {
    if (phase != s.phase || s.interval == PhaseInterval::allRed) return SignalColor::red;
    return s.interval == PhaseInterval::green ? SignalColor::green : SignalColor::amber;
}
SignalColor headColor(const Scenario& s, const ScenarioIndex& index, const std::vector<ActuatedState>& actuated,
                      std::size_t head, double time) {
    const auto program = index.programOfHead[head];
    if (program != SIZE_MAX) return signalColorAt(s.signalPrograms[program], time);
    const auto& at = index.actuatedOfHead[head];
    return phaseColor(actuated[at.controller], at.phase);
}
double headRedElapsed(const Scenario& s, const ScenarioIndex& index, const std::vector<ActuatedState>& actuated,
                      std::size_t head, std::uint64_t tick, double time) {
    const auto program = index.programOfHead[head];
    if (program != SIZE_MAX) return redElapsed(s.signalPrograms[program], time);
    const auto& at = index.actuatedOfHead[head];
    const auto& since = actuated[at.controller].redSince[at.phase];
    return since ? static_cast<double>(tick - *since) * s.timeStep : std::numeric_limits<double>::infinity();
}
}
