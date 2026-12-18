#include "lateral_motion.hpp"
#include "following.hpp"
#include "lanes.hpp"
#include "lane_sharing.hpp"
#include "lateral.hpp"
#include "routes.hpp"
#include <algorithm>
#include <cmath>
#include <optional>

namespace multra {
namespace {
// Where a body's front is across the road: its route part, the cross-section there and that
// section's width and reference station at the front.
struct Place { const RoutePart* part; const SegmentCrossSection* section; double width, reference; };
Place placeAt(const Scenario& s, const std::vector<RoutePart>& parts, double front) {
    const auto& part = frontPart(parts, front);
    const auto& c = s.segmentCrossSections[part.segmentIndex];
    const double share = part.length > 0 ? std::clamp((front - part.start) / part.length, 0.0, 1.0) : 0;
    return {&part, &c, c.startWidth + (c.endWidth - c.startWidth) * share,
            c.referenceStart + (c.referenceEnd - c.referenceStart) * share};
}
// The other lane sections of the carriageway at this reference station.
template <class F> void forNeighbours(const Scenario& s, const ScenarioIndex& index, const Place& at, F&& f) {
    for (const auto n : index.lateral.neighbours[at.part->segmentIndex]) {
        const auto& c = s.segmentCrossSections[n];
        if (c.referenceStart <= at.reference && at.reference <= c.referenceEnd) f(c);
    }
}
struct Crossing { const RouteLaneChange* change; const SegmentCrossSection* section; };
// The span that covers this body and leads onto the adjacent lane on side `sign` (+1 left, -1 right).
std::optional<Crossing> crossingOn(const Scenario& s, const ScenarioIndex& index, std::size_t route,
                                   const Place& at, double front, double rear, int sign) {
    double adjacent = INFINITY; // the nearest lane centre on that side
    forNeighbours(s, index, at, [&](const auto& c) {
        if (const double d = sign * (c.centre - at.section->centre); d > 0) adjacent = std::min(adjacent, d);
    });
    for (const auto* list : {&index.laneChangesOfRoute[route], &index.discretionaryOfRoute[route]})
        for (const auto& change : *list) {
            if (!spanHolds(change, front, rear)) continue;
            const auto& to = targetSectionAt(s, index, change, front); // D444
            if (to.carriageway != at.section->carriageway) continue;
            if (const double d = sign * (to.centre - at.section->centre); d > 0 && d <= adjacent + 1e-9) return Crossing{&change, &to};
        }
    return std::nullopt;
}
// The clamp of LATERAL §7, with the crossings it allows (moveLaterally needs them; lateralReach not).
struct Reach { double low, high; std::optional<Crossing> toRight, toLeft; };
Reach reachAt(const Scenario& s, const ScenarioIndex& index, std::size_t route, const Place& at,
              double front, double rear, double width) {
    const double centre = at.section->centre, half = at.width / 2;
    // The carriageway's outer edges at this station, then the lane on each side no span covers.
    double right = centre - half, left = centre + half;
    forNeighbours(s, index, at, [&](const auto& c) {
        right = std::min(right, c.centre - c.startWidth / 2); left = std::max(left, c.centre + c.startWidth / 2);
    });
    Reach r{right + width / 2 - centre, left - width / 2 - centre,
            crossingOn(s, index, route, at, front, rear, -1), crossingOn(s, index, route, at, front, rear, +1)};
    // D444: on a side it cannot cross, the whole body stays in its lane (a body over that line comes back).
    const double inside = std::max(0.0, half - width / 2);
    if (!r.toRight) r.low = std::max(r.low, -inside);
    if (!r.toLeft) r.high = std::min(r.high, inside);
    return r;
}
// LANE_CHANGE_DURATION §4 (D208): a move that puts the body further over a lane line waits at the
// line until that lane is as safe as a start (M3_8_CONTRACT §2 rules 3-5): no vehicle of that lane
// alongside the body, and the car-following model accepts the nearest leader ahead of it and the
// nearest follower behind it with the changer as leader. Each vehicle whose route runs on the covered
// segment is compared in its own route's distances, so the test sees across segment ends.
// D752: a MOTORCYCLES §4 target skips this test, which reads whole lanes: a rider between two queues has a
// vehicle of the lane it reaches into alongside, and that lane's nearest leader may be outside its band.
// §4's own clear test reads the band, and 2D overlap still refuses.
bool coversSafely(const Scenario& s, const ScenarioIndex& index, const std::vector<Vehicle>& vehicles,
                  const std::vector<VehicleRefs>& refs, std::size_t v, const std::vector<OccupiedSpan>& body) {
    const auto& vehicle = vehicles[v];
    const auto accepts = [&](std::size_t f, const Leader& leader) { return acceptsAsLeader(s, vehicles, refs, f, leader); }; // D446: shared with D207
    for (const auto& mine : body) {
        if (mine.own) continue;
        std::optional<Leader> leader, follower;
        std::size_t followerSlot{};
        for (std::size_t o = 0; o < vehicles.size(); ++o) {
            if (o == v) continue;
            const auto& parts = index.parts[refs[o].route];
            const auto part = std::find_if(parts.begin(), parts.end(), [&](const auto& p) { return p.segmentIndex == mine.segmentIndex; });
            if (part == parts.end()) continue;
            const auto& other = vehicles[o];
            const double front = part->start + mine.front, rear = part->start + mine.rear;
            const double otherRear = other.distance - s.vehicleTypes[refs[o].type].length;
            if (otherRear >= front) {
                if (!leader || otherRear - front < leader->gap) leader = Leader{otherRear - front, other.speed, other.acceleration};
            } else if (other.distance <= rear) {
                if (!follower || rear - other.distance < follower->gap) {
                    follower = Leader{rear - other.distance, vehicle.speed, vehicle.acceleration}; followerSlot = o;
                }
            } else return false; // alongside
        }
        if ((leader && !accepts(v, *leader)) || (follower && !accepts(followerSlot, *follower))) return false;
    }
    return true;
}
// Positive area in both directions: touching bodies may stand side by side.
bool bodiesOverlap(const OccupiedSpan& a, const OccupiedSpan& b) {
    return a.segmentIndex == b.segmentIndex && a.rear < b.front && b.rear < a.front && a.right < b.left && b.right < a.left;
}
}
void moveLaterally(const Scenario& s, const ScenarioIndex& index, std::vector<Vehicle>& vehicles,
                   std::uint64_t tick, double time, double dt, std::vector<SimEvent>& events,
                   std::uint32_t seed, const std::vector<std::size_t>& sharing) {
    for (auto& vehicle : vehicles) vehicle.lateralSpeed = 0;
    if (std::none_of(vehicles.begin(), vehicles.end(), [](const auto& v) { return v.lateralTarget.has_value(); })) return;
    const auto refs = resolveRefs(s, vehicles, index);
    // D209: only bodies that can meet a mover's are built. A mover's body and its moves stay on its own
    // segments and their neighbours; a body reaches those from its own segments or their neighbours.
    const auto onParts = [&](std::size_t v, auto&& f) {
        const double front = vehicles[v].distance, rear = front - s.vehicleTypes[refs[v].type].length;
        for (const auto& part : index.parts[refs[v].route]) {
            if (part.start > front) break; // parts ascend
            if (part.start + part.length >= rear) f(part.segmentIndex);
        }
    };
    std::vector<char> near(s.segments.size(), 0);
    for (std::size_t v = 0; v < vehicles.size(); ++v)
        if (vehicles[v].lateralTarget) onParts(v, [&](std::size_t own) {
            near[own] = 1;
            for (const auto n : index.lateral.neighbours[own]) {
                near[n] = 1;
                for (const auto m : index.lateral.neighbours[n]) near[m] = 1;
            }
        });
    std::vector<OccupiedSpan> spans;
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        bool reaches = false;
        onParts(v, [&](std::size_t own) { reaches = reaches || near[own]; });
        if (reaches) appendVehicleSpans(spans, s, index, vehicles[v], refs[v]);
    }
    const auto buckets = bucketSpans(spans, s.segments.size());
    std::vector<OccupiedSpan> moved;   // admitted bodies at their new places, this tick
    std::vector<std::uint64_t> movedIds; // ascending: vehicles are in id order
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        auto& vehicle = vehicles[v];
        const auto& behaviour = s.behaviours[refs[v].behaviour];
        if (!vehicle.lateralTarget || !behaviour.lateral.maxLateralSpeed) continue; // no keys: never sideways
        const auto& type = s.vehicleTypes[refs[v].type];
        const double front = vehicle.distance, rear = front - type.length;
        const auto at = placeAt(s, index.parts[refs[v].route], front);
        const double centre = at.section->centre, half = at.width / 2;
        const auto [low, high, toRight, toLeft] = reachAt(s, index, refs[v].route, at, front, rear, type.width);
        if (low > high) continue;
        const double step = *behaviour.lateral.maxLateralSpeed * dt;
        const double delta = std::clamp(std::clamp(*vehicle.lateralTarget, low, high) - vehicle.lateral, -step, step);
        if (delta == 0) { if (vehicle.lateral == *vehicle.lateralTarget) vehicle.lateralTarget.reset(); continue; }
        const auto bodyAt = [&](double move) {
            auto placed = vehicle;
            placed.lateral += move;
            std::vector<OccupiedSpan> body;
            appendVehicleSpans(body, s, index, placed, refs[v]);
            return body;
        };
        const auto movedAway = [&](std::uint64_t id) { return std::binary_search(movedIds.begin(), movedIds.end(), id); };
        const auto blocked = [&](const std::vector<OccupiedSpan>& body) {
            return std::any_of(body.begin(), body.end(), [&](const auto& mine) {
                for (auto i = buckets.start[mine.segmentIndex]; i < buckets.start[mine.segmentIndex + 1]; ++i) {
                    const auto& other = spans[buckets.items[i]];
                    if (other.vehicleId != vehicle.id && !movedAway(other.vehicleId) && bodiesOverlap(mine, other)) return true;
                }
                return std::any_of(moved.begin(), moved.end(), [&](const auto& other) { return bodiesOverlap(mine, other); });
            });
        };
        double move = delta;
        auto body = bodyAt(move);
        // D208, and D447 for a move refused by 2D overlap: a refused move waits in its own lane, so a
        // body already over the line steps back toward its centre by up to one step. False: no move.
        const bool filtering = std::binary_search(sharing.begin(), sharing.end(), v); // MOTORCYCLES §4's target (D752)
        const auto stepBack = [&] {
            const auto now = bodyAt(0);
            if (std::all_of(now.begin(), now.end(), [](const auto& x) { return x.own; })) return false;
            move = std::clamp(-vehicle.lateral, -step, step);
            body = bodyAt(move);
            return move != 0 && !blocked(body);
        };
        // D453 (B): an outward step is also refused while D450 (b) refuses the landing it leads to.
        const auto& side = move > 0 ? toLeft : toRight;
        const bool outward = std::abs(vehicle.lateral + move) > std::abs(vehicle.lateral); // from its lane centre
        const bool intoPartner = outward && side &&
            landsInWaitingPlace(s, index, vehicles, refs, spans, buckets, v, *side->change, mappedOnto(*side->change, front));
        if (blocked(body)) { if (!stepBack()) continue; }
        else if (outward && (intoPartner || (!filtering && !coversSafely(s, index, vehicles, refs, v, body))) && !stepBack()) continue;
        vehicle.lateral += move; vehicle.lateralSpeed = move / dt;
        moved.insert(moved.end(), body.begin(), body.end()); movedIds.push_back(vehicle.id);
        // Crossing: the centre strictly past a boundary only a covering span lets it reach.
        const auto& crossing = vehicle.lateral > half ? toLeft : vehicle.lateral < -half ? toRight : std::nullopt;
        // LANE_CHANGE_DURATION §5 (D206): centred on the target, the move is over.
        const auto arrive = [&] { if (std::abs(*vehicle.lateralTarget - vehicle.lateral) <= 1e-9) { vehicle.lateral = *vehicle.lateralTarget; vehicle.lateralTarget.reset(); } };
        if (!crossing) { arrive(); continue; }
        const double shift = centre - crossing->section->centre;
        vehicle.lateral += shift; *vehicle.lateralTarget += shift;
        const auto route = static_cast<std::uint32_t>(crossing->change->target);
        recordLaneChange(s, index, vehicle, route, mappedOnto(*crossing->change, front), tick, time, events, seed);
        vehicle.laneChangeTrace.back().lateral = true; // D203: the body never left its place, so no display slide
        // The tick's MovedEvent reports where the vehicle ends the tick: on its new lane.
        for (auto e = events.rbegin(); e != events.rend(); ++e)
            if (auto* m = std::get_if<MovedEvent>(&*e); m && m->vehicleId == vehicle.id && m->time == time) {
                const auto location = locateOnParts(index.parts[route], vehicle);
                m->segmentId = location.segmentId; m->position = location.position;
                break;
            }
        arrive();
    }
}
LateralReach lateralReach(const Scenario& s, const ScenarioIndex& index, std::size_t route,
                          double front, double rear, double width) {
    const auto at = placeAt(s, index.parts[route], front);
    const auto r = reachAt(s, index, route, at, front, rear, width);
    return {at.section, at.width, r.low, r.high};
}
void moveSideways(const Scenario& s, const ScenarioIndex& index, std::vector<Vehicle>& vehicles,
                  std::uint64_t tick, double time, double dt, std::vector<SimEvent>& events, std::uint32_t seed) {
    const auto sharing = index.lateral.sharing ? laneSharingTargets(s, index, vehicles) : std::vector<std::size_t>{};
    if (index.lateral.on) moveLaterally(s, index, vehicles, tick, time, dt, events, seed, sharing);
    clearLaneSharingTargets(vehicles, sharing);
}
}
