#pragma once
// M3.2.3a: the crossing admission runtime (docs/reference/M3_CONTRACT.md §4). Everything here reads the
// immutable pre-step snapshot, so no vehicle's decision depends on the order vehicles are visited.
#include "following.hpp"
#include "routes.hpp"
#include <map>
#include <string>
#include <vector>

namespace multra {
// Every zone this route meets, in route distances (M3.2.3b). Shared by the run index and by
// validation, so the two cannot disagree about where a route meets a chain. Minor zones with
// less than one vehicle (the longest type plus its standstill distance) between one's exit and
// the next one's line are chained: they share the first line and the last exit, so a vehicle is
// admitted to all of them at once or to none (A15).
std::vector<RouteZone> zoneIncidence(const Scenario&, const std::vector<RoutePart>& parts);
// The zones, by index, with a side over each segment: for a caller that asks for every route (D882).
using ZonesOnSegment = std::map<std::string, std::vector<std::size_t>>;
ZonesOnSegment zonesOnSegment(const Scenario&);
std::vector<RouteZone> zoneIncidence(const Scenario&, const std::vector<RoutePart>& parts, const ZonesOnSegment&);
// The room a vehicle needs to wait in: the longest type plus its standstill distance. Less than
// this between two zones means a vehicle waiting at the second still occupies the first.
double waitingRoom(const Scenario&);
// M3.2.8a (docs/reference/M3_8_CONTRACT.md §1): a vehicle `gap` short of a line it gives way at that cannot
// stop there at its type's maximum deceleration. A committed vehicle ignores the anticipation
// part of the gap test (headway, gapTime), never occupancy, an unserved Stop, receiving space or
// the swept check. Read off the snapshot, never stored. Equality can stop.
inline bool committed(double speed, double gap, const VehicleType& type) {
    return speed * speed > 2 * type.maxDeceleration * gap;
}
// B-2 (docs/reference/COMMITMENT.md, D219): at a give-way line the behaviour's
// commitmentDeceleration, when set, replaces the maximum; the lower of the two wins. Signal heads
// keep the type-only test (owner).
// M3.2.8a.1 (GIVE_WAY_STOP §2, D240): the braking that stops a moving vehicle exactly at a give-way
// line `gap` ahead, when it fits the type's maximum; otherwise none, and the caller clamps as before.
inline std::optional<double> stopAtLine(double speed, double gap, const VehicleType& type) {
    if (speed <= 0 || gap <= 0 || speed * speed > 2 * type.maxDeceleration * gap) return std::nullopt;
    return -(speed * speed) / (2 * gap);
}
// M3.2.8a.1 (MERGE_CLAMPS §2-§3, D251; relievedCap is in caps.cpp): this tick's hard cap, min(holds, leaderCap),
// leaderCap being the leader's gap less the standstill distance. Only when `proposed` passes it: `leaderTravel` credits what the leader's rear must still travel on
// this route under its type's maximum braking; `sideEntryAtLine` caps a vehicle held at a give-way line nearer
// than a leader partly off its route by its holds, not by that leader. The rules off: exactly the plain cap.
struct LateralFilter;
double relievedCap(const Scenario&, const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs, const Vehicle& vehicle,
                   const std::vector<RoutePart>& parts, const std::vector<OccupiedSpan>& spans, const SpanBuckets& buckets,
                   const LateralFilter* lateral, const Leader& leader, double leaderCap, double holdCap, double giveWayLine, double proposed, double dt);
// The common tick moves within the plain cap and never leaves this inline test.
inline double tickCap(const Scenario& scenario, const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs, const Vehicle& vehicle,
                      const std::vector<RoutePart>& parts, const std::vector<OccupiedSpan>& spans, const SpanBuckets& buckets,
                      const LateralFilter* lateral, const std::optional<Leader>& leader, double leaderCap, double holdCap, double giveWayLine,
                      double proposed, double dt) {
    const double cap = std::min(holdCap, leaderCap);
    if (proposed <= cap || leaderCap >= holdCap) [[likely]] return cap;
    return relievedCap(scenario, vehicles, refs, vehicle, parts, spans, buckets, lateral, *leader, leaderCap, holdCap, giveWayLine, proposed, dt);
}
inline bool committed(double speed, double gap, const VehicleType& type, const DriverBehaviour& behaviour) {
    const double deceleration = std::min(behaviour.commitmentDeceleration.value_or(type.maxDeceleration), type.maxDeceleration);
    return speed * speed > 2 * deceleration * gap;
}
std::vector<ValidationIssue> commitmentParameterIssues(const DriverBehaviour&, const std::string& path);
// One zone as the snapshot sees it at the start of a tick.
struct ZoneState {
    bool majorBlocks{};                  // a major vehicle is inside, within headway, or within gapTime
    bool majorInside{};                  // the occupancy part alone: a major front past entry, rear not clear
    std::vector<std::uint64_t> holders;  // minor vehicles past the waiting line, rear not yet clear
    // YIELD_IMPATIENCE (D618), only under index.yields: each major body short of entry, so a minor
    // driver's own gap and impatience can be tested against it (majorBlocks keeps the zone's gapTime).
    struct Approach { double distance{}, speed{}, maxDeceleration{}; };
    std::vector<Approach> approaching;
};
// With the lateral switch on, a span a body casts on another lane (`own = false`, LATERAL §5) also
// occupies that lane's zones (D202): inside a major area it blocks, on the chain's first segment short
// of entry it is anticipated by headway and gapTime, inside a minor area it holds. `spans` is the
// snapshot's occupiedSpans; the overload without it builds them only when the switch is on.
// D869 (PERMITTED_TURNS §3): with `headColors`, at a zone of ScenarioIndex::zoneSeesRed a major vehicle that a red
// head will stop short of the area is not anticipated. A straddler's span on another lane still is.
std::vector<ZoneState> summarizeZones(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&,
                                      const std::vector<VehicleRefs>&, const std::vector<OccupiedSpan>& spans,
                                      const std::vector<SignalColor>* headColors = nullptr);
std::vector<ZoneState> summarizeZones(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&,
                                      const std::vector<VehicleRefs>&);
// The nearest line a zone holds this vehicle at, as a distance ahead of its front; none when no
// zone holds it. A minor vehicle waits at its waiting line while the major side blocks or its
// receiving space past the exit is taken by a stopped leader; a major vehicle waits at the entry
// while another vehicle holds the crossing.
// A Stop zone (M3.2.5) also holds a minor vehicle at its line until `service` says it has served
// that line by `tick`, whatever the gap.
std::optional<double> zoneHold(const Scenario&, const ScenarioIndex&, const std::vector<ZoneState>&,
                               const Vehicle&, const VehicleRefs&, const std::optional<Leader>& leader,
                               const StopService* service = nullptr, std::uint64_t tick = 0, std::uint32_t seed = 0);
// M3.2.5, contract §5: the stop-service table for the snapshot at the start of `tick`, from the
// previous one. Each vehicle keeps at most one entry, for the nearest Stop line it has not passed:
// carried over while it is the same line, created when the vehicle has come to the line -- slower
// than walking pace (kStoppedSpeed), front within stopLineReach of it. A queued vehicle behind a
// leader stands a vehicle length further back, so it has not reached the line. Sorted by id.
//
// The reduced car-following model never brings a vehicle to exactly zero behind a line: it crawls
// ever slower towards its standstill gap. So the Stop itself finishes the stop -- restsAtStop --
// and the vehicle stands at zero speed for the tick that entry was made in and one whole tick
// more before it has served the line (the one-tick minimum of §5; no dwell parameter is added).
// How far short of a line a vehicle at walking pace is still "at" it: the gap car-following keeps
// behind a standing obstacle at kStoppedSpeed, plus kLineReach.
double stopLineReach(const DriverBehaviour&, double driverFactor, std::optional<double> cc1Share = {});
// Come to the line, in that sense: below walking pace with the front within stopLineReach. A Stop and a
// parking lot's gate (M8.4a) use this one test.
bool atStopLine(const Vehicle&, double line, const DriverBehaviour&);
bool stopMade(const Vehicle&, double line, const DriverBehaviour&); // refreshStops' test: atStopLine, or lever E (D546)
// Held at rest by its Stop this tick: service began but has not yet run a whole tick at zero.
inline bool restsAtStop(const StopService* s, std::uint64_t tick) { return s && s->since + s->ticks >= tick; }
// Vehicle `v` has made its stop at `line`; `stopOf` is empty when no vehicle is at a Stop.
inline bool stopServed(const std::vector<const StopService*>& stopOf, std::size_t v, double line, std::uint64_t tick) {
    return !stopOf.empty() && stopOf[v] && stopOf[v]->line == line && !restsAtStop(stopOf[v], tick);
}
// B-8 (docs/reference/STOP_DWELL.md, D231): the whole ticks of rest after coming to the line; one without
// stopDwellTime, as always.
std::uint64_t stopDwellTicks(const DriverBehaviour&, double timeStep);
std::vector<ValidationIssue> stopDwellIssues(const DriverBehaviour&, const std::string& path);
std::vector<StopService> refreshStops(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&,
                                      const std::vector<VehicleRefs>&, const std::vector<StopService>& previous,
                                      std::uint64_t tick, const std::vector<SignalColor>* headColors = nullptr);
// Phase 2, after every candidate move is known and before any is published. A minor vehicle
// crossing its waiting line this tick is a request, and it is capped back at the line when:
//  - a major vehicle's front reaches that zone's area within the same tick (the swept check); or
//  - it and other requests of this tick wait on the same standing leader, which leaves room for
//    fewer of them than asked -- lower vehicle ids are served first (receiving space, M3.2.3c).
// `moves` is each vehicle's candidate distance, `leaders` its snapshot vehicle leader, `spans` the
// snapshot's occupiedSpans: a straddler's span on a major chain sweeps that area too (D202).
struct ZoneCap { std::size_t vehicle{}; double distance{}; };
struct VehicleLeader { double gap{}, speed{}; std::uint64_t vehicleId{}; };
std::vector<ZoneCap> resolveRequests(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&,
                                     const std::vector<VehicleRefs>&, const std::vector<double>& moves,
                                     const std::vector<std::optional<VehicleLeader>>& leaders,
                                     const std::vector<OccupiedSpan>& spans);
}
