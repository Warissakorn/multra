#pragma once
// M3.2.8b: mandatory lane changes (docs/reference/M3_8_CONTRACT.md §2). A vehicle on a stub route -- one
// whose lane cannot reach its movement's end -- moves to an adjacent chain of the same movement
// when both the gap ahead and the gap behind are safe there. Everything is read off the tick's
// pre-step snapshot and decided in vehicle-id order, with no random draw, so replay is exact.
#include "following.hpp"
#include "routes.hpp"
#include <limits>
#include <optional>

namespace multra {
// Whether a span's from-range holds the whole body: the one test the start and the crossing share (D444).
inline bool spanHolds(const RouteLaneChange& change, double front, double rear) {
    return rear >= change.fromStart - 1e-9 && front <= change.fromEnd + 1e-9;
}
// Validation of the compiled spans and dead ends; called by validateScenario.
std::vector<ValidationIssue> laneChangeIssues(const Scenario&);
// OVERTAKING §2 (D215): kerbLaneBias outside (0, 5], or without D95's threshold, at `path`.kerbLaneBias.
std::vector<ValidationIssue> kerbParameterIssues(const DriverBehaviour& behaviour, const std::string& path);
// B-3 (MERGE_DECELERATION.md §2, D221): each mandatory deceleration key in (0, 15].
std::vector<ValidationIssue> mandatoryParameterIssues(const DriverBehaviour& behaviour, const std::string& path);
// Fills the index's lane-change fields. Needs `index.parts` already built.
void indexLaneChanges(const Scenario&, ScenarioIndex&);
// How many changes each route still needs: 0 for a route without a dead end, else one more than
// the best target reachable through its spans. UINT32_MAX when no chain of spans reaches a full
// route. Shared by the index and by validation, so the two cannot disagree.
std::vector<std::uint32_t> laneChangesRemaining(const Scenario&);
// With `lateralTarget` (LANE_CHANGE_DURATION §3, D206), the change is a lateral move toward the
// target lane's centre, from the current one; the route remaps later, at the crossing.
struct LaneChange { std::size_t vehicle{}; std::uint32_t route{}; double distance{}; std::optional<double> lateralTarget; };
// This tick's accepted changes: the mandatory ones in vehicle order, then the discretionary ones (D95). `stopService` is the previous tick's table: a
// vehicle serving a Stop line does not change lanes, since its line is a distance on its route.
// `desires` receives (vehicle, LC2013 desires after this tick) for each vehicle OVERTAKING_INCENTIVE §3 updated.
std::vector<LaneChange> decideLaneChanges(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&,
                                          const std::vector<VehicleRefs>&, const std::vector<OccupiedSpan>&,
                                          const SpanBuckets&, const std::vector<StopService>& stopService,
                                          std::uint64_t tick,
                                          std::vector<std::pair<std::size_t, SpeedGainDesire>>* desires = nullptr);
// Moves `vehicle` to `route` at `distance`, as a change started at `tick`: the LaneChangeEvent, the
// D101 hold's record and the display trace. Shared by the instantaneous change and LATERAL §7's crossing.
// D823: onto a member of a route tie, the route is drawn among the group (route_ties.hpp) with `seed`.
void recordLaneChange(const Scenario&, const ScenarioIndex&, Vehicle& vehicle, std::uint32_t route, double distance,
                      std::uint64_t tick, double time, std::vector<SimEvent>& events, std::uint32_t seed);
// An accepted change: a lateral one sets the vehicle's target, an instantaneous one records it now.
void applyLaneChange(const Scenario&, const ScenarioIndex&, Vehicle& vehicle, const LaneChange& change,
                     std::uint64_t tick, double time, std::vector<SimEvent>& events, std::uint32_t seed);
// A place a vehicle holds back from so that a changer can come in ahead of it. Waiting (D71): a
// standing obstacle that caps the move. Moving (cooperative braking, M3.2.8c): a leader at the
// changer's speed that the vehicle brakes behind at no more than its
// maxDecelerationCooperativeBraking, with no cap.
struct CourtesyHold {
    double gap{std::numeric_limits<double>::infinity()}, speed{};
    bool moving{};
    double acceleration{}; // a moving changer's; 0 for a waiting one (W74.md §2)
    double cap{};          // a moving hold brakes no harder than this (D90's parameter, or D207's comfortable)
};
// Rule 4 as D208 tests it (lane_swap.cpp, D446): vehicle `f` accepts `leader` -- its car-following
// brakes no harder than comfortably and this tick's move stays inside the room the leader leaves.
bool acceptsAsLeader(const Scenario&, const std::vector<Vehicle>&, const std::vector<VehicleRefs>&,
                     std::size_t f, const Leader& leader);
// D207/D446: stub vehicle `x`'s swapping partner holds back behind x's target place (lane_swap.cpp).
void yieldMutual(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&, const std::vector<VehicleRefs>&,
                 const std::vector<OccupiedSpan>&, const SpanBuckets&, std::size_t x, const RouteLaneChange& change,
                 std::vector<CourtesyHold>& holds);
// D451: a change under way already counts, for D207, as on the stub route it leads to -- its
// partners there yield from the start of the crossing, not from its end (lane_swap.cpp).
void yieldMutualUnderWay(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&, const std::vector<VehicleRefs>&,
                         const std::vector<OccupiedSpan>&, const SpanBuckets&, std::size_t x, std::vector<CourtesyHold>& holds);
// D450 (contract §2, "Cooperation"): vehicle `v`'s mandatory change onto `change.target` at `at`
// would land, still a stub, inside the target place (widened by the standstill distance) of a stub
// on its next target lane that needs the landing lane and is waiting or inside its look-ahead.
bool landsInWaitingPlace(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&, const std::vector<VehicleRefs>&,
                         const std::vector<OccupiedSpan>&, const SpanBuckets&, std::size_t v, const RouteLaneChange& change, double at);
// Cooperation (contract §2): for each vehicle, the nearest place it holds back from; gap
// +infinity for none. For a stub vehicle waiting at its dead end, the nearest vehicle behind its
// target place that can stop there comfortably and without a clamp holds back. For one still
// moving inside its look-ahead (it must brake for its dead end), the nearest whose behaviour has
// maxDecelerationCooperativeBraking and can fall in behind it at that deceleration. Any nearer
// pass first. Read off the snapshot; nothing is stored.
std::vector<CourtesyHold> courtesyHolds(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&,
                                        const std::vector<VehicleRefs>&, const std::vector<OccupiedSpan>&, const SpanBuckets&);
}
