#include "laps.hpp"
#include "lateral.hpp"
#include <algorithm>
#include <set>

namespace multra {
bool drivesASectionTwice(const Route& route) {
    return std::set<std::string>(route.segmentIds.begin(), route.segmentIds.end()).size() != route.segmentIds.size();
}
std::vector<ValidationIssue> lapRouteIssues(const Scenario& s) {
    std::vector<ValidationIssue> issues;
    const bool lateral = lateralSwitch(s.behaviours);
    for (std::size_t r = 0; r < s.routes.size(); ++r) {
        const auto& route = s.routes[r];
        if (!drivesASectionTwice(route)) continue;
        const std::set<std::string> on(route.segmentIds.begin(), route.segmentIds.end());
        const auto stub = [&](const std::string& id) {
            return std::any_of(s.routeDeadEnds.begin(), s.routeDeadEnds.end(), [&](const auto& d) { return d.routeId == id; }); };
        const bool read =
            // D828: spans between full routes are read by distance; a stub's dead end and its swap partners
            // (lane_swap.cpp) still find a lane by its first part on a route.
            std::any_of(s.laneChanges.begin(), s.laneChanges.end(), [&](const auto& c) {
                return (c.fromRouteId == route.id || c.toRouteId == route.id) && (stub(c.fromRouteId) || stub(c.toRouteId)); }) ||
            stub(route.id) ||
            std::any_of(s.parkingLots.begin(), s.parkingLots.end(), [&](const auto& lot) {
                return std::find(lot.gateRouteIds.begin(), lot.gateRouteIds.end(), route.id) != lot.gateRouteIds.end() ||
                       std::any_of(lot.exits.begin(), lot.exits.end(), [&](const auto& e) { return e.routeId == route.id; }); }) ||
            lateral || route.circuit;
        if (read) issues.push_back({"UNSUPPORTED_ROUTE_CYCLE", "routes[" + std::to_string(r) + "].segmentIds"});
    }
    return issues;
}
}
