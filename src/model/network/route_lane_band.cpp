// D789: the one answer to "which lanes do this route's vehicles use", for the canvas's route band.
// It reads the same lane family and section expansion the compiler turns into core routes
// (compile.cpp), so the drawing cannot show a lane the run does not use, nor miss one it does.
#include "network.hpp"
#include <algorithm>
#include <cmath>

namespace multra {
std::vector<std::vector<Point>> routeLaneBand(const Network& network, const std::vector<std::string>& objectIds,
                                              std::optional<double> originStation) {
    std::vector<std::vector<Point>> result;
    if (objectIds.empty()) return result;
    const auto table = runtimeSections(network);
    auto family = routeLaneFamily(network, objectIds);
    // Full chains first: an input's chevron is drawn on the front one, and a stub ends at a dead end.
    std::stable_partition(family.begin(), family.end(), [](const auto& chain) { return !chain.stub; });
    // A stub's vehicles change lanes before its dead end and never travel past it, so its band stops
    // there: the same spans and dead ends the compiler hands the core (compile.cpp).
    std::vector<FamilyRoute> members;
    for (std::size_t k = 0; k < family.size(); ++k)
        members.push_back({std::to_string(k), expandRouteSegments(table, family[k].ids), family[k].stub, {}, family[k].joined});
    std::vector<LaneChangeSpan> spans;
    std::vector<RouteDeadEnd> deadEnds;
    try { appendLaneChanges(network, table, members, spans, deadEnds); } catch (const std::exception&) { deadEnds.clear(); }
    // D794: the discretionary changes between full chains, as compile.cpp adds them, so a lane
    // vehicles move onto after they arrive starts where that change is first offered.
    std::vector<DiscretionaryRoute> full;
    for (const auto& member : members) if (!member.stub) full.push_back({member.id, member.segments, {"route"}, {}});
    try { appendDiscretionaryLaneChanges(network, table, full, spans); } catch (const std::exception&) {}
    try { appendChoicesOntoStubs(network, table, members, deadEnds, spans); } catch (const std::exception&) {} // D797
    const Link* first = nullptr;
    for (const auto& link : network.links) if (link.id == objectIds.front()) first = &link;
    for (std::size_t k = 0; k < family.size(); ++k) {
        const auto& chain = family[k];
        std::vector<Point> drawn;
        const auto append = [&](const std::vector<Point>& part) {
            for (const auto& point : part)
                if (drawn.empty() || std::hypot(point.x - drawn.back().x, point.y - drawn.back().y) > 1e-9)
                    drawn.push_back(point);
        };
        // The COMPILED chain: it joins a Link where a Connector arrives and leaves it where the next
        // object departs, so a mid-body arrival or exit draws no lane the vehicles never travel.
        for (const auto& id : members[k].segments) {
            for (const auto& section : table.sections) if (section.id == id) append(section.geometry);
            for (const auto& path : table.paths) if (path.id == id) {
                // Display tessellation only; travel positions and lengths use the equation.
                if (path.equation) { std::vector<Point> shown; for (int j = 0; j <= 64; ++j) shown.push_back(equationPoint(*path.equation, j / 64.)); append(shown); }
                else append(path.geometry);
            }
        }
        if (chain.stub && drawn.size() > 1)
            for (const auto& end : deadEnds) if (end.routeId == members[k].id && end.at > 0 && end.at < polylineLength(drawn))
                drawn = polylineSpan(drawn, 0, end.at);
        // D792: a joined chain is a lane vehicles change into on a later Link. It starts where the
        // first change onto it is offered, never at that Link's start upstream of the route's arrival
        // (cut after the dead end, which counts from the chain's start).
        if (chain.joined && drawn.size() > 1) {
            std::optional<double> entry;
            for (const auto& span : spans) if (span.toRouteId == members[k].id) entry = std::min(entry.value_or(span.toStart), span.toStart);
            if (entry && *entry > 0 && *entry < polylineLength(drawn)) drawn = polylineSpan(drawn, *entry, polylineLength(drawn));
        }
        // A positioned origin: the chains that start on the first Link begin at its station.
        if (originStation && first && !chain.joined && !chain.ids.empty() && drawn.size() > 1)
            for (const auto& lane : first->lanes) if (lane.id == chain.ids.front()) {
                std::vector<Point> geometry;
                try { geometry = laneGeometry(*first, lane.id, network.drivingSide); } catch (const std::exception&) { break; }
                drawn = polylineSpan(drawn, matchedStation(first->geometry, geometry, *originStation), polylineLength(drawn));
                break;
            }
        if (drawn.size() > 1) result.push_back(std::move(drawn));
    }
    return result;
}
}
