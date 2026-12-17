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
        const auto onAny = [&](const std::vector<std::string>& ids) { return std::any_of(ids.begin(), ids.end(), [&](const auto& id) { return on.contains(id); }); };
        const bool read =
            std::any_of(s.signalHeads.begin(), s.signalHeads.end(), [&](const auto& h) { return on.contains(h.segmentId); }) ||
            std::any_of(s.speedDecisions.begin(), s.speedDecisions.end(), [&](const auto& d) { return on.contains(d.segmentId); }) ||
            std::any_of(s.reducedSpeedAreas.begin(), s.reducedSpeedAreas.end(), [&](const auto& a) { return on.contains(a.segmentId); }) ||
            std::any_of(s.priorityRules.begin(), s.priorityRules.end(), [&](const auto& p) {
                return on.contains(p.yieldSegmentId) || on.contains(p.conflictSegmentId); }) ||
            std::any_of(s.conflictZones.begin(), s.conflictZones.end(), [&](const auto& z) {
                return onAny(z.major.segmentIds) || onAny(z.minor.segmentIds); }) ||
            std::any_of(s.laneChanges.begin(), s.laneChanges.end(), [&](const auto& c) {
                return c.fromRouteId == route.id || c.toRouteId == route.id; }) ||
            std::any_of(s.parkingLots.begin(), s.parkingLots.end(), [&](const auto& lot) {
                return std::find(lot.gateRouteIds.begin(), lot.gateRouteIds.end(), route.id) != lot.gateRouteIds.end() ||
                       std::any_of(lot.exits.begin(), lot.exits.end(), [&](const auto& e) { return e.routeId == route.id; }); }) ||
            lateral || route.circuit;
        if (read) issues.push_back({"UNSUPPORTED_ROUTE_CYCLE", "routes[" + std::to_string(r) + "].segmentIds"});
    }
    return issues;
}
}
