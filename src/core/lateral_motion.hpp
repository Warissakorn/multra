#pragma once
// M3.7 lateral motion and its admission (docs/reference/LATERAL.md §7, D189). Runs only with the
// lateral switch on, after the tick's longitudinal step has published every body.
#include "types.hpp"
#include <cstdint>
#include <vector>

namespace multra {
// In vehicle-id order: each vehicle with a `lateralTarget` proposes a move toward it, capped at
// maxLateralSpeed * dt, kept inside the carriageway's outer edges and, on a side without a covering
// lane-change span, with its centre inside its lane. A move is admitted only if the new body
// overlaps (with positive area) no published body of this tick and no move admitted before it; a
// refused or absent move keeps `lateral` with `lateralSpeed` 0. A centre past a lane boundary that a
// span covers remaps the route (recordLaneChange, started at `tick`), re-expresses `lateral` and the
// target from the new lane's centre, and moves the vehicle's MovedEvent of `time` to the new lane.
// A body centred on its target clears it (LANE_CHANGE_DURATION §5, D206). `sharing`: the ascending
// slots whose target MOTORCYCLES §4 wrote this tick; for them D208's lane-based test does not refuse a
// step over a line (D752): §4's clear test and the 2D overlap do.
void moveLaterally(const Scenario& scenario, const ScenarioIndex& index, std::vector<Vehicle>& vehicles,
                   std::uint64_t tick, double time, double dt, std::vector<SimEvent>& events,
                   std::uint32_t seed, const std::vector<std::size_t>& sharing = {});
// The tick's sideways step, after its publish (D753): MOTORCYCLES §4's targets when index.lateral.sharing
// (laneSharingTargets, lane_sharing.hpp), then moveLaterally when index.lateral.on, both against the
// published bodies. §4's targets last this call only (D749), so a target present at the next tick's
// lane-change checks is always a lane change's (D206).
void moveSideways(const Scenario& scenario, const ScenarioIndex& index, std::vector<Vehicle>& vehicles,
                  std::uint64_t tick, double time, double dt, std::vector<SimEvent>& events, std::uint32_t seed);
// The clamp moveLaterally applies to a body of `width` whose front is at `front` on `route` (MOTORCYCLES
// §4 step 4 reads the same one): the front's lane section and its width there, and the offsets from that
// lane's centre the body may take -- inside the carriageway's outer edges and, on a side no lane-change
// span covers, inside its lane. low > high: none.
struct LateralReach { const SegmentCrossSection* section{}; double laneWidth{}, low{}, high{}; };
LateralReach lateralReach(const Scenario& scenario, const ScenarioIndex& index, std::size_t route,
                          double front, double rear, double width);
}
