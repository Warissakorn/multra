#include "lanes.hpp"
#include "conflicts.hpp"
#include "following.hpp"
#include "perception.hpp"
#include "lateral.hpp"
#include "speed_gain.hpp"
#include "route_ties.hpp"
#include <algorithm>
#include <map>
#include <cmath>
#include <limits>
#include <optional>

namespace multra {
namespace {
constexpr auto kNone = std::numeric_limits<std::uint32_t>::max();
// The first place of each id in a list; npos for another. One map a check, not one search an id (D882).
struct Slots {
    explicit Slots(const auto& items) { for (std::size_t i = 0; i < items.size(); ++i) at.emplace(items[i].id, i); }
    std::size_t operator()(const std::string& id) const { const auto it = at.find(id); return it == at.end() ? std::string::npos : it->second; }
    std::map<std::string, std::size_t> at; };
double routeLength(const Scenario& s, const Slots& segments, const Route& route, bool& known) {
    double length = 0;
    for (const auto& id : route.segmentIds) {
        if (segments(id) == std::string::npos) { known = false; return 0; }
        length += s.segments[segments(id)].length;
    }
    return length;
}
// Between a zone's waiting line (or entry, for a major route) and its exit, anywhere along
// [rear, front]: no lane change there, on either route (contract §2, rule 2).
bool inConflictArea(const ScenarioIndex& index, std::size_t route, double rear, double front) {
    for (const auto& rz : index.routeZones[route]) {
        const double lo = rz.role == ZoneRole::minor ? rz.waitAt : rz.entryAt;
        const double hi = rz.role == ZoneRole::minor ? rz.clearAt : rz.exitAt;
        if (front >= lo - 1e-9 && rear <= hi + 1e-9) return true;
    }
    return false;
}
// Who is around [atRear, at] on a target route: the nearest vehicle ahead, the nearest behind,
// and whether anything lies alongside. Over the snapshot's spans and any extra ones (the changes
// already accepted this tick). With the changer's forward keys (PERCEPTION.md §4), `ahead` lists
// the perceived leaders from the same scan; with `lookBackDistance`, a follower further back than
// it is not seen. Alongside is physical, whatever the keys.
struct Around {
    std::optional<Leader> leader, follower; std::uint64_t followerId{}; bool alongside{};
    std::vector<PerceivedLeader> ahead;
};
Around around(const ScenarioIndex& index, std::size_t target, double at, double atRear, std::uint64_t self,
              const std::vector<OccupiedSpan>& spans, const SpanBuckets& buckets, const std::vector<OccupiedSpan>& extra,
              const PerceptionParameters& sight, const LateralFilter* lateral = nullptr) {
    Around a;
    const bool perceiving = perceivesAhead(sight);
    const std::size_t count = perceiving ? observedCount(sight) : 0;
    const double range = perceiving ? lookAheadRange(sight) : 0;
    const auto consider = [&](const RoutePart& part, const OccupiedSpan& span) {
        if (span.vehicleId == self || !lateralCounts(lateral, span)) return; // LATERAL §6: alongside in 2D
        const double otherFront = part.start + span.front, otherRear = part.start + span.rear;
        if (otherRear >= at) {
            if (!a.leader || otherRear - at < a.leader->gap) a.leader = Leader{otherRear - at, span.speed, span.acceleration};
            if (perceiving && otherRear - at <= range)
                notePerceived(a.ahead, count, {Leader{otherRear - at, span.speed, span.acceleration}, span.vehicleId});
        } else if (otherFront <= atRear) {
            if (!a.follower || atRear - otherFront < a.follower->gap) {
                a.follower = Leader{atRear - otherFront, span.speed, span.acceleration}; a.followerId = span.vehicleId;
            }
        } else a.alongside = true;
    };
    for (const auto* list : {&index.parts[target], index.feedersOfRoute.empty() ? nullptr : &index.feedersOfRoute[target]})
        if (list) for (const auto& part : *list) {
            for (auto i = buckets.start[part.segmentIndex]; i < buckets.start[part.segmentIndex + 1]; ++i)
                consider(part, spans[buckets.items[i]]);
            for (const auto& span : extra) if (span.segmentIndex == part.segmentIndex) consider(part, span);
        }
    // The nearest follower is the only candidate, so dropping it past the range is §4's filter.
    if (sight.lookBackDistance && a.follower && a.follower->gap > *sight.lookBackDistance) a.follower.reset();
    return a;
}
// LANE_CHANGE_DURATION §3 (D206): with the lateral switch on and a lateral rate, the target lane's
// centre from the current one, if the move can finish before the next zone's line on both routes and
// its centre cross the lane line inside the span window (half the front's travel during the move, not
// counting the body's length: a changer standing at its dead end must still start). `refused` refuses
// the start; without a rate (or the switch) the change stays instantaneous.
struct LateralStart { bool refused{}; std::optional<double> target; };
LateralStart lateralStart(const Scenario& s, const ScenarioIndex& index, const Vehicle& vehicle, const VehicleRefs& refs,
                          const RouteLaneChange& change, double at) {
    const auto& rate = s.behaviours[refs.behaviour].lateral.maxLateralSpeed;
    if (!index.lateral.on || !rate) return {};
    const double front = vehicle.distance;
    const double target = targetSectionAt(s, index, change, front).centre -
                          s.segmentCrossSections[frontPart(index.parts[refs.route], front).segmentIndex].centre;
    const double ahead = vehicle.speed * std::abs(target - vehicle.lateral) / *rate; // the front's travel during the move
    const double travel = ahead + s.vehicleTypes[refs.type].length;
    // The nearest zone line at or ahead of `from` must be at least `travel` ahead (equal starts).
    const auto clear = [&](std::size_t route, double from) {
        for (const auto& rz : index.routeZones[route])
            if (const double line = rz.role == ZoneRole::minor ? rz.waitAt : rz.entryAt;
                line >= from - 1e-9 && line - from < travel - 1e-9) return false;
        return true;
    };
    if (!clear(refs.route, front) || !clear(change.target, at) || front + ahead / 2 > change.fromEnd + 1e-9) return {true, {}};
    return {false, target};
}
std::size_t slotOfId(const std::vector<Vehicle>& vehicles, std::uint64_t id) {
    const auto it = std::lower_bound(vehicles.begin(), vehicles.end(), id,
                                     [](const Vehicle& v, std::uint64_t at) { return v.id < at; });
    return it != vehicles.end() && it->id == id ? static_cast<std::size_t>(it - vehicles.begin()) : vehicles.size();
}
// Rules 3-5 at a mapped place, for both kinds of change: nothing alongside, and the car-following
// model itself accepts the change ahead and behind. Safe: the follower's acceleration behind the
// changer (+infinity without one), for a discretionary change's stricter test. Unsafe: nullopt.
// B-3 (MERGE_DECELERATION.md, D221): a mandatory change brakes up to the changer's own key, and asks
// its follower up to the changer's trailing key. Following never asks more than the braking type's
// maximum, so a key above it acts as that maximum.
std::optional<double> safeAt(const Scenario& s, const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs,
                             std::size_t v, const Around& near, bool mandatory = false) {
    if (near.alongside) return std::nullopt;
    const auto& vehicle = vehicles[v];
    const auto& type = s.vehicleTypes[refs[v].type];
    const auto& behaviour = s.behaviours[refs[v].behaviour];
    const auto limit = [&](const std::optional<double>& key, const VehicleType& braking) {
        return mandatory && key ? *key : braking.comfortableDeceleration;
    };
    const double own = limit(behaviour.mandatoryDecelerationOwn, type);
    // Forward safety (rule 3), by the car-following model itself: braking it would accept,
    // and this tick's move inside the room the leader leaves, so the change never clamps.
    // With forward perception keys, against the perceived leaders (§3's lowest acceleration) and
    // the room the nearest SEEN one leaves; none seen, no forward test (the cap governs, §2).
    if (perceivesAhead(behaviour.perception)) {
        if (!near.ahead.empty()) {
            const auto& leader = near.ahead.front().leader;
            auto following = follow(vehicle.speed, vehicle, vehicle.w74State, vehicle.acceleration, s.timeStep, type, behaviour, leader);
            anticipate(following, s, vehicles, refs, vehicle, type, behaviour, near.ahead);
            const double a = following.acceleration;
            if (a < -own ||
                integrate(vehicle.speed, a, s.timeStep).distance > leader.gap - standstillGap(behaviour)) return std::nullopt;
        }
    } else if (const auto& leader = near.leader) {
        const double a = follow(vehicle.speed, vehicle, vehicle.w74State, vehicle.acceleration, s.timeStep, type, behaviour, leader).acceleration;
        if (a < -own ||
            integrate(vehicle.speed, a, s.timeStep).distance > leader->gap - standstillGap(behaviour)) return std::nullopt;
    }
    // Rearward safety (rule 4): the follower's own reaction to the changer ahead of it.
    if (const auto& follower = near.follower) {
        const auto f = slotOfId(vehicles, near.followerId);
        if (f == vehicles.size()) return std::nullopt; // never: every span is a vehicle of this snapshot
        const auto& fType = s.vehicleTypes[refs[f].type];
        const auto& fBehaviour = s.behaviours[refs[f].behaviour];
        const auto& other = vehicles[f];
        // §4's rear time-to-collision, for a seen follower closing on the changer; equal accepts.
        if (const auto& ttc = behaviour.perception.rearTimeToCollision; ttc && other.speed > vehicle.speed &&
            follower->gap / (other.speed - vehicle.speed) < *ttc) return std::nullopt;
        // Its leader would be the changer itself, with the changer's own snapshot acceleration.
        const double a = follow(other.speed, other, other.w74State, other.acceleration, s.timeStep, fType, fBehaviour,
                                Leader{follower->gap, vehicle.speed, vehicle.acceleration}).acceleration;
        if (a < -limit(behaviour.mandatoryDecelerationTrailingVehicle, fType) ||
            integrate(other.speed, a, s.timeStep).distance > follower->gap - standstillGap(fBehaviour)) return std::nullopt;
        return a;
    }
    return std::numeric_limits<double>::infinity();
}
}
void recordLaneChange(const Scenario& s, const ScenarioIndex& index, Vehicle& vehicle, std::uint32_t route, double distance,
                      std::uint64_t tick, double time, std::vector<SimEvent>& events, std::uint32_t seed) {
    route = drawRouteTie(s, index, vehicle, route, tick, seed);
    events.emplace_back(LaneChangeEvent{time, vehicle.id, s.routes[vehicle.routeIndex].id, s.routes[route].id});
    vehicle.lastLaneChange = LastLaneChange{tick, vehicle.routeIndex};
    vehicle.speedGain = {}; // OVERTAKING_INCENTIVE §3 rule 6: LC2013's changed()
    vehicle.laneChangeTrace.push_back({vehicle.routeIndex, route, vehicle.distance, distance, vehicle.speed, false, tick});
    if (vehicle.desiredQuantile >= 0) vehicle.freeFlowFrom += distance - vehicle.distance; // SPEED_DECISIONS §4 (D223)
    vehicle.routeIndex = route; vehicle.distance = distance;
}
void applyLaneChange(const Scenario& s, const ScenarioIndex& index, Vehicle& vehicle, const LaneChange& change,
                     std::uint64_t tick, double time, std::vector<SimEvent>& events, std::uint32_t seed) {
    if (change.lateralTarget) vehicle.lateralTarget = change.lateralTarget;
    else recordLaneChange(s, index, vehicle, change.route, change.distance, tick, time, events, seed);
}
double mappedOnto(const RouteLaneChange& c, double at) {
    const double from = c.fromEnd - c.fromStart;
    return from > 0 ? c.toStart + (at - c.fromStart) * (c.toEnd - c.toStart) / from : c.toStart;
}
const RouteLaneChange* laneChangeTargetOf(const ScenarioIndex& index, std::size_t route, double front, double rear) {
    for (const auto& change : index.laneChangesOfRoute[route]) {
        if (index.remainingOfRoute[change.target] >= index.remainingOfRoute[route]) break;
        if (spanHolds(change, front, rear)) return &change;
    }
    return nullptr;
}
bool deadEndGoverns(const ScenarioIndex& index, std::size_t route, const Vehicle& vehicle, const VehicleType& type,
                    const DriverBehaviour& behaviour, double timeStep) {
    if (index.remainingOfRoute[route] == 0) return false;
    const double toDeadEnd = index.deadEndOfRoute[route] - vehicle.distance;
    return follow(vehicle.speed, vehicle, vehicle.w74State, vehicle.acceleration, timeStep, type, behaviour, Leader{toDeadEnd, 0, 0}).mode != FollowingMode::free;
}
bool waitingAtDeadEnd(const ScenarioIndex& index, std::size_t route, const Vehicle& vehicle,
                      const DriverBehaviour& behaviour) {
    return index.remainingOfRoute[route] != 0 && vehicle.speed < kWaitingSpeed &&
           index.deadEndOfRoute[route] - vehicle.distance <= stopLineReach(behaviour, vehicle.driverFactor, vehicle.w99Cc1Share);
}
std::vector<std::uint32_t> laneChangesRemaining(const Scenario& s) {
    std::vector<std::uint32_t> remaining(s.routes.size(), 0); const Slots routes(s.routes);
    for (const auto& dead : s.routeDeadEnds) {
        const auto r = routes(dead.routeId);
        if (r < remaining.size()) remaining[r] = kNone;
    }
    // Bellman-Ford over the spans, in the scenario's order: a stub needs one change more than its best target.
    std::vector<std::pair<std::size_t, std::size_t>> slots; // looked up once, not once a pass (D881)
    for (const auto& span : s.laneChanges) slots.push_back({routes(span.fromRouteId), routes(span.toRouteId)});
    for (std::size_t pass = 0; pass < s.routes.size(); ++pass) {
        bool changed = false;
        for (const auto& [from, to] : slots) {
            if (from >= remaining.size() || to >= remaining.size() || remaining[to] == kNone) continue;
            if (remaining[from] != 0 && remaining[to] + 1 < remaining[from]) { remaining[from] = remaining[to] + 1; changed = true; }
        }
        if (!changed) break;
    }
    return remaining;
}
std::vector<ValidationIssue> laneChangeIssues(const Scenario& s) {
    std::vector<ValidationIssue> issues;
    if (s.laneChanges.empty() && s.routeDeadEnds.empty()) return issues;
    std::map<std::string, double> lengths, deadEnds; const Slots routes(s.routes), segments(s.segments);
    for (const auto& route : s.routes) {
        bool known = true;
        const double length = routeLength(s, segments, route, known);
        if (known) lengths[route.id] = length;
    }
    const auto finite = [](double v) { return std::isfinite(v) && v >= 0; };
    for (std::size_t i = 0; i < s.routeDeadEnds.size(); ++i) {
        const auto& dead = s.routeDeadEnds[i];
        const auto p = "routeDeadEnds[" + std::to_string(i) + "]";
        const auto length = lengths.find(dead.routeId);
        if (length == lengths.end()) { issues.push_back({"UNKNOWN_ROUTE", p + ".routeId"}); continue; }
        if (!deadEnds.try_emplace(dead.routeId, dead.at).second) issues.push_back({"DUPLICATE_ID", p + ".routeId"});
        if (!finite(dead.at) || dead.at > length->second + 1e-9) issues.push_back({"INVALID_POSITION", p + ".at"});
    }
    for (std::size_t i = 0; i < s.laneChanges.size(); ++i) {
        const auto& span = s.laneChanges[i];
        const auto p = "laneChanges[" + std::to_string(i) + "]";
        const auto from = lengths.find(span.fromRouteId), to = lengths.find(span.toRouteId);
        if (from == lengths.end()) issues.push_back({"UNKNOWN_ROUTE", p + ".fromRouteId"});
        if (to == lengths.end()) issues.push_back({"UNKNOWN_ROUTE", p + ".toRouteId"});
        if (from == lengths.end() || to == lengths.end()) continue;
        // A span leaves a stub (mandatory, §2) or a full route (discretionary, D95). D797: a choice
        // may lead onto a stub, but only up to that stub's dead end.
        const auto dead = deadEnds.find(span.fromRouteId);
        const auto targetDead = deadEnds.find(span.toRouteId);
        if (span.fromRouteId == span.toRouteId) issues.push_back({"INVALID_RANGE", p + ".fromRouteId"});
        if (dead == deadEnds.end() && targetDead != deadEnds.end() && span.toEnd > targetDead->second + 1e-9)
            issues.push_back({"INVALID_RANGE", p + ".to"});
        if (!finite(span.fromStart) || !finite(span.fromEnd) || span.fromStart > span.fromEnd ||
            span.fromEnd > from->second + 1e-9 || (dead != deadEnds.end() && span.fromEnd > dead->second + 1e-9))
            issues.push_back({"INVALID_RANGE", p + ".from"});
        if (!finite(span.toStart) || !finite(span.toEnd) || span.toStart > span.toEnd || span.toEnd > to->second + 1e-9)
            issues.push_back({"INVALID_RANGE", p + ".to"});
    }
    if (!issues.empty()) return issues;
    // A stub no chain of changes leads off would hold its vehicles at the dead end for ever.
    const auto remaining = laneChangesRemaining(s);
    for (std::size_t i = 0; i < s.routeDeadEnds.size(); ++i)
        if (remaining[routes(s.routeDeadEnds[i].routeId)] == kNone)
            issues.push_back({"LANE_CHANGE_DEAD_END_UNREACHABLE", "routeDeadEnds[" + std::to_string(i) + "]"});
    return issues;
}
std::vector<ValidationIssue> mandatoryParameterIssues(const DriverBehaviour& b, const std::string& path) {
    std::vector<ValidationIssue> issues; // MERGE_DECELERATION §2: each (0, 15]
    for (const auto& [key, value] : {std::pair{"mandatoryDecelerationOwn", b.mandatoryDecelerationOwn},
                                     std::pair{"mandatoryDecelerationTrailingVehicle", b.mandatoryDecelerationTrailingVehicle}})
        if (value && !(std::isfinite(*value) && *value > 0 && *value <= 15)) issues.push_back({"INVALID_BEHAVIOUR_PARAMETER", path + "." + key});
    return issues;
}
std::vector<ValidationIssue> kerbParameterIssues(const DriverBehaviour& b, const std::string& path) {
    if (!b.kerbLaneBias) return {};
    const double bias = *b.kerbLaneBias;
    if (!(std::isfinite(bias) && bias > 0 && bias <= 5)) return {{"INVALID_BEHAVIOUR_PARAMETER", path + ".kerbLaneBias"}};
    if (!b.discretionaryLaneChangeThreshold) return {{"INCOMPLETE_DISCRETIONARY_BEHAVIOUR", path + ".kerbLaneBias"}};
    return {};
}
void indexLaneChanges(const Scenario& s, ScenarioIndex& index) {
    index.laneChanges = !s.laneChanges.empty();
    index.laneChangesOfRoute.assign(s.routes.size(), {});
    index.deadEndOfRoute.assign(s.routes.size(), std::numeric_limits<double>::infinity());
    index.remainingOfRoute = laneChangesRemaining(s);
    index.missedExitTicks.assign(s.behaviours.size(), 0); // D581
    for (std::size_t b = 0; b < s.behaviours.size(); ++b)
        if (const auto after = s.behaviours[b].missedExitAfter; after && s.timeStep > 0)
            index.missedExitTicks[b] = std::max<std::uint64_t>(1, static_cast<std::uint64_t>(std::ceil(*after / s.timeStep - 1e-9)));
    index.missedExits = !s.routeDeadEnds.empty() &&
        std::any_of(index.missedExitTicks.begin(), index.missedExitTicks.end(), [](auto n) { return n > 0; });
    index.diffusionTicks.assign(s.behaviours.size(), 0); // D613
    for (std::size_t b = 0; b < s.behaviours.size(); ++b)
        if (const auto after = s.behaviours[b].diffusionTime; after && s.timeStep > 0)
            index.diffusionTicks[b] = std::max<std::uint64_t>(1, static_cast<std::uint64_t>(std::ceil(*after / s.timeStep - 1e-9)));
    index.diffusions = !s.routeDeadEnds.empty() &&
        std::any_of(index.diffusionTicks.begin(), index.diffusionTicks.end(), [](auto n) { return n > 0; });
    index.yields = std::any_of(s.behaviours.begin(), s.behaviours.end(), [](const auto& b) { return b.yieldTime || b.impatience; }); // D618
    const Slots routes(s.routes);
    for (const auto& dead : s.routeDeadEnds)
        if (const auto r = routes(dead.routeId); r < s.routes.size()) index.deadEndOfRoute[r] = dead.at;
    index.discretionaryOfRoute.assign(s.routes.size(), {});
    indexRouteTies(s, index); // D823
    // D459, D840: segments the route does not use may feed any of its lanes; a change onto one sees a vehicle
    // still arriving (SUMO MSLane::getFollowersOnConsecutive). D459 did a joined route's first lane only.
    index.feedersOfRoute.assign(s.routes.size(), {});
    std::map<std::string, std::vector<std::size_t>> feeding; // segment id -> the segments leading into it
    for (std::size_t g = 0; g < s.segments.size(); ++g)
        for (const auto& next : s.segments[g].next) feeding[next].push_back(g);
    for (std::size_t r = 0; r < s.routes.size(); ++r)
        for (const auto& part : index.parts[r])
            if (const auto it = feeding.find(part.segmentId); it != feeding.end())
                for (const auto g : it->second)
                    if (std::none_of(index.parts[r].begin(), index.parts[r].end(), [&](const RoutePart& p) { return p.segmentIndex == g; }))
                        index.feedersOfRoute[r].push_back({s.segments[g].id, g, part.start - s.segments[g].length, s.segments[g].length});
    bool anyDiscretionary = false;
    for (const auto& span : s.laneChanges) {
        const auto from = routes(span.fromRouteId), to = routes(span.toRouteId);
        if (from >= s.routes.size() || to >= s.routes.size()) continue;
        const RouteLaneChange change{to, span.fromStart, span.fromEnd, span.toStart, span.toEnd, span.towardKerb};
        // From a full route is a discretionary span (D95; D797: onto a stub too); the mandatory paths never see one.
        if (!std::isfinite(index.deadEndOfRoute[from])) {
            index.discretionaryOfRoute[from].push_back(change); anyDiscretionary = true;
        } else index.laneChangesOfRoute[from].push_back(change);
    }
    for (auto& spans : index.discretionaryOfRoute)
        std::stable_sort(spans.begin(), spans.end(), [](const auto& a, const auto& b) { return a.target < b.target; });
    index.discretionary = anyDiscretionary && std::any_of(s.behaviours.begin(), s.behaviours.end(),
        [](const auto& b) { return b.discretionaryLaneChangeThreshold || b.speedGainEagerness; }); // D815
    // The order a vehicle tries its targets in: fewest changes left, then the lower slot (§2).
    for (auto& spans : index.laneChangesOfRoute)
        std::stable_sort(spans.begin(), spans.end(), [&](const auto& a, const auto& b) {
            const auto ra = index.remainingOfRoute[a.target], rb = index.remainingOfRoute[b.target];
            return ra != rb ? ra < rb : a.target < b.target;
        });
}
std::vector<LaneChange> decideLaneChanges(const Scenario& s, const ScenarioIndex& index,
                                          const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs,
                                          const std::vector<OccupiedSpan>& spans, const SpanBuckets& buckets,
                                          const std::vector<StopService>& stopService, std::uint64_t tick,
                                          std::vector<std::pair<std::size_t, SpeedGainDesire>>* desires) {
    std::vector<LaneChange> accepted;
    std::vector<OccupiedSpan> moved; // accepted changers at their new places, this tick
    // D206: a change under way already holds its target place, so no other change starts into it --
    // unless D450 (b) refuses its landing (D453 (E)): then it holds nothing.
    if (index.lateral.on)
        for (std::size_t v = 0; v < vehicles.size(); ++v) {
            const auto& under = vehicles[v];
            if (!under.lateralTarget) continue;
            const double length = s.vehicleTypes[refs[v].type].length;
            if (const auto* c = laneChangeTargetOf(index, refs[v].route, under.distance, under.distance - length);
                c && landsInWaitingPlace(s, index, vehicles, refs, spans, buckets, v, *c, mappedOnto(*c, under.distance))) continue;
            auto placed = under; placed.lateral = *placed.lateralTarget; appendVehicleSpans(moved, s, index, placed, refs[v]);
        }
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        const auto route = refs[v].route;
        if (index.remainingOfRoute[route] == 0) continue;
        const auto& vehicle = vehicles[v];
        const auto& type = s.vehicleTypes[refs[v].type];
        const double front = vehicle.distance, rear = front - type.length;
        if (std::any_of(stopService.begin(), stopService.end(), [&](const auto& x) { return x.vehicleId == vehicle.id; })) continue;
        if (inConflictArea(index, route, rear, front) || vehicle.lateralTarget) continue; // D206: one change at a time
        for (const auto& change : index.laneChangesOfRoute[route]) {
            if (index.remainingOfRoute[change.target] >= index.remainingOfRoute[route]) break;
            if (!spanHolds(change, front, rear)) continue;
            const double at = mappedOnto(change, front), atRear = at - type.length;
            if (inConflictArea(index, change.target, atRear, at)) continue;
            // Nearest vehicle ahead of and behind the mapped place, over this tick's snapshot and
            // the changes already accepted; anything alongside refuses the change (rule 5).
            // LATERAL §6: the changer centred on the target lane (the change is instantaneous).
            const auto sideways = followerFilterOn(s, index, targetPartAt(index, change, front), at, type.width, 0,
                                                   s.behaviours[refs[v].behaviour], vehicle.speed); // D448
            const auto near = around(index, change.target, at, atRear, vehicle.id, spans, buckets, moved,
                                     s.behaviours[refs[v].behaviour].perception, &sideways);
            if (!safeAt(s, vehicles, refs, v, near, true)) continue;
            if (landsInWaitingPlace(s, index, vehicles, refs, spans, buckets, v, change, at)) continue; // D450
            const auto start = lateralStart(s, index, vehicle, refs[v], change, at);
            if (start.refused) continue;
            accepted.push_back({v, static_cast<std::uint32_t>(change.target), at, start.target});
            auto placed = vehicle;
            placed.routeIndex = static_cast<std::uint32_t>(change.target); placed.distance = at;
            appendVehicleSpans(moved, s, index, placed, {change.target, refs[v].type, refs[v].behaviour});
            break;
        }
    }
    // D95: changes by choice, after every mandatory one, in vehicle-id order, each against the same
    // snapshot and the moves accepted so far (contract §2 "Discretionary lane changes").
    if (!index.discretionary) return accepted;
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        const auto route = refs[v].route;
        const auto& options = index.discretionaryOfRoute[route];
        const auto& behaviour = s.behaviours[refs[v].behaviour];
        if (options.empty() || !(behaviour.discretionaryLaneChangeThreshold || behaviour.speedGainEagerness) ||
            !behaviour.acceptedDecelerationTrailingVehicle) continue;
        const auto& vehicle = vehicles[v];
        const auto& type = s.vehicleTypes[refs[v].type];
        const double front = vehicle.distance, rear = front - type.length;
        if (std::any_of(stopService.begin(), stopService.end(), [&](const auto& x) { return x.vehicleId == vehicle.id; })) continue;
        if (inConflictArea(index, route, rear, front) || vehicle.lateralTarget) continue; // D206: one change at a time
        // D101: no change by choice while the hold since this vehicle's last change runs.
        if (const auto& last = vehicle.lastLaneChange; last && behaviour.discretionaryLaneChangeHoldTime &&
            static_cast<double>(tick - last->tick) * s.timeStep < *behaviour.discretionaryLaneChangeHoldTime - 1e-9) continue;
        // The incentive compares vehicles only, never signals or lines: both routes share the
        // route's destination. D797: a target that is a stub is not taken once its dead end would
        // already hold the vehicle back there; it then changes back by §2's rule.
        // With forward perception keys, against the perceived leaders on each lane (§7).
        const auto acceleration = [&](const Around& near) {
            if (!perceivesAhead(behaviour.perception))
                return follow(vehicle.speed, vehicle, vehicle.w74State, vehicle.acceleration, s.timeStep, type, behaviour, near.leader).acceleration;
            auto following = follow(vehicle.speed, vehicle, vehicle.w74State, vehicle.acceleration, s.timeStep, type, behaviour,
                near.ahead.empty() ? std::nullopt : std::optional<Leader>(near.ahead.front().leader));
            anticipate(following, s, vehicles, refs, vehicle, type, behaviour, near.ahead);
            return following.acceleration;
        };
        const auto& sight = behaviour.perception;
        const auto own = followerFilter(s, index, index.parts[route], front, type.width, vehicle.lateral, behaviour, vehicle.speed);
        const auto hereNear = around(index, route, front, rear, vehicle.id, spans, buckets, moved, sight, &own);
        const double here = acceleration(hereNear);
        const auto nearOn = [&](const RouteLaneChange& change, double at) {
            const auto sideways = followerFilterOn(s, index, targetPartAt(index, change, front), at, type.width, 0, behaviour, vehicle.speed); // D448
            return around(index, change.target, at, at - type.length, vehicle.id, spans, buckets, moved, sight, &sideways);
        };
        // The tests every change by choice passes: conflict area, stub (D797), §2's rules 3-5 with the
        // trailing vehicle at no worse than the CHANGER's accepted value, and the lateral start.
        const auto admitted = [&](const RouteLaneChange& change, double at, const Around& near) -> std::optional<LaneChange> {
            if (inConflictArea(index, change.target, at - type.length, at)) return std::nullopt;
            if (std::isfinite(index.deadEndOfRoute[change.target])) {
                auto there = vehicle; there.distance = at;
                if (at >= index.deadEndOfRoute[change.target] || deadEndGoverns(index, change.target, there, type, behaviour, s.timeStep)) return std::nullopt;
            }
            const auto trailing = safeAt(s, vehicles, refs, v, near);
            if (!trailing || *trailing < -*behaviour.acceptedDecelerationTrailingVehicle) return std::nullopt;
            const auto start = lateralStart(s, index, vehicle, refs[v], change, at);
            if (start.refused) return std::nullopt;
            return LaneChange{v, static_cast<std::uint32_t>(change.target), at, start.target};
        };
        const auto take = [&](const LaneChange& c) {
            accepted.push_back(c);
            auto placed = vehicle; placed.routeIndex = c.route; placed.distance = c.distance;
            appendVehicleSpans(moved, s, index, placed, {c.route, refs[v].type, refs[v].behaviour});
        };
        if (behaviour.speedGainEagerness) { // OVERTAKING_INCENTIVE §3 (D815): SUMO LC2013's desires
            const auto leaderOf = [&](const Around& near) { // the nearest seen, perceived under forward keys (D183)
                return perceivesAhead(sight) ? (near.ahead.empty() ? std::nullopt : std::optional<Leader>(near.ahead.front().leader)) : near.leader;
            };
            const auto endOf = [&](std::size_t t) {
                const auto& last = index.parts[t].back();
                return std::isfinite(index.deadEndOfRoute[t]) ? index.deadEndOfRoute[t]
                    : s.routes[t].circuit ? std::numeric_limits<double>::infinity() : last.start + last.length;
            };
            const Anticipation anticipation{vehicle.desiredSpeed, type.comfortableDeceleration, behaviour.followingTime, behaviour.standstillDistance};
            const auto hereLeader = leaderOf(hereNear);
            struct Side { const RouteLaneChange* change; double at; Around near; };
            std::optional<Side> sides[2]; // outward, kerb: the first span holding here on each
            for (const auto& change : options)
                if (auto& side = sides[change.towardKerb ? 1 : 0]; !side && spanHolds(change, front, rear)) {
                    const double at = mappedOnto(change, front);
                    side = Side{&change, at, nearOn(change, at)};
                }
            std::optional<SpeedGainSide> in[2];
            for (int k = 0; k < 2; ++k)
                if (sides[k]) {
                    const auto t = sides[k]->change->target;
                    const auto thereLeader = leaderOf(sides[k]->near);
                    // D819: LC2013 l. 1576-1582, the one-second branch on both lanes when either leader accelerates.
                    const bool accelerating = (hereLeader && hereLeader->acceleration > 0) || (thereLeader && thereLeader->acceleration > 0);
                    const double remain = endOf(t) - sides[k]->at;
                    in[k] = SpeedGainSide{anticipatedSpeed(anticipation, vehicle.speed + acceleration(sides[k]->near), remain, thereLeader, accelerating),
                                          remain, sides[k]->near.leader, std::isfinite(index.deadEndOfRoute[t]),
                                          anticipatedSpeed(anticipation, vehicle.speed + here, endOf(route) - front, hereLeader, accelerating)};
                }
            const auto step = stepSpeedGain(vehicle.speedGain, behaviour, type.comfortableDeceleration, vehicle.speed,
                                            vehicle.desiredSpeed, in[0], in[1], s.timeStep);
            if (desires) desires->push_back({v, step.desire});
            std::optional<LaneChange> chosen;
            if (step.kerb) chosen = admitted(*sides[1]->change, sides[1]->at, sides[1]->near);
            if (!chosen && step.out) chosen = admitted(*sides[0]->change, sides[0]->at, sides[0]->near);
            if (chosen) take(*chosen);
            continue;
        }
        // D215 (OVERTAKING §4): with a kerb bias, a return toward the kerb while free on its own lane
        // needs the threshold less the bias; passing and undertaking need it plus the bias.
        const bool free = behaviour.kerbLaneBias &&
            follow(vehicle.speed, vehicle, vehicle.w74State, vehicle.acceleration, s.timeStep, type, behaviour, hereNear.leader).mode == FollowingMode::free;
        std::optional<LaneChange> best;
        double bestGain = 0;
        for (const auto& change : options) { // target-slot order, so a tie keeps the lower slot
            if (!spanHolds(change, front, rear)) continue;
            const double at = mappedOnto(change, front);
            const auto near = nearOn(change, at);
            const double gain = acceleration(near) - here;
            const double bias = behaviour.kerbLaneBias.value_or(0);
            if (gain < *behaviour.discretionaryLaneChangeThreshold + (change.towardKerb && free ? -bias : bias)) continue;
            const auto candidate = admitted(change, at, near);
            if (candidate && (!best || gain > bestGain)) { best = candidate; bestGain = gain; }
        }
        if (best) take(*best);
    }
    return accepted;
}
}
