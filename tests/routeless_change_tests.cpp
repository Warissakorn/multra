#include "test.hpp"
#include "../tools/four_leg_network.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/core/route_ties.hpp"
#include "../src/project/demand_catalog.hpp"
#include "../src/project/demand_paths.hpp"
#include "../src/project/run.hpp"
#include <algorithm>
#include <map>
using namespace multra;
// D823 (M3_8_CONTRACT, routeless changes): a routeless vehicle changes lanes by choice, then takes the
// first Connector reached from its new lane (D822). The owner's case: overtaken into a lane with no
// Connector, it may come back and take the other lane's, or leave at its own lane's end (Vissim).
namespace {
const auto data = [] { return test::root() / "data"; };
// Link A, two lanes, 600 m. `kerbConnectors` Connectors leave lane 0 (the kerb lane) at its end, to B
// (and C); lane 1 has none. Every vehicle enters on lane 1. `keys`: LC2013's keys on every behaviour.
ProjectDocument road(bool keys, int kerbConnectors = 1) {
    ProjectDocument d; d.definition = AuthoringDefinition{};
    const auto a = addLink(d, {{0, 0}, {600, 0}}, 2, 3.5);
    const auto b = addLink(d, {{620, -10}, {800, -10}}, 1, 3.5);
    const auto c = addLink(d, {{620, -30}, {800, -60}}, 1, 3.5);
    const auto lane = [&](const std::string& l, std::size_t k) { return fixture::detail::lane(d, l, k); };
    addConnector(d, {a, lane(a, 0)}, {b, lane(b, 0)});
    if (kerbConnectors > 1) addConnector(d, {a, lane(a, 0)}, {c, lane(c, 0)});
    changeRunSettings(d, 300, 0.1);
    auto catalog = resolveDemandCatalog(AuthoringDefinition{}, data());
    for (auto& behaviour : catalog.behaviours) {
        behaviour.amberDeceleration.reset();
        behaviour.speedGainEagerness.reset(); behaviour.acceptedDecelerationTrailingVehicle.reset(); // D841: off unless asked
        if (!keys || behaviour.w74 || behaviour.w99) continue;
        behaviour.acceptedDecelerationTrailingVehicle = 1; behaviour.speedGainEagerness = 1; behaviour.kerbEagerness = 1;
    }
    putDemandCatalog(d, catalog);
    putInput(d, {"in", "", "car", 600, 0, 240, {0, 1}, {}, {}, {}, a});
    return d;
}
bool changeRoute(const std::string& id) { return id.find("/change-") != std::string::npos; }
std::map<std::string, int> arrivals(const Scenario& s) {
    std::map<std::string, int> by;
    runSimulation(s, 42, [&](const SimEvent& e) { if (const auto* a = std::get_if<ArrivedEvent>(&e)) by[a->routeId]++; }, false);
    return by;
}
}
TEST(routelesschange, rc1_spans_onto_the_kerb_lanes_way_only_when_a_behaviour_changes_by_choice) { // RC1
    const auto off = compileDocument(road(false), data()).scenario;
    CHECK(std::none_of(off.routes.begin(), off.routes.end(), [](const auto& r) { return changeRoute(r.id); }));
    CHECK(off.laneChanges.empty()); CHECK(off.routeTies.empty());
    const auto on = compileDocument(road(true), data()).scenario;
    CHECK(validateScenario(on).empty());
    // From the input's lane-1 path onto a route from the kerb lane that takes the Connector to B.
    const auto onto = std::find_if(on.laneChanges.begin(), on.laneChanges.end(), [](const auto& s) {
        return !changeRoute(s.fromRouteId) && changeRoute(s.toRouteId) && s.towardKerb; });
    CHECK(onto != on.laneChanges.end());
    if (onto == on.laneChanges.end()) return;
    const auto& to = *std::find_if(on.routes.begin(), on.routes.end(), [&](const auto& r) { return r.id == onto->toRouteId; });
    CHECK(to.segmentIds.size() >= 3); // kerb-lane section(s), the Connector path, B's lane
    CHECK(on.routeTies.empty());      // one Connector: nothing to draw
}
TEST(routelesschange, rc2_a_vehicle_that_comes_back_takes_the_kerb_lanes_connector) { // RC2
    const auto off = arrivals(compileDocument(road(false), data()).scenario);
    CHECK(off.size() == 1); // every vehicle leaves at lane 1's end
    CHECK(std::none_of(off.begin(), off.end(), [](const auto& a) { return changeRoute(a.first); }));
    const auto on = arrivals(compileDocument(road(true), data()).scenario);
    int viaB = 0;
    for (const auto& [route, n] : on) if (changeRoute(route)) viaB += n;
    CHECK(viaB > 0);
}
TEST(routelesschange, rc3_connectors_reached_together_are_drawn_on_the_change) { // RC3
    const auto s = compileDocument(road(true, 2), data()).scenario;
    CHECK(s.routeTies.size() >= 1);
    if (s.routeTies.empty()) return;
    CHECK(s.routeTies.front().routeIds.size() == 2);
    CHECK(s.routeTies.front().weights == (std::vector<double>{0.5, 0.5}));
    const auto by = arrivals(s);
    for (const auto& id : s.routeTies.front().routeIds) CHECK(by.contains(id) && by.at(id) > 0);
}
TEST(routelesschange, rc4_a_tie_names_known_routes_once_with_positive_weights) { // RC4
    auto s = compileDocument(road(true, 2), data()).scenario;
    CHECK(routeTieIssues(s).empty());
    s.routeTies.push_back({{"nowhere"}, {1}});
    s.routeTies.push_back({{s.routeTies.front().routeIds.front()}, {0}});
    const auto issues = routeTieIssues(s);
    const auto has = [&](const char* code) { return std::any_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code; }); };
    CHECK(has("UNKNOWN_ROUTE")); CHECK(has("INVALID_SHARE")); CHECK(has("DUPLICATE_ID"));
}
