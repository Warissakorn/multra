#pragma once
#include "document.hpp"
#include "json.hpp"

// Detectors and actuated timing in a project file, schema 91 (docs/reference/SIGNAL_ACTUATION.md §10.1), and
// two rings, schema 92 (SIGNAL_RINGS.md §2); a detector's `delay`, schema 93 (SIGNAL_ACTUATION §13).
namespace multra {
bool usesActuation(const ProjectDocument&);
bool usesSignalRings(const ProjectDocument&);
bool usesDetectorDelay(const ProjectDocument&);
bool usesSecondMaximum(const ProjectDocument&); // a phase's `secondMaxGreen`, a controller's `secondMaxTimes`, schema 95 (D870)
bool usesTurnOnRed(const ProjectDocument&); // a head's `turnOnRed`, schema 97 (TURN_ON_RED §5)
bool usesPermittedGroup(const ProjectDocument&); // a head's `permittedGroup`, schema 94 (PERMITTED_TURNS §5)
// Refuses, even null and at its path, a key the file's version does not have: before 91 network.detectors, a
// controller's `actuated` and a group's `actuation`; before 92 `rings`, `dualEntry` and `simultaneousGapOut`; before 93 a detector's `delay`.
void rejectActuationFields(const Json& file, int version);
void addDetectorsJson(const Network&, Json& network);
Json phaseActuationJson(const PhaseActuation&);
namespace networkCodec {
std::vector<NetworkDetector> readDetectors(const Json& network, int version);
PhaseActuation readPhaseActuation(const Json&, const std::string& path);
inline constexpr std::pair<const char*, PhaseRecall> phaseRecalls[] = {
    {"none", PhaseRecall::none}, {"minimum", PhaseRecall::minimum}, {"maximum", PhaseRecall::maximum}};
}
}
