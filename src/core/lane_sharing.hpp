#pragma once
#include "types.hpp"
#include <string>
#include <vector>

namespace multra {
// M3.8 lane sharing (docs/reference/MOTORCYCLES.md §6, §11, D747). Slice 1: the keys, their names and
// their validation. Slice 2: §4's targets in the tick.
// The two number keys: the one list the codec, the serializer and the validator read (hard rule 3).
struct LaneSharingKey {
    const char* name;
    std::optional<double> LaneSharingParameters::* member;
};
const std::vector<LaneSharingKey>& laneSharingNumberKeys();
inline constexpr const char* kDesiredLateralPositionKey = "desiredLateralPosition";
// The text a file carries for each position; the names exist only here.
const char* lateralPositionName(LateralPosition position);
std::optional<LateralPosition> lateralPositionFromName(const std::string& name);
bool hasLaneSharing(const LaneSharingParameters& parameters);
// §6: out-of-range numbers, one filtering key without the other, and any key without LATERAL §9's
// three. One INVALID_BEHAVIOUR_PARAMETER at `path.<first offending key>`, or none.
std::vector<ValidationIssue> laneSharingIssues(const LateralParameters& parameters, const std::string& path);
// Slice 2 (§4, D749), defined in lane_sharing_target.cpp. Runs only with index.lateral.sharing, after the
// tick's publish and before moveLaterally: writes each named vehicle's `lateralTarget` for this tick
// (seek past a slow leader, else settle) and returns the slots it wrote, in vehicle-id order.
std::vector<std::size_t> laneSharingTargets(const Scenario& scenario, const ScenarioIndex& index, std::vector<Vehicle>& vehicles);
// The target lasts one tick (D749): after moveLaterally, the slots written are cleared again, so a
// target present at the next tick's lane-change checks is always a lane change's (D206).
void clearLaneSharingTargets(std::vector<Vehicle>& vehicles, const std::vector<std::size_t>& written);
}
