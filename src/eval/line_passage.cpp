#include "line_passage.hpp"
#include <algorithm>
#include <cmath>

namespace multra {
LinePlaces::LinePlaces(const ScenarioIndex& index, const std::vector<CounterLine>& line) : at_(index.parts.size()) {
    for (std::size_t r = 0; r < at_.size(); ++r)
        for (const auto& part : index.parts[r]) // ascending, so the distances are
            for (const auto& place : line)
                if (part.segmentId == place.segmentId) { at_[r].push_back(part.start + place.position); break; }
}
std::optional<double> LinePlaces::ahead(std::size_t route, double front) const {
    for (const double at : at_[route]) if (!pastLine(front, at)) return at;
    return std::nullopt;
}
double LinePlaces::beforeLanding(const RouteFront& before, const RouteFront& landed) const {
    for (const double p : at_[before.route])
        if (std::abs(p - before.distance) <= 1e-9)
            for (const double q : at_[landed.route])
                if (std::abs(q - landed.distance) <= 1e-9)
                    return landed.distance == q ? p : std::nextafter(p, landed.distance > q ? p + 1 : p - 1);
    return before.distance;
}
bool sameWayToLine(const ScenarioIndex& index, const LinePlaces& line, const RouteFront& a, const RouteFront& b) {
    const auto p = line.ahead(a.route, a.distance), q = line.ahead(b.route, b.distance);
    if (!p || !q || std::abs((*p - a.distance) - (*q - b.distance)) > 1e-9) return false;
    // Back from the line, so a front at a join of two segments reads the same on both routes.
    const auto partAt = [&](std::size_t route, double at) {
        const auto& parts = index.parts[route];
        std::size_t i = 0;
        while (i + 1 < parts.size() && at > parts[i].start + parts[i].length + 1e-9) ++i;
        return i;
    };
    const auto &x = index.parts[a.route], &y = index.parts[b.route];
    for (std::size_t i = partAt(a.route, *p), j = partAt(b.route, *q);; --i, --j) {
        if (x[i].segmentIndex != y[j].segmentIndex) return false;
        if (x[i].start <= a.distance + 1e-9) return true;
        if (i == 0 || j == 0) return false;
    }
}
double landingShift(const Scenario& s, const RoutingEvent& event) {
    for (const auto& d : s.routeDecisions)
        if (d.id == event.decisionId && d.fromRouteId == event.fromRouteId)
            for (const auto& c : d.choices)
                if (c.routeId == event.toRouteId) return c.toAt ? *c.toAt - d.at : 0;
    return 0;
}
std::map<std::uint64_t, RouteFront> frontsBeforeLanding(const SimState& state) {
    std::map<std::uint64_t, RouteFront> result;
    const auto& routes = state.scenario->routes;
    for (const auto& event : state.events) {
        const auto* r = std::get_if<RoutingEvent>(&event);
        if (!r || r->time != state.time) continue; // at the start of a tick it moves the drive's start instead
        const double shift = landingShift(*state.scenario, *r);
        if (shift == 0) continue;
        const auto v = std::find_if(state.vehicles.begin(), state.vehicles.end(), [&](const auto& x) { return x.id == r->vehicleId; });
        const auto from = std::find_if(routes.begin(), routes.end(), [&](const auto& x) { return x.id == r->fromRouteId; });
        if (v != state.vehicles.end() && from != routes.end())
            result[r->vehicleId] = {static_cast<std::size_t>(from - routes.begin()), v->distance - shift};
    }
    return result;
}
std::optional<double> frontAfterLaneChange(const ScenarioIndex& index, const RouteFront& before, std::size_t target, double length) {
    std::optional<double> mapped;
    const double rear = before.distance - length;
    for (const auto* spans : {&index.laneChangesOfRoute[before.route], &index.discretionaryOfRoute[before.route]})
        for (const auto& span : *spans)
            if (span.target == target && rear >= span.fromStart - 1e-9 && before.distance <= span.fromEnd + 1e-9) {
                const double at = mappedOnto(span, before.distance);
                if (mapped && std::abs(*mapped - at) > 1e-9) return std::nullopt;
                mapped = at;
            }
    return mapped;
}
}
