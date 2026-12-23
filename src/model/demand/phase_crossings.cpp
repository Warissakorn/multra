#include "signal_control.hpp"
#include "../network/right_of_way.hpp"
#include <algorithm>
#include <map>

namespace multra {
namespace {
// A path traffic takes past a head: the head's own lane or path, and every Connector path that leaves the lane after it.
struct Way { ControlPathRef path; double from{}; LaneReference to; };
void waysPast(const Network& n, const NetworkSignalHead& h, std::vector<Way>& ways) {
    if (h.connectorId.empty()) ways.push_back({{h.lane.linkId, h.lane.laneId, {}, {}, {}}, h.position, {}});
    for (const auto& c : n.connectors) {
        const bool leaves = h.connectorId.empty() && c.from.linkId == h.lane.linkId && (!c.from.station || *c.from.station >= h.position);
        if (!leaves && !(h.connectorId == c.id || h.connectorId.starts_with(c.id + "/"))) continue;
        for (const auto& p : connectorPaths(n, c))
            if (leaves ? p.from.laneId == h.lane.laneId : h.connectorId == p.id || h.connectorId == c.id)
                ways.push_back({{{}, {}, c.id, p.from.laneId, p.to.laneId}, leaves ? 0 : h.position, p.to});
    }
}
bool meet(const Network& n, const Way& a, const Way& b) {
    if (a.path == b.path || (!a.path.linkId.empty() && a.path.linkId == b.path.linkId)) return false;
    if (!a.to.linkId.empty() && a.to.linkId == b.to.linkId && a.to.laneId == b.to.laneId) return true; // one lane receives both
    const auto pieces = crossingOverlaps(n, a.path, b.path);
    return std::any_of(pieces.begin(), pieces.end(), [&](const auto& o) {
        return o.status == SurfaceOverlap::Status::overlap && o.first.to > a.from && o.second.to > b.from &&
               !belowConflictMinimum(o.first.to - o.first.from, o.second.to - o.second.from);
    });
}
}
std::vector<std::pair<int, int>> crossingPhases(const Network& n, const SignalController& c, const std::vector<NetworkSignalHead>& heads) {
    std::vector<std::pair<int, int>> out;
    if (!c.actuated || c.rings != 2) return out;
    std::map<int, std::vector<Way>> ways;
    for (const auto& g : c.groups) for (const auto& h : heads)
        if (g.number >= 1 && g.number <= 8 && h.controllerId == c.id && h.groupNumber == g.number) waysPast(n, h, ways[g.number]);
    for (const auto& [a, first] : ways) for (const auto& [b, second] : ways) {
        if (a > 4 || b <= 4 || (a - 1) / 2 != (b - 5) / 2) continue; // one of each ring, on one side of the barrier
        if (std::any_of(first.begin(), first.end(), [&](const auto& x) {
                return std::any_of(second.begin(), second.end(), [&](const auto& y) { return meet(n, x, y); }); }))
            out.emplace_back(a, b);
    }
    return out;
}
}
