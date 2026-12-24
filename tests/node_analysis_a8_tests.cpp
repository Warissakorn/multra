// M13 A8.2 (docs/reference/NODE_ANALYSIS_A8.md §8, D873): the Node run on the average plan, rows NA35-NA38.
#include "test.hpp"
#include "../src/analysis/queue.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/node_analysis_commands.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "../src/project/json.hpp"
#include "../src/project/node_analysis_run.hpp"
#include "../tools/eight_phase_network.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

using namespace multra;
namespace {
const std::vector<std::array<const char*, 4>> kLegs{{"link-4", "link-32", "link-20", "link-44"}, {"link-16", "link-44", "link-8", "link-32"},
                                                     {"link-28", "link-20", "link-44", "link-8"}, {"link-40", "link-8", "link-32", "link-20"}};
NodeAnalysis volumes(double far, double through, double kerb) {
    NodeAnalysis a;
    for (const auto& t : kLegs) { a.turns.push_back({t[0], t[1], far, std::nullopt}); a.turns.push_back({t[0], t[2], through, std::nullopt}); a.turns.push_back({t[0], t[3], kerb, std::nullopt}); }
    return a;
}
// The eight-phase example with a Node over the junction, posted speeds and one volume a movement.
ProjectDocument eight(double far = 90, double through = 420, double kerb = 60) {
    auto d = fixture::eightPhaseFourLeg();
    putNode(d, {"", "Centre", {{-25, -25}, {25, -25}, {25, 25}, {-25, 25}}, false});
    for (const auto& leg : kLegs) setLinkSpeedLimit(d, leg[0], 50);
    setNodeAnalysis(d, d.network.nodes[0].id, volumes(far, through, kerb));
    return d;
}
// The same in one ring of four phases, the approaches one after another: every turn protected.
ProjectDocument four(double far = 90, double through = 420, double kerb = 60) {
    auto d = eight(far, through, kerb); auto& c = d.definition->signalControllers[0]; const std::map<int, int> into{{1, 6}, {5, 2}, {3, 8}, {7, 4}};
    for (auto& h : d.network.signalHeads) if (into.contains(h.groupNumber)) {
        auto& from = c.groups[static_cast<std::size_t>(h.groupNumber - 1)].actuation->detectorIds; auto& to = c.groups[static_cast<std::size_t>(into.at(h.groupNumber) - 1)].actuation->detectorIds;
        to.insert(to.end(), from.begin(), from.end()); from.clear(); h.groupNumber = into.at(h.groupNumber);
    }
    std::erase_if(c.groups, [](const auto& g) { return g.number % 2 == 1; }); c.rings = 1;
    for (auto& g : c.groups) { g.actuation->dualEntry = false; g.actuation->simultaneousGapOut = true; }
    return d;
}
NodeAnalysisRun run(const ProjectDocument& d) { return runNodeAnalysis(d, test::root() / "data"); }
int count(const AnalysedNode& n, const std::string& code) { return static_cast<int>(std::count_if(n.advisories.begin(), n.advisories.end(), [&](const auto& i) { return i.code == code; })); }
const AveragePhase& phase(const AnalysedNode& n, int number) {
    const auto& a = *n.average; return a.plan.phases.at(static_cast<std::size_t>(std::find(a.numbers.begin(), a.numbers.end(), number) - a.numbers.begin()));
}
// What must hold of any settled plan, worked again from its lane groups: Eq. 31-9, Step M, k and d2.
void consistent(const AnalysedNode& n, const std::string& controller) {
    const auto& plan = n.average->plan; CHECK(plan.converged && n.average->controllerId == controller);
    std::map<std::string, double> queue;
    for (const auto& g : n.groups) {
        const auto& r = *g.result; const double q = g.flowRate / (3600. * g.group.lanes), s = r.saturation / 3600;
        const auto& p = phase(n, std::stoi(g.group.program.substr(g.group.program.find('#') + 1)));
        test::near(g.group.effectiveGreen, p.green, 1e-9); test::near(g.group.cycle, plan.cycle, 1e-9); test::near(g.group.greenStart, p.start, 1e-9);
        auto& longest = queue[g.group.program]; longest = std::max(longest, q * (plan.cycle - p.green) / (s - q));
        const double x = g.flowRate / (r.saturation * g.group.lanes * (g.group.program.back() % 2 ? 15 : 30) / plan.cycle), k = std::clamp((1 - 2 * .04012) * (x - .5) + .04012, .04012, .5); // passage 2 s
        test::near(*g.delayFactor, k, 1e-9); const double u = r.ratio - 1;
        test::near(r.incrementalDelay, 225 * (u + std::sqrt(u * u + 8 * k * r.ratio / (r.capacity * .25))), 1e-6);
    }
    for (const auto& [id, service] : queue) {
        const auto& p = phase(n, std::stoi(id.substr(id.find('#') + 1)));
        test::near(p.serviceTime, service, .1); // the last step's plan: greens within 0.1 s of the plan before
        test::near(p.unbalanced, std::max(5., 2 + p.serviceTime + p.extension) * p.called + 5, 1e-9);
    }
}
}
namespace {
// The four right (far) turns give way to the opposing through movement: in its green alone (`permitted`), or also in their own phase.
void giveWay(ProjectDocument& d, bool permitted) {
    const char* pairs[][2]{{"connector-51", "connector-52"}, {"connector-54", "connector-49"}, {"connector-57", "connector-58"}, {"connector-60", "connector-55"}};
    for (const auto& p : pairs) addCrossingAreas(d, p[0], p[1], p[0], {3.0, 5.0});
    const std::map<int, int> beside{{1, 6}, {5, 2}, {3, 8}, {7, 4}}; auto& c = d.definition->signalControllers[0];
    for (auto& h : d.network.signalHeads) if (beside.contains(h.groupNumber)) {
        if (!permitted) { h.permittedGroup = beside.at(h.groupNumber); continue; }
        auto& from = c.groups[static_cast<std::size_t>(h.groupNumber - 1)].actuation->detectorIds; auto& to = c.groups[static_cast<std::size_t>(beside.at(h.groupNumber) - 1)].actuation->detectorIds;
        to.insert(to.end(), from.begin(), from.end()); from.clear(); h.groupNumber = beside.at(h.groupNumber);
    }
}
}
TEST(nodeanalysis, na39_turns_that_wait_for_a_gap) { // NA39
    const double zone = 2 + (11.5 / .3048 + 17.6) / (1.47 * approachSpeed(50 / 1.609344)); // MAH of a through vehicle
    const auto apart = [](ProjectDocument& d) { for (auto& g : d.definition->signalControllers[0].groups) g.actuation->simultaneousGapOut = false; }; // each phase by its own lane groups
    const auto far = [](const AnalysedNode& n, const std::string& in) -> const AnalysedLaneGroup& { return *std::find_if(n.groups.begin(), n.groups.end(), [&](const auto& g) { return g.group.inLink == in && g.permitted; }); };
    const auto served = [](const AnalysedNode& n) { CHECK(n.average && n.average->plan.converged && count(n, "NODE_ANALYSIS_NO_QUEUE") == static_cast<int>(n.advisories.size())); };
    const auto demand = [](ProjectDocument& d, const std::string& in, const std::string& out, double v) { auto a = *d.network.nodes[0].analysis; for (auto& t : a.turns) if (t.in == in && t.out == out) t.vehiclesPerHour = v; setNodeAnalysis(d, d.network.nodes[0].id, a); };
    const auto factor = [](double x) { return std::clamp((1 - 2 * .04012) * (x - .5) + .04012, .04012, .5); };
    const auto most = [](ProjectDocument& d, int number, double green) { d.definition->signalControllers[0].groups[static_cast<std::size_t>(number - 1)].actuation->maxGreen = green; };
    // In the through green alone: West, 240 veh/h against 420 + 60.
    auto d = eight(); apart(d); giveWay(d, true); demand(d, "link-4", "link-32", 240); most(d, 6, 14); const auto n = run(d).nodes[0]; served(n); CHECK(n.groups.size() == 12);
    {
        const auto& g = far(n, "link-4"); const auto& r = *g.permitted; const auto& p = phase(n, 6); const double cycle = n.average->plan.cycle, q = g.flowRate / 3600, s = r.laneSaturation / 3600;
        CHECK(r.operation == "permitted" && phase(n, 1).duration == 0); test::near(g.group.permitted->window, std::min(p.green, phase(n, 2).green), .02);
        // Its queue waits for the opposing one to clear, and is timed from the start of the phase: longer than the through queue.
        test::near(p.serviceTime, r.green.effective - r.green.unblocked + q * (cycle - r.green.unblocked) / (s - q), .1); CHECK(p.serviceTime > r.green.effective - r.green.unblocked + 3);
        std::vector<ExtensionGroup> west; for (const auto& x : n.groups) if (x.group.inLink == "link-4") west.push_back({x.flowRate, 1, zone + (x.permitted ? 1 / s - 2.5 : x.kerbTurns * .18 / x.flowRate * 3600 / 1900)});
        test::near(p.headway, extensionRate(west).headway, .01);
        test::near(*g.delayFactor, factor(g.flowRate / (r.result.capacity + (14 - r.green.effective) * r.laneSaturation / cycle)), 1e-9); CHECK(*g.delayFactor > .05);
        // The windows are those of the average plan: a fixed plan with its greens gives the same turn.
        auto fixed = d; auto& f = fixed.definition->signalControllers[0]; f.actuated = false; f.rings = 1; f.cycle = cycle; f.offset = 0; std::erase_if(f.groups, [](const auto& x) { return x.number % 2; });
        for (auto& x : f.groups) { x.greenStart = phase(n, x.number).start; x.greenEnd = x.greenStart + phase(n, x.number).green; }
        const auto plan = run(fixed).nodes[0]; const auto& same = *far(plan, "link-4").permitted; test::near(same.result.capacity, r.result.capacity, 1e-6); test::near(same.result.uniformDelay, r.result.uniformDelay, 1e-6);
    }
    // Also in its own phase, which leads: West far is the long one, so its through phase starts while it still runs.
    d = eight(); apart(d); giveWay(d, false); demand(d, "link-4", "link-32", 330); demand(d, "link-16", "link-44", 40); most(d, 1, 10);
    {
        const auto both = run(d).nodes[0]; served(both); CHECK(both.groups.size() == 12); const auto& plan = both.average->plan; const auto &own = phase(both, 1), &with = phase(both, 6), &against = phase(both, 2);
        const auto& g = far(both, "link-4"); const auto& r = *g.permitted; const auto& t = *g.group.permitted; const double q = g.flowRate / 3600, s = r.protectedSaturation / 3600;
        CHECK(r.operation == "protected-permitted" && t.leading && with.start < own.start + own.green); test::near(t.window, with.start + with.green - against.start, .02);
        test::near(r.protectedGreen, own.green, 1e-9); test::near(r.green.startupLost, 0); test::near(r.green.extension, 2); // Exhibit 31-12 note b
        test::near(own.headway, zone + .05 * 3600 / 1900, 1e-9); test::near(own.serviceTime, q * (plan.cycle - with.start - with.green) / (s - q), .1); // what comes after the last permitted green
        test::near(*g.delayFactor, factor(g.flowRate / (r.result.capacity + (10 - own.green) * r.protectedSaturation / plan.cycle)), 1e-9); CHECK(*g.delayFactor > .05); // Eq. 31-125
        const auto& e = *far(both, "link-16").permitted; test::near(e.green.startupLost, 2); // East's through phase starts long after its own ends
        std::vector<ExtensionGroup> west; for (const auto& x : both.groups) if (x.group.inLink == "link-4" && !x.permitted) west.push_back({x.flowRate, 1, zone + x.kerbTurns * .18 / x.flowRate * 3600 / 1900});
        test::near(with.headway, extensionRate(west).headway, 1e-9); // the turn does not hold its second phase
        auto alone = d; for (auto& h : alone.network.signalHeads) h.permittedGroup = 0;
        const auto guarded = run(alone).nodes[0]; const auto w = std::find_if(guarded.groups.begin(), guarded.groups.end(), [](const auto& x) { return x.group.inLink == "link-4" && x.farTurns > 0; });
        CHECK(guarded.average && !w->permitted && phase(guarded, 1).duration > own.duration && w->result->delay > g.result->delay); // less to serve in its own phase
    }
    // Almost alike: a through phase that starts just before the opposing one gives no permitted time until that one starts.
    demand(d, "link-4", "link-32", 100); demand(d, "link-16", "link-44", 90);
    {
        const auto near = run(d).nodes[0]; served(near); const auto &own = phase(near, 1), &with = phase(near, 6), &against = phase(near, 2);
        CHECK(near.groups.size() == 12 && with.start > own.start + own.green && with.start < against.start); test::near(far(near, "link-4").group.permitted->window, against.green, .02);
    }
    // In a through phase that outlasts the opposing one (5 is held for its minimum, after 6): the rest of the maximum green is at the protected rate.
    d = eight(); apart(d); giveWay(d, true); demand(d, "link-16", "link-44", 300); most(d, 2, 15); std::swap(d.definition->signalControllers[0].groups[4], d.definition->signalControllers[0].groups[5]);
    d.definition->signalControllers[0].groups[5].actuation->recall = PhaseRecall::minimum;
    {
        const auto tail = run(d).nodes[0]; served(tail); const auto& g = far(tail, "link-16"); const auto& r = *g.permitted;
        CHECK(r.operation == "protected-permitted" && !g.group.permitted->leading && !g.group.permitted->endsDisplay && phase(tail, 5).start > phase(tail, 6).start);
        test::near(*g.delayFactor, factor(g.flowRate / (r.result.capacity + (15 - r.green.effective - r.protectedGreen) * r.protectedSaturation / tail.average->plan.cycle)), 1e-9); CHECK(*g.delayFactor > .05);
    }
    // West's own phase last in its pair: the window opens the display, and note c gives its extension.
    d = eight(); apart(d); giveWay(d, false); std::swap(d.definition->signalControllers[0].groups[0], d.definition->signalControllers[0].groups[1]); demand(d, "link-16", "link-44", 40);
    {
        const auto lag = run(d).nodes[0]; served(lag); const auto& r = *far(lag, "link-4").permitted; const auto &own = phase(lag, 1), &with = phase(lag, 6);
        CHECK(own.start > phase(lag, 2).start && !far(lag, "link-4").group.permitted->leading); test::near(r.green.startupLost, 2); test::near(r.green.extension, std::clamp(own.start - with.start - with.green, 0., 2.)); test::near(r.green.extension, 0);
    }
    // From a lane it shares with the through movement (Eqs. 31-18 and 31-20).
    d = eight(); apart(d); giveWay(d, true); for (auto& c : d.network.connectors) if (c.id == "connector-51") c.from.laneId = "lane-6";
    {
        const auto shared = run(d).nodes[0]; served(shared); const auto& g = far(shared, "link-4"); CHECK(g.group.turns.size() == 2 && g.flowRate > g.farTurns);
        std::vector<ExtensionGroup> west; for (const auto& x : shared.groups) if (x.group.inLink == "link-4") west.push_back({x.flowRate, 1, zone + (x.permitted ? x.farTurns * (3600 / x.permitted->turnSaturation - 2.5) : x.kerbTurns * .18 * 3600 / 1900) / x.flowRate});
        test::near(phase(shared, 6).headway, extensionRate(west).headway, .01); test::near(g.permitted->turnSaturation, 1900 * g.permitted->result.factors.fw * g.permitted->result.factors.fHVg * g.permitted->permittedSaturation / 1900, 1e-6);
    }
}
TEST(nodeanalysis, na35_a_fixed_plan_says_nothing_new) { // NA35
    auto d = eight(); auto& c = d.definition->signalControllers[0]; c.actuated = false; // its fixed plan: the approaches one after another
    const auto r = run(d); const auto j = nodeAnalysisJson(r).dump(); const auto csv = nodeAnalysisCsv(r);
    CHECK(r.nodes[0].groups.size() == 12 && j.find("average") == std::string::npos && j.find("incrementalFactor") == std::string::npos && csv.find("Average") == std::string::npos);
    CHECK(j.find("Ch. 31: pretimed; protected, permitted and protected-permitted lane groups)") != std::string::npos);
    for (const auto& g : r.nodes[0].groups) CHECK(!g.delayFactor);
}
TEST(nodeanalysis, na36_one_ring_and_two) { // NA36
    auto d = eight(); const auto id = d.definition->signalControllers[0].id;
    // The West through movement is the heavy one, the North right turn the light one.
    auto a = *d.network.nodes[0].analysis; for (auto& t : a.turns) { if (t.in == "link-4" && t.out == "link-20") t.vehiclesPerHour = 900; if (t.in == "link-40" && t.out == "link-8") t.vehiclesPerHour = 20; }
    setNodeAnalysis(d, d.network.nodes[0].id, a);
    const auto two = run(d).nodes[0]; CHECK(two.advisories.empty() && two.groups.size() == 12 && two.critical && two.delay); consistent(two, id);
    const auto at = [&](int k) -> const AveragePhase& { return phase(two, k); };
    test::near(at(1).duration, at(1).unbalanced); test::near(at(5).duration, at(5).unbalanced);               // the first of a pair keeps its length
    const double barrier = at(5).unbalanced + at(6).unbalanced; CHECK(barrier > at(1).unbalanced + at(2).unbalanced + 5); // West through leads
    test::near(at(6).duration, at(6).unbalanced); test::near(at(1).duration + at(2).duration, barrier); test::near(at(3).start, barrier); test::near(at(7).start, barrier);
    test::near(at(7).start + at(7).duration, at(8).start); test::near(at(8).start + at(8).duration, two.average->plan.cycle); test::near(at(4).start + at(4).duration, two.average->plan.cycle);
    CHECK(at(7).called < .5 && at(3).called > .8);
    // MAH of a right (far) turn: 2 + (11.5 m + 17.6 ft at 3 % HV)/(1.47 S_a) + 0.05/(1900/3600).
    test::near(at(1).headway, 2 + (11.5 / .3048 + 17.6) / (1.47 * approachSpeed(50 / 1.609344)) + .05 * 3600 / 1900, 1e-9);
    auto one = four(); const auto ring = run(one).nodes[0]; CHECK(ring.advisories.empty() && ring.groups.size() == 12); consistent(ring, id);
    double from = 0; for (const auto& p : ring.average->plan.phases) { test::near(p.start, from); test::near(p.duration, p.unbalanced); from += p.duration; } test::near(ring.average->plan.cycle, from);
    // One ring joins no phases: MAH of phase 6 is Eq. 31-20's mean over its own lane groups, each with its turns' shares.
    std::vector<ExtensionGroup> west; for (const auto& g : ring.groups) if (g.group.inLink == "link-4")
        west.push_back({g.flowRate, 1, 2 + (11.5 / .3048 + 17.6) / (1.47 * approachSpeed(50 / 1.609344)) + (g.farTurns * .05 + g.kerbTurns * .18) / g.flowRate * 3600 / 1900});
    CHECK(west.size() == 3 && west[0].headway != west[1].headway); test::near(phase(ring, 6).headway, extensionRate(west).headway, 1e-9);
    // Two through lanes in one lane group: per lane in g_s and lambda, both in the available capacity.
    auto wide = eight(90, 850); deleteConnector(wide, "connector-50"); for (auto& g : wide.definition->signalControllers[0].groups) g.actuation->simultaneousGapOut = false; const auto lanes = run(wide).nodes[0]; consistent(lanes, id);
    const auto both = std::find_if(lanes.groups.begin(), lanes.groups.end(), [](const auto& g) { return g.group.lanes == 2; });
    CHECK(both != lanes.groups.end() && *both->delayFactor > .05 && *both->delayFactor < .5); const std::vector<ExtensionGroup> pair{{both->flowRate, 2, 2 + (11.5 / .3048 + 17.6) / (1.47 * approachSpeed(50 / 1.609344))}};
    test::near(phase(lanes, 6).extension, greenExtension(extensionRate(pair), 30, phase(lanes, 6).serviceTime).duration, .05);
    // A movement without demand has no result, takes no time and leaves the rest whole; over capacity, the maximum and k 0.5.
    const auto none = run(eight(0)).nodes[0]; CHECK(none.groups.size() == 8 && count(none, "NODE_ANALYSIS_ACTUATED_UNCALLED") == 4 && none.advisories.size() == 4 && none.critical && phase(none, 1).duration == 0);
    const auto full = run(eight(900, 2000, 300)).nodes[0]; test::near(full.average->plan.cycle, 110); for (const auto& g : full.groups) CHECK(*g.delayFactor == .5 && g.result->ratio > 2);
    // In the file: the plan per phase, k per lane group, and the measure that says so.
    const auto j = nodeAnalysisJson(run(d)); const auto& average = j["nodes"][0]["average"];
    CHECK(average["controller"] == id && average["phases"].size() == 8 && average["phases"][5]["number"] == 6 && average["phases"][5]["name"] == "West through" && average["converged"] == true);
    test::near(average["phases"][5]["green"].get<double>(), at(6).green); test::near(average["cycle"].get<double>(), two.average->plan.cycle); test::near(average["phases"][0]["callProbability"].get<double>(), at(1).called);
    CHECK(j["nodes"][0]["laneGroups"][0].contains("incrementalFactor") && j["measure"].get<std::string>().find("average phase durations") != std::string::npos);
    const auto csv = nodeAnalysisCsv(run(d)); const auto from2 = csv.find("# Average phases"); CHECK(from2 != std::string::npos && std::count(csv.begin() + static_cast<std::ptrdiff_t>(from2), csv.end(), '\n') == 10);
}
TEST(nodeanalysis, na37_what_is_refused_and_what_is_told) { // NA37
    const auto told = [](const ProjectDocument& d, const std::string& code, const std::string& where) {
        const auto n = run(d).nodes[0]; bool found = false; for (const auto& i : n.advisories) found = found || (i.code == code && i.path.find(where) != std::string::npos);
        if (!found) { std::printf("missing %s %s\n", code.c_str(), where.c_str()); for (const auto& i : n.advisories) std::printf("  %s %s\n", i.code.c_str(), i.path.c_str()); }
        CHECK(found); return n;
    };
    const auto refused = [&](const ProjectDocument& d, const std::string& code, const std::string& where) {
        const auto n = told(d, code, where); CHECK(n.groups.empty() && n.approaches.empty() && !n.delay && !n.average && !n.critical && count(n, "NODE_ANALYSIS_PARTIAL") == 1);
    };
    const auto actuation = [](ProjectDocument& d, int number) -> PhaseActuation& { return *d.definition->signalControllers[0].groups[static_cast<std::size_t>(number - 1)].actuation; };
    auto d = eight(); setLinkSpeedLimit(d, "link-16", std::nullopt); refused(d, "NODE_ANALYSIS_ACTUATED_SPEED", ": link-16");
    d = eight(); actuation(d, 2).detectorIds.pop_back(); refused(d, "NODE_ANALYSIS_ACTUATED_DETECTOR", "East approach");
    d = eight(); { auto twin = d.network.detectors[0]; twin.id = ""; twin.position -= 20; for (auto& g : d.definition->signalControllers[0].groups) if (g.actuation->detectorIds.front() == d.network.detectors[0].id) { g.actuation->detectorIds.push_back(putDetector(d, twin)); break; } }
    refused(d, "NODE_ANALYSIS_ACTUATED_DETECTOR", "approach");
    d = eight(); { auto away = d.network.signalHeads[0]; away.id = "head-away"; const auto& out = *std::find_if(d.network.links.begin(), d.network.links.end(), [](const auto& l) { return l.id == "link-8"; }); away.lane = {out.id, out.lanes[0].id}; away.position = 60; d.network.signalHeads.push_back(away); }
    refused(d, "NODE_ANALYSIS_ACTUATED_SHARED", "head-away");
    d = eight(); d.definition->signalPrograms.push_back({"own", 0, {{30, SignalColor::green}, {30, SignalColor::red}}}); { auto& h = d.network.signalHeads[0]; h.controllerId.clear(); h.groupNumber = 0; h.programId = "own"; }
    refused(d, "NODE_ANALYSIS_ACTUATED_SHARED", "approach");
    d = eight(); { auto a = *d.network.nodes[0].analysis; a.turns.pop_back(); setNodeAnalysis(d, d.network.nodes[0].id, a); } refused(d, "NODE_ANALYSIS_NO_VOLUME", "North approach");
    d = eight(); for (auto& h : d.network.signalHeads) if (h.groupNumber == 1) h.permittedGroup = 6; refused(d, "NODE_ANALYSIS_ACTUATED", "West approach"); CHECK(count(run(d).nodes[0], "NODE_ANALYSIS_ACTUATED") == 1);
    d = eight(); giveWay(d, false); for (auto& c : d.network.connectors) if (c.id == "connector-51") c.from.laneId = "lane-6"; // two phases from a shared lane
    for (auto& h : d.network.signalHeads) if (h.lane.laneId == "lane-6") { h.groupNumber = 1; h.permittedGroup = 6; } refused(d, "NODE_ANALYSIS_ACTUATED", "West approach");
    d = eight(); giveWay(d, false); for (auto& h : d.network.signalHeads) if (h.groupNumber == 2 && !h.permittedGroup) h.groupNumber = 1; // it would yield in its own phase too
    refused(d, "NODE_ANALYSIS_ACTUATED", "West approach");
    // Told, with a result that does not move; so is a zone on the Connector path that leaves its lane, and a crossing of phases the barrier parts.
    d = eight(); const auto plain = run(d).nodes[0];
    for (auto& x : d.network.detectors) if (x.lane.laneId == "lane-7") { for (const auto& c : d.network.connectors) if (c.id == "connector-51") x.connectorId = connectorPaths(d.network, c)[0].id; x.lane = {}; x.position = 0; }
    for (const char* across : {"connector-55", "connector-58"}) addCrossingAreas(d, "connector-52", across, "connector-52", {3.0, 5.0});
    CHECK(run(d).nodes[0].advisories.empty()); test::near(*run(d).nodes[0].delay, *plain.delay, 1e-12); d = eight();
    d.definition->signalControllers[0].secondMaxTimes = {{0, 3600}}; CHECK(run(d).nodes[0].advisories.empty()); actuation(d, 2).secondMaxGreen = 80;
    test::near(*told(d, "NODE_ANALYSIS_ACTUATED_SECOND", ": ").delay, *plain.delay, 1e-12);
    d = eight(); d.network.detectors[0].delay = 5; test::near(*told(d, "NODE_ANALYSIS_ACTUATED_DELAY", ": ").delay, *plain.delay, 1e-12);
}
TEST(nodeanalysis, na38_maximum_recall_is_a_fixed_plan) { // NA38
    auto d = eight(); auto& c = d.definition->signalControllers[0]; for (auto& g : c.groups) g.actuation->recall = PhaseRecall::maximum;
    d.network.detectors.clear(); for (auto& g : c.groups) g.actuation->detectorIds.clear(); // none needed
    auto fixed = d; auto& f = fixed.definition->signalControllers[0]; f.actuated = false; f.rings = 1; f.cycle = 110; f.offset = 0;
    const double start[]{0, 20, 55, 75, 0, 20, 55, 75}, green[]{15, 30, 15, 30, 15, 30, 15, 30};
    for (std::size_t i = 0; i < 8; ++i) { f.groups[i].greenStart = start[i]; f.groups[i].greenEnd = start[i] + green[i]; }
    auto held = nodeAnalysisJson(run(d))["nodes"][0], plan = nodeAnalysisJson(run(fixed))["nodes"][0]; CHECK(plan["laneGroups"].size() == 12);
    for (auto& g : held["laneGroups"]) { CHECK(g["incrementalFactor"] == .5); g.erase("incrementalFactor"); } CHECK(held.contains("average")); held.erase("average");
    CHECK(held.dump() == plan.dump());
}
