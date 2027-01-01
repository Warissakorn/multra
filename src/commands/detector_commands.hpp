#pragma once
#include "../model/demand/signal_control.hpp"
#include "../project/document.hpp"
#include <map>
#include <set>
#include <string>
#include <vector>

// Edits of detectors, and what every other edit does to one (docs/reference/SIGNAL_ACTUATION.md §10.4).
namespace multra {
std::string putDetector(ProjectDocument&, NetworkDetector); // Empty id allocates; same id replaces.
void deleteDetector(ProjectDocument&, const std::string& id); // and from every phase that names it
// Slides the zone; its place is checked with the network on commit (INVALID_POSITION).
void moveDetector(ProjectDocument&, const std::string& id, double position);
// Exactly these phases name the detector afterwards. A fixed-time controller's group keeps the choice in an
// `actuation` with no times, for when the controller becomes actuated.
void setDetectorPhases(ProjectDocument&, const std::string& id, const std::vector<PhaseRef>& phases);
namespace detail {
// The detectors on removed Links or Connector lane paths go, and leave their phases.
void removeDetectorsOn(ProjectDocument&, const std::set<std::string>& links, const std::set<std::string>& paths);
// splitLink and addTurnPocket: a zone that meets the replaced span (near, far) of `original` refuses the
// split (EDIT_SPLIT_CONTROL) before anything changes; one past it then moves to `downstream`, on its own ground.
void checkSplitDetectors(const Network&, const Link& original, double near, double far);
void splitDetectors(Network&, const Link& original, const std::string& downstream, double far, const std::map<std::string, std::string>& lanes);
// duplicateObjects: a detector whose Link or path was copied is copied, and so is a `chosen` one by itself,
// `offset` away; no phase names a copy. Returns the copies of the chosen ones.
std::vector<std::string> copyDetectors(ProjectDocument&, const Network& source, const std::map<std::string, std::string>& links,
                                       const std::map<std::string, std::string>& lanes, const std::map<std::string, std::string>& paths,
                                       const std::set<std::string>& chosen, Point offset);
}
}
