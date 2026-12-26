#include "node_analysis_actuated.hpp"
#include "../analysis/queue.hpp"
#include "../model/demand/signal_control.hpp"
#include "../model/network/path_owner.hpp"
#include <algorithm>
#include <cmath>

namespace multra {
namespace {
constexpr double kMile = 1.609344, kFoot = 0.3048; // km, m: exact
// A head with a second phase: its program in the plan, the phases of the turn, of the through movement beside it and of the
// one it yields to (indexes into the controller's phases).
struct TwoPhase { std::string id; std::size_t own{}, second{}, opposing{}; };
// Each phase of the plan as a program: green, amber, then red to the cycle's end. A two-phase head is green in its own phase, and
// in the second while the movement it yields to is too: the time before that one starts is no permitted time (Exhibit 31-12).
NodeSignals signalsOf(const std::vector<SignalController>& others, const std::vector<SignalProgram>& programs, const ActuatedController& c, const AveragePlan& plan,
                      const std::vector<TwoPhase>& pairs) {
    NodeSignals out{others, programs, {}, {}};
    for (std::size_t i = 0; i < c.phases.size(); ++i) {
        const auto& phase = c.phases[i]; const auto& average = plan.phases[i];
        if (!(average.duration > 0)) { out.uncalled.insert(phase.id); continue; }
        out.phases[phase.id] = {phase.passage, phase.maxGreen, phase.recall == PhaseRecall::maximum};
        out.programs.push_back({phase.id, std::fmod(plan.cycle - average.start, plan.cycle),
                                {{average.green, SignalColor::green}, {phase.amber, SignalColor::amber}, {plan.cycle - average.green - phase.amber, SignalColor::red}}});
    }
    for (const auto& pair : pairs) {
        const auto &own = plan.phases[pair.own], &second = plan.phases[pair.second], &against = plan.phases[pair.opposing];
        if (!(own.duration > 0)) { out.uncalled.insert(pair.id); continue; }
        auto phase = out.phases.at(c.phases[pair.own].id);
        std::vector<std::pair<double, double>> greens{{own.start, own.start + own.green}};
        const double from = std::max(second.start, against.start), to = std::min(second.start + second.green, against.start + against.green);
        if (second.duration > 0 && against.duration > 0 && to > from + .1) { // shorter than Step R settles: no window
            greens.push_back({from, to}); std::sort(greens.begin(), greens.end());
            phase.pair = NodeSignals::Pair{own.start, own.green, second.start, second.green};
        }
        SignalProgram shown{pair.id, 0, {}}; double at = 0;
        for (const auto& [start, end] : greens) { shown.phases.push_back({start - at, SignalColor::red}); shown.phases.push_back({end - start, SignalColor::green}); at = end; }
        shown.phases.push_back({plan.cycle - at, SignalColor::red});
        out.phases[pair.id] = std::move(phase); out.programs.push_back(std::move(shown));
    }
    return out;
}
// The length of the one zone of this phase in a lane of the in-leg, m; none without one, or with two.
std::optional<double> zoneIn(const Network& n, const ActuatedPhase& phase, const std::string& link, int lane) {
    const auto l = std::find_if(n.links.begin(), n.links.end(), [&](const auto& x) { return x.id == link; });
    const auto& id = l->lanes.at(static_cast<std::size_t>(lane)).id;
    std::optional<double> length;
    for (const auto& d : n.detectors) {
        if (std::find(phase.detectorIds.begin(), phase.detectorIds.end(), d.id) == phase.detectorIds.end()) continue;
        LaneReference at = d.lane;
        if (!d.connectorId.empty()) for (const auto& c : n.connectors) if (connectorMayOwnPath(c, d.connectorId)) for (const auto& path : connectorPaths(n, c)) if (path.id == d.connectorId) at = path.from;
        if (at.linkId != link || at.laneId != id) continue;
        if (length) return {};
        length = d.length;
    }
    return length;
}
}
AnalysedNode analyseActuatedNode(const ProjectDocument& d, std::size_t index, AnalysedNode fixed, const SignalisedLosPack& pack) {
    const auto def = d.definition.value_or(AuthoringDefinition{});
    const auto& n = d.network;
    const auto& a = *n.nodes[index].analysis;
    const auto at = "network.nodes[" + std::to_string(index) + "]";
    std::vector<ValidationIssue> issues;
    const auto issue = [&](const std::string& code, const std::string& where) {
        if (std::none_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code && i.path == at + ": " + where; })) issues.push_back({code, at + ": " + where});
    };
    const auto refused = [&] {
        std::erase_if(fixed.advisories, [&](const auto& i) {
            return i.code == "NODE_ANALYSIS_ACTUATED" || std::find(issues.begin(), issues.end(), i) != issues.end(); });
        fixed.advisories.insert(fixed.advisories.begin(), issues.begin(), issues.end());
        fixed.groups.clear(); fixed.approaches.clear(); fixed.flow = 0; fixed.delay.reset(); fixed.los.reset(); fixed.critical.reset();
        return std::move(fixed);
    };
    // Every turn of the Node with the phase it goes in; all of one controller, which shows nowhere else.
    const auto drawn = compileNodeAnalysis(n, index, def.signalControllers, def.signalPrograms);
    const auto& m = drawn.membership;
    std::map<std::string, const SignalController*> owner;
    for (const auto& c : def.signalControllers) if (c.actuated) for (const auto& g : c.groups) owner[signalGroupProgramId(c.id, g.number)] = &c;
    const SignalController* controller = nullptr;
    std::vector<std::string> phaseOf(m.turns.size()), programOf(m.turns.size()), secondOf(m.turns.size());
    for (std::size_t t = 0; t < m.turns.size(); ++t) {
        const auto ids = turnSignalPrograms(n, m, m.turns[t]);
        for (const auto& id : ids) {
            const auto c = owner.find(id);
            if (c == owner.end() || (controller && c->second != controller)) issue("NODE_ANALYSIS_ACTUATED_SHARED", m.turns[t].name);
            else controller = c->second;
        }
        if (ids.size() == 1) phaseOf[t] = programOf[t] = *ids.begin();
        else for (const auto& h : n.signalHeads) if (h.permittedGroup && ids == std::set{headProgramId(h), signalGroupProgramId(h.controllerId, h.permittedGroup)}) {
            phaseOf[t] = headProgramId(h); secondOf[t] = signalGroupProgramId(h.controllerId, h.permittedGroup); programOf[t] = phaseOf[t] + "+" + std::to_string(h.permittedGroup);
        }
        if (ids.size() > 1 && phaseOf[t].empty()) issue("NODE_ANALYSIS_SIGNAL", m.turns[t].name);
    }
    if (!controller) return refused();
    for (const auto& h : n.signalHeads)
        if (h.controllerId == controller->id && std::find(m.signalHeads.begin(), m.signalHeads.end(), h.id) == m.signalHeads.end()) issue("NODE_ANALYSIS_ACTUATED_SHARED", h.id);
    if (!issues.empty()) return refused(); // below, every turn with a signal has a phase of this controller
    const auto actuated = actuatedController(*controller);
    const bool twoRings = controller->rings == 2;
    const auto phaseIndex = [&](const std::string& id) {
        return static_cast<std::size_t>(std::find_if(actuated.phases.begin(), actuated.phases.end(), [&](const auto& p) { return p.id == id; }) - actuated.phases.begin());
    };
    // A turn with a second phase yields, in it, to one phase that shows with that one and never with its own.
    const auto together = [&](std::size_t p, std::size_t q) {
        const auto &a1 = actuated.phases[p], &b = actuated.phases[q];
        return p == q || (twoRings && a1.side == b.side && a1.ring != b.ring);
    };
    std::vector<TwoPhase> pairs;
    for (std::size_t t = 0; t < m.turns.size(); ++t) {
        if (secondOf[t].empty()) continue;
        const auto own = phaseIndex(phaseOf[t]), second = phaseIndex(secondOf[t]);
        std::set<std::size_t> opposing;
        for (const auto& c : m.conflicts) {
            const auto other = c.first == t ? c.second : c.first;
            if (c.kind == ConflictKind::branching || (c.first != t && c.second != t) || phaseOf[other].empty()) continue;
            if (c.priority == (c.first == t ? ConflictPriority::secondYields : ConflictPriority::firstYields)) continue;
            if (const auto q = phaseIndex(phaseOf[other]); together(second, q)) opposing.insert(q);
        }
        // Far turns only, so no shared lane either: the head there is also that of its through turns.
        if (opposing.size() != 1 || together(own, *opposing.begin()) || drawn.movements[t] != LaneGroupMovement::farTurn) { issue("NODE_ANALYSIS_ACTUATED", m.turns[t].name); continue; }
        if (std::none_of(pairs.begin(), pairs.end(), [&](const auto& p) { return p.id == programOf[t]; })) pairs.push_back({programOf[t], own, second, *opposing.begin()});
    }
    // The document whose two-phase heads show those programs.
    auto shown = d;
    for (auto& h : shown.network.signalHeads) if (h.permittedGroup && h.controllerId == controller->id) {
        h.programId = headProgramId(h) + "+" + std::to_string(h.permittedGroup); h.controllerId.clear(); h.groupNumber = h.permittedGroup = 0;
    }
    const auto programPhase = [&](const std::string& id) { // the phase that serves a program and that its detectors call
        for (const auto& p : pairs) if (p.id == id) return p.own;
        return phaseIndex(id);
    };
    std::vector<AveragePhaseInput> input;
    for (const auto& p : actuated.phases)
        input.push_back({p.minGreen, p.maxGreen, p.amber, p.allRed, p.recall == PhaseRecall::maximum ? AverageRecall::maximum : p.recall == PhaseRecall::minimum ? AverageRecall::minimum
                         : AverageRecall::none, p.ring, p.side, p.dualEntry, p.simultaneousGapOut, 0});
    for (std::size_t t = 0; t < m.turns.size(); ++t) {
        if (phaseOf[t].empty()) continue;
        const auto row = std::find_if(a.turns.begin(), a.turns.end(), [&](const auto& x) { return x.in == m.inLegs[m.turns[t].in].linkId && x.out == m.outLegs[m.turns[t].out].linkId; });
        if (row == a.turns.end()) issue("NODE_ANALYSIS_NO_VOLUME", m.turns[t].name);
        else input[phaseIndex(phaseOf[t])].callFlow += row->vehiclesPerHour / fixed.peakHourFactor;
    }
    if (!issues.empty()) return refused();
    std::vector<SignalController> others;
    for (const auto& c : def.signalControllers) if (c.id != controller->id) others.push_back(c);
    // The lane groups, which the plan does not move: from a plan with every phase in it.
    auto every = input;
    for (auto& p : every) p.recall = AverageRecall::maximum;
    const auto all = signalsOf(others, def.signalPrograms, actuated, averagePlan(every, twoRings, [](std::size_t, const AveragePlan&) { return PhaseLoad{}; }), pairs);
    const auto lanes = compileNodeAnalysis(shown.network, index, all.controllers, all.programs);
    for (std::size_t t = 0; t < m.turns.size(); ++t)
        if (!programOf[t].empty() && std::none_of(lanes.groups.begin(), lanes.groups.end(), [&](const auto& g) { return std::find(g.turns.begin(), g.turns.end(), t) != g.turns.end(); }))
            for (const auto& i : lanes.advisories) if (i.path == at + ": " + m.turns[t].name) issue(i.code, m.turns[t].name);
    // The part of MAH that no turn changes: passage time and the time over the zone (Eq. 31-10), %HV added later.
    struct Detection { double zoneFeet{}, speed{}; };
    std::map<std::string, Detection> detection; // by lane group name
    bool delayed = false;
    for (const auto& g : lanes.groups) {
        if (g.program.empty() || programPhase(g.program) == actuated.phases.size()) continue;
        const auto found = programPhase(g.program);
        if (actuated.phases[found].recall == PhaseRecall::maximum) continue;
        const auto& phase = actuated.phases[found];
        const auto link = std::find_if(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == g.inLink; });
        if (!link->speedLimit) issue("NODE_ANALYSIS_ACTUATED_SPEED", g.inLink);
        double length = 0;
        for (const int lane : g.laneIndexes) {
            if (const auto zone = zoneIn(n, phase, g.inLink, lane)) length += *zone;
            else issue("NODE_ANALYSIS_ACTUATED_DETECTOR", g.name);
        }
        detection[g.name] = {length / g.lanes / kFoot, approachSpeed(link->speedLimit.value_or(0) / kMile)};
        for (const auto& x : n.detectors) delayed = delayed || (x.delay > 0 && std::find(phase.detectorIds.begin(), phase.detectorIds.end(), x.id) != phase.detectorIds.end());
    }
    if (!issues.empty()) return refused();
    AnalysedNode current; int analysed = -1;
    const auto load = [&](std::size_t i, const AveragePlan& plan) {
        if (analysed != plan.iterations) {
            current = analyseNode(shown, index, signalsOf(others, def.signalPrograms, actuated, plan, pairs), pack); analysed = plan.iterations;
            const auto told = [&](std::size_t t, const auto& x) { return x.path == at + ": " + m.turns[t].name; };
            for (std::size_t t = 0; t < m.turns.size(); ++t) // a turn that this plan leaves without a lane group, by the code that says why
                if (!programOf[t].empty() && std::none_of(current.advisories.begin(), current.advisories.end(), [&](const auto& x) { return x.code == "NODE_ANALYSIS_ACTUATED_UNCALLED" && told(t, x); }) && std::none_of(current.groups.begin(), current.groups.end(), [&](const auto& r) { return std::find(r.group.turns.begin(), r.group.turns.end(), t) != r.group.turns.end(); }))
                    for (const auto& x : current.advisories) if (told(t, x) || x.path == at + ": " + m.inLegs[m.turns[t].in].linkId) issue(x.code, m.turns[t].name);
        }
        PhaseLoad out;
        for (const auto& row : current.groups) {
            if (programPhase(row.group.program) != i) continue;
            if (row.issue) { issue(*row.issue, row.group.name); continue; }
            const auto service = !row.permitted ? row.serviceTime : row.group.program == actuated.phases[i].id ? row.permitted->greenServiceTime : row.permitted->protectedServiceTime;
            // A queue that does not clear lasts the whole green: the flow is taken at capacity (PDF p. 2922).
            out.serviceTime = std::max(out.serviceTime, service.value_or(plan.phases[i].green));
            if (actuated.phases[i].recall == PhaseRecall::maximum) continue; // it never gaps out, so it lends no calls either
            const auto& seen = detection.at(row.group.name);
            double headway = allowableHeadway(actuated.phases[i].passage, seen.zoneFeet, row.heavyPercent, seen.speed);
            // A far turn that waits for gaps in this phase (Eqs. 31-16 and 31-18), or one with the right of way (Eq. 31-14).
            const double far = row.permitted && row.group.program == actuated.phases[i].id ? permittedTurnHeadway(row.permitted->turnSaturation) : turnHeadway(1.05, fixed.baseSaturationFlow);
            if (row.flowRate > 0) // each turn's share (Eqs. 31-17 and 31-19 for the kerb turns)
                headway += (row.farTurns * far + row.kerbTurns * turnHeadway(1.18, fixed.baseSaturationFlow)) / row.flowRate;
            out.groups.push_back({row.flowRate, row.group.lanes, headway});
        }
        return out;
    };
    const auto plan = averagePlan(input, twoRings, load);
    if (!issues.empty()) return refused();
    auto out = analyseNode(shown, index, signalsOf(others, def.signalPrograms, actuated, plan, pairs), pack);
    out.average = AnalysedAverage{controller->id, plan, {}, {}};
    for (const auto& g : controller->groups) { out.average->numbers.push_back(g.number); out.average->names.push_back(g.name); }
    if (!plan.converged) out.advisories.push_back({"NODE_ANALYSIS_NO_CONVERGENCE", at + ": " + controller->id});
    if (!actuated.secondMaxTimes.empty() && std::any_of(actuated.phases.begin(), actuated.phases.end(), [](const auto& p) { return p.secondMaxGreen > 0; }))
        out.advisories.push_back({"NODE_ANALYSIS_ACTUATED_SECOND", at + ": " + controller->id});
    if (delayed) out.advisories.push_back({"NODE_ANALYSIS_ACTUATED_DELAY", at + ": " + controller->id});
    return out;
}
}
