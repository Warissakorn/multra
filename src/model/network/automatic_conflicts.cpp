#include "right_of_way.hpp"
#include "conflict_display.hpp"
#include "conflict_surface.hpp"
#include "connector_surface.hpp"
#include "path_owner.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>
#include <unordered_map>

// M3.2.4c (D68): conflict areas the drawing implies, as Vissim generates them. See the header.
namespace multra {
namespace {
// How far upstream of the join a taken-over merge's waiting line stands: the same 1 m the derived
// rule waits short of the join (D50), so a take-over compiles to what the fallback already ran.
constexpr double kMergeSideLength = 1.0;
std::string refKey(const ControlPathRef& r) {
    return r.connectorId.empty() ? r.linkId + "/" + r.laneId : r.connectorId + "/" + r.fromLaneId + ">" + r.toLaneId;
}
// One lane path a crossing can involve, with what the exclusions and the prefilter read.
struct Path {
    ControlPathRef ref; std::string owner, key;
    std::string segment; Point lo{}, hi{}; // segment: the generating Street segment, if any
};
// D436 (D201 B3): a drawing level alone is not physical separation (M3_CONTRACT §1). Two lane paths
// are apart only when their Links come from Street segments confirmed as an overpass, or from
// Street segments on different levels, which never meet (STREET_SEGMENTS §5, D382).
bool separated(const Network& n, const std::unordered_map<std::string, int>& levels, const Path& a, const Path& b) {
    if (a.segment.empty() || b.segment.empty() || a.segment == b.segment) return false;
    const auto pair = std::minmax(a.segment, b.segment);
    for (const auto& o : n.overpasses)
        if (std::minmax(o.first, o.second) == pair) return true;
    const auto x = levels.find(a.segment), y = levels.find(b.segment);
    return x != levels.end() && y != levels.end() && x->second != y->second;
}
void bound(Path& p, const std::vector<Point>& g, double margin) {
    p.lo = {INFINITY, INFINITY}; p.hi = {-INFINITY, -INFINITY};
    for (const auto& q : g) {
        p.lo = {std::min(p.lo.x, q.x - margin), std::min(p.lo.y, q.y - margin)};
        p.hi = {std::max(p.hi.x, q.x + margin), std::max(p.hi.y, q.y + margin)};
    }
}
// Holds the piece's middle, so a stale area that merely touches a piece does not hide it (D86).
bool holds(double from, double to, StationInterval i) { const double m = (i.from + i.to) / 2; return from <= m && m <= to; }

}
// Every station is chosen on the runtime segment itself, then converted to the authored polyline.
// Choosing it on the authored polyline was only exact for a path that IS that polyline: lane 2
// of a curved range is a translated copy with other segment lengths (connector_paths.cpp).
// The entry is at most half the segment back, so it cannot fall into the previous section.
MergeSide mergeSide(const Network& n, const RuntimeSections& table, const std::string& segment) {
    if (const auto* found = table.pathById(segment)) {
        const auto& path = *found;
        for (const auto& c : n.connectors) if (connectorMayOwnPath(c, segment))
            for (int i = 0; i < std::max(c.fromLaneCount, c.toLaneCount); ++i)
                if (connectorPathId(c, i) == segment) {
                    const double length = connectorPathLength(path);
                    const auto base = [&](double s) { return connectorAuthoringStation(c,path,s); };
                    return {{"", "", c.id, path.from.laneId, path.to.laneId},
                            base(std::max(0.0, length - kMergeSideLength)),
                            base(length - std::min(kMergeSideLength, length / 2)), base(length), base(0)};
                }
    }
    if (const auto* found = table.sectionById(segment)) {
        const auto& section = *found;
        for (const auto& link : n.links)
            if (link.id == section.linkId) {
                const auto lane = laneGeometry(link, section.laneId, n.drivingSide);
                const auto reference = [&](double s) { return matchedStation(lane, link.geometry, s); };
                // A station exactly on a cut resolves upstream (sectionForStation), so the waiting
                // line never goes further back than the entry does.
                const double entry = section.end - std::min(kMergeSideLength, (section.end - section.start) / 2);
                return {{link.id, section.laneId, "", "", ""}, reference(entry), reference(entry), reference(section.end),
                        reference(section.start)};
            }
    }
    throw std::invalid_argument("EDIT_UNKNOWN_OBJECT");
}
MergePair mergeMouth(const Network& n, const MergeSide& a, const MergeSide& b, ConnectorSurfaceCache* cache) {
    MergePair pair{{a.path, a.entry, a.exit, ""}, {b.path, b.entry, b.exit, ""}};
    const auto g = conflictAreaGeometry(n, ConflictKind::merge, pair.first, pair.second, cache);
    if (g.polygons.empty() || g.first.empty() || g.second.empty()) return pair; // R3: the strips
    // R1/R4: from the first overlapping station on the joining segment to the join. Past the join
    // both streams share one lane and car-following keeps them apart; a mouth that tapers on past
    // it, or begins upstream of a section cut, is clipped so each side stays on its own segment.
    const auto cover = [](const std::vector<ConflictSide>& spans, const MergeSide& side, ConflictSide& out) {
        double from = side.entry;
        for (const auto& s : spans) from = std::min(from, s.entryStation);
        // On a Link no closer to the cut than the strip's own rule (a metre, or half a short
        // segment): a station exactly on a cut resolves to the segment before it.
        const double floor = side.path.connectorId.empty() ? side.start + std::min(kMergeSideLength, (side.exit - side.start) / 2) : side.start;
        out.entryStation = std::min(side.entry, std::max(from, floor));
    };
    cover(g.first, a, pair.first); cover(g.second, b, pair.second);
    pair.measured = true;
    return pair;
}
// An authored area covers the piece it lies over, not every piece of the pair (D72).
bool authoredCovers(const Network& n, const ControlPathRef& a, const ControlPathRef& b, const SurfaceOverlap& o) {
    return std::any_of(n.rightOfWay.conflictAreas.begin(), n.rightOfWay.conflictAreas.end(), [&](const auto& x) {
        if (x.first.path == a && x.second.path == b)
            return holds(x.first.entryStation, x.first.exitStation, o.first) && holds(x.second.entryStation, x.second.exitStation, o.second);
        if (x.first.path == b && x.second.path == a)
            return holds(x.first.entryStation, x.first.exitStation, o.second) && holds(x.second.entryStation, x.second.exitStation, o.first);
        return false; });
}
std::vector<AutomaticConflict> automaticConflicts(const Network& n) {
    ConnectorSurfaceCache cache(n);
    std::vector<AutomaticConflict> result;
    std::vector<Path> paths;
    for (const auto& l : n.links)
        for (const auto& lane : l.lanes) {
            Path p{{l.id, lane.id, "", "", ""}, l.id, "", l.streetSegmentId.value_or("")};
            const auto surface=conflictSurface(n,p.ref,&cache);
            if(!surface)continue;
            auto edges=surface->left;edges.insert(edges.end(),surface->right.begin(),surface->right.end());
            bound(p,edges,0);
            paths.push_back(std::move(p));
        }
    for (const auto& c : n.connectors)
        for (const auto& cp : connectorPaths(n, c)) {
            Path p{{"", "", c.id, cp.from.laneId, cp.to.laneId}, c.id, "", ""};
            const auto surface=conflictSurface(n,p.ref,&cache);
            if(!surface)continue;
            auto edges=surface->left;edges.insert(edges.end(),surface->right.begin(),surface->right.end());
            bound(p,edges,0);
            paths.push_back(std::move(p));
        }
    for (auto& p : paths) p.key = refKey(p.ref);
    std::unordered_map<std::string, int> levels;
    for (const auto& s : n.streetSegments) levels.emplace(s.id, s.level);
    std::sort(paths.begin(), paths.end(), [](const auto& a, const auto& b) { return a.key < b.key; });
    for (std::size_t i = 0; i < paths.size(); ++i)
        for (std::size_t j = i + 1; j < paths.size(); ++j) {
            const auto& a = paths[i]; const auto& b = paths[j];
            if(a.owner==b.owner || separated(n, levels, a, b))continue;
            if (a.hi.x < b.lo.x || b.hi.x < a.lo.x || a.hi.y < b.lo.y || b.hi.y < a.lo.y) continue;
            const auto pieces = classifiedOverlaps(n, a.ref, b.ref,&cache);
            std::size_t crossingIndex=0,branchingIndex=0;
            for (std::size_t k = 0; k < pieces.size(); ++k) {
                const auto& o = pieces[k];
                if (o.status != SurfaceOverlap::Status::overlap) continue; // no guessed area (§1)
                if(o.geometryKind==ConflictGeometryKind::merge || o.geometryKind==ConflictGeometryKind::continuation)continue;
                const auto index=o.geometryKind==ConflictGeometryKind::crossing?crossingIndex++:branchingIndex++;
                // D791: counted before the cut, so the keys of the areas that remain do not shift.
                if(belowConflictMinimum(o.first.to-o.first.from,o.second.to-o.second.from))continue;
                if(o.geometryKind==ConflictGeometryKind::crossing && authoredCovers(n, a.ref, b.ref, o))continue;
                result.push_back({o.geometryKind==ConflictGeometryKind::branching?ConflictKind::branching:ConflictKind::crossing, {a.ref, o.first.from, o.first.to, ""}, {b.ref, o.second.from, o.second.to, ""},
                                  ConflictPriority::undetermined,
                                  "auto/" + a.key + "|" + b.key +
                                      (o.geometryKind==ConflictGeometryKind::branching?"/branching":"") +
                                      (index?"#"+std::to_string(index):std::string{}), "", o.geometryKind, conflictAreaPolygons(n,
                                      o.geometryKind==ConflictGeometryKind::branching?ConflictKind::branching:ConflictKind::crossing,
                                      {a.ref,o.first.from,o.first.to,""},{b.ref,o.second.from,o.second.to,""},&cache)});
            }
        }
    const auto table = runtimeSections(n);
    for (const auto& g : mergeGroups(n, table)) {
        if (g.explicitControl) continue;
        std::vector<MergeSide> sides;
        for (const auto& segment : g.incoming) sides.push_back(mergeSide(n, table, segment));
        // The fallback's order: each later incoming path gives way to every earlier one.
        // What a take-over would write (M3.2.4e): the sides over the measured mouth.
        for (std::size_t j = 1; j < sides.size(); ++j)
            for (std::size_t i = 0; i < j; ++i) {
                const auto pair = mergeMouth(n, sides[j], sides[i], &cache);
                result.push_back({ConflictKind::merge, pair.first, pair.second, ConflictPriority::firstYields,
                                  "auto/" + g.section + "/" + std::to_string(j) + "/" + std::to_string(i), g.section, ConflictGeometryKind::merge,
                                  conflictAreaPolygons(n,ConflictKind::merge,pair.first,pair.second,&cache)});
            }
    }
    std::sort(result.begin(), result.end(), [](const auto& a, const auto& b) { return a.key < b.key; });
    return result;
}
}
