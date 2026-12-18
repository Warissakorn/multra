#pragma once
#include "document.hpp"
#include <string>

namespace multra {
// M3.8 slice 1 (docs/reference/MOTORCYCLES.md §6, §11, D747-D748): the JSON seam of the lane-sharing
// keys, so the loops over the lateral key table stay as they are.
// Reads the present keys into `parameters`: a number for each number key, a known name for the
// position; anything else throws INVALID_BEHAVIOUR_PARAMETER at `path.<key>`. Ranges and completeness
// are the validator's (laneSharingIssues).
void readLaneSharing(const Json& behaviour, const std::string& path, LaneSharingParameters& parameters);
// Writes only the present keys, so a behaviour without them keeps its bytes (BA288).
void writeLaneSharing(const LaneSharingParameters& parameters, Json& behaviour);
// Schema 89 exactly when an owned behaviour carries a key; below it each key is refused, even null.
bool ownsLaneSharing(const ProjectDocument&);
void rejectLaneSharingBefore89(const Json& document);
}
