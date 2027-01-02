#include "conflicts.hpp"
#include "turn_on_red.hpp"
#include "yield_time.hpp"
#include <algorithm>
#include <cmath>

namespace multra {
namespace {
// Named numerical constants, not calibration (contract §1).
constexpr double kPast = 1e-9;          // m: a front this far beyond a line has crossed it
constexpr double kStoppedSpeed = 0.1;   // m/s: a leader slower than this is taken as standing
constexpr double kLineReach = 0.1;      // m: beyond the standstill distance, still "at" a Stop line
const ZoneSide& sideOf(const ConflictZone& z, ZoneRole role) { return role == ZoneRole::major ? z.major : z.minor; }
// One major body against its area: `d` is its front's distance short of entry (negative inside),
// `rearInside` its rear not yet clear of the exit. Route positions and spans (D202) share it.
void blockMajor(ZoneState& state, const ConflictZone& zone, double d, bool rearInside, double speed, const double* maxDeceleration = nullptr) {
    if (maxDeceleration && d >= 0) state.approaching.push_back({d, speed, *maxDeceleration}); // D618
    if (d < 0) { if (rearInside) state.majorBlocks = state.majorInside = true; }
    else if (d <= zone.headway) state.majorBlocks = true;
    // Equality satisfies the time threshold (contract §4); a standing vehicle beyond the
    // headway is a gap, not a block -- it cannot enter while a minor vehicle holds anyway.
    else if (speed > 0 && d / speed < zone.gapTime) state.majorBlocks = true;
}
// D618: the zone's test with the minor driver's own gap and impatience; with gapTime and no
// impatience it is exactly majorBlocks (contract §4).
bool blocksFor(const ZoneState& state, const ConflictZone& zone, double gap, double impatience) {
    if (state.majorInside) return true;
    for (const auto& m : state.approaching) {
        if (majorCanYield(impatience, m.distance, m.speed, m.maxDeceleration)) continue;
        if (m.distance <= zone.headway || (m.speed > 0 && m.distance / m.speed < gap)) return true;
    }
    return false;
}
// LATERAL §5 (D202): the spans a body casts on lanes other than its route's, with the switch on.
bool scansSpans(const ScenarioIndex& index) { return index.lateral.on && !index.lateral.zoneSides.empty(); }
}
double waitingRoom(const Scenario& scenario) {
    const auto standstill = [&](const std::string& id) {
        const auto behaviour = std::find_if(scenario.behaviours.begin(), scenario.behaviours.end(),
                                            [&](const auto& b) { return b.id == id; });
        return behaviour == scenario.behaviours.end() ? 0 : standstillGap(*behaviour);
    };
    double room = 0;
    for (const auto& type : scenario.vehicleTypes) room = std::max(room, type.length + standstill(type.behaviourId));
    // M3.3.2b: an assigned behaviour can need more room to wait; chaining stays conservative.
    for (const auto& entry : scenario.segmentBehaviours) {
        const auto type = std::find_if(scenario.vehicleTypes.begin(), scenario.vehicleTypes.end(),
                                       [&](const auto& t) { return t.id == entry.vehicleTypeId; });
        if (type != scenario.vehicleTypes.end()) room = std::max(room, type->length + standstill(entry.behaviourId));
    }
    return room;
}
ZonesOnSegment zonesOnSegment(const Scenario& scenario) {
    ZonesOnSegment result;
    for (std::size_t z = 0; z < scenario.conflictZones.size(); ++z)
        for (const auto role : {ZoneRole::major, ZoneRole::minor})
            for (const auto& id : sideOf(scenario.conflictZones[z], role).segmentIds) result[id].push_back(z);
    return result;
}
std::vector<RouteZone> zoneIncidence(const Scenario& scenario, const std::vector<RoutePart>& parts) {
    return zoneIncidence(scenario, parts, zonesOnSegment(scenario));
}
std::vector<RouteZone> zoneIncidence(const Scenario& scenario, const std::vector<RoutePart>& parts, const ZonesOnSegment& onSegment) {
    std::vector<RouteZone> result;
    std::vector<std::size_t> met; // the zones the route can meet, in the scenario's order
    for (const auto& part : parts)
        if (const auto at = onSegment.find(part.segmentId); at != onSegment.end()) met.insert(met.end(), at->second.begin(), at->second.end());
    std::sort(met.begin(), met.end());
    met.erase(std::unique(met.begin(), met.end()), met.end());
    for (const auto z : met)
        for (const auto role : {ZoneRole::major, ZoneRole::minor}) {
            const auto& zone = scenario.conflictZones[z];
            const auto& chain = sideOf(zone, role).segmentIds;
            // D827: every meeting, so a lap route (and a circuit's copies) meets the area on every pass.
            for (std::size_t p = 0; p < parts.size(); ++p) {
                const auto at = std::find(chain.begin(), chain.end(), parts[p].segmentId);
                if (at == chain.end()) continue;
                const auto k = static_cast<std::size_t>(at - chain.begin());
                const auto& side = sideOf(zone, role);
                RouteZone rz{z, role, k == 0 ? parts[p].start + side.entry : parts[p].start, 0, 0, 0, k > 0};
                // Follow the chain for as long as the route does; turning off frees the area there.
                std::size_t q = p, c = k;
                while (q + 1 < parts.size() && c + 1 < chain.size() && parts[q + 1].segmentId == chain[c + 1]) { ++q; ++c; }
                rz.exitAt = c + 1 == chain.size() ? parts[q].start + side.exit : parts[q].start + parts[q].length;
                rz.waitAt = parts[p].start + zone.waitPosition;
                rz.clearAt = rz.exitAt;
                result.push_back(rz);
                p = q;
            }
        }
    // Chain the minor zones with nowhere to wait between them, in the order the route meets them.
    const double room = waitingRoom(scenario);
    std::vector<RouteZone*> minors;
    for (auto& rz : result) if (rz.role == ZoneRole::minor) minors.push_back(&rz);
    std::stable_sort(minors.begin(), minors.end(), [](const auto* a, const auto* b) { return a->waitAt < b->waitAt; });
    for (std::size_t i = 0; i < minors.size();) {
        std::size_t j = i + 1;
        double exit = minors[i]->exitAt;
        while (j < minors.size() && minors[j]->waitAt - exit < room) { exit = std::max(exit, minors[j]->exitAt); ++j; }
        for (std::size_t m = i; m < j; ++m) { minors[m]->waitAt = minors[i]->waitAt; minors[m]->clearAt = exit; }
        i = j;
    }
    return result;
}
std::vector<ZoneState> summarizeZones(const Scenario& scenario, const ScenarioIndex& index,
                                      const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs) {
    if (!scansSpans(index)) return summarizeZones(scenario, index, vehicles, refs, {});
    return summarizeZones(scenario, index, vehicles, refs, occupiedSpans(scenario, vehicles, index, refs));
}
std::vector<ZoneState> summarizeZones(const Scenario& scenario, const ScenarioIndex& index,
                                      const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs,
                                      const std::vector<OccupiedSpan>& spans, const std::vector<SignalColor>* headColors) {
    // D869: a red head stops this vehicle before `entry`; one that cannot stop at it goes (as at the head itself).
    const auto stopsAtRed = [&](std::size_t v, double entry) {
        return std::any_of(index.routeHeads[refs[v].route].begin(), index.routeHeads[refs[v].route].end(), [&](const auto& at) {
            const double line = at.partStart + scenario.signalHeads[at.headIndex].position, gap = line - vehicles[v].distance;
            return gap >= -kPast && line <= entry && (*headColors)[at.headIndex] == SignalColor::red &&
                   !committed(vehicles[v].speed, std::max(0.0, gap), scenario.vehicleTypes[refs[v].type]);
        });
    };
    const bool seesRed = headColors && !index.zoneSeesRed.empty();
    std::vector<ZoneState> zones(scenario.conflictZones.size());
    if (zones.empty()) return zones;
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        const auto& vehicle = vehicles[v];
        const double rear = vehicle.distance - scenario.vehicleTypes[refs[v].type].length;
        for (const auto& rz : index.routeZones[refs[v].route]) {
            const auto& zone = scenario.conflictZones[rz.zoneIndex];
            auto& state = zones[rz.zoneIndex];
            if (rz.role == ZoneRole::minor) {
                if (vehicle.distance - rz.waitAt > kPast && rear < rz.exitAt) state.holders.push_back(vehicle.id);
                continue;
            }
            if (seesRed && index.zoneSeesRed[rz.zoneIndex] && stopsAtRed(v, rz.entryAt)) continue;
            const double decel = scenario.vehicleTypes[refs[v].type].maxDeceleration;
            blockMajor(state, zone, rz.entryAt - vehicle.distance, rear < rz.exitAt, vehicle.speed, index.yields ? &decel : nullptr);
        }
    }
    if (!scansSpans(index)) return zones;
    // A straddler occupies the zone of the other lane its body covers, as the other side sees it:
    // inside a major area it blocks, approaching on the chain's first segment it is anticipated,
    // inside a minor area it holds. It is not itself held there (D202).
    for (const auto& span : spans) {
        if (span.own) continue;
        for (const auto& side : index.lateral.zoneSides[span.segmentIndex]) {
            auto& state = zones[side.zone];
            const double d = side.lo - span.front;
            if (!side.major) { if (d < 0 && span.rear < side.hi) state.holders.push_back(span.vehicleId); }
            else if (side.first || d < 0) {
                double decel = 0; // D618: the straddler's own type, found by id (vehicles are in id order)
                if (index.yields) {
                    const auto at = std::lower_bound(vehicles.begin(), vehicles.end(), span.vehicleId, [](const auto& x, std::uint64_t id) { return x.id < id; });
                    if (at != vehicles.end() && at->id == span.vehicleId) decel = scenario.vehicleTypes[refs[static_cast<std::size_t>(at - vehicles.begin())].type].maxDeceleration;
                }
                blockMajor(state, scenario.conflictZones[side.zone], d, span.rear < side.hi, span.speed, index.yields ? &decel : nullptr);
            }
        }
    }
    return zones;
}
std::optional<double> zoneHold(const Scenario& scenario, const ScenarioIndex& index,
                               const std::vector<ZoneState>& zones, const Vehicle& vehicle,
                               const VehicleRefs& refs, const std::optional<Leader>& leader,
                               const StopService* service, std::uint64_t tick, std::uint32_t seed) {
    std::optional<double> hold;
    const auto& type = scenario.vehicleTypes[refs.type];
    const auto& behaviour = scenario.behaviours[refs.behaviour];
    for (const auto& rz : index.routeZones[refs.route]) {
        const auto& state = zones[rz.zoneIndex];
        double gap;
        if (rz.role == ZoneRole::minor) {
            gap = rz.waitAt - vehicle.distance;
            if (gap < -kPast) continue; // past the line: it holds the crossing, never revoked
            // A Stop is served once, and the service survives waiting for a gap (contract §5).
            const bool unserved = scenario.conflictZones[rz.zoneIndex].control == ZoneControl::stop &&
                !(service && service->line == rz.waitAt && !restsAtStop(service, tick));
            // Receiving space: a standing leader must leave room for the whole vehicle past the
            // exit -- the chain's last exit -- or it would be admitted only to stop inside.
            const bool exitTaken = leader && leader->speed < kStoppedSpeed &&
                vehicle.distance + leader->gap - rz.clearAt < type.length + standstillGap(behaviour);
            // A driver who cannot stop at the line goes, unless the area is physically taken.
            // D596: one resting at its line (LINE_APPROACH §9) with a residue of speed from the stop
            // that ended there has not "failed to stop": it is stopped.
            const bool resting = gap <= kPast && vehicle.speed < kStoppedSpeed;
            // VISIBILITY (D607): beyond its visibility the driver cannot judge the gap, so the area counts
            // as blocked (an unseen stretch may hold a major vehicle); commitment is unchanged.
            const bool unseen = gap > scenario.conflictZones[rz.zoneIndex].visibility + kPast;
            const auto& zone = scenario.conflictZones[rz.zoneIndex];
            const double waited = static_cast<double>(vehicle.standstillTicks) * scenario.timeStep; // D618
            const bool majorBlocks = !index.yields ? state.majorBlocks
                : blocksFor(state, zone, requiredGap(zone.gapTime, zone.gapReduction, behaviour, seed, vehicle, waited), impatienceAfter(behaviour, waited));
            const bool blocked = !resting && committed(vehicle.speed, std::max(0.0, gap), type, behaviour) ? state.majorInside : majorBlocks || unseen;
            if (!unserved && !blocked && !exitTaken) continue;
        } else {
            gap = rz.entryAt - vehicle.distance;
            if (gap < -kPast) continue;
            if (std::none_of(state.holders.begin(), state.holders.end(),
                             [&](auto id) { return id != vehicle.id; })) continue;
        }
        gap = std::max(0.0, gap);
        if (!hold || gap < *hold) hold = gap;
    }
    return hold;
}
std::vector<ValidationIssue> commitmentParameterIssues(const DriverBehaviour& b, const std::string& path) {
    if (!b.commitmentDeceleration) return {};
    const double d = *b.commitmentDeceleration; // COMMITMENT §2: (0, 15]
    if (std::isfinite(d) && d > 0 && d <= 15) return {};
    return {{"INVALID_BEHAVIOUR_PARAMETER", path + ".commitmentDeceleration"}};
}
double stopLineReach(const DriverBehaviour& b, double driverFactor, std::optional<double> cc1Share) {
    return desiredGap(b, driverFactor, kStoppedSpeed, cc1Share) + kLineReach;
}
bool atStopLine(const Vehicle& vehicle, double line, const DriverBehaviour& behaviour) {
    return vehicle.speed < kStoppedSpeed && line - vehicle.distance <= stopLineReach(behaviour, vehicle.driverFactor, vehicle.w99Cc1Share);
}
bool stopMade(const Vehicle& vehicle, double line, const DriverBehaviour& behaviour) {
    if (!behaviour.stopArrival) return atStopLine(vehicle, line, behaviour);
    return vehicle.speed < 0.5 && line - vehicle.distance <= stopLineReach(behaviour, vehicle.driverFactor, vehicle.w99Cc1Share); // M6_SWEEP §4 (D546), lever E
}
std::uint64_t stopDwellTicks(const DriverBehaviour& b, double dt) {
    if (!b.stopDwellTime) return 1;
    return std::max<std::uint64_t>(1, static_cast<std::uint64_t>(std::ceil(*b.stopDwellTime / dt - 1e-9)));
}
std::vector<ValidationIssue> stopDwellIssues(const DriverBehaviour& b, const std::string& path) {
    if (!b.stopDwellTime) return {};
    const double t = *b.stopDwellTime; // STOP_DWELL §2: (0, 60] s
    if (std::isfinite(t) && t > 0 && t <= 60) return {};
    return {{"INVALID_BEHAVIOUR_PARAMETER", path + ".stopDwellTime"}};
}
std::vector<StopService> refreshStops(const Scenario& scenario, const ScenarioIndex& index,
                                      const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs,
                                      const std::vector<StopService>& previous, std::uint64_t tick,
                                      const std::vector<SignalColor>* headColors) {
    std::vector<StopService> next;
    auto old = previous.begin();
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        const auto& vehicle = vehicles[v];
        while (old != previous.end() && old->vehicleId < vehicle.id) ++old;
        std::optional<double> line;
        for (const auto& rz : index.routeZones[refs[v].route])
            if (rz.role == ZoneRole::minor && scenario.conflictZones[rz.zoneIndex].control == ZoneControl::stop &&
                rz.waitAt - vehicle.distance >= -kPast && (!line || rz.waitAt < *line)) line = rz.waitAt;
        for (const auto& rr : index.routeRules[refs[v].route]) { // D615: a Stop on a priority rule's line
            const double at = rr.partStart + scenario.priorityRules[rr.ruleIndex].yieldPosition;
            if (scenario.priorityRules[rr.ruleIndex].stop && at - vehicle.distance >= -kPast && (!line || at < *line)) line = at;
        }
        if (headColors && !scenario.turnsOnRed.empty()) // D905: a turn on red stops first, as at a Stop line
            if (const auto red = redTurnLine(scenario, index, vehicle, refs[v], *headColors); red && (!line || *red < *line)) line = red;
        if (!line) continue; // no Stop ahead: passing the last line cleared its service
        if (old != previous.end() && old->vehicleId == vehicle.id && old->line == *line) { next.push_back(*old); continue; }
        const auto& behaviour = scenario.behaviours[refs[v].behaviour];
        if (stopMade(vehicle, *line, behaviour)) next.push_back({vehicle.id, *line, tick, stopDwellTicks(behaviour, scenario.timeStep)});
    }
    return next;
}
std::vector<ZoneCap> resolveRequests(const Scenario& scenario, const ScenarioIndex& index,
                                     const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs,
                                     const std::vector<double>& moves, const std::vector<std::optional<VehicleLeader>>& leaders,
                                     const std::vector<OccupiedSpan>& spans) {
    std::vector<ZoneCap> caps;
    if (scenario.conflictZones.empty()) return caps;
    std::vector<bool> majorSweeps(scenario.conflictZones.size(), false);
    // D202: a straddler's span on a major chain sweeps that area too. Spans come in vehicle order, so
    // one cursor finds each span's move; the move is mapped one to one (exact on a straight Link).
    if (scansSpans(index))
        for (std::size_t s = 0, v = 0; s < spans.size(); ++s) {
            while (v + 1 < vehicles.size() && vehicles[v].id != spans[s].vehicleId) ++v;
            if (spans[s].own || vehicles[v].id != spans[s].vehicleId) continue;
            for (const auto& side : index.lateral.zoneSides[spans[s].segmentIndex])
                if (side.major && spans[s].front + moves[v] > side.lo && spans[s].rear < side.hi) majorSweeps[side.zone] = true;
        }
    // One request per vehicle crossing a line this tick: a chain shares one line, so a request
    // is made to every zone of it at once, and its receiving space is past the chain's end.
    struct Request { std::size_t vehicle; double distance, clearAt; std::vector<std::size_t> zones; };
    std::vector<Request> requests;
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        const double length = scenario.vehicleTypes[refs[v].type].length;
        const double from = vehicles[v].distance, to = from + moves[v];
        for (const auto& rz : index.routeZones[refs[v].route]) {
            if (rz.role == ZoneRole::minor) {
                // Crossing the line this tick: a new request, not yet a grant.
                if (from - rz.waitAt > kPast || to - rz.waitAt <= kPast) continue;
                if (requests.empty() || requests.back().vehicle != v)
                    requests.push_back({v, std::max(0.0, rz.waitAt - from), rz.clearAt, {}});
                auto& request = requests.back();
                request.distance = std::min(request.distance, std::max(0.0, rz.waitAt - from));
                request.clearAt = std::max(request.clearAt, rz.clearAt);
                request.zones.push_back(rz.zoneIndex);
            } else if (to > rz.entryAt && from - length < rz.exitAt) {
                // Its front reaches the area at some instant of the tick while its rear is not
                // yet clear: the whole swept interval, not just where the tick ends.
                majorSweeps[rz.zoneIndex] = true;
            }
        }
    }
    std::vector<bool> capped(requests.size(), false);
    for (std::size_t i = 0; i < requests.size(); ++i)
        for (const auto z : requests[i].zones) if (majorSweeps[z]) capped[i] = true;
    // Receiving space shared by requests queueing behind one standing leader. Requests are in
    // vehicle order, which is id order, so the lower id is served first; each takes its length
    // plus standstill of the room past its own clearing point.
    for (std::size_t i = 0; i < requests.size(); ++i) {
        const auto& leader = leaders[requests[i].vehicle];
        if (capped[i] || !leader || leader->speed >= kStoppedSpeed) continue;
        double taken = 0;
        for (std::size_t j = 0; j < i; ++j) {
            const auto& other = leaders[requests[j].vehicle];
            if (capped[j] || !other || other->vehicleId != leader->vehicleId) continue;
            const auto& r = refs[requests[j].vehicle];
            taken += scenario.vehicleTypes[r.type].length + standstillGap(scenario.behaviours[r.behaviour]);
        }
        const auto& own = refs[requests[i].vehicle];
        const double need = scenario.vehicleTypes[own.type].length + standstillGap(scenario.behaviours[own.behaviour]);
        const double room = vehicles[requests[i].vehicle].distance + leader->gap - requests[i].clearAt;
        if (taken > 0 && room - taken < need) capped[i] = true;
    }
    for (std::size_t i = 0; i < requests.size(); ++i)
        if (capped[i]) caps.push_back({requests[i].vehicle, requests[i].distance});
    return caps;
}
}
