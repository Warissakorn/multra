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
#include <stdexcept>

namespace multra {
namespace {
std::uint64_t ticksOf(double seconds, double timeStep) { return static_cast<std::uint64_t>(std::llround(seconds / timeStep)); }
bool called(const ActuatedController& c, const ActuatedState& s, std::size_t phase) {
    return s.calls[phase] || c.phases[phase].recall != PhaseRecall::none;
}
// The first called phase of `ring` on `side`, among the phases listed after `after` or before it.
std::size_t calledPhase(const ActuatedController& c, const ActuatedState& s, std::size_t ring, std::uint8_t side,
                        std::size_t after, bool later) {
    const auto from = later ? (after == noPhase ? 0 : after + 1) : 0, to = later ? c.phases.size() : after;
    for (auto p = from; p < to; ++p)
        if (c.phases[p].ring == ring && c.phases[p].side == side && called(c, s, p)) return p;
    return noPhase;
}
bool calledAcross(const ActuatedController& c, const ActuatedState& s) {
    for (std::size_t p = 0; p < c.phases.size(); ++p) if (c.phases[p].side != s.side && called(c, s, p)) return true;
    return false;
}
// The phase after ring `r`'s on this side of the barrier; an earlier one only when nothing calls across.
std::size_t nextOnSide(const ActuatedController& c, const ActuatedState& s, std::size_t r, bool across) {
    const auto next = calledPhase(c, s, r, s.side, s.rings[r].phase, true);
    if (next != noPhase || across || s.rings[r].phase == noPhase) return next;
    return calledPhase(c, s, r, s.side, s.rings[r].phase, false);
}
std::uint8_t otherSide(const ActuatedState& s) { return static_cast<std::uint8_t>(1 - s.side); }
// HCM 7 Ch. 19 "Dual Entry": the ring's first call there, else its first dual-entry phase, else nothing.
std::size_t entry(const ActuatedController& c, const ActuatedState& s, std::size_t r) {
    if (const auto p = calledPhase(c, s, r, otherSide(s), noPhase, true); p != noPhase) return p;
    for (std::size_t p = 0; p < c.phases.size(); ++p)
        if (c.phases[p].ring == r && c.phases[p].side == otherSide(s) && c.phases[p].dualEntry) return p;
    return noPhase;
}
void startGreen(ActuatedState& s, std::size_t r, std::size_t phase, std::uint64_t tick) {
    auto& ring = s.rings[r];
    ring.phase = phase; ring.interval = PhaseInterval::green; ring.since = ring.lastPresence = tick;
    ring.conflictSince.reset(); ring.ready = false;
    s.calls[phase] = 0;
}
void occupy(const std::vector<RouteDetector>& zones, double front, double rear, std::vector<char>& occupied) {
    for (const auto& zone : zones)
        if (front > zone.from + 1e-9 && rear < zone.to - 1e-9) occupied[zone.detector] = 1;
}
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
        if (!std::isfinite(d.delay) || d.delay < 0 || !onTimeGrid(d.delay, s.timeStep)) add("INVALID_SIGNAL_TIMING", p + ".delay");
        if (!d.whole.empty() && std::none_of(s.detectors.begin(), s.detectors.end(), [&](const auto& x) { return x.id == d.whole; }))
            add("UNKNOWN_DETECTOR", p + ".whole");
    }
    for (std::size_t i = 0; i < s.actuatedControllers.size(); ++i) {
        const auto& c = s.actuatedControllers[i];
        const auto p = "actuatedControllers[" + std::to_string(i) + "]";
        if (isBlank(c.id)) add("INVALID_ID", p + ".id");
        else if (!controllers.insert(c.id).second) add("DUPLICATE_ID", p + ".id");
        if (!std::isfinite(c.clockStart) || c.clockStart < 0) add("INVALID_SIGNAL_TIMING", p + ".clockStart");
        for (std::size_t k = 0; k < c.secondMaxTimes.size(); ++k)
            if (const auto& t = c.secondMaxTimes[k]; !(t.from >= 0 && t.from < t.to && t.to <= 86400)) add("INVALID_SIGNAL_TIMING", p + ".secondMaxTimes[" + std::to_string(k) + "]");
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
            if (phase.secondMaxGreen != 0) seconds(phase.secondMaxGreen, phase.minGreen, ".secondMaxGreen");
            seconds(phase.passage, 0, ".passage"); seconds(phase.amber, 0, ".amber"); seconds(phase.allRed, 0, ".allRed");
            std::set<std::string> own;
            for (const auto& id : phase.detectorIds) {
                if (!detectors.contains(id)) add("UNKNOWN_DETECTOR", q + ".detectorIds");
                if (!own.insert(id).second) add("DUPLICATE_ID", q + ".detectorIds");
            }
            if (phase.ring > 1 || phase.side > 1) add("INVALID_SIGNAL_RING", q);
            // Nothing could ever call it, so its traffic would wait for the whole run.
            if (phase.detectorIds.empty() && phase.recall == PhaseRecall::none) add("UNCALLED_SIGNAL_PHASE", q);
        }
    }
    return issues;
}
void indexPermittedHeads(const Scenario& s, ScenarioIndex& index) {
    if (std::none_of(s.signalHeads.begin(), s.signalHeads.end(), [](const auto& h) { return !h.permittedProgramId.empty(); })) return;
    index.permittedOfHead.resize(s.signalHeads.size());
    for (std::size_t h = 0; h < s.signalHeads.size(); ++h) {
        const auto& id = s.signalHeads[h].permittedProgramId;
        if (id.empty()) continue;
        auto& at = index.permittedOfHead[h]; at.shown = true;
        for (std::size_t p = 0; p < s.signalPrograms.size(); ++p) if (s.signalPrograms[p].id == id) at.program = p;
        for (std::size_t c = 0; c < s.actuatedControllers.size(); ++c)
            for (std::size_t p = 0; p < s.actuatedControllers[c].phases.size(); ++p)
                if (s.actuatedControllers[c].phases[p].id == id) at.phase = {c, p};
    }
    index.zoneSeesRed.resize(s.conflictZones.size());
    for (std::size_t r = 0; r < s.routes.size(); ++r)
        for (const auto& rz : index.routeZones[r])
            if (rz.role == ZoneRole::minor && std::any_of(index.routeHeads[r].begin(), index.routeHeads[r].end(), [&](const auto& at) {
                    return index.permittedOfHead[at.headIndex].shown && at.partStart + s.signalHeads[at.headIndex].position <= rz.entryAt; }))
                index.zoneSeesRed[rz.zoneIndex] = 1;
}
void indexActuation(const Scenario& s, ScenarioIndex& index) {
    if (s.actuatedControllers.empty()) return;
    index.actuatedOfHead.resize(s.signalHeads.size());
    for (std::size_t h = 0; h < s.signalHeads.size(); ++h)
        for (std::size_t c = 0; c < s.actuatedControllers.size(); ++c)
            for (std::size_t p = 0; p < s.actuatedControllers[c].phases.size(); ++p)
                if (s.actuatedControllers[c].phases[p].id == s.signalHeads[h].programId) index.actuatedOfHead[h] = {c, p};
    if (std::any_of(s.detectors.begin(), s.detectors.end(), [](const auto& d) { return d.delay > 0; }))
        for (std::size_t d = 0; d < s.detectors.size(); ++d) {
            index.detectorWhole.push_back(d);
            if (!s.detectors[d].whole.empty())
                for (std::size_t w = 0; w < s.detectors.size(); ++w) if (s.detectors[w].id == s.detectors[d].whole) index.detectorWhole[d] = w;
        }
    index.routeDetectors.resize(s.routes.size());
    // Once per pass over the segment, as a head is, and behind a joined route's start for its rear.
    for (std::size_t r = 0; r < s.routes.size(); ++r)
        for (const auto* parts : {&index.parts[r], index.feedersOfRoute.empty() ? nullptr : &index.feedersOfRoute[r]})
            if (parts) for (const auto& part : *parts)
                for (std::size_t d = 0; d < s.detectors.size(); ++d)
                    if (s.detectors[d].segmentId == part.segmentId)
                        index.routeDetectors[r].push_back({d, part.start + s.detectors[d].from, part.start + s.detectors[d].to});
}
std::size_t nextCalled(const ActuatedController& c, const ActuatedState& s, std::size_t r) {
    const bool across = calledAcross(c, s);
    const auto next = nextOnSide(c, s, r, across);
    return next != noPhase ? next : across ? entry(c, s, r) : s.rings[r].phase;
}
ActuatedState startActuated(const ActuatedController& c) {
    ActuatedState s;
    s.calls.resize(c.phases.size());
    s.redSince.resize(c.phases.size());
    s.side = !c.phases.empty() && std::all_of(c.phases.begin(), c.phases.end(), [](const auto& p) { return p.side == 1; });
    std::size_t rings = 1;
    for (const auto& p : c.phases) rings = std::max<std::size_t>(rings, p.ring + 1u);
    s.rings.resize(rings);
    for (std::size_t r = 0; r < rings; ++r) {
        const auto first = std::find_if(c.phases.begin(), c.phases.end(), [&](const auto& p) { return p.ring == r && p.side == s.side; });
        if (first != c.phases.end()) s.rings[r].phase = s.rings[r].next = static_cast<std::size_t>(first - c.phases.begin());
        else { s.rings[r].phase = s.rings[r].next = noPhase; s.rings[r].interval = PhaseInterval::red; }
    }
    const bool across = calledAcross(c, s); // a recall calls from the start
    for (std::size_t r = 0; r < rings; ++r)
        if (s.rings[r].phase != noPhase && (across || nextOnSide(c, s, r, across) != noPhase)) s.rings[r].conflictSince = 0;
    return s;
}
void advanceActuated(const ActuatedController& c, double timeStep, const std::vector<char>& present,
                     std::uint64_t tick, ActuatedState& s) { advanceActuated(c, timeStep, present, present, tick, s); }
void advanceActuated(const ActuatedController& c, double timeStep, const std::vector<char>& present,
                     const std::vector<char>& calling, std::uint64_t tick, ActuatedState& s) {
    const auto ticks = [&](double seconds) { return ticksOf(seconds, timeStep); };
    for (std::size_t p = 0; p < c.phases.size(); ++p) {
        if (auto& ring = s.rings[c.phases[p].ring]; p == ring.phase && ring.interval == PhaseInterval::green) {
            if (present[p]) ring.lastPresence = tick;
        } else s.calls[p] = calling[p] || (c.phases[p].lockCalls && s.calls[p]);
    }
    const auto gapped = [&](const RingState& ring) {
        const auto& phase = c.phases[ring.phase];
        // A vehicle on the zone in this very tick holds the green, also with a passage of 0 s (D864).
        return phase.recall != PhaseRecall::maximum && tick - ring.lastPresence >= std::max<std::uint64_t>(1, ticks(phase.passage));
    };
    const auto end = [&](RingState& ring, std::size_t next) {
        const auto& phase = c.phases[ring.phase];
        const bool gapOut = gapped(ring);
        // Ending with vehicles still extending it (at its maximum, or committed before they came): they keep their call.
        if (!gapOut && phase.lockCalls && phase.recall != PhaseRecall::maximum) s.calls[ring.phase] = 1;
        if (!ring.ready) ring.maxedOut = !gapOut;
        ring.next = next; ring.interval = PhaseInterval::amber; ring.since = tick;
    };
    // An interval of 0 s passes within the tick; a green lasts at least one, so this ends.
    for (bool moved = true; moved;) {
        moved = false;
        bool cleared = true;
        for (std::size_t r = 0; r < s.rings.size(); ++r) {
            auto& ring = s.rings[r];
            if (ring.interval == PhaseInterval::amber && tick - ring.since >= ticks(c.phases[ring.phase].amber)) {
                s.redSince[ring.phase] = tick;
                ring.interval = PhaseInterval::allRed; ring.since = tick; moved = true;
            }
            if (ring.interval == PhaseInterval::allRed && tick - ring.since >= ticks(c.phases[ring.phase].allRed)) {
                if (s.crossing) { ring.interval = PhaseInterval::red; ring.since = tick; }
                else startGreen(s, r, ring.next, tick);
                moved = true;
            }
            cleared = cleared && ring.interval == PhaseInterval::red;
        }
        if (s.crossing) {
            if (!cleared) continue;
            s.side = otherSide(s); s.crossing = false; moved = true;
            for (std::size_t r = 0; r < s.rings.size(); ++r)
                if (s.rings[r].next != noPhase) startGreen(s, r, s.rings[r].next, tick); else s.rings[r].phase = noPhase;
        }
        const bool across = calledAcross(c, s);
        bool allReady = across;
        for (std::size_t r = 0; r < s.rings.size(); ++r) {
            auto& ring = s.rings[r];
            const auto next = nextOnSide(c, s, r, across);
            if (ring.interval == PhaseInterval::red) { // nothing to clear, so a call is served at once
                if (next != noPhase) { startGreen(s, r, next, tick); moved = true; allReady = false; }
                continue;
            }
            if (ring.interval != PhaseInterval::green) { allReady = false; continue; }
            if (!across && next == noPhase) { ring.conflictSince.reset(); ring.ready = false; continue; } // rests in green
            if (!ring.conflictSince) ring.conflictSince = tick;
            const auto& phase = c.phases[ring.phase];
            const bool gapOut = gapped(ring);
            const bool done = ring.ready || (tick - ring.since >= ticks(phase.minGreen) &&
                                             (gapOut || tick - *ring.conflictSince >= ticks(maxGreenAt(c, phase, static_cast<double>(tick) * timeStep))));
            if (next != noPhase) {
                allReady = false;
                if (done) { end(ring, next); moved = true; }
            } else {
                if (done && !ring.ready && !phase.simultaneousGapOut) { ring.ready = true; ring.maxedOut = !gapOut; }
                allReady = allReady && done;
            }
        }
        if (!allReady) continue;
        s.crossing = moved = true; // the barrier: every green ends in this tick, on the calls of now
        std::vector<std::size_t> entered;
        for (std::size_t r = 0; r < s.rings.size(); ++r) entered.push_back(entry(c, s, r));
        for (std::size_t r = 0; r < s.rings.size(); ++r)
            if (s.rings[r].interval == PhaseInterval::green) end(s.rings[r], entered[r]); else s.rings[r].next = entered[r];
    }
}
double maxGreenAt(const ActuatedController& c, const ActuatedPhase& phase, double time) {
    if (!(phase.secondMaxGreen > 0) || c.secondMaxTimes.empty()) return phase.maxGreen;
    const double clock = std::fmod(c.clockStart + time + 1e-6, 86400.0); // 1 us: a tick's rounding
    return std::any_of(c.secondMaxTimes.begin(), c.secondMaxTimes.end(), [&](const auto& s) { return s.from <= clock && clock < s.to; })
        ? phase.secondMaxGreen : phase.maxGreen;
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
                        std::uint64_t tick, std::vector<ActuatedState>& states, std::vector<std::optional<std::uint64_t>>& since) {
    if (since.size() != index.detectorWhole.size()) throw std::invalid_argument("state.detectorSince must be parallel to scenario.detectors");
    std::vector<char> occupied(s.detectors.size());
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        const double front = vehicles[v].distance + moves[v].distance;
        const double rear = vehicles[v].distance - s.vehicleTypes[refs[v].type].length;
        occupy(index.routeDetectors[refs[v].route], front, rear, occupied);
    }
    // §13: a delayed zone calls once it has been occupied for its delay without a break; the parts of one zone are one.
    auto calls = occupied;
    if (!since.empty()) {
        std::vector<char> whole(occupied.size());
        for (std::size_t d = 0; d < occupied.size(); ++d) if (occupied[d]) whole[index.detectorWhole[d]] = 1;
        for (std::size_t d = 0; d < whole.size(); ++d) if (!whole[d]) since[d].reset(); else if (!since[d]) since[d] = tick;
        for (std::size_t d = 0; d < occupied.size(); ++d)
            if (occupied[d]) calls[d] = tick - *since[index.detectorWhole[d]] >= ticksOf(s.detectors[d].delay, s.timeStep);
    }
    for (std::size_t c = 0; c < states.size(); ++c) {
        const auto& controller = s.actuatedControllers[c];
        std::vector<char> present(controller.phases.size()), calling(controller.phases.size());
        for (std::size_t d = 0; d < s.detectors.size(); ++d)
            if (occupied[d])
                for (std::size_t p = 0; p < controller.phases.size(); ++p) {
                    const auto& ids = controller.phases[p].detectorIds;
                    if (std::find(ids.begin(), ids.end(), s.detectors[d].id) != ids.end()) { present[p] = 1; calling[p] |= calls[d]; }
                }
        advanceActuated(controller, s.timeStep, present, calling, tick, states[c]);
    }
}
SignalColor phaseColor(const ActuatedState& s, std::size_t phase) {
    for (const auto& ring : s.rings) if (ring.phase == phase)
        return ring.interval == PhaseInterval::green ? SignalColor::green : ring.interval == PhaseInterval::amber ? SignalColor::amber : SignalColor::red;
    return SignalColor::red;
}
SignalColor eitherColor(SignalColor a, SignalColor b) {
    for (const auto c : {SignalColor::green, SignalColor::amber}) if (a == c || b == c) return c;
    return SignalColor::red;
}
SignalColor headColor(const Scenario& s, const ScenarioIndex& index, const std::vector<ActuatedState>& actuated,
                      std::size_t head, double time) {
    const auto shown = [&](std::size_t program, const ActuatedHead* at) {
        return program != SIZE_MAX ? signalColorAt(s.signalPrograms[program], time) : phaseColor(actuated[at->controller], at->phase);
    };
    const auto own = shown(index.programOfHead[head], index.actuatedOfHead.empty() ? nullptr : &index.actuatedOfHead[head]);
    if (index.permittedOfHead.empty() || !index.permittedOfHead[head].shown) return own;
    return eitherColor(own, shown(index.permittedOfHead[head].program, &index.permittedOfHead[head].phase));
}
double headRedElapsed(const Scenario& s, const ScenarioIndex& index, const std::vector<ActuatedState>& actuated,
                      std::size_t head, std::uint64_t tick, double time) {
    const auto elapsed = [&](std::size_t program, const ActuatedHead* at) {
        if (program != SIZE_MAX) return redElapsed(s.signalPrograms[program], time);
        const auto& since = actuated[at->controller].redSince[at->phase];
        return since ? static_cast<double>(tick - *since) * s.timeStep : std::numeric_limits<double>::infinity();
    };
    const auto own = elapsed(index.programOfHead[head], index.actuatedOfHead.empty() ? nullptr : &index.actuatedOfHead[head]);
    if (index.permittedOfHead.empty() || !index.permittedOfHead[head].shown) return own;
    return std::min(own, elapsed(index.permittedOfHead[head].program, &index.permittedOfHead[head].phase)); // red since the later of the two
}
}
