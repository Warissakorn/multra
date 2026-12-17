// D824: a decision choice that lands at `toAt`, the core of routeless laps (ROUTELESS_CHANGES §3).
#include <map>
#include "test.hpp"
#include "../src/core/routing.hpp"
#include "../src/core/validate.hpp"
#include "../src/eval/priority_lines.hpp"
using namespace multra;
namespace {
// A two-segment ring with a way out of r1; "loop" holds the lap (200 m) three times. Its self-switch at
// 400 (the start of the third copy) lands at 200 (the start of the second). No entry, so no merge.
Scenario ring() {
    auto s = test::straight();
    s.segments = {{"r1", 100, {"r2", "out"}}, {"r2", 100, {"r1"}}, {"out", 100, {}}};
    s.routes = {{"loop", {"r1", "r2", "r1", "r2", "r1", "r2"}}, {"away", {"r2", "r1", "out"}}};
    s.inputs.clear();
    RouteDecision lap{"lap", "loop", 400, {}, {{"loop", 1, {}, 200.0}}};
    lap.repeats = true;
    s.routeDecisions = {lap};
    return s;
}
bool any(const SimState& state, auto pred) { return std::any_of(state.events.begin(), state.events.end(), pred); }
}
// L1: the self-switch keeps a vehicle circling for the whole run: no arrival, no clamp, one jump per lap.
TEST(laprouting, a_self_switch_circles_without_arriving) {
    auto state = test::withVehicles(ring(), {{1, "loop", 390, 13}});
    int laps = 0;
    while (state.tick < totalTicks(*state.scenario)) {
        state = stepSimulation(state);
        CHECK(!any(state, [](const auto& e) { return std::holds_alternative<ArrivedEvent>(e); }));
        CHECK(!any(state, [](const auto& e) { return std::holds_alternative<SafetyClampEvent>(e); }));
        laps += static_cast<int>(std::count_if(state.events.begin(), state.events.end(),
            [](const auto& e) { return std::holds_alternative<RoutingEvent>(e); }));
        CHECK(state.vehicles.size() == 1);
        CHECK(state.vehicles[0].distance <= 400 + 1e-9 && state.vehicles[0].distance >= 200 - 1e-9);
    }
    CHECK(laps >= 6); // about 120 s at up to the desired speed over a 200 m lap
}
// L2: a shifted switch onto another route lands at `toAt` with the body on the same segments.
TEST(laprouting, a_shifted_switch_lands_at_its_station) {
    auto s = ring();
    s.routeDecisions = {{"leave", "loop", 210, {}, {{"away", 1, {}, 110.0}}}};
    auto state = stepSimulation(test::withVehicles(s, {{1, "loop", 209, 10}}));
    CHECK(state.scenario->routes[state.vehicles[0].routeIndex].id == "away");
    test::near(state.vehicles[0].distance, 110);
    CHECK(any(state, [](const auto& e) {
        const auto* m = std::get_if<MovedEvent>(&e);
        return m && m->segmentId == "r1" && std::abs(m->position - 10) < 1e-7; }));
    CHECK(state.vehicles[0].passedDecisions.empty() && state.vehicles[0].laneChangeTrace.empty());
    state = test::finish(state);
    CHECK(state.completed == 1);
}
// L3: a shifted choice is valid only where both routes hold the body's segments at the same offset.
TEST(laprouting, a_shifted_choice_must_keep_the_body_on_its_segments) {
    auto s = ring();
    CHECK(routingIssues(s).empty());
    s.routeDecisions = {{"leave", "loop", 210, {}, {{"away", 1, {}, 110.0}}}};
    CHECK(routingIssues(s).empty());
    const auto code = [](const Scenario& x) { const auto i = routingIssues(x); return i.empty() ? std::string{} : i[0].code; };
    s.routeDecisions[0].choices[0].toAt = 50; // r2, not r1
    CHECK(code(s) == "ROUTING_PREFIX_MISMATCH");
    s.routeDecisions[0].choices[0].toAt = 111; // r1, one metre further on
    CHECK(code(s) == "ROUTING_PREFIX_MISMATCH");
    s.segments.push_back({"side", 100, {"r1"}});
    s.routes.push_back({"fromSide", {"side", "r1", "out"}});
    s.routeDecisions[0].choices[0] = {"fromSide", 1, {}, 110.0}; // r1 at 10 m, but "side" behind it
    CHECK(code(s) == "ROUTING_PREFIX_MISMATCH");
    s.routeDecisions[0].choices[0] = {"away", 1, {}, std::nullopt}; // unshifted keeps the full-prefix rule
    CHECK(code(s) == "ROUTING_PREFIX_MISMATCH");
    s = ring();
    s.routeDecisions[0].choices[0].toAt = 400; // a self-switch goes back, never stands still
    CHECK(code(s) == "INVALID_POSITION");
}
// Under perInput a repeating decision is drawn afresh at every passage; a plain one keeps its draw.
TEST(laprouting, a_repeating_decision_draws_afresh_each_lap) {
    auto s = ring();
    s.randomStreams = RandomStreams::perInput;
    s.duration = 600; // a vehicle staying 40 laps at even odds is 2^-40
    s.routeDecisions[0].choices = {{"loop", 1, {}, 200.0}, {"away", 1, {}, 100.0}};
    std::vector<test::Placement> five;
    for (std::uint64_t id = 1; id <= 5; ++id) five.push_back({id, "loop", 10.0 + 40 * static_cast<double>(id - 1), 10});
    CHECK(test::finish(test::withVehicles(s, five)).completed == 5);
    s.routeDecisions[0].repeats = false;
    auto state = test::withVehicles(s, five);
    std::map<std::uint64_t, int> passes;
    while (state.tick < totalTicks(*state.scenario)) {
        state = stepSimulation(state);
        for (const auto& e : state.events)
            if (const auto* r = std::get_if<RoutingEvent>(&e)) {
                ++passes[r->vehicleId];
                CHECK(passes[r->vehicleId] == 1 || r->toRouteId == "loop"); // the same draw every lap
            }
    }
}
// A lap route runs while nothing on it is read once per route; a circuit flag still is (D824-D827).
TEST(laprouting, a_lap_route_runs_undecorated_and_is_refused_decorated) {
    auto s = ring();
    CHECK(validateScenario(s).empty());
    s.routes[0].circuit = true;
    bool refused = false;
    for (const auto& issue : validateScenario(s)) refused = refused || (issue.code == "UNSUPPORTED_ROUTE_CYCLE" && issue.path == "routes[0].segmentIds");
    CHECK(refused);
}
// D825: a signal head on a lap holds the vehicle on every lap, not just the first copy.
TEST(laprouting, a_signal_on_the_lap_holds_on_every_lap) {
    auto s = ring();
    s.signalHeads = {{"head", "r2", 50, "p"}}; // at 150, 350 and 550 on "loop"
    s.signalPrograms = {{"p", 0, {{30, SignalColor::green}, {30, SignalColor::red}}}};
    CHECK(validateScenario(s).empty());
    auto state = test::withVehicles(s, {{1, "loop", 390, 13}, {2, "loop", 300, 13}});
    std::map<std::uint64_t, std::pair<std::string, double>> was;
    int crossings = 0, stops = 0;
    while (state.tick < totalTicks(*state.scenario)) {
        const double start = state.time;
        state = stepSimulation(state);
        // The program has no amber, so a car too near the line at red onset is clamped there (core's report).
        if (any(state, [](const auto& e) { return std::holds_alternative<SafetyClampEvent>(e); }))
            CHECK(std::fmod(start + 1e-9, 60.0) >= 30 && std::fmod(start + 1e-9, 60.0) < 31);
        for (const auto& e : state.events)
            if (const auto* m = std::get_if<MovedEvent>(&e)) {
                const auto before = was.find(m->vehicleId);
                if (before != was.end() && before->second.first == "r2" && before->second.second <= 50 + 1e-9 &&
                    (m->segmentId != "r2" || m->position > 50 + 1e-9)) {
                    ++crossings;
                    CHECK(std::fmod(start + 1e-9, 60.0) < 30); // only on green
                }
                if (m->segmentId == "r2" && m->speed < 0.1 && std::abs(m->position - 50) < 10) ++stops;
                was[m->vehicleId] = {m->segmentId, m->position};
            }
    }
    CHECK(crossings >= 6); // both vehicles pass the head on at least three laps
    CHECK(stops > 0);      // and some lap meets it red
}
// D825: a speed decision on a lap is passed on every lap: two decisions alternate the desired speed.
TEST(laprouting, a_speed_decision_on_the_lap_is_met_every_lap) {
    auto s = ring();
    s.speedDecisions = {{"slow", "r2", 50, {{"car", 6, 6}}}, {"fast", "r1", 50, {{"car", 14, 14}}}};
    CHECK(validateScenario(s).empty());
    auto state = test::withVehicles(s, {{1, "loop", 390, 13}});
    std::vector<double> seen;
    while (state.tick < totalTicks(*state.scenario)) {
        state = stepSimulation(state);
        const double desired = state.vehicles[0].desiredSpeed;
        if (seen.empty() || std::abs(seen.back() - desired) > 1e-9) seen.push_back(desired);
    }
    CHECK(seen.size() >= 7); // 120 s at 6-14 m/s is more than three 200 m laps, two changes each
    for (std::size_t k = 1; k < seen.size(); ++k) CHECK(std::abs(seen[k] - 6) < 1e-9 || std::abs(seen[k] - 14) < 1e-9);
}
// D826: a priority rule whose line is on the lap holds the vehicle on every lap. Here the ring gives way to
// "in", where a car stands at a red head inside the rule's headway, so the ring car waits at its line.
TEST(laprouting, a_priority_rule_on_the_lap_holds_on_every_lap) {
    auto s = ring();
    s.segments.push_back({"in", 50, {"r1"}});
    s.routes.push_back({"enter", {"in", "r1", "out"}});
    s.routeDecisions = {{"lap", "loop", 450, {}, {{"loop", 1, {}, 250.0}}}}; // lines at 200, 400 and 600
    s.priorityRules = {{"rule", "r2", 100, "in", 50, 3, 5}};
    s.signalHeads = {{"head", "in", 49.5, "p"}};
    s.signalPrograms = {{"p", 0, {{120, SignalColor::red}}}};
    CHECK(validateScenario(s).empty());
    auto state = test::withVehicles(s, {{1, "loop", 260, 10}, {2, "enter", 49, 0}});
    state = test::finish(state);
    const auto ring = std::find_if(state.vehicles.begin(), state.vehicles.end(), [](const auto& v) { return v.id == 1; });
    CHECK(ring != state.vehicles.end());
    CHECK(ring->distance > 390 && ring->distance <= 400 + 1e-9); // waiting at the second copy's line, never past it
    CHECK(ring->speed < 0.1);
}
// D827: a conflict zone on the lap admits the vehicle on every lap. The ring is the minor side of a crossing
// whose major area holds a car standing at a red head, so the ring car waits at its line.
TEST(laprouting, a_conflict_zone_on_the_lap_holds_on_every_lap) {
    auto s = ring();
    s.segments.push_back({"cross", 100, {}});
    s.routes.push_back({"crossing", {"cross"}});
    s.routeDecisions = {{"lap", "loop", 450, {}, {{"loop", 1, {}, 250.0}}}}; // r2's lines at 140, 340 and 540
    s.conflictZones = {{"zone", {{"cross"}, 45, 55}, {{"r2"}, 45, 55}, 40, 3, 10}};
    s.signalHeads = {{"head", "cross", 56, "p"}};
    s.signalPrograms = {{"p", 0, {{120, SignalColor::red}}}};
    CHECK(validateScenario(s).empty());
    auto state = test::finish(test::withVehicles(s, {{1, "loop", 260, 10}, {2, "crossing", 52, 0}}));
    const auto ring = std::find_if(state.vehicles.begin(), state.vehicles.end(), [](const auto& v) { return v.id == 1; });
    CHECK(ring != state.vehicles.end());
    CHECK(ring->distance > 330 && ring->distance <= 340 + 1e-9); // waiting at the second copy's line
    CHECK(ring->speed < 0.1);
}
// D827: the priority-line counter counts a lap route's line on every pass, and a lap's jump excludes nothing.
TEST(laprouting, the_priority_line_counter_counts_every_lap) {
    auto s = ring();
    s.segments.push_back({"cross", 100, {}});
    s.routes.push_back({"crossing", {"cross"}});
    s.routeDecisions = {{"lap", "loop", 450, {}, {{"loop", 1, {}, 250.0}}}};
    s.conflictZones = {{"zone", {{"cross"}, 45, 55}, {{"r2"}, 45, 55}, 40, 3, 10}};
    auto state = test::withVehicles(s, {{1, "loop", 260, 10}});
    EvaluationSpec spec; spec.queue = {5 / 3.6, 10 / 3.6, 20}; spec.end = 120;
    PriorityLineAccumulator lines(spec);
    lines.observe(state);
    int passes = 0; double from = state.vehicles[0].distance;
    while (state.tick < totalTicks(s)) {
        state = stepSimulation(std::move(state)); lines.observe(state);
        if (from <= 340 + 1e-9 && state.vehicles[0].distance > 340 + 1e-9) ++passes;
        from = state.vehicles[0].distance;
    }
    CHECK(passes >= 3);
    const auto row = lines.report().rows.front();
    CHECK(row.minorCrossed == static_cast<std::uint64_t>(passes));
    CHECK(row.excluded == 0);
}
// D828: lane changes between two lap routes. On a two-lane ring a car meets a car standing at a red head
// on its lane after its first lap's jump, changes to the other lane by choice and goes round.
TEST(laprouting, a_car_changes_lanes_on_a_later_lap) {
    auto s = test::straight();
    s.segments = {{"a1", 100, {"a2"}}, {"a2", 100, {"a1"}}, {"b1", 100, {"b2"}}, {"b2", 100, {"b1"}}};
    s.routes = {{"A", {"a1", "a2", "a1", "a2", "a1", "a2"}}, {"B", {"b1", "b2", "b1", "b2", "b1", "b2"}}};
    s.inputs.clear();
    for (auto& b : s.behaviours) { b.discretionaryLaneChangeThreshold = 0.5; b.acceptedDecelerationTrailingVehicle = 1; }
    s.laneChanges = {{"A", "B", 0, 600, 0, 600}, {"B", "A", 0, 600, 0, 600}};
    s.routeDecisions = {{"lapA", "A", 450, {}, {{"A", 1, {}, 250.0}}}, {"lapB", "B", 450, {}, {{"B", 1, {}, 250.0}}}};
    s.signalHeads = {{"head", "a2", 50, "p"}}; // at 150, 350 and 550 on A
    s.signalPrograms = {{"p", 0, {{120, SignalColor::red}}}};
    CHECK(validateScenario(s).empty());
    auto state = test::withVehicles(s, {{1, "A", 349, 0}, {2, "A", 440, 10}});
    bool lapped = false, changedAfter = false;
    while (state.tick < totalTicks(*state.scenario)) {
        state = stepSimulation(state);
        CHECK(!any(state, [](const auto& e) { return std::holds_alternative<SafetyClampEvent>(e); }));
        for (const auto& e : state.events) {
            if (const auto* r = std::get_if<RoutingEvent>(&e); r && r->vehicleId == 2) lapped = true;
            if (const auto* c = std::get_if<LaneChangeEvent>(&e); c && c->vehicleId == 2 && lapped) changedAfter = true;
        }
    }
    CHECK(lapped && changedAfter);
    const auto two = std::find_if(state.vehicles.begin(), state.vehicles.end(), [](const auto& v) { return v.id == 2; });
    CHECK(two != state.vehicles.end());
    CHECK(two->distance >= 250 - 1e-9 && two->distance <= 450 + 1e-9);
}
