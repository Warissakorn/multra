#pragma once
#include "network.hpp"
#include <optional>
#include <set>
#include <string>
#include <vector>

// Authored detectors (docs/reference/SIGNAL_ACTUATION.md §10): how they compile and what holds one.
namespace multra {
// How far a zone may pass its lane's end and still be on it, in metres: rounding, not placement.
inline constexpr double detectorTolerance = 1e-6;
// Each detector as the engine's: one zone per runtime section it lies on, the first under its own id
// and the rest `id/part-2`, ... Every phase that names it names all of its parts. Compiling a compiled
// Scenario's definition again adds nothing to its phases.
void appendDetectors(const Network&, const RuntimeSections&, Scenario&);
// Whether the detector lies on one of these Links or Connector lane paths.
bool detectorOn(const NetworkDetector&, const std::set<std::string>& links, const std::set<std::string>& paths);
// A3. The authored detectors a vehicle stands on at the state's time: one id however many parts it compiled to.
std::set<std::string> occupiedDetectorIds(const SimState&);
// The lane or path a detector lies on; empty when it is gone. `slotLength` is the last station on it.
std::optional<HeadSlot> detectorSlot(const Network&, const NetworkDetector&);
double slotLength(const HeadSlot&);
// The zone [from, to] as a closed ring over the lane, 0.15 m inside each edge so neighbours stay apart; empty
// when the zone has no length on the lane.
std::vector<Point> zoneOutline(const HeadSlot&, double from, double to);
}
