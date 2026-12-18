// ROUTE_JOINED_LANES (D809-D810): routes whose lanes join part way along, from the owner's #178 file.
#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/project/run.hpp"
#include "../src/core/simulation.hpp"
#include "../src/model/network/network.hpp"
#include <map>
using namespace multra;
namespace {
// The owner's #178 shape (D808): a 1-lane Link A feeds lane 2 of a 3-lane Link B; Link C leaves B
// from lane 0, so every car must change twice on B. With `twice`, C has 3 lanes, is entered on
// lane 0, and E leaves it from lane 2: a second Link of changes.
struct Net { ProjectDocument d; std::string a, b, c, e, route; };
Net net(bool twice) {
    Net n; auto& d = n.d; d.definition = AuthoringDefinition{};
    changeRunSettings(d, 600, 0.1);
    n.a = addLink(d, {{0, 0}, {60, 0}}, 1, 3.5);
    n.b = addLink(d, {{70, 0}, {270, 0}}, 3, 3.5);
    n.c = addLink(d, {{280, 0}, {480, 0}}, twice ? 3 : 1, 3.5);
    const auto lane = [&](const std::string& link, std::size_t k) {
        for (const auto& l : d.network.links) if (l.id == link) return l.lanes[k].id;
        return std::string{}; };
    const auto ab = addConnector(d, {n.a, lane(n.a, 0)}, {n.b, lane(n.b, 2)});
    const auto bc = addConnector(d, {n.b, lane(n.b, 0)}, {n.c, lane(n.c, 0)});
    std::vector<std::string> objects{n.a, ab, n.b, bc, n.c};
    if (twice) {
        n.e = addLink(d, {{490, 0}, {690, 0}}, 1, 3.5);
        objects.push_back(addConnector(d, {n.c, lane(n.c, 2)}, {n.e, lane(n.e, 0)}));
        objects.push_back(n.e);
    }
    n.route = putRoute(d, {"", objects});
    return n;
}
// How many vehicles left the run, and how many of them were last on a route not ending on `lane`.
struct Left { int total{}, elsewhere{}; };
Left leftOn(const Scenario& s, const std::string& lane, double until) {
    auto state = createSimulation(s, 1);
    std::map<std::uint64_t, std::size_t> last;
    Left left;
    while (state.time < until) {
        state = stepSimulation(std::move(state));
        std::map<std::uint64_t, std::size_t> now;
        for (const auto& v : state.vehicles) now[v.id] = v.routeIndex;
        for (const auto& [id, route] : last)
            if (!now.contains(id)) {
                ++left.total;
                const auto& end = state.scenario->routes[route].segmentIds.back();
                if (end != lane && end.rfind(lane + "/", 0) != 0) ++left.elsewhere;
            }
        last = std::move(now);
    }
    return left;
}
}
// BA312 (D809): an input with no route on A and a routing decision on A sending it all along the
// route. Before D809 the decision was dropped (no lane runs from A to C without a change) and the
// cars ran on to the end of B's lane 2 and left the network there.
TEST(joinedroute, ba312_a_decision_onto_a_route_whose_lanes_join_later_is_followed) {
    auto n = net(false);
    VehicleInput input; input.vehicleTypeId = "car"; input.vehiclesPerHour = 600; input.endTime = 300; input.linkId = n.a;
    putInput(n.d, input);
    RoutingDecision decision; decision.linkId = n.a; decision.position = 20; decision.routes = {{n.route, 1.0, {}, {}}};
    putRoutingDecision(n.d, decision);
    const auto s = compileDocument(n.d, test::root() / "data").scenario;
    std::string cLane;
    for (const auto& l : n.d.network.links) if (l.id == n.c) cLane = l.lanes[0].id;
    const auto left = leftOn(s, cLane, 300);
    CHECK(left.total > 20);
    CHECK(left.elsewhere == 0); // before D809: every car left at the end of B's lane 2
}
// BA313 (D809): the same route given to the input directly, as before D809: unchanged.
TEST(joinedroute, ba313_the_same_route_on_the_input_still_runs) {
    auto n = net(false);
    VehicleInput input; input.vehicleTypeId = "car"; input.vehiclesPerHour = 600; input.endTime = 300; input.routeId = n.route;
    putInput(n.d, input);
    const auto s = compileDocument(n.d, test::root() / "data").scenario;
    std::string cLane;
    for (const auto& l : n.d.network.links) if (l.id == n.c) cLane = l.lanes[0].id;
    const auto left = leftOn(s, cLane, 300);
    CHECK(left.total > 20);
    CHECK(left.elsewhere == 0);
}
// BA314 (D810): a route that changes lanes on two successive Links -- lane 2 to lane 0 on B, then
// lane 0 to lane 2 on C -- has lane chains, so the Route tool accepts it (the owner's connector-29,
// refused before D810).
TEST(joinedroute, ba314_a_route_changing_lanes_on_two_successive_links_has_lane_chains) {
    auto n = net(true);
    const auto& route = n.d.definition->routes.back();
    CHECK(!routeLaneChains(n.d.network, route.segmentIds).empty());
    const auto family = routeLaneFamily(n.d.network, route.segmentIds);
    int stubs = 0, joinedFull = 0;
    for (const auto& c : family) { stubs += c.stub; joinedFull += c.joined && !c.stub; }
    CHECK(stubs >= 2);       // A's lane on B, and the lane it takes on C
    CHECK(joinedFull >= 1);  // C's lane 2 on to E
}
// BA315 (D810): cars on that route reach E, none left at a lane's end.
TEST(joinedroute, ba315_cars_on_that_route_reach_the_last_link) {
    auto n = net(true);
    VehicleInput input; input.vehicleTypeId = "car"; input.vehiclesPerHour = 600; input.endTime = 300; input.routeId = n.route;
    putInput(n.d, input);
    const auto s = compileDocument(n.d, test::root() / "data").scenario;
    std::string eLane;
    for (const auto& l : n.d.network.links) if (l.id == n.e) eLane = l.lanes[0].id;
    const auto left = leftOn(s, eLane, 600);
    CHECK(left.total >= 45);
    CHECK(left.elsewhere == 0);
}
// BA316 (D810): the owner's #178 shape, one Link of changes, keeps exactly its three chains.
TEST(joinedroute, ba316_one_link_of_changes_keeps_its_family) {
    auto n = net(false);
    const auto family = routeLaneFamily(n.d.network, n.d.definition->routes.back().segmentIds);
    CHECK(family.size() == 3);
    int stubs = 0, joined = 0;
    for (const auto& c : family) { stubs += c.stub; joined += c.joined; }
    CHECK(stubs == 2); CHECK(joined == 2);
}
namespace {
// The owner's #179 shape (D812): A (1 lane) feeds lane 2 of B (3 lanes) part way along; B's end
// leads on lane 2 to C (3 lanes), which D leaves from lane 0; D comes back onto B's lane 0 at its
// start, and E leaves B from lane 2 before A joins. The route passes B twice and changes lanes on
// C and on B's second pass.
struct Loop { ProjectDocument d; std::string e, route; };
Loop loop() {
    Loop n; auto& d = n.d; d.definition = AuthoringDefinition{};
    changeRunSettings(d, 900, 0.1);
    const auto a = addLink(d, {{150, -100}, {150, -10}}, 1, 3.5);
    const auto b = addLink(d, {{0, 0}, {300, 0}}, 3, 3.5);
    const auto c = addLink(d, {{310, 0}, {500, 0}, {500, 100}}, 3, 3.5);
    const auto dd = addLink(d, {{490, 110}, {-50, 110}, {-50, 10}}, 1, 3.5);
    n.e = addLink(d, {{100, -10}, {100, -150}}, 1, 3.5);
    const auto lane = [&](const std::string& link, std::size_t k) {
        for (const auto& l : d.network.links) if (l.id == link) return l.lanes[k].id;
        return std::string{}; };
    const auto ab = addConnector(d, {a, lane(a, 0)}, {b, lane(b, 2), 160.0});
    const auto bc = addConnector(d, {b, lane(b, 2)}, {c, lane(c, 2)});
    const auto cd = addConnector(d, {c, lane(c, 0)}, {dd, lane(dd, 0)});
    const auto db = addConnector(d, {dd, lane(dd, 0)}, {b, lane(b, 0)});
    const auto be = addConnector(d, {b, lane(b, 2), 90.0}, {n.e, lane(n.e, 0)});
    n.route = putRoute(d, {"", {a, ab, b, bc, c, cd, dd, db, b, be, n.e}});
    return n;
}
}
// BA317 (D812): that route has lane chains, so the Route tool accepts the Connector off B's second
// pass (the owner's connector-38, refused on #179). Before D812 the run on B's second pass matched
// A's chain from the first pass and dropped the chain that leaves by E.
TEST(joinedroute, ba317_a_route_changing_lanes_on_a_link_it_passes_again_has_lane_chains) {
    auto n = loop();
    const auto& ids = n.d.definition->routes.back().segmentIds;
    CHECK(ids.size() == 11);
    CHECK(!routeLaneChains(n.d.network, ids).empty());
}
// BA318 (D812): cars on that route reach E.
TEST(joinedroute, ba318_cars_on_that_route_reach_the_link_after_the_second_pass) {
    auto n = loop();
    VehicleInput input; input.vehicleTypeId = "car"; input.vehiclesPerHour = 600; input.endTime = 300; input.routeId = n.route;
    putInput(n.d, input);
    const auto s = compileDocument(n.d, test::root() / "data").scenario;
    std::string eLane;
    for (const auto& l : n.d.network.links) if (l.id == n.e) eLane = l.lanes[0].id;
    const auto left = leftOn(s, eLane, 900);
    CHECK(left.total >= 20);
    CHECK(left.elsewhere == 0);
}
// BA319 (D812): an input with no route on A and a routing decision there sending it all along that
// route, as in the owner's file: cars reach E.
TEST(joinedroute, ba319_a_decision_onto_a_route_passing_a_link_twice_is_followed) {
    auto n = loop();
    VehicleInput input; input.vehicleTypeId = "car"; input.vehiclesPerHour = 600; input.endTime = 300;
    input.linkId = n.d.definition->routes.back().segmentIds.front();
    putInput(n.d, input);
    RoutingDecision decision; decision.linkId = input.linkId; decision.position = 20; decision.routes = {{n.route, 1.0, {}, {}}};
    putRoutingDecision(n.d, decision);
    const auto s = compileDocument(n.d, test::root() / "data").scenario;
    std::string eLane;
    for (const auto& l : n.d.network.links) if (l.id == n.e) eLane = l.lanes[0].id;
    const auto left = leftOn(s, eLane, 900);
    CHECK(left.total >= 20);
    CHECK(left.elsewhere == 0);
}
namespace {
// BA320 (D814): a one-lane loop. A joins L at 160 m; D leaves L's end and comes back onto L's start;
// X leaves L at 90 m. The route passes L twice on its only lane.
struct OneLane { ProjectDocument d; std::string a, x, route; };
OneLane oneLane() {
    OneLane n; auto& d = n.d; d.definition = AuthoringDefinition{};
    changeRunSettings(d, 900, 0.1);
    n.a = addLink(d, {{150, -100}, {150, -10}}, 1, 3.5);
    const auto l = addLink(d, {{0, 0}, {300, 0}}, 1, 3.5);
    const auto dd = addLink(d, {{310, 10}, {310, 110}, {-50, 110}, {-50, 10}}, 1, 3.5);
    n.x = addLink(d, {{100, -10}, {100, -150}}, 1, 3.5);
    const auto lane = [&](const std::string& link) {
        for (const auto& k : d.network.links) if (k.id == link) return k.lanes[0].id;
        return std::string{}; };
    const auto al = addConnector(d, {n.a, lane(n.a)}, {l, lane(l), 160.0});
    const auto ld = addConnector(d, {l, lane(l)}, {dd, lane(dd)});
    const auto dl = addConnector(d, {dd, lane(dd)}, {l, lane(l)});
    const auto lx = addConnector(d, {l, lane(l), 90.0}, {n.x, lane(n.x)});
    n.route = putRoute(d, {"", {n.a, al, l, ld, dd, dl, l, lx, n.x}});
    return n;
}
}
// BA320 (D814): a routing decision onto a route that comes back onto the same lane is followed,
// as the route on an input is. Before D814 the decision's walk called the repeated lane a cycle.
TEST(joinedroute, ba320_a_decision_onto_a_route_passing_a_lane_twice_is_followed) {
    auto n = oneLane();
    VehicleInput input; input.vehicleTypeId = "car"; input.vehiclesPerHour = 600; input.endTime = 300; input.linkId = n.a;
    putInput(n.d, input);
    RoutingDecision decision; decision.linkId = n.a; decision.position = 20; decision.routes = {{n.route, 1.0, {}, {}}};
    putRoutingDecision(n.d, decision);
    for (const auto& issue : runDiagnostics(n.d, test::root() / "data")) CHECK(issue.code != "ROUTELESS_CYCLE");
    const auto compiled = compileDocument(n.d, test::root() / "data");
    std::string xLane;
    for (const auto& l : n.d.network.links) if (l.id == n.x) xLane = l.lanes[0].id;
    const auto left = leftOn(compiled.scenario, xLane, 900);
    CHECK(left.total >= 20);
    CHECK(left.elsewhere == 0);
}
