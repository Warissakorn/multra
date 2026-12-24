// D869 (docs/reference/PERMITTED_TURNS.md): a signal head with a second phase, rows PMT1-PMT9.
#include "test.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "../src/core/conflicts.hpp"
#include "../src/core/routes.hpp"
#include "../src/core/signal_actuation.hpp"
#include "../src/model/demand/signal_control.hpp"
#include "../src/model/network/node_membership.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/json.hpp"
#include "../src/project/run.hpp"
#include "../src/runner/batch.hpp"
#include "../tools/eight_phase_network.hpp"
#include <algorithm>
#include <array>
#include <map>
#include <set>
#include <string>

using namespace multra;
namespace {
constexpr auto red = SignalColor::red, amber = SignalColor::amber, green = SignalColor::green;
const PriorityDefaults kDefaults{3, 7};
bool has(const std::vector<ValidationIssue>& issues, const std::string& code, const std::string& path) {
    return std::any_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code && i.path == path; });
}
// One road under two fixed programs: "own" is green 0-10, amber to 13; "second" green from `start` for 10 s, amber 3 s; cycle 60.
Scenario twoPrograms(double start) {
    auto s = test::straight(); s.duration = 60; s.inputs.clear();
    const auto program = [](const std::string& id, double from) {
        return SignalProgram{id, from > 0 ? 60 - from : 0, {{10, green}, {3, amber}, {47, red}}};
    };
    s.signalPrograms = {program("own", 0), program("second", start)};
    s.signalHeads = {{"h", s.segments[0].id, 90, "own", "second"}};
    return s;
}
// A turn (yielding, its area at 98-102, waiting at 90) across a road whose head stands at 60. The turn's head at 80 shows
// "own"; "second" too when `permitted`. The road's head shows `major` for the whole run.
SimState across(bool permitted, SignalColor major, double distance, double speed, double turnAt = 70, double headway = 7) {
    const auto source = test::demo().scenario;
    Scenario s; s.duration = 60; s.timeStep = 0.1;
    s.segments = {{"road", 200, {}}, {"turn", 200, {}}}; s.routes = {{"major", {"road"}}, {"minor", {"turn"}}};
    s.vehicleTypes = source.vehicleTypes; s.behaviours = source.behaviours;
    s.signalPrograms = {{"own", 0, {{60, green}}}, {"second", 0, {{60, red}}}, {"road", 0, {{60, major}}}};
    s.signalHeads = {{"turnHead", "turn", 80, "own", permitted ? "second" : ""}, {"roadHead", "road", 60, "road"}};
    s.conflictZones = {{"zone", {{"road"}, 98, 102}, {{"turn"}, 98, 102}, 90, 6, headway}};
    return test::withVehicles(s, {{1, "major", distance, speed}, {2, "minor", turnAt, 5}});
}
bool blocked(const SimState& s) {
    std::vector<SignalColor> colors; for (std::size_t h = 0; h < 2; ++h) colors.push_back(headColorNow(s, h));
    const auto refs = resolveRefs(*s.scenario, s.vehicles, *s.index);
    return summarizeZones(*s.scenario, *s.index, s.vehicles, refs, occupiedSpans(*s.scenario, s.vehicles, *s.index, refs), &colors).front().majorBlocks;
}
SignalController& controller(ProjectDocument& d) { return d.definition->signalControllers[0]; }
// The eight-phase example; each right turn (1, 3, 5, 7) also goes with its own approach's through phase.
const std::map<int, int> kThrough{{1, 6}, {5, 2}, {3, 8}, {7, 4}};
ProjectDocument example(bool permitted, bool yields = true) {
    auto d = fixture::eightPhaseFourLeg();
    std::vector<std::string> turns;
    if (permitted) for (auto& h : d.network.signalHeads)
        if (const auto at = kThrough.find(h.groupNumber); at != kThrough.end()) { h.permittedGroup = at->second; turns.push_back(h.id); }
    if (yields) for (const auto& id : turns) CHECK(!yieldPermittedTurn(d, id, kDefaults).empty());
    validateDocument(d);
    return d;
}
const NetworkSignalHead& showing(const ProjectDocument& d, int group) {
    return *std::find_if(d.network.signalHeads.begin(), d.network.signalHeads.end(), [&](const auto& h) { return h.groupNumber == group; });
}
}
TEST(permittedturns, pmt1_a_head_is_green_in_either_phase_and_amber_only_when_neither_is) { // PMT1
    const auto changes = [](double start) {
        std::vector<std::pair<double, SignalColor>> out; auto s = createSimulation(twoPrograms(start), 42);
        while (s.time < 45 - 1e-9) {
            s = stepSimulation(std::move(s));
            for (const auto& e : s.events) if (const auto* c = std::get_if<SignalEvent>(&e)) { out.emplace_back(c->time, c->color); CHECK(headColorNow(s, 0) == c->color); }
        }
        return out;
    };
    const auto same = [](const auto& got, const std::vector<std::pair<double, SignalColor>>& want) {
        CHECK(got.size() == want.size());
        for (std::size_t i = 0; i < want.size(); ++i) { test::near(got[i].first, want[i].first); CHECK(got[i].second == want[i].second); }
    };
    same(changes(20), {{10, amber}, {13, red}, {20, green}, {30, amber}, {33, red}});
    same(changes(12), {{10, amber}, {12, green}, {22, amber}, {25, red}}); // the second starts inside the first's amber
    same(changes(5), {{15, amber}, {18, red}});                             // no amber between the two
}
TEST(permittedturns, pmt2_red_is_counted_from_the_later_of_the_two) { // PMT2
    auto s = createSimulation(twoPrograms(20), 42);
    const auto at = [&](double t) { while (s.time < t - 1e-9) s = stepSimulation(std::move(s)); return headRedElapsed(*s.scenario, *s.index, s.actuated, 0, s.tick, s.time); };
    test::near(at(15), 2); test::near(at(40), 7);
}
TEST(permittedturns, pmt3_a_vehicle_that_a_red_will_stop_does_not_hold_the_turn) { // PMT3
    // 10 m/s, 58 m short of the area: 5.8 s, inside the 6 s gap. Its head is 20 m ahead of it.
    CHECK(!blocked(across(true, red, 40, 10)));
    CHECK(blocked(across(true, green, 40, 10)) && blocked(across(true, amber, 40, 10))); // amber may still be run
    CHECK(blocked(across(false, red, 40, 10)));                                          // no second phase: as before D869
    CHECK(blocked(across(true, red, 59, 12)));                                           // 1 m before a red it cannot stop at
    CHECK(blocked(across(true, red, 62, 10)) && blocked(across(true, red, 92, 0))); // past its head
}
TEST(permittedturns, pmt4_a_queue_at_red_does_not_shut_the_turns_own_phase) { // PMT4
    const auto enters = [](bool permitted) {
        auto s = across(permitted, red, 59.5, 0, 84, 45); // standing at its line, which is within the area's headway
        while (s.time < 20 - 1e-9) {
            s = stepSimulation(std::move(s));
            const auto v = std::find_if(s.vehicles.begin(), s.vehicles.end(), [](const auto& x) { return x.id == 2; });
            if (v == s.vehicles.end() || v->distance > 91) return s.time;
        }
        return s.time;
    };
    CHECK(enters(true) < 3); CHECK(enters(false) > 19.9); // without the rule the queue at red shuts the turn's own phase
}
TEST(permittedturns, pmt5_the_crossings_a_turn_must_yield_at_are_found_and_made) { // PMT5
    auto d = example(true, false); const auto& controllers = d.definition->signalControllers;
    const auto turn = showing(d, 1).id;
    const auto found = [&] { return unyieldedCrossings(d.network, controllers, showing(d, 1)); };
    const auto open = found(); CHECK(open.size() == 2); // the opposing road's two through lanes, in phase 2
    for (const auto& x : open) {
        const auto other = std::find_if(d.network.signalHeads.begin(), d.network.signalHeads.end(), [&](const auto& h) { return h.id == x.otherHeadId; });
        CHECK(other->groupNumber == 2 && !x.authored);
    }
    CHECK(unyieldedCrossings(d.network, controllers, showing(d, 2)).empty()); // no second phase
    const auto made = yieldPermittedTurn(d, turn, kDefaults);
    CHECK(made.size() == 2 && found().empty() && yieldPermittedTurn(d, turn, kDefaults).empty()); // once
    for (const auto& a : d.network.rightOfWay.conflictAreas) CHECK(a.priority == ConflictPriority::firstYields && a.first.path == open.front().turn);
    CHECK(d.network.rightOfWay.priorityRules.size() == 2 && d.network.rightOfWay.priorityRules[0].gapTime == 3 && d.network.rightOfWay.priorityRules[0].headway == 7);
    validateDocument(d);
    // The other priority is told, and the command leaves it: it is the author's.
    setConflictControl(d, made[0], "", ConflictPriority::secondYields, 3, 7);
    CHECK(found().size() == 1 && found()[0].authored && yieldPermittedTurn(d, turn, kDefaults).empty());
    deleteConflictArea(d, made[0]); CHECK(found().size() == 1 && !found()[0].authored);
    test::throws([&] { yieldPermittedTurn(d, "nothing", kDefaults); }, "EDIT_UNKNOWN_OBJECT");
    test::throws([&] { yieldPermittedTurn(d, turn, {0, 7}); }, "EDIT_NO_PRIORITY_DEFAULTS");
}
TEST(permittedturns, pmt6_only_phases_green_together_count) { // PMT6
    auto d = example(true, false);
    auto head = showing(d, 1); const auto count = [&] { return unyieldedCrossings(d.network, d.definition->signalControllers, head).size(); };
    CHECK(count() == 2);
    controller(d).rings = 1; CHECK(count() == 0);                          // one ring serves one phase at a time
    for (auto& h : d.network.signalHeads) if (h.groupNumber == 2) h.groupNumber = 6;
    CHECK(count() == 2);                                                   // but both roads may show the same phase
    // Fixed time: the plan's greens decide. The example keeps the split phasing: 2 and 6 are never green together.
    auto fixed = example(true, false); controller(fixed).actuated = false; head = showing(fixed, 1);
    const auto planned = [&] { return unyieldedCrossings(fixed.network, fixed.definition->signalControllers, head).size(); };
    CHECK(planned() == 0);
    auto& groups = controller(fixed).groups; const auto group = [&](int n) { return std::find_if(groups.begin(), groups.end(), [&](const auto& g) { return g.number == n; }); };
    group(2)->greenStart = group(6)->greenStart; group(2)->greenEnd = group(6)->greenEnd; CHECK(planned() == 2);
}
TEST(permittedturns, pmt7_the_example_with_permitted_turns_runs_without_a_collision_and_faster) { // PMT7
    const auto data = test::root() / "data"; const auto d = example(true); const auto snapshot = compileDocument(d, data);
    CHECK(snapshot.scenario.conflictZones.size() == 8);
    auto s = createSimulation(snapshot.scenario, 42);
    const auto& index = *s.index; std::set<std::uint64_t> permitted; // turns that crossed their stop line in the through phase alone
    std::map<std::string, int> own; for (const auto& h : d.network.signalHeads) if (h.permittedGroup) own[h.id] = h.groupNumber;
    const auto phase = [&](int number) { std::size_t i = 0; for (const auto& g : d.definition->signalControllers[0].groups) { if (g.number == number) return i; ++i; } return i; };
    while (s.time < 900 - 1e-9) {
        const auto before = s; s = stepSimulation(std::move(s));
        std::vector<std::array<bool, 2>> inside(s.scenario->conflictZones.size());
        for (const auto& v : s.vehicles) {
            const double rear = v.distance - s.scenario->vehicleTypes[v.typeIndex].length;
            for (const auto& rz : index.routeZones[v.routeIndex]) if (v.distance > rz.entryAt + 1e-9 && rear < rz.exitAt - 1e-9) inside[rz.zoneIndex][rz.role == ZoneRole::minor] = true;
            const auto was = std::find_if(before.vehicles.begin(), before.vehicles.end(), [&](const auto& x) { return x.id == v.id; });
            if (was == before.vehicles.end()) continue;
            for (const auto& at : index.routeHeads[v.routeIndex]) {
                const auto& head = s.scenario->signalHeads[at.headIndex]; const double line = at.partStart + head.position;
                if (const auto n = own.find(head.id); n != own.end() && was->distance <= line && v.distance > line && phaseColor(before.actuated[0], phase(n->second)) == red) permitted.insert(v.id);
            }
        }
        for (const auto& z : inside) CHECK(!(z[0] && z[1])); // never both in one area
    }
    CHECK(permitted.size() > 10);
    const auto delay = [&](const ProjectDocument& x, std::uint32_t seed) {
        const auto snap = compileDocument(x, data); const auto run = runSeed(snap.scenario, evaluationSpec(x, snap, data), seed);
        CHECK(!run.overloaded && run.report.safetyClamps == 0); return *run.report.meanDelay;
    };
    for (const std::uint32_t seed : {42, 43, 44}) CHECK(delay(d, seed) < delay(example(false), seed));
}
TEST(permittedturns, pmt8_the_file_and_its_faults) { // PMT8
    const auto d = example(true); const auto j = documentJson(d);
    CHECK(j["schemaVersion"] == 94 && parseDocument(j) == d);
    const auto plain = documentJson(example(false)); CHECK(plain["schemaVersion"] == 92 && plain.dump().find("permittedGroup") == std::string::npos);
    for (const auto& written : {Json(6), Json(nullptr)}) {
        auto old = plain; old["schemaVersion"] = 93; old["network"]["signalHeads"][0]["permittedGroup"] = written;
        try { (void)parseDocument(old); CHECK(false); }
        catch (const ValidationError& error) { CHECK(has(error.issues, "EDIT_UNSUPPORTED_FIELD", "network.signalHeads[0].permittedGroup")); }
    }
    const auto refused = [&](auto change, const char* code) { auto x = d; change(x.network.signalHeads[0]); test::throws([&] { validateDocument(x); }, code); };
    refused([](auto& h) { h.permittedGroup = h.groupNumber; }, "INVALID_PERMITTED_GROUP");
    refused([](auto& h) { h.permittedGroup = -1; }, "INVALID_PERMITTED_GROUP");
    refused([](auto& h) { h.permittedGroup = 9; }, "UNKNOWN_SIGNAL_GROUP");
    auto s = compileDocument(d, test::root() / "data").scenario; CHECK(validateScenario(s).empty());
    s.signalHeads[2].permittedProgramId = "x"; CHECK(has(validateScenario(s), "UNKNOWN_SIGNAL_PROGRAM", "signalHeads[2].permittedProgramId"));
}
TEST(permittedturns, pmt9_the_second_phase_follows_a_new_number_and_readers_of_one_green_refuse) { // PMT9
    auto d = example(true); const auto id = controller(d).id; const auto head = showing(d, 1).id;
    const auto now = [&] { return *std::find_if(d.network.signalHeads.begin(), d.network.signalHeads.end(), [&](const auto& h) { return h.id == head; }); };
    renumberSignalGroups(d, id, {{6, 8}, {8, 6}, {1, 1}, {2, 2}, {3, 3}, {4, 4}, {5, 5}, {7, 7}}); CHECK(now().groupNumber == 1 && now().permittedGroup == 8);
    test::throws([&] { renumberSignalGroups(d, id, {{1, 1}, {2, 8}}); }, "EDIT_SIGNAL_GROUP_TAKEN"); // 8 is gone, and 2 takes its number
    auto e = example(true); const auto turn = showing(e, 1); std::size_t two = 0;
    Node node; node.id = "node"; node.polygon = {{-40, -40}, {40, -40}, {40, 40}, {-40, 40}};
    const auto m = nodeMembership(e.network, node);
    for (const auto& t : m.turns) two += turnSignalPrograms(e.network, m, t).size() == 2;
    CHECK(two == 4);
}
