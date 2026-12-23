// M4.1 A2 (docs/reference/SIGNAL_ACTUATION.md §10.7, D854): authored detectors and actuated Signal
// Controllers, rows ACT16-ACT28; what the editor
// builds on (§11, D855), ACT30-ACT34; and the outputs (§12, D856), ACT43.
#include "test.hpp"
#include "../src/commands/appearance_commands.hpp"
#include "../src/commands/coarse_commands.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/detector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/model/demand/nema.hpp"
#include "../src/model/demand/node_analysis_compile.hpp"
#include "../src/model/demand/signal_control.hpp"
#include "../src/model/network/detectors.hpp"
#include "../src/project/batch_output.hpp"
#include "../src/project/diagnostics.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/document_schema.hpp"
#include "../src/project/meso_input.hpp"
#include "../src/project/run.hpp"
#include "../src/project/study_area_run.hpp"
#include <algorithm>
#include <fstream>
#include <map>
#include <string>
#include <tuple>

using namespace multra;
namespace {
constexpr double kHead = 90;
struct Crossing { ProjectDocument d; std::string main, side, controller, mainDetector, sideDetector; };
SignalGroup phase(int number, std::vector<std::string> detectors, PhaseRecall recall = PhaseRecall::none) {
    return {number, "", 0, 0, 3, PhaseActuation{5, 20, 2, 1, recall, true, std::move(detectors)}};
}
// Two one-lane Links, a head on each and one actuated controller: the main phase on minimum recall.
Crossing crossing() {
    Crossing c;
    auto& d = c.d; d.definition = AuthoringDefinition{};
    d.definition->duration = 300; d.definition->timeStep = 0.1;
    c.main = addLink(d, {{0, 0}, {200, 0}}, 1, 3.5);
    c.side = addLink(d, {{100, -100}, {100, 100}}, 1, 3.5);
    const auto lane = [&](const std::string& link) { return LaneReference{link, editableLink(d, link).lanes[0].id}; };
    c.mainDetector = putDetector(d, {"", "Main", lane(c.main), "", 80, 10});
    c.sideDetector = putDetector(d, {"", "", lane(c.side), "", 80, 10});
    SignalController controller; controller.name = "Actuated"; controller.actuated = true;
    controller.groups = {phase(1, {c.mainDetector}, PhaseRecall::minimum), phase(2, {c.sideDetector})};
    c.controller = putSignalController(d, controller);
    putSignalHead(d, {"", lane(c.main), kHead, "", "", "", c.controller, 1});
    putSignalHead(d, {"", lane(c.side), kHead, "", "", "", c.controller, 2});
    putInput(d, {"", putRoute(d, {"", {c.main}}), "car", 0, 0, 300});
    putInput(d, {"", putRoute(d, {"", {c.side}}), "car", 60, 0, 120});
    return c;
}
Point ground(const Network& n, const NetworkDetector& x, double at) {
    for (const auto& l : n.links) if (l.id == x.lane.linkId) return pointAlong(laneGeometry(l, x.lane.laneId, n.drivingSide), at);
    throw std::runtime_error("no such Link");
}
bool has(const std::vector<ValidationIssue>& issues, const std::string& code, const std::string& path) {
    return std::any_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code && i.path == path; });
}
ProjectDocument shipped(const char* project) {
    std::ifstream file(test::root() / "data/projects" / project); Json j; file >> j; return parseDocument(j);
}
PhaseActuation& timing(ProjectDocument& d, std::size_t group) { return *d.definition->signalControllers[0].groups[group].actuation; }
void actuate(SignalController& c) {
    c.actuated = true;
    for (auto& g : c.groups) g.actuation = PhaseActuation{5, 20, 2, 1, PhaseRecall::minimum, true, {}};
}
}
TEST(actuatedproject, act16_a_project_round_trips_at_schema_91) { // ACT16
    auto c = crossing();
    // Another on a Connector's lane path, and an unused actuation on a fixed-time controller.
    const auto exit = addLink(c.d, {{220, 0}, {300, 0}}, 1, 3.5);
    const auto connector = addConnector(c.d, {c.main, editableLink(c.d, c.main).lanes[0].id}, {exit, editableLink(c.d, exit).lanes[0].id});
    putDetector(c.d, {"", "", {}, connector, 2, 5});
    SignalController fixed{"", "Fixed", 60, 0, {{1, "", 0, 30, 3, PhaseActuation{4, 9, 1, 0, PhaseRecall::maximum, false, {}}}}};
    putSignalController(c.d, fixed);
    const auto j = documentJson(c.d);
    CHECK(j["schemaVersion"] == 91 && j["network"]["detectors"].size() == 3);
    CHECK(j["network"]["detectors"][2]["connectorId"] == connector && !j["network"]["detectors"][2].contains("lane"));
    CHECK(parseDocument(j) == c.d);
    auto bare = c.d; bare.network.detectors.clear(); bare.definition->signalControllers.clear(); bare.network.signalHeads.clear();
    const auto old = documentJson(bare);
    CHECK(old["schemaVersion"] < 91 && !old["network"].contains("detectors"));
    // The two optional keys take the contract's defaults.
    auto shorter = j; auto& a = shorter["definition"]["signalControllers"][0]["groups"][1]["actuation"]; a.erase("recall"); a.erase("lockCalls");
    CHECK(parseDocument(shorter) == c.d);
}
TEST(actuatedproject, act17_an_older_file_carrying_a_key_is_refused_at_its_path) { // ACT17
    const auto plain = [] {
        ProjectDocument d; d.definition = AuthoringDefinition{};
        putSignalController(d, {"", "", 60, 0, {{1, "", 0, 30, 3}}});
        return documentJson(d);
    }();
    CHECK(plain["schemaVersion"] < 91); (void)parseDocument(plain); // forcing: legal without the key
    for (const auto& [pointer, path, value] : std::vector<std::tuple<std::string, std::string, Json>>{
             {"/network/detectors", "network.detectors", Json::array()},
             {"/definition/signalControllers/0/actuated", "definition.signalControllers[0].actuated", true},
             {"/definition/signalControllers/0/groups/0/actuation", "definition.signalControllers[0].groups[0].actuation", Json::object()}})
        for (const auto& written : {value, Json(nullptr)})
            for (const int version : {6, 90}) {
                auto j = plain; j["schemaVersion"] = version; j[Json::json_pointer(pointer)] = written;
                try { (void)parseDocument(j); CHECK(false); }
                catch (const ValidationError& e) { CHECK(has(e.issues, "EDIT_UNSUPPORTED_FIELD", path)); }
            }
}
TEST(actuatedproject, act18_faults_are_refused_at_their_path) { // ACT18
    const auto c = crossing();
    const auto network = [&](auto change) { auto d = c.d; change(d.network.detectors[0]); return validateNetwork(d.network); };
    CHECK(network([](auto&) {}).empty());
    CHECK(has(network([](auto& x) { x.id = " "; }), "INVALID_ID", "detectors[0].id"));
    CHECK(has(network([&](auto& x) { x.id = c.main; }), "DUPLICATE_ID", "detectors[0].id"));
    CHECK(has(network([](auto& x) { x.lane.laneId = "nope"; }), "UNKNOWN_LANE", "detectors[0].lane"));
    CHECK(has(network([](auto& x) { x.lane = {}; x.connectorId = "nope"; }), "UNKNOWN_SEGMENT", "detectors[0].connectorId"));
    CHECK(has(network([](auto& x) { x.position = -1; }), "INVALID_POSITION", "detectors[0].position"));
    CHECK(has(network([](auto& x) { x.length = 0; }), "INVALID_POSITION", "detectors[0].length"));
    CHECK(has(network([](auto& x) { x.length = 120.01; }), "INVALID_POSITION", "detectors[0].length"));
    CHECK(network([](auto& x) { x.length = 120; }).empty()); // to the lane's very end
    const auto control = [&](auto change) { auto d = c.d; change(d); return signalControlIssues(d.network, *d.definition); };
    const std::string g = "signalControllers[0].groups[1]", a = g + ".actuation";
    CHECK(control([](auto&) {}).empty());
    CHECK(has(control([](auto& d) { d.definition->signalControllers[0].groups[1].actuation.reset(); }), "INVALID_SIGNAL_TIMING", a));
    CHECK(has(control([](auto& d) { timing(d, 1).minGreen = 0; }), "INVALID_SIGNAL_TIMING", a + ".minGreen"));
    CHECK(has(control([](auto& d) { timing(d, 1).maxGreen = 4; }), "INVALID_SIGNAL_TIMING", a + ".maxGreen"));
    CHECK(has(control([](auto& d) { timing(d, 1).passage = 0.25; }), "INVALID_SIGNAL_TIMING", a + ".passage"));
    CHECK(has(control([](auto& d) { timing(d, 1).allRed = -1; }), "INVALID_SIGNAL_TIMING", a + ".allRed"));
    CHECK(has(control([](auto& d) { d.definition->signalControllers[0].groups[1].amber = -1; }), "INVALID_SIGNAL_TIMING", g + ".amber"));
    CHECK(has(control([](auto& d) { timing(d, 1).detectorIds = {"nope"}; }), "UNKNOWN_DETECTOR", a + ".detectorIds"));
    CHECK(has(control([](auto& d) { auto& ids = timing(d, 1).detectorIds; ids.push_back(ids[0]); }), "DUPLICATE_ID", a + ".detectorIds"));
    CHECK(has(control([](auto& d) { d.definition->signalControllers[0].groups[1].number = 1; }), "DUPLICATE_SIGNAL_GROUP", g + ".number"));
    CHECK(has(control([](auto& d) { d.definition->signalControllers[0].groups.clear(); }), "EMPTY_SIGNAL_CONTROLLER", "signalControllers[0].groups"));
    // The unused fixed plan (green 0 to 0) is no fault; an edit may leave a phase uncalled, Run may not start.
    auto uncalled = c.d; timing(uncalled, 1).detectorIds.clear();
    validateAuthoredDemand(uncalled);
    test::throws([&] { compileDocument(uncalled, test::root() / "data"); }, "UNCALLED_SIGNAL_PHASE");
    const auto rows = documentDiagnostics(uncalled);
    CHECK(std::any_of(rows.begin(), rows.end(), [&](const auto& r) { return r.code == "UNCALLED_SIGNAL_PHASE" && r.objectId == c.controller; }));
}
TEST(actuatedproject, act19_the_phases_compile_under_the_heads_programs) { // ACT19
    const auto c = crossing();
    const auto s = compileDocument(c.d, test::root() / "data").scenario;
    CHECK(s.actuatedControllers.size() == 1 && s.signalPrograms.empty());
    const auto& phases = s.actuatedControllers[0].phases;
    CHECK(phases.size() == 2 && phases[0].id == c.controller + "#1" && phases[1].id == c.controller + "#2");
    CHECK((phases[0] == ActuatedPhase{c.controller + "#1", 5, 20, 2, 3, 1, PhaseRecall::minimum, {c.mainDetector}, true}));
    CHECK(s.signalHeads[1].programId == phases[1].id);
    CHECK(s.detectors.size() == 2 && s.detectors[0].id == c.mainDetector);
    test::near(s.detectors[0].from, 80); test::near(s.detectors[0].to, 90);
}
TEST(actuatedproject, act20_a_zone_across_a_section_cut_is_two_adjoining_parts) { // ACT20
    auto c = crossing();
    const auto feeder = addLink(c.d, {{40, 30}, {70, 5}}, 1, 3.5);
    addConnector(c.d, {feeder, editableLink(c.d, feeder).lanes[0].id}, {c.main, editableLink(c.d, c.main).lanes[0].id, 85});
    const auto table = runtimeSections(c.d.network);
    const auto cut = std::count_if(table.sections.begin(), table.sections.end(), [&](const auto& s) { return s.linkId == c.main; });
    CHECK(cut == 2); // forcing: the Connector joins inside the zone 80..90
    ScenarioDefinition definition = *c.d.definition;
    appendSignalControl(c.d.definition->signalControllers, definition);
    const auto s = buildScenario(c.d.network, definition);
    CHECK(s.detectors.size() == 3);
    const auto &a = s.detectors[0], &b = s.detectors[1];
    CHECK(a.id == c.mainDetector && b.id == c.mainDetector + "/part-2" && a.segmentId != b.segmentId);
    test::near(a.from, 80); test::near(a.to, 85); test::near(b.from, 0); test::near(b.to, 5);
    CHECK((s.actuatedControllers[0].phases[0].detectorIds == std::vector<std::string>{a.id, b.id}));
    CHECK(buildScenario(c.d.network, s).actuatedControllers == s.actuatedControllers);
}
TEST(actuatedproject, act21_deleting_takes_the_detector_out_of_its_phases) { // ACT21
    const auto c = crossing();
    const auto named = [](const History& h) { return h.document().definition->signalControllers[0].groups[1].actuation->detectorIds; };
    History h; h.reset(c.d);
    CHECK(named(h).size() == 1);
    h.execute("detector", [&](auto& d) { deleteDetector(d, c.sideDetector); });
    CHECK(named(h).empty() && h.document().network.detectors.size() == 1);
    test::throws([&] { compileDocument(h.document(), test::root() / "data"); }, "UNCALLED_SIGNAL_PHASE");
    h.undo(); CHECK(h.document().network == c.d.network && h.document().definition == c.d.definition);
    h.execute("link", [&](auto& d) { deleteObjects(d, {c.side}); });
    CHECK(named(h).empty() && h.document().network.detectors.size() == 1);
    h.undo(); CHECK(h.document().network == c.d.network && h.document().definition == c.d.definition);
    // On a Connector, by its own deletion.
    std::string connector, id;
    h.execute("build", [&](auto& d) {
        const auto exit = addLink(d, {{220, 0}, {300, 0}}, 1, 3.5);
        connector = addConnector(d, {c.main, editableLink(d, c.main).lanes[0].id}, {exit, editableLink(d, exit).lanes[0].id});
        id = putDetector(d, {"", "", {}, connector, 2, 5});
        timing(d, 1).detectorIds.push_back(id);
    });
    CHECK(named(h).size() == 2);
    h.execute("connector", [&](auto& d) { deleteConnector(d, connector); });
    CHECK(named(h) == std::vector<std::string>{c.sideDetector} && h.document().network.detectors.size() == 2);
    h.execute("picked", [&](auto& d) { deleteObjects(d, {c.sideDetector}); });
    CHECK(named(h).empty());
    test::throws([&] { h.execute("none", [&](auto& d) { deleteDetector(d, "nope"); }); }, "EDIT_UNKNOWN_OBJECT");
}
TEST(actuatedproject, act22_what_holds_a_detector_refuses_to_change_under_it) { // ACT22
    ProjectDocument d;
    const auto a = addLink(d, {{0, 0}, {100, 0}}, 2, 3.5), b = addLink(d, {{120, 0}, {200, 0}}, 2, 3.5);
    const auto lanes = [&](const std::string& id) { return editableLink(d, id).lanes; };
    const auto connector = addConnectorRange(d, {a, lanes(a)[0].id}, {b, lanes(b)[0].id}, 2, 2);
    { auto free = d; changeLanes(free, b, {3.5, 3.5}); deleteConnector(free, connector); reverseLink(free, a); changeLanes(free, a, {3.5}); } // forcing
    putDetector(d, {"", "", {a, lanes(a)[1].id}, "", 10, 5});
    { auto free = d; deleteConnector(free, connector);
      test::throws([&] { changeLanes(free, a, {3.5}); }, "EDIT_REFERENCED_LANE");
      test::throws([&] { reverseLink(free, a); }, "EDIT_REFERENCED_LINK"); }
    d.network.detectors.clear();
    { auto free = d; changeConnectorRange(free, connector, 1, 1, false); } // forcing
    putDetector(d, {"", "", {}, connectorPathId(d.network.connectors[0], 1), 2, 5});
    test::throws([&] { changeConnectorRange(d, connector, 1, 1, false); }, "EDIT_REFERENCED_CONNECTOR");
}
TEST(actuatedproject, act23_a_split_keeps_a_zone_on_its_ground_or_refuses) { // ACT23
    ProjectDocument base;
    const auto link = addLink(base, {{0, 0}, {100, 0}, {180, 60}}, 2, 3.5); // 200 m, bent at 100
    const auto outer = editableLink(base, link).lanes[1].id;
    for (const double cut : {40., 99.9, 100., 100.1, 150.}) // the 0.2 m span on both sides of the bend, and across it
        for (const bool pocket : {false, true})
            for (const double at : {20., 70., 120., 170.}) {
                auto d = base; const auto id = putDetector(d, {"", "", {link, outer}, "", at, 8});
                const auto before = d.network;
                const auto downstream = splitLink(d, link, cut, pocket);
                const auto& x = d.network.detectors[0];
                CHECK(x.id == id && x.lane.linkId == (at < cut ? link : downstream) && validateNetwork(d.network).empty());
                for (const double edge : {0., x.length}) {
                    const auto p = ground(before, before.detectors[0], at + edge), q = ground(d.network, x, x.position + edge);
                    test::near(p.x, q.x, 1e-6); test::near(p.y, q.y, 1e-6);
                }
            }
    putDetector(base, {"", "", {link, outer}, "", 60, 20});
    for (const double cut : {61., 70., 79.}) {
        auto d = base;
        test::throws([&] { splitLink(d, link, cut); }, "EDIT_SPLIT_CONTROL");
        CHECK(d == base);
    }
}
TEST(actuatedproject, act24_a_copy_is_named_by_no_phase) { // ACT24
    auto c = crossing();
    const auto before = c.d.definition;
    duplicateObjects(c.d, {c.side}, {50, 0});
    CHECK(c.d.network.detectors.size() == 3 && c.d.definition->signalControllers == before->signalControllers);
    const auto& copy = c.d.network.detectors[2];
    CHECK(copy.id != c.sideDetector && copy.lane.linkId == c.d.network.links.back().id);
    test::near(copy.position, 80); test::near(copy.length, 10);
    renameObject(c.d, copy.id, "Copy"); CHECK(c.d.network.detectors[2].name == "Copy");
}
// Found by ACT25 on a fixed-time project: a head on a Connector has no Link, and the cut kept heads by their Link.
TEST(actuatedproject, a_study_area_keeps_the_heads_on_its_connectors) {
    auto d = shipped("signalised-node-analysis.traffic.json");
    CHECK(std::all_of(d.network.signalHeads.begin(), d.network.signalHeads.end(), [](const auto& h) { return !h.connectorId.empty(); })); // forcing
    d.zones.studyArea.nodes = {d.network.nodes.at(0).id};
    CHECK(studyAreaDocument(d).network.signalHeads == d.network.signalHeads);
}
TEST(actuatedproject, act25_a_study_area_keeps_what_stands_in_it) { // ACT25
    auto d = shipped("signalised-node-analysis.traffic.json");
    auto& own = d.definition->signalControllers.at(0); actuate(own);
    const auto leg = d.network.signalHeads[0].connectorId.empty() ? d.network.signalHeads[0].lane.linkId : std::string{};
    const auto near = putDetector(d, leg.empty() ? NetworkDetector{"", "", {}, d.network.signalHeads[0].connectorId, 0, 1}
                                                 : NetworkDetector{"", "", d.network.signalHeads[0].lane, "", 1, 5});
    const auto away = addLink(d, {{5000, 5000}, {5100, 5000}}, 1, 3.5);
    const auto far = putDetector(d, {"", "", {away, editableLink(d, away).lanes[0].id}, "", 10, 5});
    d.definition->signalControllers.at(0).groups[0].actuation->detectorIds = {near, far};
    SignalController other; other.actuated = true; other.groups = {phase(1, {far})};
    const auto otherId = putSignalController(d, other);
    putSignalHead(d, {"", {away, editableLink(d, away).lanes[0].id}, 90, "", "", "", otherId, 1});
    d.zones.studyArea.nodes = {d.network.nodes.at(0).id};
    const auto cut = studyAreaDocument(d);
    CHECK(cut.network.detectors.size() == 1 && cut.network.detectors[0].id == near);
    CHECK(cut.definition->signalControllers.size() == 1);
    CHECK(cut.definition->signalControllers[0].groups[0].actuation->detectorIds == std::vector<std::string>{near});
    CHECK(signalControlIssues(cut.network, *cut.definition).empty());
}
TEST(actuatedproject, act26_readers_of_a_fixed_green_refuse) { // ACT26
    auto d = shipped("signalised-node-analysis.traffic.json");
    const auto analysis = [&] { return compileNodeAnalysis(d.network, 0, d.definition->signalControllers, d.definition->signalPrograms); };
    const auto count = [](const auto& issues, const char* code) { return std::count_if(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code; }); };
    const auto data = test::root() / "data";
    const auto layout = approachLayout(d.network, d.network.nodes[0]);
    CHECK(!analysis().groups.empty() && count(mesoNetwork(d, data).issues, "MESO_ACTUATED_SIGNAL") == 0); // forcing
    CHECK(count(nemaCheck(d.definition->signalControllers[0], {d.network, layout}), "NEMA_ACTUATED") == 0);
    actuate(d.definition->signalControllers[0]);
    const auto after = analysis();
    CHECK(after.groups.empty() && count(after.advisories, "NODE_ANALYSIS_ACTUATED") > 0 && count(after.advisories, "NODE_ANALYSIS_SIGNAL") == 0);
    CHECK(has(mesoNetwork(d, data).issues, "MESO_ACTUATED_SIGNAL", "definition.signalControllers[0]"));
    CHECK(mesoGreenShares(d.definition->signalControllers, {}).empty());
    CHECK(has(nemaCheck(d.definition->signalControllers[0], {d.network, layout}), "NEMA_ACTUATED", d.definition->signalControllers[0].id));
    const auto coarse = deriveCoarse(d, d.network.nodes[0]);
    CHECK(!coarse || !coarse->signal);
    // One no head shows refuses nothing.
    for (auto& head : d.network.signalHeads) { head.controllerId.clear(); head.groupNumber = 0; head.programId = "p"; }
    CHECK(count(mesoNetwork(d, data).issues, "MESO_ACTUATED_SIGNAL") == 0);
}
TEST(actuatedproject, act27_a_saved_project_runs_and_serves_the_side_street) { // ACT27
    const auto c = crossing();
    const auto snapshot = compileDocument(parseDocument(documentJson(c.d)), test::root() / "data");
    auto s = createSimulation(snapshot.scenario, 42);
    std::size_t sideGreens = 0; bool sideWasGreen = false, crossedOnRed = false;
    std::map<std::uint64_t, double> before;
    while (s.tick < totalTicks(snapshot.scenario)) {
        const auto main = headColorNow(s, 0), side = headColorNow(s, 1);
        CHECK(main == SignalColor::red || side == SignalColor::red);
        if (side == SignalColor::green && !sideWasGreen) ++sideGreens;
        sideWasGreen = side == SignalColor::green;
        before.clear(); for (const auto& v : s.vehicles) before[v.id] = v.distance;
        s = stepSimulation(s);
        for (const auto& v : s.vehicles) if (const auto was = before.find(v.id); was != before.end())
            crossedOnRed = crossedOnRed || (side == SignalColor::red && was->second < kHead && v.distance > kHead);
    }
    CHECK(sideGreens > 0 && !crossedOnRed && s.completed > 0 && s.vehicles.empty());
    CHECK(headColorNow(s, 0) == SignalColor::green && s.actuated[0].rings[0].phase == 0); // back, and resting
}
TEST(actuatedproject, act28_switching_to_fixed_time_and_back_loses_nothing) { // ACT28
    auto d = shipped("signalised-node-analysis.traffic.json");
    auto c = d.definition->signalControllers.at(0); const auto fixed = c;
    actuate(c); const auto first = c;
    putSignalController(d, c); d = parseDocument(documentJson(d));
    c = d.definition->signalControllers.at(0); CHECK(c == first);
    c.actuated = false; putSignalController(d, c); d = parseDocument(documentJson(d));
    c = d.definition->signalControllers.at(0);
    CHECK(signalGroupPrograms({c}) == signalGroupPrograms({fixed}));
    c.actuated = true; CHECK(c == first);
}
TEST(actuatedproject, act30_a_fixed_plan_gives_its_maxima_and_clearances) { // ACT30
    // Green 0-30, 35-65, 70-90 and 95-115 of 120, amber 3: the plan of the four-leg example.
    SignalController c{"c", "", 120, 0, {{1, "", 0, 30, 3}, {2, "", 35, 65, 3}, {3, "", 70, 90, 3}, {4, "", 95, 115, 3}}};
    const double greens[]{30, 30, 20, 20};
    for (std::size_t i = 0; i < 4; ++i) {
        const auto seed = phaseSeed(c, i);
        test::near(seed.maxGreen, greens[i]); CHECK(seed.allRed.has_value()); test::near(*seed.allRed, 2); // the last one round the cycle
    }
    CHECK(!plansOverlap(c));
    c.groups[2].greenStart = 68; test::near(*phaseSeed(c, 1).allRed, 0); // green as amber ends
    // Two groups green together: a clearance between them is nobody's to say.
    c.groups = {{1, "", 0, 50, 3}, {2, "", 0, 40, 3}, {3, "", 60, 80, 3}};
    CHECK(plansOverlap(c)); CHECK(!phaseSeed(c, 1).allRed); test::near(*phaseSeed(c, 0).allRed, 7);
    c.groups.resize(1); CHECK(!phaseSeed(c, 0).allRed && !plansOverlap(c));
}
TEST(actuatedproject, act31_a_lane_knows_the_phases_its_heads_show) { // ACT31
    auto c = crossing();
    const auto at = [&](double position) {
        NetworkDetector x; x.lane = {c.main, editableLink(c.d, c.main).lanes[0].id}; x.position = position; x.length = 2;
        return phasesAtDetector(c.d.network, *c.d.definition, x);
    };
    CHECK((at(50) == std::vector<PhaseRef>{{c.controller, 1}}));
    CHECK(at(kHead + 1).empty()); // past the stop line
    // Heads of a template junction stand on the Connectors that leave the lane: every one of them counts.
    const auto d = shipped("four-leg-signalised.traffic.json"); bool onPath = false;
    for (const auto& h : d.network.signalHeads) if (!h.connectorId.empty())
        for (const auto& connector : d.network.connectors) for (const auto& path : connectorPaths(d.network, connector)) if (path.id == h.connectorId) {
            NetworkDetector x; x.lane = path.from; x.length = 2; onPath = true;
            const auto found = phasesAtDetector(d.network, *d.definition, x);
            CHECK(std::find(found.begin(), found.end(), PhaseRef{h.controllerId, h.groupNumber}) != found.end());
            NetworkDetector own; own.connectorId = path.id; own.length = 1;
            CHECK((phasesAtDetector(d.network, *d.definition, own) == std::vector<PhaseRef>{{h.controllerId, h.groupNumber}}));
        }
    if (!onPath) { // the example's heads stand on the lanes; put one on a path
        auto moved = d; auto& h = moved.network.signalHeads.at(0); const auto lane = h.lane;
        std::erase_if(moved.network.signalHeads, [&](const auto& x) { return x.id != h.id && x.lane.laneId == lane.laneId; });
        for (const auto& connector : moved.network.connectors) for (const auto& path : connectorPaths(moved.network, connector))
            if (path.from.laneId == lane.laneId && !onPath) { auto& head = moved.network.signalHeads.at(0); head.lane = {}; head.connectorId = path.id; head.position = 0; onPath = true; }
        CHECK(onPath);
        NetworkDetector x; x.lane = lane; x.length = 2;
        CHECK((phasesAtDetector(moved.network, *moved.definition, x) == std::vector<PhaseRef>{{moved.network.signalHeads[0].controllerId, moved.network.signalHeads[0].groupNumber}}));
    }
}
TEST(actuatedproject, act32_choosing_a_detectors_phases) { // ACT32
    auto c = crossing();
    setDetectorPhases(c.d, c.mainDetector, {{c.controller, 1}, {c.controller, 2}});
    CHECK((timing(c.d, 1).detectorIds == std::vector<std::string>{c.sideDetector, c.mainDetector}));
    setDetectorPhases(c.d, c.mainDetector, {{c.controller, 2}});
    CHECK(timing(c.d, 0).detectorIds.empty() && timing(c.d, 1).detectorIds.size() == 2);
    // On a fixed-time controller the choice waits, saves and runs, and leaves nothing behind when taken back.
    auto d = shipped("four-leg-signalised.traffic.json");
    const auto head = d.network.signalHeads.at(0); const auto before = d.definition->signalControllers;
    const auto id = putDetector(d, {"", "", head.lane, head.connectorId, 0, 2});
    setDetectorPhases(d, id, {{head.controllerId, head.groupNumber}});
    CHECK(d.definition->signalControllers != before);
    auto again = parseDocument(documentJson(d)); CHECK(again.definition->signalControllers == d.definition->signalControllers);
    CHECK(!compileDocument(again, test::root() / "data").scenario.signalHeads.empty()); // it still runs on its fixed plan
    setDetectorPhases(d, id, {}); CHECK(d.definition->signalControllers == before);
}
TEST(actuatedproject, act33_a_detector_copied_by_itself_lands_on_the_lane_under_it) { // ACT33
    auto c = crossing();
    const auto made = duplicateObjects(c.d, {c.mainDetector}, {-30, 0});
    CHECK(made.size() == 1 && c.d.network.detectors.size() == 3);
    const auto& copy = c.d.network.detectors.back();
    CHECK(copy.id == made[0] && copy.lane.linkId == c.main); test::near(copy.position, 50); test::near(copy.length, 10);
    for (std::size_t g : {0u, 1u}) for (const auto& id : timing(c.d, g).detectorIds) CHECK(id != copy.id);
    // Near the end it backs up to fit; off every lane it is refused.
    const auto end = duplicateObjects(c.d, {c.mainDetector}, {115, 0}); test::near(c.d.network.detectors.back().position, 190);
    test::throws([&] { duplicateObjects(c.d, {c.mainDetector}, {0, 40}); });
}
TEST(actuatedproject, act34_a_shown_state_names_the_occupied_detectors) { // ACT34
    auto c = crossing(); c.d.definition->inputs[0].vehiclesPerHour = 300;
    const auto feeder = addLink(c.d, {{40, 30}, {70, 5}}, 1, 3.5);
    addConnector(c.d, {feeder, editableLink(c.d, feeder).lanes[0].id}, {c.main, editableLink(c.d, c.main).lanes[0].id, 85});
    auto s = createSimulation(compileDocument(c.d, test::root() / "data").scenario, 42);
    CHECK(s.scenario->detectors.size() == 3 && occupiedDetectorIds(s).empty()); // forcing: the main zone has two parts
    bool alone = false, never = true;
    for (int i = 0; i < 3000; ++i) {
        s = stepSimulation(std::move(s));
        const auto on = occupiedDetectorIds(s);
        for (const auto& id : on) CHECK(id == c.mainDetector || id == c.sideDetector); // never a part
        // By hand from the zone 80..90 along the main Link, whose sections the front runs through in order.
        bool expected = false;
        for (const auto& v : s.vehicles) if (s.scenario->inputs[0].routeId == s.scenario->routes[v.routeIndex].id)
            expected = expected || (v.distance > 80 + 1e-9 && v.distance - s.scenario->vehicleTypes[v.typeIndex].length < 90 - 1e-9);
        CHECK(on.contains(c.mainDetector) == expected);
        alone = alone || expected; never = never && !on.contains(c.sideDetector);
    }
    CHECK(alone && !never);
    // The outline drawn for a zone is that ground: 10 m of a 3.5 m lane, 0.15 m inside each edge.
    const auto& x = c.d.network.detectors[0]; const auto ring = zoneOutline(*detectorSlot(c.d.network, x), x.position, x.position + x.length);
    double left = 1e9, right = -1e9, low = 1e9, high = -1e9;
    for (const auto& p : ring) { left = std::min(left, p.x); right = std::max(right, p.x); low = std::min(low, p.y); high = std::max(high, p.y); }
    test::near(left, 80); test::near(right, 90); test::near(high - low, 3.2);
    CHECK(zoneOutline(*detectorSlot(c.d.network, x), 250, 260).empty());
}
TEST(actuatedproject, act43_a_run_and_a_batch_report_each_phase) { // ACT43
    auto c = crossing(); c.d.definition->inputs[0].vehiclesPerHour = 600; c.d.definition->inputs[1].vehiclesPerHour = 300;
    c.d.definition->signalControllers[0].groups[1].name = "Side";
    const auto snapshot = compileDocument(c.d, test::root() / "data"); const auto spec = evaluationSpec(c.d, snapshot, test::root() / "data");
    const auto run = runSeed(snapshot.scenario, spec, 42);
    const auto& rows = run.report.signalPhases;
    CHECK(rows.size() == 2 && rows[0].controller == "Actuated" && rows[0].phase == "1" && rows[1].phase == "2 Side");
    // The same greens, read from the colour changes the engine reports at each head.
    std::vector<double> since{0, -1}, longest{0, 0}; std::vector<std::uint64_t> greens{0, 0};
    auto s = createSimulation(snapshot.scenario, 42);
    while (s.tick < totalTicks(snapshot.scenario)) {
        s = stepSimulation(std::move(s));
        for (const auto& e : s.events) if (const auto* change = std::get_if<SignalEvent>(&e)) {
            const std::size_t p = change->signalId == snapshot.scenario.signalHeads[0].id ? 0 : 1;
            if (change->color == SignalColor::green) since[p] = change->time;
            if (change->color == SignalColor::amber) { ++greens[p]; longest[p] = std::max(longest[p], change->time - since[p]); }
        }
    }
    CHECK(greens[0] > 1 && greens[1] > 1); // forcing
    for (std::size_t p : {0u, 1u}) {
        CHECK(rows[p].greens == greens[p] && rows[p].gapOuts + rows[p].maxOuts == greens[p]); test::near(*rows[p].greenMax, longest[p]);
    }
    const auto json = movementJson(run.report); CHECK(json.at("signalPhases").at("rows").size() == 2 && json["signalPhases"]["validated"] == false);
    CHECK(movementCsv(run.report).find("\ncontroller,phase,greens,") != std::string::npos);
    // Over seeds: each seed's own figures, in the JSON and the CSV.
    const auto runs = runSeeds(snapshot.scenario, spec, {44, 42, 43}); const auto batch = aggregate(runs);
    CHECK(batch.signalPhases.size() == 2 && batch.signalPhases[0].greenMean.n == 3);
    double sum = 0; for (const auto& r : runs) sum += *r.report.signalPhases[1].greenMean;
    test::near(*batch.signalPhases[1].greenMean.mean, sum / 3);
    double least = 0, most = 0; for (const auto& r : runs) { least += *r.report.signalPhases[1].greenMin / 3; most += *r.report.signalPhases[1].greenMax / 3; }
    CHECK(least < most); test::near(*batch.signalPhases[1].greenMin.mean, least); test::near(*batch.signalPhases[1].greenMax.mean, most);
    const auto out = batchJson(batch, runs); CHECK(out.at("signalPhases").at("rows").size() == 2);
    CHECK(out["perSeed"][0]["seed"] == 42 && out["perSeed"][0]["signalPhases"][1]["greens"] == rows[1].greens);
    const auto csv = batchCsv(batch, runs); CHECK(csv.find("\n42,\"Actuated\",") != std::string::npos || csv.find("\n42,Actuated,") != std::string::npos);
    // Nothing of it on a fixed-time controller.
    c.d.definition->signalControllers[0].actuated = false; c.d.definition->signalControllers[0].groups[0].greenEnd = 30;
    c.d.definition->signalControllers[0].groups[1].greenStart = 40; c.d.definition->signalControllers[0].groups[1].greenEnd = 60;
    const auto fixed = compileDocument(c.d, test::root() / "data"); const auto plain = runSeed(fixed.scenario, evaluationSpec(c.d, fixed, test::root() / "data"), 42);
    CHECK(plain.report.signalPhases.empty() && !movementJson(plain.report).contains("signalPhases"));
    CHECK(movementCsv(plain.report).find("controller,phase") == std::string::npos && !batchJson(aggregate(std::vector{plain}), std::vector{plain}).contains("signalPhases"));
}
