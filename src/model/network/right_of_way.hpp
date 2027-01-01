#pragma once
// M3.2.2: what the authored right-of-way controls (control.hpp) mean. Two kinds of check, kept
// apart on purpose (docs/reference/M3_CONTRACT.md §2):
//   - structural issues reject the edit or the load -- the document stays as it was;
//   - runtime issues leave a savable draft that Run refuses, each naming the object at fault.
#include "network.hpp"

namespace multra {
// Cached overloads share surfaces only while the same Network remains unchanged.
class ConnectorSurfaceCache;
// Duplicate or blank ids, a reference to a Link/Connector/waiting line/area that does not
// exist, a non-finite station, entry not before exit, a rule whose gap time or headway is not
// finite and positive, two rules on one area, a malformed path (neither or both kinds set).
// Paths are "rightOfWay.<collection>[i]..." so the editor's Problems rows can name them.
std::vector<ValidationIssue> rightOfWayStructuralIssues(const Network&);

// The runtime segment a path reference names, or empty when it no longer resolves to exactly
// one: a lane gone from its Link, a Connector lane pair that now matches zero or several paths.
// Resolution is by id, never by ordinal, so a lane-count change cannot retarget a control.
std::string resolveControlPath(const Network&, const RuntimeSections&, const ControlPathRef&,
                               double station);
// M3.2.6b: the same resolution with the metres along that segment, for a queue counter's line.
struct ControlLocation { std::string segment; double position{}; };
std::optional<ControlLocation> locateControlPoint(const Network&, const RuntimeSections&, const ControlPoint&);

// M3.2.2c. Where two lane surfaces really overlap, as an interval of authored stations on each
// path's own polyline (a Link's reference polyline, a Connector's base polyline) -- the numbers a
// crossing area's extents must contain. A surface is the quad strip between the lane's two
// boundaries, vertex for vertex with that polyline, so a station names the same cross-section
// matchedStation does. `none` is no overlap of positive area (a shared edge is not a crossing);
// `unsupported` names what this resolver cannot measure honestly -- two overlaps (the paths
// cross twice), a strip folded on a tight bend, boundaries that do not correspond -- and
// `unresolved` a path that does not name exactly one lane or Connector path.
struct StationInterval { double from{}, to{}; };
// Derived geometry only. Continuation is a one-stream attachment, not a traffic conflict.
// Branching is displayed/selected but has no authored priority or new engine reservation.
enum class ConflictGeometryKind { crossing, merge, branching, continuation };
using ConflictPolygons = std::vector<std::vector<Point>>;
struct SurfaceOverlap {
    enum class Status { overlap, none, unsupported, unresolved } status{Status::unresolved};
    StationInterval first, second;
    ConflictPolygons polygons; // Convex clipped pieces; their union is the measured overlap.
    ConflictGeometryKind geometryKind{ConflictGeometryKind::crossing};
};
SurfaceOverlap surfaceOverlap(const Network&, const ControlPathRef& first, const ControlPathRef& second);
// D72: each separate overlap of the two surfaces, ordered along `first`. Every element has status
// `overlap`, or the result is a single element carrying none/unsupported/unresolved.
std::vector<SurfaceOverlap> surfaceOverlaps(const Network&, const ControlPathRef& first, const ControlPathRef& second);
std::vector<SurfaceOverlap> surfaceOverlaps(const Network&, const ControlPathRef& first, const ControlPathRef& second, ConnectorSurfaceCache* cache);
// Retains every raw piece, classifying attachment mouths from directed lane topology.
std::vector<SurfaceOverlap> classifiedOverlaps(const Network&, const ControlPathRef&, const ControlPathRef&);
std::vector<SurfaceOverlap> classifiedOverlaps(const Network&, const ControlPathRef&, const ControlPathRef&, ConnectorSurfaceCache* cache);
// Crossing candidates exclude the connected overlap rooted at an actual shared attachment.
// Raw surfaceOverlaps remains available for geometric measurement. Merge topology owns mouths.
std::vector<SurfaceOverlap> crossingOverlaps(const Network&, const ControlPathRef& first, const ControlPathRef& second);
// Whether an authored area of this pair already holds this piece of its overlap (D72, D86).
bool authoredCovers(const Network&, const ControlPathRef& first, const ControlPathRef& second, const SurfaceOverlap&);
// M3.2.4: what the editor draws, from the same lane strips. A side's area is the strip between
// its entry and exit as a closed outline; a waiting line is a bar across its lane. Empty when the
// reference does not resolve -- the editor draws nothing rather than a guess.
std::vector<Point> conflictSideOutline(const Network&, const ConflictSide&);
// Exact measured overlap polygons for physical grouping. Stored stations control the runtime.
// Merge polygons come from terminal mouths, not the old one-metre admission markers.
ConflictPolygons conflictAreaPolygons(const Network&, ConflictKind, const ConflictSide&, const ConflictSide&);
ConflictPolygons conflictAreaPolygons(const Network&, ConflictKind, const ConflictSide&, const ConflictSide&, ConnectorSurfaceCache* cache);
std::optional<std::pair<Point, Point>> waitingLineBar(const Network&, const ControlPoint&);
// M3.2.4b: the polyline a ControlPoint's station is measured on (a Link's reference polyline, a
// Connector's base polyline), so a drag commits the station waitingLineBar and the resolver read.
// Empty when the reference does not resolve.
std::vector<Point> controlPathPolyline(const Network&, const ControlPathRef&);
// D620: the lane's own centre (midway between its two boundaries) from the side's lower station to its
// higher one, in travel order; empty when the strip does not resolve. A multi-lane Link's base line is
// its reference line, not a lane's centre, so the conflict band's centre arrow is drawn on this.
std::vector<Point> conflictSideCentre(const Network&, const ConflictSide&);
// Physical distance/offset on the driving lane, adapted to stored authoring coordinates.
double controlStationDistance(const Network&, const ControlPathRef&, double from, double to);
double offsetControlStation(const Network&, const ControlPathRef&, double station, double metres);
// M3.2.12 (STOP_LINES §3, D594): where a side waits -- its named line, or with none its derived line,
// frontStopDistance short of its entry (clamped to the path's start).
double derivedWaitingStation(const Network&, const ConflictSide&);
double waitingStation(const Network&, const ConflictSide&);
// M3.2.6c: the ControlPoint at a place on a Link lane, from a station along that lane's own
// polyline (what nearestHeadSlot picks) -- mapped cross-section for cross-section onto the Link's
// reference polyline, where a ControlPoint's station is measured. Empty when the lane is gone.
std::optional<ControlPoint> laneControlPoint(const Network&, const LaneReference&, double laneStation);
// M3.2.12 slice 3: the ControlPoint at a place nearestHeadSlot picked, on a Link lane or a Connector
// path (its station converted to the Connector's base polyline). Empty when the path is gone.
std::optional<ControlPoint> slotControlPoint(const Network&, const HeadPlacement&);

// One merge: the incoming segments that arrive on one section, in drawing order -- the order
// derivedPriorityRules ranks them in. `explicitControl` is set when an authored area covers two
// of them; the authored areas then own the whole group (§3, policy 2).
struct MergeGroup {
    std::string section;
    std::vector<std::string> incoming;
    bool explicitControl{};
};
std::vector<MergeGroup> mergeGroups(const Network&, const RuntimeSections&);
// M3.2.4, for the editor's two named actions. The merge sections any path of this Connector
// arrives on ("Take over merge"), and the one an authored merge area covers ("Restore automatic
// priority"); empty when there is none.
std::vector<std::string> mergeSectionsOf(const Network&, const RuntimeSections&, const std::string& connectorId);
std::string mergeSectionOfArea(const Network&, const RuntimeSections&, const ConflictArea&);
// The side a taken-over merge gives one incoming segment, in authored coordinates: its waiting
// line, entry and exit (the join). Shared by takeOverMerge and automaticConflicts, so what the
// editor shows before a take-over is what the take-over writes. Throws EDIT_UNKNOWN_OBJECT.
// `start` is where that segment begins on the same polyline.
struct MergeSide { ControlPathRef path; double wait{}, entry{}, exit{}, start{}; };
MergeSide mergeSide(const Network&, const RuntimeSections&, const std::string& segment);
// M3.2.4e (docs/reference/MERGE_MOUTH.md R1, R3, R4): two incoming sides of one merge over their
// measured overlap -- entry at the first overlapping station on the joining segment, exit at the
// join -- or the D50/D59 strips when no overlap of positive area is measured. Its sides name no
// line: each waits at its derived line (STOP_LINES, D594).
struct MergePair { ConflictSide first, second; bool measured{}; };
MergePair mergeMouth(const Network&, const MergeSide& first, const MergeSide& second, ConnectorSurfaceCache* = nullptr);

// M3.2.4c (D68): what the drawing implies where nobody has authored an area -- Vissim's automatic
// conflict areas. Derived, never stored, so they need no lifecycle and a file never holds one.
//  - A crossing: two lane paths of different roads whose surfaces overlap, that no authored area
//    covers. A drawing level alone does not keep them apart; Links generated from an overpass pair
//    or from Street segments on different levels do (D436). It is PASSIVE (priority undetermined): it compiles to nothing, and
//    vehicles ignore each other there until the author sets a priority. A Connector against its
//    own Links (its mouths) and two Connectors leaving or entering the same lane are not crossings.
//  - A merge: each pair of an automatic merge group, as takeOverMerge would store it, with the
//    drawing-order priority it already runs with.
// `key` names it stably across revisions; output is in key order, whatever the input order.
struct AutomaticConflict {
    ConflictKind kind{ConflictKind::crossing};
    ConflictSide first, second;
    ConflictPriority priority{ConflictPriority::undetermined};
    std::string key, mergeSection;
    ConflictGeometryKind geometryKind{ConflictGeometryKind::crossing};
    ConflictPolygons polygons;
    bool operator==(const AutomaticConflict&) const = default;
};
std::vector<AutomaticConflict> automaticConflicts(const Network&);
// D791: an overlap no longer than this on BOTH paths is not offered as a conflict area, automatically
// or by Add crossing areas. PTV Vissim 2021 help, "Using conflict areas": conflict areas are not
// inserted "If the overlapping is less than or equal to 0.5 m". Vissim does not say what it measures;
// MULTRA measures length along each path, so a long thin strip (where a motorcycle may still meet
// traffic, M3.8) is kept. Authored areas are never filtered; one this short gets an advisory.
inline constexpr double kMinConflictOverlap = 0.5; // m
inline bool belowConflictMinimum(double firstLength, double secondLength) {
    return firstLength <= kMinConflictOverlap && secondLength <= kMinConflictOverlap;
}

// Derived UI groups: one connected place of a pair of road objects. Lane pairs and their
// reservations remain separate. Mixed authored/passive and crossing/merge/branching members share one selectable group.
struct ConflictGroup {
    std::string key, firstOwner, secondOwner;
    ConflictKind kind{ConflictKind::crossing};
    std::vector<std::string> areaIds, automaticKeys;
    ConflictGeometryKind geometryKind{ConflictGeometryKind::crossing};
    std::vector<ConflictKind> kinds; // includes read-only branching members
};
std::string conflictOwner(const ControlPathRef&);
std::vector<ConflictGroup> conflictGroups(const Network&, const std::vector<AutomaticConflict>&);
bool conflictGroupContains(const ConflictGroup&, const std::string& id);


// The one resolver the compiler and the diagnostics share. `issues` are runtime (Run-blocking)
// issues; with none, `rules` and `zones` are what compiles. With no authored controls `rules` is
// exactly derivedPriorityRules -- the frozen fixtures and seed 42 depend on it.
// `rules` are the derived rules of every merge nobody overrode. `zones` are the authored areas the
// admission solver runs: each crossing with nothing reported against it (M3.2.3a/b), and each
// area of a complete, acyclic merge group (M3.2.3c) -- an authored merge no longer compiles to a
// rule, because the solver also holds the major side for an admitted minor vehicle.
struct RightOfWayResolution {
    std::vector<PriorityRule> rules;
    std::vector<ConflictZone> zones;
    std::vector<ValidationIssue> issues;
};
RightOfWayResolution resolveRightOfWay(const Network&, const RuntimeSections&, const PriorityDefaults&);
// A station on a control path as the runtime runs it: the segment, metres along it and its length.
// Empty when the path no longer resolves to exactly one runtime path, or the station is off it.
struct RuntimeLocation { std::string segment; double position{}, length{}; };
std::optional<RuntimeLocation> runtimeLocation(const Network&, const RuntimeSections&, const ControlPathRef&, double station);
// D623, D892 (M3_CONTRACT, branching): each branching area automaticConflicts draws between two
// Connectors, or between a Connector and the lane it leaves before the Link's end, as the runtime runs it. Sorted.
std::vector<BranchingSpan> compiledBranchings(const Network&, const RuntimeSections&);
}
