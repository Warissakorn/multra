#include "route_ties.hpp"
#include "random_streams.hpp"
#include <cmath>
#include <limits>
#include <map>

namespace multra {
namespace {
std::size_t slot(const Scenario& s, const std::string& id) {
    for (std::size_t r = 0; r < s.routes.size(); ++r) if (s.routes[r].id == id) return r;
    return s.routes.size();
}
}
std::vector<ValidationIssue> routeTieIssues(const Scenario& s) {
    std::vector<ValidationIssue> issues;
    std::map<std::string, std::size_t> seen;
    for (std::size_t i = 0; i < s.routeTies.size(); ++i) {
        const auto& tie = s.routeTies[i];
        const auto path = "routeTies[" + std::to_string(i) + "]";
        if (tie.routeIds.empty() || tie.weights.size() != tie.routeIds.size()) issues.push_back({"INVALID_SHARE", path});
        for (const double w : tie.weights)
            if (!(std::isfinite(w) && w > 0)) { issues.push_back({"INVALID_SHARE", path + ".weights"}); break; }
        for (const auto& id : tie.routeIds) {
            if (slot(s, id) == s.routes.size()) issues.push_back({"UNKNOWN_ROUTE", path + ".routeIds"});
            if (!seen.try_emplace(id, i).second) issues.push_back({"DUPLICATE_ID", path + ".routeIds"});
        }
    }
    return issues;
}
void indexRouteTies(const Scenario& s, ScenarioIndex& index) {
    index.tieOfRoute.assign(s.routes.size(), std::numeric_limits<std::size_t>::max());
    for (std::size_t i = 0; i < s.routeTies.size(); ++i)
        for (const auto& id : s.routeTies[i].routeIds)
            if (const auto r = slot(s, id); r < s.routes.size()) index.tieOfRoute[r] = i;
}
std::uint32_t drawRouteTie(const Scenario& s, const ScenarioIndex& index, const Vehicle& vehicle, std::uint32_t route,
                           std::uint64_t tick, std::uint32_t seed) {
    if (route >= index.tieOfRoute.size() || index.tieOfRoute[route] >= s.routeTies.size()) return route;
    const auto& tie = s.routeTies[index.tieOfRoute[route]];
    double sum = 0;
    for (const double w : tie.weights) sum += w;
    const double draw = sum * detail::hashedUniform(seed, detail::traitIdentity(vehicle.id, vehicle.streamKey, vehicle.ordinal),
        static_cast<std::uint32_t>(tick), detail::streamKey('T', tie.routeIds.front())); // D830: a lap's jump clears the trace
    double cumulative = 0;
    for (std::size_t m = 0; m < tie.routeIds.size(); ++m) {
        cumulative += tie.weights[m];
        if (draw < cumulative || m + 1 == tie.routeIds.size())
            if (const auto r = slot(s, tie.routeIds[m]); r < s.routes.size()) return static_cast<std::uint32_t>(r);
    }
    return route;
}
}
