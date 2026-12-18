#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/project/run.hpp"
#include <algorithm>
#include <set>
using namespace multra;
// D795: the owner's #173 screenshots. A racetrack: L runs north, a bend takes it onto R running
// south, and a bend brings R back onto L's start. A stem In arrives on L at 100 m; Out leaves L at
// 50 m, upstream of that arrival. A route from In to Out has to go round and pass L twice.
namespace {
struct Track { ProjectDocument d; std::string in, out, l, r, cIn, cOut, cTop, cBottom; };
Track track() {
    Track t; t.d.definition = AuthoringDefinition{};
    auto& d = t.d;
    t.l = addLink(d, {{0, 0}, {0, 200}}, 1, 3.5);
    t.r = addLink(d, {{30, 200}, {30, 0}}, 1, 3.5);
    t.in = addLink(d, {{-100, 120}, {-6, 100}}, 1, 3.5);
    t.out = addLink(d, {{-6, 45}, {-100, 25}}, 1, 3.5);
    const auto lane = [&](const std::string& id) {
        for (const auto& link : d.network.links) if (link.id == id) return link.lanes.front().id;
        return std::string{};
    };
    t.cIn = addConnector(d, {t.in, lane(t.in)}, {t.l, lane(t.l), 100.0});
    t.cOut = addConnector(d, {t.l, lane(t.l), 50.0}, {t.out, lane(t.out)});
    t.cTop = addConnector(d, {t.l, lane(t.l)}, {t.r, lane(t.r)});
    t.cBottom = addConnector(d, {t.r, lane(t.r)}, {t.l, lane(t.l)});
    changeRunSettings(d, 300, 0.1);
    return t;
}
}
TEST(routerevisit, a_route_goes_round_rather_than_back_against_travel) {
    const auto t = track();
    const std::vector<std::string> loop{t.cIn, t.l, t.cTop, t.r, t.cBottom, t.l, t.cOut, t.out};
    // The forcing: Out's Connector really leaves L upstream of where In's arrives.
    CHECK(*t.d.network.connectors[1].from.station < *t.d.network.connectors[0].to.station);
    CHECK(routeChainTo(t.d.network, {t.in}, t.out) == loop);
    // Once on L past 100 m, the Connector at 50 m is behind the vehicle.
    const auto after = routeContinuations(t.d.network, {t.in, t.cIn, t.l});
    CHECK(std::find(after.begin(), after.end(), t.cOut) == after.end());
    // Back on L from its start, the same Connector is ahead, and a third pass never is.
    const auto again = routeContinuations(t.d.network, {t.in, t.cIn, t.l, t.cTop, t.r, t.cBottom, t.l});
    CHECK(std::find(again.begin(), again.end(), t.cOut) != again.end());
    CHECK(std::find(again.begin(), again.end(), t.cTop) == again.end());
    // D798: a Link passed twice may be the destination, round the loop.
    CHECK(routeChainTo(t.d.network, {t.in, t.cIn, t.l, t.cTop, t.r}, t.l) == std::vector<std::string>({t.cBottom, t.l}));
}
TEST(routerevisit, a_route_ending_on_its_second_pass_stops_where_the_first_came_in) {
    auto t = track();
    const auto route = putRoute(t.d, {"", {t.in, t.cIn, t.l, t.cTop, t.r, t.cBottom, t.l}});
    putInput(t.d, {"in", route, "car", 300, 0, 300, {}, {}, {}, {}, {}});
    const auto snapshot = compileDocument(t.d, test::root() / "data");
    CHECK(!snapshot.scenario.routes.empty());
    const auto& lane = t.d.network.links.front().lanes.front().id; // L's one lane: cut at 50 m and 100 m
    for (const auto& r : snapshot.scenario.routes) {
        CHECK(std::set<std::string>(r.segmentIds.begin(), r.segmentIds.end()).size() == r.segmentIds.size());
        // The second pass ends on L's [50, 100] section: where the first pass came in.
        CHECK(r.segmentIds.back() == lane + "/sec-2");
    }
    int arrived = 0;
    runSimulation(snapshot.scenario, 42, [&](const SimEvent& e) { if (std::get_if<ArrivedEvent>(&e)) ++arrived; }, false);
    CHECK(arrived > 0);
}
TEST(routerevisit, the_loop_compiles_without_a_repeated_section_and_runs) {
    auto t = track();
    std::vector<std::string> ids{t.in};
    for (const auto& id : routeChainTo(t.d.network, {t.in}, t.out)) ids.push_back(id);
    const auto route = putRoute(t.d, {"", ids});
    putInput(t.d, {"in", route, "car", 300, 0, 300, {}, {}, {}, {}, {}});
    const auto snapshot = compileDocument(t.d, test::root() / "data");
    CHECK(!snapshot.scenario.routes.empty());
    for (const auto& r : snapshot.scenario.routes)
        CHECK(std::set<std::string>(r.segmentIds.begin(), r.segmentIds.end()).size() == r.segmentIds.size());
    int arrived = 0;
    runSimulation(snapshot.scenario, 42, [&](const SimEvent& e) { if (std::get_if<ArrivedEvent>(&e)) ++arrived; }, false);
    CHECK(arrived > 0);
}
