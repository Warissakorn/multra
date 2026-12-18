// M13 A1 (docs/reference/NODE_ANALYSIS.md §9, D371): HCM 7 Ch. 19, pretimed, protected, exclusive
// lane groups. Rows NA1-NA8; every expected value is worked by hand from the cited equation.
#include "test.hpp"
#include "../src/analysis/signalised.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/node_analysis_commands.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/model/demand/node_analysis_compile.hpp"
#include "../src/project/document.hpp"
#include "../src/project/document_schema.hpp"
#include "../src/project/json.hpp"
#include "../src/project/node_analysis_run.hpp"
#include "../src/model/network/node_membership.hpp"
#include <algorithm>
#include <cmath>
#include <fstream>
#include "../src/commands/right_of_way_commands.hpp"

using namespace multra;
namespace {
SignalisedLaneGroup base() {
    SignalisedLaneGroup g;
    g.heavyPercent = 0; g.effectiveGreen = 30; g.cycle = 90; g.arrivalsOnGreen = 30.0 / 90; g.flowRate = 300;
    return g;
}
double saturation(const SignalisedLaneGroup& g) { return analyseSignalised(g).saturation; }
ProjectDocument shipped(const char* project) {
    std::ifstream file(test::root() / "data/projects" / project); Json j; file >> j; return parseDocument(j);
}
Node box(double x0, double y0, double x1, double y1) { return {"", "Centre", {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, false}; }
// The A1/A2 fixture: the shipped four-leg with a Node and every turn's volume (cli-node-analysis).
ProjectDocument fixture() {
    std::ifstream file(test::root() / "tests/node-analysis-four-leg.traffic.json"); Json j; file >> j; return parseDocument(j);
}
bool advised(const std::vector<ValidationIssue>& list, const std::string& code) {
    return std::any_of(list.begin(), list.end(), [&](const auto& i) { return i.code == code; });
}
}
TEST(nodeanalysis, na1_saturation_flow_factors) { // NA1: Eq. 19-8 and its factors, PDF p. 1465-1470, Exhibit 19-15
    auto g = base();
    CHECK(!signalisedRangeIssue(g));
    test::near(saturation(g), 1900, 1e-9); // 12 ft, no heavy vehicles, flat, no parking/buses, one through lane
    g.laneWidth = 2.8; test::near(saturationFactors(g).fw, 0.96, 0);   // 9.19 ft
    g.laneWidth = 4.0; test::near(saturationFactors(g).fw, 1.04, 0);   // 13.12 ft
    g.laneWidth = 3.048; test::near(saturationFactors(g).fw, 1.00, 0); // exactly 10.0 ft
    g = base(); g.heavyPercent = 10; test::near(saturationFactors(g).fHVg, 0.922, 1e-12);          // Eq. 19-10
    g.gradePercent = -2; test::near(saturationFactors(g).fHVg, 0.9624, 1e-12);                     // Eq. 19-9
    g.heavyPercent = 0; g.gradePercent = 4; test::near(saturationFactors(g).fHVg, 0.9504, 1e-12);   // Eq. 19-10
    g = base(); g.parkingManeuvers = 20; test::near(saturationFactors(g).fp, 0.8, 1e-12);           // Eq. 19-11
    g.lanes = 2; g.parkingManeuvers = 0; test::near(saturationFactors(g).fp, 0.95, 1e-12);
    g = base(); g.busesStopping = 10; test::near(saturationFactors(g).fbb, 0.96, 1e-12);            // Eq. 19-12
    g = base(); g.cbd = true; test::near(saturationFactors(g).fa, 0.90, 0);
    test::near(laneUtilization(LaneGroupMovement::through, 2), 0.952, 0);
    test::near(laneUtilization(LaneGroupMovement::through, 4), 0.908, 0); // note a: the smallest shown
    test::near(laneUtilization(LaneGroupMovement::farTurn, 2), 0.971, 0);
    test::near(laneUtilization(LaneGroupMovement::kerbTurn, 3), 0.885, 0);
    g = base(); g.movement = LaneGroupMovement::kerbTurn; test::near(saturation(g), 1900 / 1.18, 1e-9); // Eq. 19-13
    g.movement = LaneGroupMovement::farTurn; test::near(saturation(g), 1900 / 1.05, 1e-9);              // Eq. 19-14
    // Ranges the equations state: refused, not extrapolated.
    g = base(); g.laneWidth = 2.4; CHECK(signalisedRangeIssue(g) == std::optional<std::string>("ANALYSIS_LANE_WIDTH"));
    g = base(); g.heavyPercent = 51; CHECK(signalisedRangeIssue(g) == std::optional<std::string>("ANALYSIS_HEAVY_VEHICLES"));
    g = base(); g.gradePercent = -5; CHECK(signalisedRangeIssue(g) == std::optional<std::string>("ANALYSIS_GRADE"));
    g = base(); g.parkingManeuvers = 181; CHECK(signalisedRangeIssue(g) == std::optional<std::string>("ANALYSIS_PARKING"));
    g = base(); g.busesStopping = 251; CHECK(signalisedRangeIssue(g) == std::optional<std::string>("ANALYSIS_BUSES"));
    g = base(); g.effectiveGreen = 100; CHECK(signalisedRangeIssue(g) == std::optional<std::string>("ANALYSIS_TIMING"));
}
TEST(nodeanalysis, na2_capacity_and_ratio) { // NA2: Eqs. 19-16, 19-17
    auto g = base(); g.lanes = 2; g.flowRate = 600;
    const auto r = analyseSignalised(g);
    test::near(r.capacity, 2 * 1900 * 0.952 * 30 / 90, 1e-9); // 1,205.87 veh/h
    test::near(r.ratio, 0.4975674480318444, 1e-12);
}
TEST(nodeanalysis, na3_progression_and_uniform_delay) { // NA3: Eqs. 19-19 to 19-21
    test::near(progressionFactor(1.0 / 3, 1.0 / 3, 0.5), 1.0, 1e-12); // random arrivals: P = g/C
    test::near(progressionFactor(1.0 / 3, 1.0 / 3, 1.4), 1.0, 1e-12);
    // P = 1 is the formula's limit, 0, on both sides of X = 1 (0/0 there as written).
    test::near(progressionFactor(1.0, 0.4, 0.5), 0.0, 1e-12);
    test::near(progressionFactor(1.0, 0.4, 1.2), 0.0, 1e-12);
    test::near(progressionFactor(1.0 - 1e-9, 0.4, 0.5), 0.0, 1e-6);
    test::near(uniformDelay(90, 1.0 / 3, 0.5, 1.0), 24.0, 1e-12);     // 0.5 x 90 x (2/3)^2 / (1 - 0.5/3)
    test::near(uniformDelay(90, 1.0 / 3, 2.0, 1.0), 30.0, 1e-12);     // min(1, X) = 1
}
TEST(nodeanalysis, na4_incremental_delay) { // NA4: Eqs. 19-26, 19-27; T 0.25 h, k 0.5, I 1, c 600 veh/h
    test::near(incrementalDelay(0.25, 0.5, 0.5, 1, 600), 2.9610323875548765, 1e-9);
    test::near(incrementalDelay(0.25, 1.0, 0.5, 1, 600), 36.742346141747674, 1e-9);
    test::near(incrementalDelay(0.25, 1.2, 0.5, 1, 600), 105.3738353924943, 1e-9);
    auto g = base(); const auto r = analyseSignalised(g);
    test::near(r.delay, r.uniformDelay + r.incrementalDelay, 1e-12); // d3 = 0 in A1 (Eq. 19-18)
    CHECK(r.initialQueueDelay == 0);
}
TEST(nodeanalysis, na5_flow_weighted_delay) { // NA5: Eqs. 19-28, 19-29
    test::near(*flowWeightedDelay({{100, 10}, {300, 30}}), 25.0, 1e-12);
    CHECK(!flowWeightedDelay({}).has_value() && !flowWeightedDelay({{0, 10}}).has_value());
}
TEST(nodeanalysis, na6_los_bounds) { // NA6: Exhibit 19-8, PDF p. 1422
    const std::array<double, 5> b{10, 20, 35, 55, 80};
    CHECK(signalisedLos(10, 0.5, b) == 'A' && signalisedLos(10.01, 0.5, b) == 'B' && signalisedLos(35, 0.5, b) == 'C');
    CHECK(signalisedLos(80, 0.9, b) == 'E' && signalisedLos(80.01, 0.9, b) == 'F');
    CHECK(signalisedLos(5, 1.01, b) == 'F' && signalisedLos(5, 1.0, b) == 'A'); // X > 1 is F for a lane group
    CHECK(signalisedLos(5, std::nullopt, b) == 'A');                            // approaches: delay only
    const auto pack = loadSignalisedLosPack(test::root() / "data");
    CHECK(pack.id == "hcm7-signalised" && pack.bounds == b);
}
TEST(nodeanalysis, na7_refusals_name_the_turn_and_give_no_number) { // NA7; shared and permitted cases are NA14
    // No detail, and no signal.
    auto far = shipped("four-leg-signalised.traffic.json");
    putNode(far, box(500, 500, 520, 520));
    CHECK(advised(compileNodeAnalysis(far.network, 0, {}, {}).advisories, "NODE_ANALYSIS_NEEDS_DETAIL"));
    auto t = shipped("t-junction-priority.traffic.json");
    putNode(t, box(-25, -18, 25, 8));
    const auto tdef = t.definition.value_or(AuthoringDefinition{});
    CHECK(advised(compileNodeAnalysis(t.network, 0, tdef.signalControllers, tdef.signalPrograms).advisories, "NODE_ANALYSIS_NOT_SIGNALISED"));
}
TEST(nodeanalysis, na8_codec_schema_and_command) { // NA8: schema 58, old bytes kept; lateral-lab owns the default at 90 (D841)
    for (const char* project : {"four-leg-signalised.traffic.json", "t-junction-priority.traffic.json",
                                "m2.6-study-template.traffic.json", "lane-change-lab.traffic.json", "weaving-lab.traffic.json"}) {
        const auto d = shipped(project);
        auto older = d; storeDerivedLines(older); // D594: derived lines alone need 79
        CHECK(documentSchemaVersion(older) < 58);
    }
    auto d = shipped("four-leg-signalised.traffic.json");
    putNode(d, box(-25, -25, 25, 25));
    const auto id = d.network.nodes.front().id;
    setNodeAnalysis(d, id, NodeAnalysis{});
    CHECK(!d.network.nodes.front().analysis); // all defaults: stored as none
    NodeAnalysis a;
    a.cbd = true; a.baseSaturationFlow = SaturationFlowSource{1750, "HCM 7 Exhibit 19-11, population < 250,000"};
    a.peakHourFactor = 0.95; a.analysisPeriod = 0.5;
    a.approaches = {{"link-1", -2, 10, 3}};
    a.turns = {{"link-1", "link-2", 420, 5}, {"link-3", "link-4", 300, std::nullopt}};
    setNodeAnalysis(d, id, a);
    const auto saved = documentJson(d);
    CHECK(saved["schemaVersion"] == 58);
    CHECK(saved["network"]["nodes"][0]["analysis"]["approaches"][0] == Json({{"link", "link-1"}, {"grade", -2.0}, {"parkingManeuvers", 10.0}, {"busesStopping", 3.0}}));
    CHECK(saved["network"]["nodes"][0]["analysis"]["turns"][1] == Json({{"in", "link-3"}, {"out", "link-4"}, {"vehiclesPerHour", 300.0}}));
    CHECK(parseDocument(saved) == d && documentJson(parseDocument(saved)) == saved);
    auto older = saved; older["schemaVersion"] = 57;
    test::throws([&] { parseDocument(older); }, "EDIT_NODE_INVALID");
    auto bad = saved; bad["network"]["nodes"][0]["analysis"]["peakHourFactor"] = 1.2;
    test::throws([&] { parseDocument(bad); }, "EDIT_NODE_INVALID");
    bad = saved; bad["network"]["nodes"][0]["analysis"]["turns"][0]["vehiclesPerHour"] = -1;
    test::throws([&] { parseDocument(bad); }, "EDIT_NODE_INVALID");
    bad = saved; bad["network"]["nodes"][0]["analysis"]["approaches"][0]["speedLimit"] = 0; // a 58 row's speed is still checked
    test::throws([&] { parseDocument(bad); }, "EDIT_NODE_INVALID");
    test::throws([&] { setNodeAnalysis(d, "nope", a); }, "EDIT_UNKNOWN_OBJECT");
}
TEST(nodeanalysis, na21_a_split_approach_keeps_its_volumes) { // NA21 (D383)
    const auto before = runNodeAnalysis(fixture(), test::root() / "data").nodes.front();
    CHECK(before.groups.size() == 12 && before.delay); // forcing: every turn analysed
    auto d = fixture();
    splitLink(d, "link-4", 20); // the in-leg's end, at the Node, goes to the downstream piece
    const auto after = runNodeAnalysis(d, test::root() / "data").nodes.front();
    CHECK(after.groups.size() == 12 && !advised(after.advisories, "NODE_ANALYSIS_NO_VOLUME"));
    CHECK(after.delay && before.delay && std::abs(*after.delay - *before.delay) < 1e-6);
    const auto& a = *d.network.nodes.front().analysis;
    CHECK(std::none_of(a.turns.begin(), a.turns.end(), [](const auto& t) { return t.in == "link-4"; }));
    CHECK(std::none_of(a.approaches.begin(), a.approaches.end(), [](const auto& r) { return r.link == "link-4"; }));
    // An out-leg keeps its start, and with it its id.
    auto out = fixture();
    splitLink(out, "link-8", 100);
    const auto& o = *out.network.nodes.front().analysis;
    CHECK(std::any_of(o.turns.begin(), o.turns.end(), [](const auto& t) { return t.out == "link-8"; }));
    CHECK(runNodeAnalysis(out, test::root() / "data").nodes.front().groups.size() == 12);
}
TEST(nodeanalysis, na22_stale_rows_are_named) { // NA22 (D383)
    auto d = fixture();
    CHECK(!advised(runNodeAnalysis(d, test::root() / "data").nodes.front().advisories, "NODE_ANALYSIS_STALE_TURN")); // forcing
    auto& a = *d.network.nodes.front().analysis;
    a.turns.push_back({"link-1", "link-20", 50}); // link-1 ends 60 m short of the Node: not a leg
    a.approaches.push_back({"link-1", 0, std::nullopt, 0});
    const auto turns = a.turns.size() - 1, approaches = a.approaches.size() - 1;
    const auto run = runNodeAnalysis(d, test::root() / "data").nodes.front();
    const auto at = [&](const std::string& code, const std::string& path) {
        return std::any_of(run.advisories.begin(), run.advisories.end(), [&](const auto& i) { return i.code == code && i.path == path; });
    };
    CHECK(at("NODE_ANALYSIS_STALE_TURN", "network.nodes[0].analysis.turns[" + std::to_string(turns) + "]"));
    CHECK(at("NODE_ANALYSIS_STALE_APPROACH", "network.nodes[0].analysis.approaches[" + std::to_string(approaches) + "]"));
    CHECK(run.groups.size() == 12); // the stale rows change no lane group
}
TEST(nodeanalysis, na23_a_membership_issue_is_named) { // NA23 (D383)
    auto d = fixture();
    d.network.nodes.front().polygon = {{-70, -70}, {70, -70}, {70, 70}, {-70, 70}};
    const auto issues = nodeMembership(d.network, d.network.nodes.front()).issues;
    CHECK(!issues.empty()); // forcing: the polygon takes in the pockets
    const auto advisories = compileNodeAnalysis(d.network, 0, d.definition->signalControllers, d.definition->signalPrograms).advisories;
    CHECK(!advised(advisories, "NODE_ANALYSIS_NEEDS_DETAIL"));
    for (const auto& code : issues) CHECK(code == "NODE_NO_TURN" || advised(advisories, code));
}
