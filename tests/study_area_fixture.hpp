#pragma once
// The study-area rows' fixture (STUDY_AREA §15): two F4 junctions on a split StreetSegment, with zones and
// demand for the cuts; test values only. Shared by study_area_tests.cpp and study_area_marking_tests.cpp.
#include "test.hpp"
#include "../tools/study_area_example_network.hpp"
#include "../src/commands/coarse_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/commands/node_detail_commands.hpp"
#include "../src/commands/street_segment_commands.hpp"
#include "../src/model/network/node_membership.hpp"
#include "../src/model/network/study_area.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/json.hpp"
#include "../src/project/run.hpp"
#include "../src/project/study_area_run.hpp"
#include "../src/project/study_area_macro.hpp"
#include "../src/project/study_area_meso.hpp"
#include "../src/project/meso_run.hpp"
#include "../src/project/macro_run.hpp"
#include "../src/project/side_files.hpp"
#include "../src/project/input_manifest.hpp"
#include <memory>
#include <cmath>
#include <map>
#include "../src/project/demand_catalog.hpp"
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/zone_commands.hpp"
#include "../src/macro/assign.hpp"
#include "../src/runner/batch.hpp"
#include <algorithm>
#include <fstream>
#include <set>
using namespace multra;
namespace studyfix {
inline std::vector<Point> square(Point c, double h) { return studyexample::studySquare(c, h); }
inline CrossSection section() { return studyexample::studySection(); }
inline const std::vector<CrossSection>& templates(const ProjectDocument& d) { return d.definition->crossSections; }
inline NodeFillCatalogs catalogs(const ProjectDocument& d) { return studyexample::studyCatalogs(d); }
inline const StreetSegment& road(const ProjectDocument& d, const std::string& id) { return studyexample::studyRoad(d, id); }
// The corridors are built in tools/study_area_example_network.hpp (one source with the shipped example, D784).
using Corridor = studyexample::StudyAreaCorridor;
inline Corridor corridor() { return studyexample::studyCorridor(test::root() / "data"); }
inline std::set<std::string> ids(const std::vector<std::string>& v) { return {v.begin(), v.end()}; }
inline bool has(const std::vector<ValidationIssue>& issues, const std::string& code, const std::string& path = {}) {
    return std::any_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code && (path.empty() || i.path == path); });
}
inline std::vector<ValidationIssue> refusal(const std::function<void()>& f) {
    try { f(); } catch (const ValidationError& e) { return e.issues; }
    return {};
}
inline std::string saved(const ProjectDocument& d) { return documentJson(d).dump(); }
// MA8's linear two-link pair (test values): 10 (1 + 0.15 x/1000) against 12 (1 + 0.15 x/1000).
inline MacroGraph pair(double beta, std::vector<double> times = {10, 12}) {
    MacroGraph g; g.nodes = {"o", "d"};
    for (const double t0 : times) { MacroLink l; l.from = 0; l.to = 1; l.freeTime = t0; l.capacity = 1000; l.alpha = 0.15; l.beta = beta; g.links.push_back(l); }
    return g;
}
inline Corridor demandCorridor(double trips) { return studyexample::studyDemandCorridor(test::root() / "data", trips); }
inline double total(const std::vector<GateFlow>& flows) { double s = 0; for (const auto& f : flows) s += f.vehiclesPerHour; return s; }
inline Corridor mesoCorridor(double trips) { return studyexample::studyMesoCorridor(test::root() / "data", trips); }

}
using namespace studyfix;
