#include "node_analysis_actuated.hpp"
#include "../analysis/queue.hpp"
#include "../model/demand/signal_control.hpp"
#include <algorithm>
#include <cmath>

namespace multra {
namespace {
constexpr double kMile = 1.609344, kFoot = 0.3048; // km, m: exact
// Each phase of the plan as a program: green, amber, then red to the cycle's end.
NodeSignals signalsOf(const std::vector<SignalController>& others, const std::vector<SignalProgram>& programs, const ActuatedController& c, const AveragePlan& plan) {
    NodeSignals out{others, programs, {}, {}};
    for (std::size_t i = 0; i < c.phases.size(); ++i) {
        const auto& phase = c.phases[i]; const auto& average = plan.phases[i];
        if (!(average.duration > 0)) { out.uncalled.insert(phase.id); continue; }
        out.phases[phase.id] = {phase.passage, phase.maxGreen, phase.recall == PhaseRecall::maximum};
        out.programs.push_back({phase.id, std::fmod(plan.cycle - average.start, plan.cycle),
                                {{average.green, SignalColor::green}, {phase.amber, SignalColor::amber}, {plan.cycle - average.green - phase.amber, SignalColor::red}}});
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
        if (!d.connectorId.empty()) for (const auto& c : n.connectors) for (const auto& path : connectorPaths(n, c)) if (path.id == d.connectorId) at = path.from;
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
    std::vector<std::string> phaseOf(m.turns.size());
    for (std::size_t t = 0; t < m.turns.size(); ++t) {
        const auto ids = turnSignalPrograms(n, m, m.turns[t]);
        for (const auto& id : ids) {
            const auto c = owner.find(id);
            if (c == owner.end() || (controller && c->second != controller)) issue("NODE_ANALYSIS_ACTUATED_SHARED", m.turns[t].name);
            else controller = c->second;
        }
        if (ids.size() == 1) phaseOf[t] = *ids.begin();
        else if (ids.size() > 1) issue("NODE_ANALYSIS_ACTUATED", m.turns[t].name); // a second phase (PERMITTED_TURNS): A8.3
    }
    if (!controller) return refused();
    for (const auto& h : n.signalHeads)
        if (h.controllerId == controller->id && std::find(m.signalHeads.begin(), m.signalHeads.end(), h.id) == m.signalHeads.end()) issue("NODE_ANALYSIS_ACTUATED_SHARED", h.id);
    const auto actuated = actuatedController(*controller);
    const bool twoRings = controller->rings == 2;
    const auto phaseIndex = [&](const std::string& id) {
        return static_cast<std::size_t>(std::find_if(actuated.phases.begin(), actuated.phases.end(), [&](const auto& p) { return p.id == id; }) - actuated.phases.begin());
    };
    // A turn that yields to one its phase may be green with (a kerb turn's yielding is only advised, NODE_ANALYSIS_A3 §1).
    for (const auto& c : m.conflicts) {
        if (c.kind == ConflictKind::branching || phaseOf[c.first].empty() || phaseOf[c.second].empty()) continue;
        const auto &p = actuated.phases[phaseIndex(phaseOf[c.first])], &q = actuated.phases[phaseIndex(phaseOf[c.second])];
        if (p.id != q.id && !(twoRings && p.side == q.side && p.ring != q.ring)) continue;
        if (c.priority != ConflictPriority::secondYields && drawn.movements[c.first] != LaneGroupMovement::kerbTurn) issue("NODE_ANALYSIS_ACTUATED", m.turns[c.first].name);
        if (c.priority != ConflictPriority::firstYields && drawn.movements[c.second] != LaneGroupMovement::kerbTurn) issue("NODE_ANALYSIS_ACTUATED", m.turns[c.second].name);
    }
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
    const auto all = signalsOf(others, def.signalPrograms, actuated, averagePlan(every, twoRings, [](std::size_t, const AveragePlan&) { return PhaseLoad{}; }));
    const auto lanes = compileNodeAnalysis(n, index, all.controllers, all.programs);
    for (std::size_t t = 0; t < m.turns.size(); ++t)
        if (!phaseOf[t].empty() && std::none_of(lanes.groups.begin(), lanes.groups.end(), [&](const auto& g) { return std::find(g.turns.begin(), g.turns.end(), t) != g.turns.end(); }))
            for (const auto& i : lanes.advisories) if (i.path == at + ": " + m.turns[t].name) issue(i.code, m.turns[t].name);
    // The part of MAH that no turn changes: passage time and the time over the zone (Eq. 31-10), %HV added later.
    struct Detection { double zoneFeet{}, speed{}; };
    std::map<std::string, Detection> detection; // by lane group name
    bool delayed = false;
    for (const auto& g : lanes.groups) {
        const auto found = phaseIndex(g.program);
        if (found == actuated.phases.size() || actuated.phases[found].recall == PhaseRecall::maximum) continue;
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
        if (analysed != plan.iterations) { current = analyseNode(d, index, signalsOf(others, def.signalPrograms, actuated, plan), pack); analysed = plan.iterations; }
        PhaseLoad out;
        for (const auto& row : current.groups) {
            if (row.group.program != actuated.phases[i].id) continue;
            if (row.issue) { issue(*row.issue, row.group.name); continue; }
            // A queue that does not clear lasts the whole green: the flow is taken at capacity (PDF p. 2922).
            out.serviceTime = std::max(out.serviceTime, row.serviceTime.value_or(plan.phases[i].green));
            if (actuated.phases[i].recall == PhaseRecall::maximum) continue; // it never gaps out, so it lends no calls either
            const auto& seen = detection.at(row.group.name);
            double headway = allowableHeadway(actuated.phases[i].passage, seen.zoneFeet, row.heavyPercent, seen.speed);
            if (row.flowRate > 0) // the protected turns' share (Eqs. 31-14, 31-15, 31-17 and 31-19)
                headway += (row.farTurns * turnHeadway(1.05, fixed.baseSaturationFlow) + row.kerbTurns * turnHeadway(1.18, fixed.baseSaturationFlow)) / row.flowRate;
            out.groups.push_back({row.flowRate, row.group.lanes, headway});
        }
        return out;
    };
    const auto plan = averagePlan(input, twoRings, load);
    if (!issues.empty()) return refused();
    auto out = analyseNode(d, index, signalsOf(others, def.signalPrograms, actuated, plan), pack);
    out.average = AnalysedAverage{controller->id, plan, {}, {}};
    for (const auto& g : controller->groups) { out.average->numbers.push_back(g.number); out.average->names.push_back(g.name); }
    if (!plan.converged) out.advisories.push_back({"NODE_ANALYSIS_NO_CONVERGENCE", at + ": " + controller->id});
    if (!actuated.secondMaxTimes.empty() && std::any_of(actuated.phases.begin(), actuated.phases.end(), [](const auto& p) { return p.secondMaxGreen > 0; }))
        out.advisories.push_back({"NODE_ANALYSIS_ACTUATED_SECOND", at + ": " + controller->id});
    if (delayed) out.advisories.push_back({"NODE_ANALYSIS_ACTUATED_DELAY", at + ": " + controller->id});
    return out;
}
}
