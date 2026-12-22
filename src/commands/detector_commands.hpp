#pragma once
#include "../project/document.hpp"
#include <map>
#include <set>
#include <string>

// Edits of detectors, and what every other edit does to one (docs/reference/SIGNAL_ACTUATION.md §10.4).
namespace multra {
std::string putDetector(ProjectDocument&, NetworkDetector); // Empty id allocates; same id replaces.
void deleteDetector(ProjectDocument&, const std::string& id); // and from every phase that names it
// Slides the zone; its place is checked with the network on commit (INVALID_POSITION).
void moveDetector(ProjectDocument&, const std::string& id, double position);
namespace detail {
// The detectors on removed Links or Connector lane paths go, and leave their phases.
void removeDetectorsOn(ProjectDocument&, const std::set<std::string>& links, const std::set<std::string>& paths);
// splitLink and addTurnPocket: a zone that meets the replaced span (near, far) of `original` refuses the
// split (EDIT_SPLIT_CONTROL) before anything changes; one past it then moves to `downstream`, on its own ground.
void checkSplitDetectors(const Network&, const Link& original, double near, double far);
void splitDetectors(Network&, const Link& original, const std::string& downstream, double far, const std::map<std::string, std::string>& lanes);
// duplicateObjects: a detector whose Link or path was copied is copied; no phase names the copy.
void copyDetectors(ProjectDocument&, const Network& source, const std::map<std::string, std::string>& links,
                   const std::map<std::string, std::string>& lanes, const std::map<std::string, std::string>& paths);
}
}
