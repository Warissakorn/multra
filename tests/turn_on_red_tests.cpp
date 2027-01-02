// D905 (docs/reference/TURN_ON_RED.md): a kerb-side turn that may pass its red after a full stop, rows TOR1-TOR9.
#include "test.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/core/routes.hpp"
#include "../src/core/turn_on_red.hpp"
#include "../src/model/network/turn_on_red.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/json.hpp"
#include "../src/project/load.hpp"
#include "../src/project/run.hpp"
#include "../src/runner/batch.hpp"
#include "../tools/kedron_study_network.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

using namespace multra;
namespace {
constexpr auto red = SignalColor::red, green = SignalColor::green;
// An approach of 100 m with its head at 99, then a turn of 20 m that joins `exit`, or `ahead`. The road whose vehicles the
// turn meets is 200 m with its own head at 180, and ends where the turn joins. Both heads keep one colour.
Scenario corner(double gapTime, SignalColor mine = red, SignalColor theirs = green) {
    const auto source = test::demo().scenario;
    Scenario s; s.duration = 120; s.timeStep = 0.1;
    s.segments = {{"approach", 100, {"turn", "ahead"}}, {"turn", 20, {"exit"}}, {"ahead", 100, {}}, {"road", 200, {"exit"}}, {"exit", 300, {}}};
    s.routes = {{"turning", {"approach", "turn", "exit"}}, {"through", {"approach", "ahead"}}, {"major", {"road", "exit"}}};
    s.vehicleTypes = source.vehicleTypes; s.behaviours = source.behaviours;
    s.signalPrograms = {{"mine", 0, {{60, mine}}}, {"theirs", 0, {{60, theirs}}}};
    s.signalHeads = {{"head", "approach", 99, "mine"}, {"roadHead", "road", 180, "theirs"}};
    s.priorityRules = {{"merge", "turn", 19, "road", 200, 3, 7}}; // the engine wants every merge arbitrated
    if (gapTime > 0) s.turnsOnRed = {{"head", {"turn"}, gapTime, {{"road", 200, 200}}}};
    return s;
}
// When vehicle `id` passes the head at 99 m, and its lowest speed before; 1e9 when it never does.
struct Passed { double at{1e9}, slowest{1e9}; };
Passed passes(SimState s, std::uint64_t id, double until = 60) {
    Passed out;
    while (s.time < until - 1e-9) {
        s = stepSimulation(std::move(s));
        const auto v = std::find_if(s.vehicles.begin(), s.vehicles.end(), [&](const auto& x) { return x.id == id; });
        if (v == s.vehicles.end()) return out;
        if (v->distance > 99 + 1e-6) { out.at = s.time; return out; }
        out.slowest = std::min(out.slowest, v->speed);
    }
    return out;
}
bool clear(const SimState& s) {
    std::vector<SignalColor> colors; for (std::size_t h = 0; h < 2; ++h) colors.push_back(headColorNow(s, h));
    return redTurnClear(*s.scenario, *s.index, 0, s.vehicles, resolveRefs(*s.scenario, s.vehicles, *s.index), colors, 1);
}
ProjectDocument kedron(bool onRed) {
    auto d = fixture::kedronStudy(test::root() / "studies/spring-hill-kedron");
    if (!onRed) for (auto& h : d.network.signalHeads) h.turnOnRed = 0;
    return d;
}
}
TEST(turnonred, tor1_it_stops_and_then_goes) { // TOR1
    const auto allowed = passes(test::withVehicles(corner(6.2), {{1, "turning", 20, 10}}), 1);
    CHECK(allowed.at < 30 && allowed.slowest == 0);
    CHECK(passes(test::withVehicles(corner(0), {{1, "turning", 20, 10}}), 1).at == 1e9);     // no permission
    CHECK(passes(test::withVehicles(corner(6.2), {{1, "through", 20, 10}}), 1).at == 1e9);   // the same head, straight on
    CHECK(passes(test::withVehicles(corner(6.2, green), {{1, "turning", 20, 10}}), 1).slowest > 1); // green: no stop
}
TEST(turnonred, tor2_each_vehicle_of_a_queue_stops_at_the_line) { // TOR2
    const auto s = test::withVehicles(corner(6.2), {{1, "turning", 60, 10}, {2, "turning", 45, 10}, {3, "through", 30, 10}, {4, "turning", 15, 10}});
    const auto first = passes(s, 1), second = passes(s, 2);
    CHECK(first.slowest == 0 && second.slowest == 0 && second.at > first.at + 1 && second.at < 60);
    CHECK(passes(s, 3).at == 1e9 && passes(s, 4).at == 1e9); // one that goes straight on holds the turn behind it
}
TEST(turnonred, tor3_it_waits_for_what_is_coming) { // TOR3
    const auto with = [](double distance, double speed, SignalColor theirs = green) {
        return clear(test::withVehicles(corner(6.2, red, theirs), {{1, "turning", 98, 0}, {2, "major", distance, speed}}));
    };
    CHECK(!with(190, 10) && !with(150, 10));
    CHECK(with(20, 2));             // 180 m away, it cannot come within 6.2 s
    CHECK(!with(179, 0));           // standing at its green: it may start
    CHECK(with(179, 0, red));       // a red holds it
    CHECK(!with(179, 12, red));     // a red it cannot stop at
    CHECK(!with(181, 0, red));      // past its red
    CHECK(!with(203, 5) && with(215, 5)); // its body at the place, then gone
}
TEST(turnonred, tor4_a_steady_road_keeps_it_until_the_gap) { // TOR4
    std::vector<test::Placement> cars{{1, "turning", 98, 0}};
    for (int i = 0; i < 6; ++i) cars.push_back({static_cast<std::uint64_t>(i + 2), "major", 190 - 30.0 * i, 12});
    const auto s = test::withVehicles(corner(6.2), cars);
    const auto it = passes(s, 1);
    CHECK(it.at > 10 && it.at < 30); // six vehicles 30 m apart at about 12 m/s, then it goes
}
TEST(turnonred, tor5_the_kerb_side_turn_of_either_side_of_the_road) { // TOR5
    const auto d = kedron(true);
    std::map<std::string, std::size_t> turns;
    for (const auto& h : d.network.signalHeads) turns[h.name] = kerbTurns(d.network, h).size();
    std::size_t with = 0; for (const auto& [name, n] : turns) { CHECK(n <= 1); with += n; }
    CHECK(with == 4 && turns["Northbound left signal"] == 0 && turns["Northbound signal, lane 1"] == 1 && turns["Northbound signal, lane 2"] == 0);
    auto other = d.network; other.drivingSide = DrivingSide::left; // the same drawing read on the other side: the left turns
    std::size_t left = 0;
    for (const auto& h : other.signalHeads) { const auto n = kerbTurns(other, h).size(); left += n; CHECK(n == (h.name.find("left") != std::string::npos ? 1U : 0U)); }
    CHECK(left == 4);
}
TEST(turnonred, tor6_it_meets_the_traffic_of_the_road_it_joins) { // TOR6
    const auto s = compileDocument(kedron(true), test::root() / "data").scenario;
    CHECK(s.turnsOnRed.size() == 4);
    for (const auto& t : s.turnsOnRed) {
        CHECK(!t.path.empty() && t.gapTime > 0 && !t.foes.empty());
        for (const auto& f : t.foes) CHECK(f.segmentId != t.path.back());
    }
    CHECK(compileDocument(kedron(false), test::root() / "data").scenario.turnsOnRed.empty());
}
TEST(turnonred, tor7_a_real_junction_runs_with_it) { // TOR7
    const auto data = test::root() / "data";
    const auto run = [&](const ProjectDocument& d) {
        const auto snapshot = compileDocument(d, data);
        return std::pair{aggregate(runSeeds(snapshot.scenario, evaluationSpec(d, snapshot, data), {42, 43})), snapshot};
    };
    const auto [with, snapshot] = run(kedron(true)); const auto [without, old] = run(kedron(false));
    CHECK(with.nodes.size() == 1 && without.nodes.size() == 1);
    std::size_t rights = 0;
    for (std::size_t t = 0; t < with.nodes[0].turns.size(); ++t) {
        CHECK(with.nodes[0].turns[t].unfinished.mean == 0);
        if (*with.nodes[0].turns[t].meanDelay.mean < *without.nodes[0].turns[t].meanDelay.mean - 3) ++rights;
    }
    CHECK(rights >= 2); // the minor road's right turns gain most
    CHECK(*with.safetyClamps.mean <= *without.safetyClamps.mean + 1);
    // Whoever passes a red head turns there, and stood still before it.
    auto s = createSimulation(snapshot.scenario, 42);
    std::map<std::uint64_t, double> slowest, before; std::set<std::uint64_t> onRed;
    while (s.time < 1800 - 1e-9) {
        std::vector<SignalColor> colors; for (std::size_t h = 0; h < s.scenario->signalHeads.size(); ++h) colors.push_back(headColorNow(s, h));
        before.clear(); for (const auto& v : s.vehicles) { before[v.id] = v.distance; if (v.speed == 0) slowest[v.id] = v.distance; }
        s = stepSimulation(std::move(s));
        const auto refs = resolveRefs(*s.scenario, s.vehicles, *s.index);
        for (std::size_t v = 0; v < s.vehicles.size(); ++v) {
            const auto& x = s.vehicles[v]; if (!before.contains(x.id)) continue;
            for (const auto& at : s.index->routeHeads[refs[v].route]) {
                const double line = at.partStart + s.scenario->signalHeads[at.headIndex].position;
                if (!(before[x.id] <= line && x.distance > line + 1e-6) || colors[at.headIndex] != red || at.redTurn == SIZE_MAX) continue;
                onRed.insert(x.id); CHECK(slowest.contains(x.id) && line - slowest[x.id] < 4);
            }
        }
    }
    CHECK(onRed.size() > 5);
}
TEST(turnonred, tor8_the_file) { // TOR8
    auto d = kedron(true);
    const auto j = documentJson(d); CHECK(j["schemaVersion"] == 97 && parseDocument(j) == d);
    CHECK(documentJson(kedron(false))["schemaVersion"] == 95 && documentJson(kedron(false)).dump().find("turnOnRed") == std::string::npos);
    for (const auto& value : {Json(6.2), Json(nullptr)}) {
        auto old = documentJson(kedron(false)); old["schemaVersion"] = 96; old["network"]["signalHeads"][0]["turnOnRed"] = value;
        try { parseDocument(old); CHECK(false); }
        catch (const ValidationError& e) { CHECK(e.issues[0].code == "EDIT_UNSUPPORTED_FIELD" && e.issues[0].path == "network.signalHeads[0].turnOnRed"); }
    }
    for (const double gap : {-1., 61.}) {
        d.network.signalHeads[0].turnOnRed = gap;
        test::throws([&] { validateDocument(d); }, "INVALID_TURN_ON_RED");
    }
    CHECK(loadTurnOnRedGap(test::root() / "data") == 6.2 && loadTurnOnRedGap(test::root() / "nothing") == 0);
}
TEST(turnonred, tor9_a_broken_scenario_is_refused) { // TOR9
    const auto code = [](auto change) { auto s = corner(6.2); change(s.turnsOnRed[0]); const auto issues = turnOnRedIssues(s); return issues.empty() ? std::string{} : issues[0].code; };
    CHECK(code([](auto&) {}).empty());
    CHECK(code([](auto& t) { t.headId = "x"; }) == "UNKNOWN_SIGNAL_HEAD");
    CHECK(code([](auto& t) { t.gapTime = 0; }) == "INVALID_TURN_ON_RED");
    CHECK(code([](auto& t) { t.path = {"x"}; }) == "UNKNOWN_SEGMENT");
    CHECK(code([](auto& t) { t.foes[0].segmentId = "x"; }) == "UNKNOWN_SEGMENT");
    CHECK(code([](auto& t) { t.foes[0].exit = 500; }) == "INVALID_POSITION");
}
