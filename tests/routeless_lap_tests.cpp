#include "test.hpp"
#include "../tools/four_leg_network.hpp"
#include "../src/project/demand_paths.hpp"
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/project/demand_catalog.hpp"
#include "../src/project/run.hpp"
#include "../src/core/routes.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "right_of_way_fixture.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>
using namespace multra;
// D829 (ROUTELESS_CHANGES §3): a routeless input whose walk comes round runs as lap routes. Vehicles follow
// the first Connector reached on every lap; Connectors reached together are drawn afresh at every pass.
namespace {
const auto data = [] { return test::root() / "data"; };
// Entry Link E feeds a one-lane ring R1 -> R2 -> R1. With `exit`, R2's lane end also has a Connector to X,
// reached together with the one back to R1, so every pass draws between them.
struct Ring { ProjectDocument d; std::string e, r1, r2, x; };
Ring ring(bool exit, double duration = 600) {
    Ring w;
    w.d.definition = AuthoringDefinition{};
    auto& d = w.d;
    w.e = addLink(d, {{-200, 0}, {0, 0}}, 1, 3.5);
    w.r1 = addLink(d, {{20, 0}, {220, 0}}, 1, 3.5);
    w.r2 = addLink(d, {{220, 80}, {20, 80}}, 1, 3.5);
    if (exit) w.x = addLink(d, {{0, 120}, {-200, 120}}, 1, 3.5);
    const auto lane = [&](const std::string& l) { return fixture::detail::lane(d, l, 0); };
    addConnector(d, {w.e, lane(w.e)}, {w.r1, lane(w.r1)});
    addConnector(d, {w.r1, lane(w.r1)}, {w.r2, lane(w.r2)});
    addConnector(d, {w.r2, lane(w.r2)}, {w.r1, lane(w.r1)});
    if (exit) addConnector(d, {w.r2, lane(w.r2)}, {w.x, lane(w.x)});
    changeRunSettings(d, duration, 0.1);
    putInput(d, {"in", "", "car", 600, 0, 120, {}, {}, {}, {}, w.e});
    return w;
}
struct Tally { int arrived{}, clamps{}, departed{}, stay{}, leave{}, laps{}; };
Tally tally(const Scenario& s, std::uint64_t seed) {
    Tally t;
    runSimulation(s, seed, [&](const SimEvent& e) {
        if (std::holds_alternative<ArrivedEvent>(e)) ++t.arrived;
        if (std::holds_alternative<DepartedEvent>(e)) ++t.departed;
        if (std::holds_alternative<SafetyClampEvent>(e)) ++t.clamps;
        if (const auto* r = std::get_if<RoutingEvent>(&e)) {
            if (r->decisionId.find("/lap") != std::string::npos) ++t.laps;
            if (r->decisionId.find("/tie-") != std::string::npos) ++(r->toRouteId == r->fromRouteId ? t.stay : t.leave);
        }
    }, false);
    return t;
}
}
TEST(routelesslap, l4_a_ring_without_exit_circles_to_the_end) { // L4
    const auto c = compileDocument(ring(false).d, data());
    CHECK(validateScenario(c.scenario).empty());
    const auto t = tally(c.scenario, 42);
    CHECK(t.departed > 0);
    CHECK(t.laps > t.departed); // the jump: each vehicle passes it more than once
    CHECK(t.arrived == 0);      // no way out: nobody leaves
    CHECK(t.clamps == 0);
}
TEST(routelesslap, l5_a_draw_at_every_pass_sends_about_half_out) { // L5
    const auto c = compileDocument(ring(true).d, data());
    CHECK(validateScenario(c.scenario).empty());
    // Each vehicle reaching R2's end draws: stays (the lap route) or leaves (an exit route), half each.
    int stay = 0, leave = 0;
    for (std::uint64_t seed = 42; seed <= 51; ++seed) {
        const auto t = tally(c.scenario, seed);
        CHECK(t.clamps == 0);
        stay += t.stay; leave += t.leave;
    }
    const int n = stay + leave;
    CHECK(n > 100);
    CHECK(stay > 0); // somebody went round at least once more
    // Binomial(n, 0.5): 99 % two-sided band, z = 2.576.
    const double band = 2.576 * std::sqrt(n * 0.25);
    CHECK(std::abs(leave - n * 0.5) <= band);
}
TEST(routelesslap, l7_a_loop_under_a_placed_decision_is_still_refused) { // L7
    auto w = ring(true);
    RoutingDecision decision; decision.linkId = w.r1; decision.name = "On the ring";
    decision.routes = {{"", 1, w.r2}}; // every pass back on R1 meets the decision again
    putRoutingDecision(w.d, decision);
    test::throws([&] { compileDocument(w.d, data()); }, "ROUTELESS_CYCLE");
}
TEST(routelesslap, l6_a_signal_and_a_priority_rule_on_the_ring_hold_on_every_lap) { // L6
    auto w = ring(true);
    // Cycle 60 s: green 0-25 s, amber 3 s, red the rest. The head stands 100 m along R1.
    SignalController controller{"", "Ring", 60, 0, {}};
    controller.groups.push_back({1, "Ring", 0, 25, 3});
    NetworkSignalHead head;
    head.lane = {w.r1, fixture::detail::lane(w.d, w.r1, 0)};
    head.position = 100; head.controllerId = putSignalController(w.d, controller); head.groupNumber = 1;
    putSignalHead(w.d, head);
    const auto c = compileDocument(w.d, data());
    CHECK(validateScenario(c.scenario).empty());
    // The lap route meets the head and the merge's give-way rule once per lap copy, a lap apart.
    const auto index = buildScenarioIndex(c.scenario);
    CHECK(c.scenario.priorityRules.size() == 1);
    CHECK(index.routeHeads.at(0).size() == 4);
    CHECK(index.routeRules.at(0).size() == 4);
    if (index.routeHeads.at(0).size() == 4) {
        const double lap = index.routeHeads[0][1].partStart - index.routeHeads[0][0].partStart;
        for (std::size_t k = 1; k < 4; ++k) CHECK(std::abs(index.routeRules[0][k].partStart - index.routeRules[0][k - 1].partStart - lap) < 1e-6);
    }
    // Run: nobody crosses on red and nothing clamps, on any lap.
    int red = 0, clamps = 0, laps = 0;
    runSimulation(c.scenario, 42, [&](const SimEvent& e) {
        if (std::holds_alternative<RedRunningEvent>(e)) ++red;
        if (std::holds_alternative<SafetyClampEvent>(e)) ++clamps;
        if (const auto* r = std::get_if<RoutingEvent>(&e); r && r->decisionId.find("/lap") != std::string::npos) ++laps;
    }, false);
    CHECK(laps > 0); // vehicles did come round past the jump
    CHECK(red == 0); CHECK(clamps == 0);
}
namespace {
// A two-lane ring, lane by lane: E -> R1 -> R2 -> R1, and an exit X from R2's kerb lane, reached together
// with its way back onto R1. Every vehicle enters on lane 1, which has no way out: only a change leaves.
ProjectDocument twoLaneRing(bool keys) {
    ProjectDocument d; d.definition = AuthoringDefinition{};
    const auto e = addLink(d, {{-200, 0}, {0, 0}}, 2, 3.5);
    const auto r1 = addLink(d, {{20, 0}, {320, 0}}, 2, 3.5);
    const auto r2 = addLink(d, {{320, 120}, {20, 120}}, 2, 3.5);
    const auto x = addLink(d, {{0, 160}, {-200, 160}}, 1, 3.5);
    const auto lane = [&](const std::string& l, std::size_t k) { return fixture::detail::lane(d, l, k); };
    for (std::size_t k = 0; k < 2; ++k) {
        addConnector(d, {e, lane(e, k)}, {r1, lane(r1, k)});
        addConnector(d, {r1, lane(r1, k)}, {r2, lane(r2, k)});
        addConnector(d, {r2, lane(r2, k)}, {r1, lane(r1, k)});
    }
    addConnector(d, {r2, lane(r2, 0)}, {x, lane(x, 0)});
    changeRunSettings(d, 600, 0.1);
    auto catalog = resolveDemandCatalog(AuthoringDefinition{}, data());
    for (auto& behaviour : catalog.behaviours) {
        behaviour.amberDeceleration.reset();
        behaviour.speedGainEagerness.reset(); behaviour.acceptedDecelerationTrailingVehicle.reset(); // D841: off unless asked
        if (!keys || behaviour.w74 || behaviour.w99) continue;
        behaviour.acceptedDecelerationTrailingVehicle = 1; behaviour.speedGainEagerness = 1; behaviour.kerbEagerness = 1;
    }
    putDemandCatalog(d, catalog);
    putInput(d, {"in", "", "car", 600, 0, 120, {0, 1}, {}, {}, {}, e});
    return d;
}
}
TEST(routelesslap, l8_a_vehicle_on_a_ring_changes_lanes_and_leaves_on_a_later_lap) { // L8
    const auto off = compileDocument(twoLaneRing(false), data()).scenario;
    CHECK(off.laneChanges.empty());
    const auto s = compileDocument(twoLaneRing(true), data()).scenario;
    CHECK(validateScenario(s).empty());
    CHECK(!s.laneChanges.empty());
    int changes = 0, afterJump = 0, arrived = 0, clamps = 0;
    for (std::uint64_t seed = 42; seed <= 46; ++seed) {
        std::set<std::uint64_t> jumped;
        runSimulation(s, seed, [&](const SimEvent& e) {
            if (const auto* r = std::get_if<RoutingEvent>(&e); r && r->decisionId.find("/lap") != std::string::npos) jumped.insert(r->vehicleId);
            if (const auto* c = std::get_if<LaneChangeEvent>(&e)) { ++changes; if (jumped.contains(c->vehicleId)) ++afterJump; }
            if (std::holds_alternative<ArrivedEvent>(e)) ++arrived;
            if (std::holds_alternative<SafetyClampEvent>(e)) ++clamps;
        }, false);
    }
    CHECK(changes > 0);
    CHECK(afterJump > 0); // changes still happen once a vehicle has come round
    CHECK(arrived > 0); // lane 1 has no way out: every arrival changed lanes first
    CHECK(clamps == 0);
}
TEST(routelesslap, l9_a_conflict_area_at_the_ring_merge_runs) { // L9, owner on #187
    auto w = ring(true);
    takeOverMerge(w.d, rowfixture::mergeAt(w.d, 2), rowfixture::kDefaults); // the merge onto R1 made an authored conflict area
    const auto c = compileDocument(w.d, data());
    CHECK(!c.scenario.conflictZones.empty());
    const auto issues = validateScenario(c.scenario);
    CHECK(issues.empty());
    if (!issues.empty()) return;
    const auto t = tally(c.scenario, 42);
    CHECK(t.laps > 0); CHECK(t.clamps == 0); CHECK(t.arrived > 0);
}
