#include "node_measurement.hpp"
#include "right_of_way.hpp"
#include <algorithm>

namespace multra {
namespace {
constexpr double kSlack = 1e-6; // metres, as nodeMembership's own station tests
const Link* linkOf(const Network& n, const std::string& id) {
    const auto l = std::find_if(n.links.begin(), n.links.end(), [&](const auto& x) { return x.id == id; });
    return l == n.links.end() ? nullptr : &*l;
}
const Connector* connectorOf(const Network& n, const std::string& id) {
    const auto c = std::find_if(n.connectors.begin(), n.connectors.end(), [&](const auto& x) { return x.id == id; });
    return c == n.connectors.end() ? nullptr : &*c;
}
bool has(const std::vector<std::string>& ids, const std::string& id) { return std::find(ids.begin(), ids.end(), id) != ids.end(); }
void add(std::vector<std::string>& ids, const std::string& id) { if (!has(ids, id)) ids.push_back(id); }

SectionLine approachStart(const Network& n, const std::vector<NodeMembership>& nodes, SectionLine line) {
    std::set<std::string> visited;
    while (visited.insert(line.linkId).second) {
        // The last Node this Link leaves before the line ends the walk where it leaves it.
        std::optional<double> left;
        for (const auto& m : nodes)
            for (const auto& out : m.outLegs)
                if (out.linkId == line.linkId && out.station <= line.station + kSlack) left = std::max(left.value_or(0.0), out.station);
        if (left) return {line.linkId, *left};
        const Connector* feeder = nullptr;
        bool one = true;
        for (const auto& c : n.connectors) {
            if (c.to.linkId != line.linkId || c.to.station.value_or(0.0) > line.station + kSlack) continue;
            // Joining part-way, or a second Link, is a merge: the Link carries traffic of its own.
            if (!attachedAtLinkEnd(n, c.to, false) || (feeder && feeder->from.linkId != c.from.linkId)) one = false;
            feeder = &c;
        }
        const bool inNode = feeder && std::any_of(nodes.begin(), nodes.end(), [&](const auto& m) {
            return has(m.connectors, feeder->id) || has(m.links, feeder->from.linkId); });
        const auto* previous = feeder && one && !inNode ? linkOf(n, feeder->from.linkId) : nullptr;
        if (!previous || visited.count(previous->id)) break;
        // Two Connectors may leave one Link at two stations; the walk goes on from the further one.
        double leave = 0;
        for (const auto& c : n.connectors)
            if (c.to.linkId == line.linkId && c.from.linkId == previous->id)
                leave = std::max(leave, c.from.station.value_or(polylineLength(previous->geometry)));
        line = {previous->id, leave};
    }
    return {line.linkId, 0.0};
}
// The lanes of `link` a turn leaves from: its next Connector's, or every lane when it runs on.
std::vector<std::string> leavingLanes(const Link& link, const Connector* next) {
    std::vector<std::string> lanes;
    auto from = link.lanes.begin(); auto to = link.lanes.end();
    if (next) {
        from = std::find_if(link.lanes.begin(), link.lanes.end(), [&](const auto& l) { return l.id == next->from.laneId; });
        to = from + std::min<std::ptrdiff_t>(link.lanes.end() - from, next->fromLaneCount);
    }
    for (; from != to; ++from) lanes.push_back(from->id);
    return lanes;
}
}
std::vector<NodeLegMeasure> nodeLegMeasures(const Network& n, const std::vector<NodeMembership>& memberships, std::size_t node) {
    const auto& m = memberships.at(node);
    std::vector<NodeLegMeasure> result;
    for (const auto& leg : m.inLegs) result.push_back({approachStart(n, memberships, {leg.linkId, leg.station}), {}, {}});
    for (const auto& turn : m.turns) for (const auto& path : turn.paths) {
        auto& measure = result[turn.in];
        std::vector<std::string> heads, lines;
        for (std::size_t k = 0; k < path.size() && heads.empty() && lines.empty(); ++k) {
            const auto& span = path[k];
            if (const auto* link = linkOf(n, span.objectId)) {
                const auto lanes = leavingLanes(*link, k + 1 < path.size() ? connectorOf(n, path[k + 1].objectId) : nullptr);
                // The in-leg's own piece outside the polygon counts too, back to the approach's start.
                const double from = k ? span.from : measure.start.linkId == link->id ? measure.start.station : 0.0;
                const auto within = [&](double s) { return s >= from - kSlack && s <= span.to + kSlack; };
                for (const auto& h : n.signalHeads)
                    if (h.connectorId.empty() && h.lane.linkId == link->id && has(lanes, h.lane.laneId)) {
                        const auto lane = laneGeometry(*link, h.lane.laneId, n.drivingSide);
                        if (within(stationOfClosestPoint(link->geometry, pointAlong(lane, h.position)))) heads.push_back(h.id);
                    }
                for (const auto& w : n.rightOfWay.waitingLines)
                    if (w.point.path.connectorId.empty() && w.point.path.linkId == link->id && has(lanes, w.point.path.laneId) && within(w.point.station))
                        lines.push_back(w.id);
            } else {
                for (const auto& h : n.signalHeads)
                    if (h.connectorId == span.objectId || h.connectorId.starts_with(span.objectId + "/lane-")) heads.push_back(h.id);
                for (const auto& w : n.rightOfWay.waitingLines)
                    if (w.point.path.connectorId == span.objectId) lines.push_back(w.id);
            }
        }
        if (!heads.empty()) for (const auto& id : heads) add(measure.signalHeads, id);
        else for (const auto& id : lines) add(measure.waitingLines, id);
    }
    return result;
}
}
