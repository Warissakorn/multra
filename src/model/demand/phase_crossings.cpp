#include "signal_control.hpp"
#include <algorithm>
#include <cmath>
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
namespace {
double greenLag(const SignalController& c, const SignalGroup& a, const SignalGroup& b) {
    const double lag = std::fmod(b.greenStart - a.greenStart, c.cycle);
    return lag < 0 ? lag + c.cycle : lag;
}
bool greenTogether(const SignalController& c, int a, int b) {
    if (a == b) return true;
    if (c.actuated) return c.rings == 2 && a >= 1 && b >= 1 && a <= 8 && b <= 8 && (a <= 4) != (b <= 4) && (a - 1) % 4 / 2 == (b - 1) % 4 / 2;
    const auto group = [&](int n) { return std::find_if(c.groups.begin(), c.groups.end(), [&](const auto& g) { return g.number == n; }); };
    const auto x = group(a), y = group(b);
    if (x == c.groups.end() || y == c.groups.end() || !(c.cycle > 0)) return false;
    const double first = signalGroupGreen(c, *x), second = signalGroupGreen(c, *y);
    return first > 0 && second > 0 && (greenLag(c, *x, *y) < first - 1e-9 || greenLag(c, *y, *x) < second - 1e-9);
}
// The Link a head's traffic arrives on: two turns off one approach part, they do not cross.
std::string approachOf(const Network& n, const NetworkSignalHead& h) {
    if (h.connectorId.empty()) return h.lane.linkId;
    for (const auto& c : n.connectors) if (h.connectorId == c.id || h.connectorId.starts_with(c.id + "/")) return c.from.linkId;
    return {};
}
}
std::vector<UnyieldedCrossing> unyieldedCrossings(const Network& n, const std::vector<SignalController>& controllers, const NetworkSignalHead& head) {
    std::vector<UnyieldedCrossing> out;
    const auto c = std::find_if(controllers.begin(), controllers.end(), [&](const auto& x) { return x.id == head.controllerId; });
    if (!head.permittedGroup || c == controllers.end()) return out;
    std::vector<Way> own; waysPast(n, head, own);
    for (const auto& h : n.signalHeads) {
        if (h.id == head.id || h.controllerId != head.controllerId || approachOf(n, h) == approachOf(n, head)) continue;
        const bool prior = greenTogether(*c, head.permittedGroup, h.groupNumber);
        if (!prior && !(h.permittedGroup && greenTogether(*c, head.permittedGroup, h.permittedGroup))) continue;
        std::vector<Way> others; waysPast(n, h, others);
        for (const auto& a : own) for (const auto& b : others) {
            if (a.path == b.path || std::any_of(out.begin(), out.end(), [&](const auto& x) { return x.turn == a.path && x.other == b.path; })) continue;
            for (const auto& o : crossingOverlaps(n, a.path, b.path)) {
                if (o.status != SurfaceOverlap::Status::overlap || o.first.to <= a.from || o.second.to <= b.from ||
                    belowConflictMinimum(o.first.to - o.first.from, o.second.to - o.second.from)) continue;
                const bool authored = authoredCovers(n, a.path, b.path, o);
                // Of two permitted turns either may give way; an undetermined area is refused by the run itself.
                const bool yields = authored && std::none_of(n.rightOfWay.conflictAreas.begin(), n.rightOfWay.conflictAreas.end(), [&](const auto& x) {
                    const bool first = x.first.path == a.path && x.second.path == b.path, second = x.second.path == a.path && x.first.path == b.path;
                    if (x.kind != ConflictKind::crossing || (!first && !second)) return false;
                    return prior && x.priority != (first ? ConflictPriority::firstYields : ConflictPriority::secondYields); });
                if (!yields) out.push_back({h.id, a.path, b.path, o, authored});
            }
        }
    }
    return out;
}
}
