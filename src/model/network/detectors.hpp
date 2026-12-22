#pragma once
#include "network.hpp"
#include <set>
#include <string>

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
}
