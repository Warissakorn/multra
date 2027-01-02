#include "turn_on_red.hpp"
#include "right_of_way.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>

namespace multra {
namespace {
const Link* linkOf(const Network& n, const std::string& id) {
    const auto at = std::find_if(n.links.begin(), n.links.end(), [&](const auto& x) { return x.id == id; });
    return at == n.links.end() ? nullptr : &*at;
}
// The angle from `from`'s travel where the Connector leaves it to `to`'s where it arrives; positive to the left.
double turnAngle(const Network& n, const Connector& c) {
    const auto *from = linkOf(n, c.from.linkId), *to = linkOf(n, c.to.linkId);
    if (!from || !to) return 0;
    const auto a = directionAlong(from->geometry, c.from.station.value_or(polylineLength(from->geometry)), true);
    const auto b = directionAlong(to->geometry, c.to.station.value_or(0), false);
    return std::atan2(a.x * b.y - a.y * b.x, a.x * b.x + a.y * b.y);
}
ControlPathRef reference(const Connector& c, const ConnectorPath& p) { return {{}, {}, c.id, p.from.laneId, p.to.laneId}; }
struct Box { double left{1e300}, bottom{1e300}, right{-1e300}, top{-1e300}; };
Box around(const Connector& c, double margin) {
    Box box;
    for (const auto& p : c.geometry) {
        box.left = std::min(box.left, p.x - margin); box.right = std::max(box.right, p.x + margin);
        box.bottom = std::min(box.bottom, p.y - margin); box.top = std::max(box.top, p.y + margin);
    }
    return box;
}
bool apart(const Box& a, const Box& b) { return a.right < b.left || b.right < a.left || a.top < b.bottom || b.top < a.bottom; }
// Half the width of a Connector's lanes at most, whichever way they lie.
double reach(const Connector& c) { return 5.0 * std::max(c.fromLaneCount, c.toLaneCount); }
template <class Visit> void eachKerbTurn(const Network& n, const NetworkSignalHead& head, Visit visit) {
    for (const auto& c : n.connectors) {
        const bool own = !head.connectorId.empty();
        if (own ? !(head.connectorId == c.id || head.connectorId.starts_with(c.id + "/"))
                : c.from.linkId != head.lane.linkId || (c.from.station && *c.from.station < head.position)) continue;
        const double angle = turnAngle(n, c) * (n.drivingSide == DrivingSide::left ? 1 : -1);
        if (angle < std::numbers::pi / 4 - 1e-9 || angle > 3 * std::numbers::pi / 4 + 1e-9) continue;
        for (const auto& p : connectorPaths(n, c))
            if (own ? head.connectorId == p.id || head.connectorId == c.id : p.from.laneId == head.lane.laneId) visit(c, p);
    }
}
// The segments a vehicle covers from the head's own to the turn: the rest of the lane's sections, then the turn.
std::vector<std::string> pathAfter(const RuntimeSections& table, const NetworkSignalHead& head, const std::string& turn) {
    if (!head.connectorId.empty()) return {};
    std::vector<std::string> out;
    const auto* at = &sectionForStation(table, head.lane.laneId, head.position);
    while (at && std::find(at->next.begin(), at->next.end(), turn) == at->next.end()) {
        const LaneSection* following = nullptr;
        for (const auto& id : at->next) if (const auto* s = table.sectionById(id); s && s->laneId == at->laneId) following = s;
        if (following) out.push_back(following->id);
        at = following;
    }
    if (!at) return {};
    out.push_back(turn);
    return out;
}
}
std::vector<ConnectorPath> kerbTurns(const Network& n, const NetworkSignalHead& head) {
    std::vector<ConnectorPath> out;
    eachKerbTurn(n, head, [&](const Connector&, const ConnectorPath& p) { out.push_back(p); });
    return out;
}
void appendTurnsOnRed(const Network& n, const RuntimeSections& table, Scenario& scenario) {
    for (const auto& head : n.signalHeads) {
        if (head.turnOnRed <= 0) continue;
        eachKerbTurn(n, head, [&](const Connector& c, const ConnectorPath& p) {
            TurnOnRed turn{head.id, pathAfter(table, head, p.id), head.turnOnRed, {}};
            if (turn.path.empty() && head.connectorId.empty()) return; // the turn does not run: its own issue says so
            const auto own = std::find_if(scenario.segments.begin(), scenario.segments.end(), [&](const auto& s) { return s.id == p.id; });
            if (own == scenario.segments.end()) return;
            // Every other way into the lane it joins, at that way's end.
            for (const auto& s : scenario.segments) if (s.id != p.id && std::any_of(s.next.begin(), s.next.end(), [&](const auto& id) {
                    return std::find(own->next.begin(), own->next.end(), id) != own->next.end(); }))
                turn.foes.push_back({s.id, s.length, s.length});
            const auto box = around(c, reach(c));
            for (const auto& o : n.connectors) {
                if (o.from.linkId == c.from.linkId || apart(box, around(o, reach(o)))) continue;
                for (const auto& q : connectorPaths(n, o)) for (const auto& x : crossingOverlaps(n, reference(c, p), reference(o, q))) {
                    if (x.status != SurfaceOverlap::Status::overlap || belowConflictMinimum(x.first.to - x.first.from, x.second.to - x.second.from)) continue;
                    const auto on = std::find_if(scenario.segments.begin(), scenario.segments.end(), [&](const auto& s) { return s.id == q.id; });
                    if (on == scenario.segments.end()) continue;
                    const double entry = std::clamp(connectorRuntimeStation(o, q, x.second.from), 0.0, on->length);
                    turn.foes.push_back({q.id, entry, std::clamp(connectorRuntimeStation(o, q, x.second.to), entry, on->length)});
                }
            }
            scenario.turnsOnRed.push_back(std::move(turn));
        });
    }
}
}
