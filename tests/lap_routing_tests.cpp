// D824: a decision choice that lands at `toAt`, the core of routeless laps (ROUTELESS_CHANGES §3).
#include <map>
#include "test.hpp"
#include "../src/core/routing.hpp"
#include "../src/core/validate.hpp"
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
// A lap route runs while nothing on it is read once per route; a signal head still is (D824).
TEST(laprouting, a_lap_route_runs_undecorated_and_is_refused_decorated) {
    auto s = ring();
    CHECK(validateScenario(s).empty());
    s.signalHeads = {{"head", "r2", 50, "p"}};
    s.signalPrograms = {{"p", 0, {{30, SignalColor::green}, {30, SignalColor::red}}}};
    bool refused = false;
    for (const auto& issue : validateScenario(s)) refused = refused || (issue.code == "UNSUPPORTED_ROUTE_CYCLE" && issue.path == "routes[0].segmentIds");
    CHECK(refused);
}
