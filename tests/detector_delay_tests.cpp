// D868 (docs/reference/SIGNAL_ACTUATION.md §13): a detector's delay, rows ACT45-ACT50. Times are worked by hand from §4 with
// minimum 5 s, passage 2 s, amber 3 s and all-red 1 s.
#include "test.hpp"
#include "../src/commands/appearance_commands.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/detector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/core/signal_actuation.hpp"
#include "../src/model/demand/signal_control.hpp"
#include "../src/project/json.hpp"
#include "../src/project/run.hpp"
#include <algorithm>
#include <limits>
#include <map>
#include <string>

using namespace multra;
namespace {
// Two roads that never meet, a head at 100 m on each; road a starts green, and a zone of b calls it away.
Scenario roads(double delay, double from = 90, double to = 100) {
    auto s = test::straight();
    s.segments = {{"a", 150, {}}, {"b", 150, {}}}; s.routes = {{"ra", {"a"}}, {"rb", {"b"}}}; s.inputs.clear();
    s.detectors = {{"a-det", "a", 90, 100}, {"b-det", "b", from, to, delay}};
    s.actuatedControllers = {{"c", {{"a", 5, 20, 2, 3, 1, PhaseRecall::none, {"a-det"}}, {"b", 5, 20, 2, 3, 1, PhaseRecall::none, {"b-det"}}}}};
    s.signalHeads = {{"ha", "a", 100, "a"}, {"hb", "b", 100, "b"}};
    return s;
}
// When the head first shows the colour; -1 when it does not by `until`.
double first(SimState state, const std::string& head, SignalColor color, double until) {
    while (state.time < until - 1e-9) {
        state = stepSimulation(std::move(state));
        for (const auto& e : state.events) if (const auto* s = std::get_if<SignalEvent>(&e); s && s->signalId == head && s->color == color) return s->time;
    }
    return -1;
}
SimState driving(const Scenario& s, const std::vector<test::Placement>& all) {
    auto state = test::withVehicles(s, all);
    for (auto& v : state.vehicles) v.desiredSpeed = v.speed;
    return state;
}
bool has(const std::vector<ValidationIssue>& issues, const std::string& code, const std::string& path) {
    return std::any_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code && i.path == path; });
}
}
TEST(detectordelay, act45_a_standing_vehicle_calls_when_its_delay_is_over) { // ACT45
    // On the zone from the first tick (0.1 s). At once: a ends at its minimum. After 7 s: at 7.1 s, and b is green 4 s later.
    const auto at = [](double delay, const char* head, SignalColor color) { return first(test::withVehicles(roads(delay), {{1, "rb", 99.5, 0}}), head, color, 20); };
    test::near(at(0, "ha", SignalColor::amber), 5.0); test::near(at(3, "ha", SignalColor::amber), 5.0); // over before the minimum
    test::near(at(7, "ha", SignalColor::amber), 7.1); test::near(at(7, "hb", SignalColor::green), 11.1);
}
TEST(detectordelay, act46_a_vehicle_that_drives_on_within_the_delay_makes_no_call) { // ACT46
    // 10 m/s over a 10 m zone: about 1.5 s. Of two, the second comes after a break, so the times do not add up.
    const auto called = [](double delay) {
        auto s = driving(roads(delay, 20, 30), {{1, "rb", 15, 10}});
        bool any = false; for (int i = 0; i < 40; ++i) { s = stepSimulation(std::move(s)); any = any || s.actuated[0].calls[1]; }
        return any;
    };
    CHECK(called(0)); CHECK(called(1)); CHECK(!called(2));
    const auto two = [](double delay) {
        auto s = roads(delay, 60, 70); s.segments[1].length = 400; s.signalHeads[1].position = 390;
        auto state = driving(s, {{1, "rb", 55, 10}, {2, "rb", 35, 10}}); // 2 s apart: the zone is empty for about half a second
        int occupied = 0; bool any = false;
        for (int i = 0; i < 50; ++i) { state = stepSimulation(std::move(state)); occupied += occupiedDetectors(state)[1]; any = any || state.actuated[0].calls[1]; }
        CHECK(occupied > 25); return any;
    };
    CHECK(two(1)); CHECK(!two(2));
}
TEST(detectordelay, act47_a_delay_never_holds_back_the_extension_of_a_green) { // ACT47
    const auto end = [](double delay) {
        auto s = roads(0); s.detectors[0].delay = delay;
        return first(driving(s, {{1, "ra", 60, 10}, {2, "rb", 99.5, 0}}), "ha", SignalColor::amber, 20);
    };
    CHECK(end(0) > 6); test::near(end(9), end(0)); // extended past the minimum by the vehicle, with either
}
TEST(detectordelay, act48_a_zone_cut_into_parts_is_one_zone) { // ACT48
    // 20 m across a section boundary at 4 m/s: 6 s over the whole, under 4 s over each part.
    auto s = roads(5); s.segments = {{"a", 150, {}}, {"b", 100, {"c"}}, {"c", 100, {}}}; s.routes[1] = {"rb", {"b", "c"}};
    s.detectors = {{"a-det", "a", 90, 100}, {"b-det", "b", 90, 100, 5}, {"b-det/part-2", "c", 0, 10, 5, "b-det"}};
    s.actuatedControllers[0].phases[1].detectorIds = {"b-det", "b-det/part-2"}; s.signalHeads[1] = {"hb", "c", 90, "b"};
    const auto called = [](const Scenario& scenario) {
        auto state = driving(scenario, {{1, "rb", 88, 4}}); bool any = false;
        for (int i = 0; i < 90; ++i) { state = stepSimulation(std::move(state)); any = any || state.actuated[0].calls[1]; }
        return any;
    };
    CHECK(called(s)); s.detectors[2].whole.clear(); CHECK(!called(s));
}
TEST(detectordelay, act49_the_clock_is_state_and_a_run_without_a_delay_has_none) { // ACT49
    auto s = roads(4); s.inputs = {{"ia", "ra", "car", 900, 0, 60}, {"ib", "rb", "car", 600, 0, 60}};
    auto one = createSimulation(s, 42); bool clock = false;
    for (int t = 0; t < 300; ++t) { one = stepSimulation(std::move(one)); clock = clock || checkpointJson(one).contains("detectorSince"); }
    auto resumed = one; for (int t = 0; t < 300; ++t) { one = stepSimulation(std::move(one)); resumed = stepSimulation(std::move(resumed)); }
    CHECK(clock && checkpointJson(one) == checkpointJson(resumed) && one.detectorSince == resumed.detectorSince);
    auto broken = one; broken.detectorSince.clear(); broken.tick = 1; test::throws([&] { stepSimulation(broken); }, "detectorSince");
    auto plain = createSimulation(roads(0), 42); CHECK(plain.detectorSince.empty() && !checkpointJson(stepSimulation(plain)).contains("detectorSince"));
    for (const double bad : {-1., 0.25, std::numeric_limits<double>::quiet_NaN()}) CHECK(has(validateScenario(roads(bad)), "INVALID_SIGNAL_TIMING", "detectors[1].delay"));
    auto lost = roads(1); lost.detectors[1].whole = "nope"; CHECK(has(validateScenario(lost), "UNKNOWN_DETECTOR", "detectors[1].whole"));
}
TEST(detectordelay, act50_a_project_keeps_the_delay) { // ACT50
    ProjectDocument d; d.definition = AuthoringDefinition{}; d.definition->duration = 60; d.definition->timeStep = 0.1;
    const auto link = addLink(d, {{0, 0}, {200, 0}}, 1, 3.5), feeder = addLink(d, {{40, 30}, {70, 5}}, 1, 3.5);
    const auto lane = [&](const std::string& id) { return LaneReference{id, editableLink(d, id).lanes[0].id}; };
    addConnector(d, lane(feeder), {link, lane(link).laneId, 85});
    const auto id = putDetector(d, {"", "", lane(link), "", 80, 10});
    SignalController c; c.actuated = true; c.groups = {{1, "", 0, 0, 3, PhaseActuation{5, 20, 2, 1, PhaseRecall::none, true, {id}}}};
    putSignalHead(d, {"", lane(link), 95, "", "", "", putSignalController(d, c), 1});
    putInput(d, {"", putRoute(d, {"", {link}}), "car", 60, 0, 60});
    const auto plain = documentJson(d); CHECK(plain["schemaVersion"] == 91 && !plain["network"]["detectors"][0].contains("delay"));
    d.network.detectors[0].delay = 5; const auto j = documentJson(d);
    CHECK(j["schemaVersion"] == 93 && j["network"]["detectors"][0]["delay"] == 5 && parseDocument(j) == d);
    for (const int version : {91, 92}) for (const auto& value : {Json(5), Json(nullptr)}) {
        auto old = plain; old["schemaVersion"] = version; old["network"]["detectors"][0]["delay"] = value;
        try { (void)parseDocument(old); CHECK(false); } catch (const ValidationError& e) { CHECK(has(e.issues, "EDIT_UNSUPPORTED_FIELD", "network.detectors[0].delay")); }
    }
    // Both parts of the cut zone carry it, on the first one's clock.
    const auto run = compileDocument(d, test::root() / "data").scenario;
    CHECK(run.detectors.size() == 2 && run.detectors[0].delay == 5 && run.detectors[1].delay == 5);
    CHECK(run.detectors[0].whole.empty() && run.detectors[1].whole == run.detectors[0].id);
    auto copy = d; duplicateObjects(copy, {link}, {0, 60}); CHECK(copy.network.detectors.size() == 2 && copy.network.detectors[1].delay == 5);
    d.network.detectors[0].delay = 0.25; CHECK(has(signalControlIssues(d.network, *d.definition), "INVALID_SIGNAL_TIMING", "detectors[0].delay"));
    d.network.detectors[0].delay = -1; CHECK(has(validateNetwork(d.network), "INVALID_SIGNAL_TIMING", "detectors[0].delay"));
}
