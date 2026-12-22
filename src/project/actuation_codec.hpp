#pragma once
#include "document.hpp"
#include "json.hpp"

// Detectors and actuated timing in a project file, schema 91 (docs/reference/SIGNAL_ACTUATION.md §10.1).
namespace multra {
bool usesActuation(const ProjectDocument&);
// Refuses network.detectors, a controller's `actuated` and a group's `actuation`, even null, at its path.
void rejectActuationBefore91(const Json& file);
void addDetectorsJson(const Network&, Json& network);
Json phaseActuationJson(const PhaseActuation&);
namespace networkCodec {
std::vector<NetworkDetector> readDetectors(const Json& network, int version);
PhaseActuation readPhaseActuation(const Json&, const std::string& path);
inline constexpr std::pair<const char*, PhaseRecall> phaseRecalls[] = {
    {"none", PhaseRecall::none}, {"minimum", PhaseRecall::minimum}, {"maximum", PhaseRecall::maximum}};
}
}
