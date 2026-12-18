#pragma once
// The study-area example (data/projects/study-area-consistency.traffic.json) and the study-area rows' corridor
// (STUDY_AREA §15), one source: tests/study_area_fixture.hpp builds its corridors here. Two F4 junctions on a split
// StreetSegment, a zone at each end and one OD cell; Node A is in a study area whose flows come from Macro, so
// Results -> Cross-level -> Consistency runs (D554, D784). Built through the editor's own commands; `studyareaexample`
// fails until the committed file is this builder's output. Regenerate with multra-study-area-example, never by hand.
//
// Every value is a test value (labelled so in the file), not a count or a calibrated figure; no output is a claim
// about a real road (rule 4) and every result keeps the not-validated marker.
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/coarse_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/commands/node_detail_commands.hpp"
#include "../src/commands/street_segment_commands.hpp"
#include "../src/commands/zone_commands.hpp"
#include "../src/project/demand_catalog.hpp"
#include "../src/project/json.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <string>
#include <vector>

namespace multra::studyexample {
struct StudyAreaCorridor { ProjectDocument d; std::string a, b, m1, m2, m3, aw, be; };
inline std::vector<Point> studySquare(Point c, double h) { return {{c.x - h, c.y - h}, {c.x + h, c.y - h}, {c.x + h, c.y + h}, {c.x - h, c.y + h}}; }
inline CrossSection studySection() { return {"ns", "ns", 2, 1, 1, 3.5, {}, 0, std::nullopt, "Test template"}; } // test values only (D304)
inline NodeFillCatalogs studyCatalogs(const ProjectDocument& d) { return {d.definition->crossSections, {}, {3.0, 7.0}}; }
inline const StreetSegment& studyRoad(const ProjectDocument& d, const std::string& id) {
    return *std::find_if(d.network.streetSegments.begin(), d.network.streetSegments.end(), [&](const auto& r) { return r.id == id; });
}
// Two priority junctions F4 generated: A at the origin (north, south, west arms) and B at (300, 0)
// (north, south, east arms), joined by a StreetSegment split at x = 100 and x = 200. The middle piece M2 is a
// leg of neither Node. Run settings from the shipped T-junction project; one period of 600 s.
inline StudyAreaCorridor studyCorridor(const std::filesystem::path& data) {
    std::ifstream file(data / "projects/t-junction-priority.traffic.json"); Json j; file >> j;
    auto base = *parseDocument(j).definition;
    base.inputs.clear(); base.routes.clear(); base.routingDecisions.clear(); base.signalPrograms.clear();
    base.crossSections.clear(); base.externalCrossSections = false;
    StudyAreaCorridor c; auto& d = c.d;
    d.definition = base;
    putCrossSection(d, studySection(), {});
    const auto add = [&](std::vector<Point> line) {
        const auto id = putStreetSegment(d, {"", "", line, std::string("ns"), 0, {}, {}}); applyTemplate(d, id, d.definition->crossSections); return id;
    };
    const auto an = add({{0, 100}, {0, 0}}), as = add({{0, -100}, {0, 0}}); c.aw = add({{-100, 0}, {0, 0}});
    const auto bn = add({{300, 100}, {300, 0}}), bs = add({{300, -100}, {300, 0}}); c.be = add({{400, 0}, {300, 0}});
    c.m1 = add({{300, 0}, {0, 0}});
    c.m2 = splitStreetSegment(d, c.m1, 100);    // m1: 300 -> 200
    c.m3 = splitStreetSegment(d, c.m2, 100);    // m2: 200 -> 100, m3: 100 -> 0
    c.a = putNode(d, {"", "A", studySquare({0, 0}, 10), false});
    c.b = putNode(d, {"", "B", studySquare({300, 0}, 10), false});
    setNodeCoarse(d, c.a, NodeCoarse{std::nullopt, {an, as}, {}, std::nullopt});
    setNodeCoarse(d, c.b, NodeCoarse{std::nullopt, {bn, bs}, {}, std::nullopt});
    generateNodeDetail(d, c.a, studyCatalogs(d));
    generateNodeDetail(d, c.b, studyCatalogs(d));
    d.zones.studyPeriods = {{"p", "P", 0, 600}};
    return c;
}
// The corridor with a zone west of A (origin, on A's west arm inbound) and one east of B (destination,
// on B's east arm outbound), `trips` from west to east in period p (0-600 s); owned catalog, PCUs and
// one link type, all test values.
inline StudyAreaCorridor studyDemandCorridor(const std::filesystem::path& data, double trips) {
    auto c = studyCorridor(data);
    auto& d = c.d;
    putDemandCatalog(d, resolveDemandCatalog(*d.definition, data));
    for (auto& ty : d.definition->vehicleTypes) ty.pcu = Pcu{1.0, "Test values"};
    d.definition->externalLinkTypes = false;
    d.definition->linkTypes = {{"arterial", "Arterial", 1800, 15, "bpr", {}, "Test values"}};
    for (auto& l : d.network.links) l.linkTypeId = "arterial";
    putZone(d, {"west", "West", studySquare({-110, 0}, 5), {}});
    putZone(d, {"east", "East", studySquare({410, 0}, 5), {}});
    putZoneConnector(d, {"zw", "west", studyRoad(d, c.aw).links[0], ZoneDirection::origin, 1});
    putZoneConnector(d, {"ze", "east", studyRoad(d, c.be).links[1], ZoneDirection::destination, 1});
    putOdMatrix(d, {"am", 0, 0, "car-only", {"west", "east"}, {{0, trips}, {0, 0}}, "p"});
    return c;
}
// With a jam density on its type, so Meso loads it (test value, HCM's 118.06 veh/km/ln).
inline StudyAreaCorridor studyMesoCorridor(const std::filesystem::path& data, double trips) {
    auto c = studyDemandCorridor(data, trips);
    c.d.definition->linkTypes[0].jamDensity = JamDensity{118.06, "Test values"};
    return c;
}
// The shipped example: 100 trips, Node A in the study area, its gate flows cut from Macro.
inline ProjectDocument studyAreaExample(const std::filesystem::path& data) {
    auto c = studyMesoCorridor(data, 100);
    setStudyAreaNodes(c.d, {c.a});
    c.d.zones.studyArea.flowSource = "macro";
    return c.d;
}
}
