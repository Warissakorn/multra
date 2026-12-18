#include "lane_sharing.hpp"
#include "lateral.hpp"
#include "lateral_motion.hpp"
#include "leaders.hpp"
#include "routes.hpp"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>
#include <optional>

// M3.8 slice 2 (docs/reference/MOTORCYCLES.md §4, D749): the filtering target and the settle.
namespace multra {
namespace {
// A numerical margin, not behaviour: a target clears its leader by dLat and this much more. Touching
// counts as overlapping (LATERAL §6), so a body exactly dLat away would still follow its leader.
constexpr double kClearMargin = 1e-6;
constexpr std::uint64_t kNobody = std::numeric_limits<std::uint64_t>::max();
struct Bodies { std::vector<OccupiedSpan> spans; SpanBuckets buckets; };
// §4 step 4's clear test: no published body but `self`'s and `except`'s overlaps [from, to] along the
// vehicle's route parts and `band` across, touching included. Each part's own lane and the lanes
// beside it are read, a neighbour's span at the same reference station (mapStation).
bool clear(const Scenario& s, const ScenarioIndex& index, const Bodies& b, const std::vector<RoutePart>& parts,
           std::uint64_t self, std::uint64_t except, double from, double to, const LateralBand& band) {
    const auto none = [&](std::size_t segment, double low, double high) {
        for (auto i = b.buckets.start[segment]; i < b.buckets.start[segment + 1]; ++i) {
            const auto& o = b.spans[b.buckets.items[i]];
            if (o.vehicleId == self || o.vehicleId == except) continue;
            if (s.segmentCrossSections[o.segmentIndex].carriageway != band.carriageway) continue;
            if (o.rear <= high && low <= o.front && bandsOverlap(band.right, band.left, o.right, o.left)) return false;
        }
        return true;
    };
    for (const auto& part : parts) {
        if (part.start > to) break; // parts ascend
        if (part.start + part.length < from) continue;
        const double low = from - part.start, high = to - part.start;
        if (!none(part.segmentIndex, low, high)) return false;
        const auto& section = s.segmentCrossSections[part.segmentIndex];
        const double length = s.segments[part.segmentIndex].length;
        for (const auto n : index.lateral.neighbours[part.segmentIndex]) {
            const auto& other = s.segmentCrossSections[n];
            const double otherLength = s.segments[n].length;
            if (!none(n, mapStation(section, length, other, otherLength, low), mapStation(section, length, other, otherLength, high)))
                return false;
        }
    }
    return true;
}
// Step 3: the leader's body across, on the follower's carriageway (its own span when it has one there).
const OccupiedSpan* bodyOf(const Scenario& s, const Bodies& b, std::uint64_t id, std::size_t carriageway) {
    const OccupiedSpan* body = nullptr;
    for (const auto& o : b.spans)
        if (o.vehicleId == id && s.segmentCrossSections[o.segmentIndex].carriageway == carriageway && (!body || o.own)) body = &o;
    return body;
}
// Step 5's candidate, or none: kerb/offside dLat inside that lane edge (the centre in a lane too narrow
// for that), centre 0, any (or absent) the nearest place with the whole body in the lane when it is not.
std::optional<double> settleAt(LateralPosition at, int kerb, double laneWidth, double width, double dLat, double lateral) {
    const double half = laneWidth / 2, inside = std::max(0.0, half - width / 2);
    switch (at) {
    case LateralPosition::centre: return 0.0;
    case LateralPosition::any: if (std::abs(lateral) > inside) return std::clamp(lateral, -inside, inside); return std::nullopt;
    case LateralPosition::kerb: case LateralPosition::offside: {
        if (laneWidth < width + 2 * dLat) return 0.0;
        const int side = at == LateralPosition::kerb ? kerb : -kerb;
        return side * (half - dLat - width / 2);
    }
    }
    return std::nullopt;
}
}

std::vector<std::size_t> laneSharingTargets(const Scenario& s, const ScenarioIndex& index, std::vector<Vehicle>& vehicles) {
    std::vector<std::size_t> written;
    const auto refs = resolveRefs(s, vehicles, index);
    // §3 and step 1: a vehicle whose behaviour carries a key, with no lane change under way.
    const auto named = [&](std::size_t v) {
        const auto& lateral = s.behaviours[refs[v].behaviour].lateral;
        return !vehicles[v].lateralTarget && lateral.maxLateralSpeed && hasLaneSharing(lateral.sharing);
    };
    // D209's pattern: only bodies that can matter are built -- those on a named vehicle's segments from its
    // rear to filterStartGap ahead (the leader that counts and the clear tests lie there), their neighbours'
    // and theirs (a body reaches a lane from its own or the next one).
    std::vector<char> near(s.segments.size(), 0);
    const auto mark = [&](std::size_t own) {
        near[own] = 1;
        for (const auto n : index.lateral.neighbours[own]) {
            near[n] = 1;
            for (const auto m : index.lateral.neighbours[n]) near[m] = 1;
        }
    };
    const auto onParts = [&](std::size_t v, double ahead, auto&& f) {
        const double front = vehicles[v].distance, rear = front - s.vehicleTypes[refs[v].type].length;
        for (const auto& part : index.parts[refs[v].route]) {
            if (part.start > front + ahead) break; // parts ascend
            if (part.start + part.length >= rear) f(part.segmentIndex);
        }
    };
    bool any = false;
    for (std::size_t v = 0; v < vehicles.size(); ++v)
        if (named(v)) { any = true; onParts(v, s.behaviours[refs[v].behaviour].lateral.sharing.filterStartGap.value_or(0), mark); }
    if (!any) return written;
    Bodies b;
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        bool reaches = false;
        onParts(v, 0, [&](std::size_t own) { reaches = reaches || near[own]; });
        if (reaches) appendVehicleSpans(b.spans, s, index, vehicles[v], refs[v]);
    }
    b.buckets = bucketSpans(b.spans, s.segments.size());
    const int kerb = s.drivingSide == DrivingSide::left ? +1 : -1; // y is positive to the left of travel
    const auto lengthOf = [&](std::uint64_t id) { // vehicles ascend by id
        const auto it = std::lower_bound(vehicles.begin(), vehicles.end(), id, [](const Vehicle& v, std::uint64_t x) { return v.id < x; });
        return it != vehicles.end() && it->id == id ? s.vehicleTypes[it->typeIndex].length : 0.0;
    };
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        if (!named(v)) continue; // a target written earlier in the order is not read: `b` is the published bodies
        auto& m = vehicles[v];
        const auto& behaviour = s.behaviours[refs[v].behaviour];
        const auto& sharing = behaviour.lateral.sharing;
        const auto& type = s.vehicleTypes[refs[v].type];
        const auto& parts = index.parts[refs[v].route];
        const double front = m.distance, rear = front - type.length, width = type.width;
        const double dLat = lateralDistance(behaviour.lateral, m.speed);
        const auto reach = lateralReach(s, index, refs[v].route, front, rear, width);
        // D752: the band swept on the way -- from the body where it stands to the body at `lateral` widened by
        // dLat -- so a candidate beyond a body is not taken across it. The body where it stands is not widened:
        // a body already within dLat of it must not refuse a move away.
        const auto now = bodyBand(*reach.section, width, m.lateral);
        const auto bandAt = [&](double lateral) {
            auto band = bodyBand(*reach.section, width, lateral, dLat);
            band.right = std::min(band.right, now.right); band.left = std::max(band.left, now.left);
            return band;
        };
        std::optional<double> target;
        bool seeking = false;
        if (sharing.filterBelowSpeed && sharing.filterStartGap) { // step 2: something to pass
            const auto filter = followerFilter(s, index, parts, front, width, m.lateral, behaviour, m.speed);
            std::uint64_t id = kNobody;
            const auto leader = closestVehicle(m, parts, b.spans, b.buckets, &id, &filter);
            seeking = leader && leader->gap <= *sharing.filterStartGap && leader->speed < *sharing.filterBelowSpeed;
            const auto* body = seeking ? bodyOf(s, b, id, reach.section->carriageway) : nullptr;
            const double leaderFront = seeking ? front + leader->gap + lengthOf(id) : 0;
            for (const int side : {-kerb, kerb}) { // step 3: away from the kerb first
                if (!body) break;
                const double y = side < 0 ? body->right - dLat - width / 2 - kClearMargin : body->left + dLat + width / 2 + kClearMargin;
                const double lateral = y - reach.section->centre;
                if (lateral < reach.low || lateral > reach.high) continue; // step 4: reachable
                if (!clear(s, index, b, parts, m.id, id, rear, leaderFront, bandAt(lateral))) continue; // and clear
                target = lateral;
                break;
            }
        }
        if (!seeking) { // step 5: settle, only into space clear from the rear to filterStartGap ahead
            const auto want = settleAt(sharing.desiredLateralPosition.value_or(LateralPosition::any), kerb,
                                       reach.laneWidth, width, dLat, m.lateral);
            if (want && *want != m.lateral &&
                clear(s, index, b, parts, m.id, kNobody, rear, front + sharing.filterStartGap.value_or(0), bandAt(*want)))
                target = want;
        }
        if (target && *target != m.lateral) { m.lateralTarget = target; written.push_back(v); }
    }
    return written;
}
void clearLaneSharingTargets(std::vector<Vehicle>& vehicles, const std::vector<std::size_t>& written) {
    for (const auto v : written) vehicles[v].lateralTarget.reset();
}
}
