// M4.1 slice B1.2 (docs/reference/SIGNAL_RINGS.md §5, D859): two rings in a project file, row RNG12.
#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/detector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/model/demand/signal_control.hpp"
#include "../src/project/document_schema.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/run.hpp"
#include "../tools/eight_phase_network.hpp"
#include "../src/runner/batch.hpp"
#include <fstream>
#include <algorithm>
#include <set>
#include <string>

using namespace multra;
namespace {
// Eight one-lane roads that never meet, one a phase, with a head at 90 m and a zone over the 10 m before it. The
// phases are listed 2 before 1, so ring 1 has a lagging turn; the even ones have dual entry.
struct Eight { ProjectDocument d; std::map<int, std::string> links; };
Eight eight() {
    Eight e; auto& d = e.d; d.definition = AuthoringDefinition{}; d.definition->duration = 400; d.definition->timeStep = 0.1;
    SignalController c; c.name = "Eight"; c.actuated = true; c.rings = 2;
    for (const int n : {2, 1, 3, 4, 5, 6, 7, 8}) {
        const auto link = e.links[n] = addLink(d, {{0, n * 20.}, {200, n * 20.}}, 1, 3.5);
        const auto id = putDetector(d, {"", "", {link, editableLink(d, link).lanes[0].id}, "", 80, 10});
        PhaseActuation a{5, 20, 2, 1, PhaseRecall::none, true, {id}}; a.dualEntry = n % 2 == 0; a.simultaneousGapOut = n != 6;
        c.groups.push_back({n, "", 0, 0, 3, a});
        putInput(d, {"", putRoute(d, {"", {link}}), "car", 150, 0, 400});
    }
    const auto controller = putSignalController(d, c);
    for (const auto& [n, link] : e.links) putSignalHead(d, {"", {link, editableLink(d, link).lanes[0].id}, 90, "", "", "", controller, n});
    return e;
}
bool has(const std::vector<ValidationIssue>& issues, const std::string& code, const std::string& path) {
    return std::any_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code && i.path == path; });
}
SignalController& controller(ProjectDocument& d) { return d.definition->signalControllers[0]; }
}
TEST(signalrings, rng12_two_rings_round_trip_and_other_files_keep_their_version) { // RNG12
    auto e = eight(); const auto j = documentJson(e.d);
    CHECK(j["schemaVersion"] == 92 && parseDocument(j) == e.d);
    const auto& c = j["definition"]["signalControllers"][0];
    CHECK(c["rings"] == 2 && c["groups"][0]["actuation"]["dualEntry"] == true && !c["groups"][0]["actuation"].contains("simultaneousGapOut"));
    CHECK(!c["groups"][1]["actuation"].contains("dualEntry") && c["groups"][5]["actuation"]["simultaneousGapOut"] == false);
    // One ring keeps the two phase keys it does not use, so changing over and back loses nothing.
    controller(e.d).rings = 1; CHECK(documentJson(e.d)["schemaVersion"] == 92 && parseDocument(documentJson(e.d)) == e.d);
    for (auto& g : controller(e.d).groups) { g.actuation->dualEntry = false; g.actuation->simultaneousGapOut = true; }
    const auto one = documentJson(e.d); CHECK(one["schemaVersion"] == 91 && !one["definition"]["signalControllers"][0].contains("rings"));
    auto said = one; said["schemaVersion"] = 92; said["definition"]["signalControllers"][0]["rings"] = 1;
    CHECK(parseDocument(said) == e.d && documentJson(parseDocument(said)) == one);
    // A fixed-time controller keeps its rings, unused: its phases may then have any number.
    ProjectDocument fixed; fixed.definition = AuthoringDefinition{};
    SignalController plan{"", "", 60, 0, {{9, "", 0, 30, 3}}}; plan.rings = 2; putSignalController(fixed, plan);
    CHECK(parseDocument(documentJson(fixed)) == fixed && signalControlIssues(fixed.network, *fixed.definition).empty());
}
TEST(signalrings, rng12_an_older_file_carrying_a_key_is_refused_at_its_path) { // RNG12
    auto e = eight(); controller(e.d).rings = 1;
    for (auto& g : controller(e.d).groups) { g.actuation->dualEntry = false; g.actuation->simultaneousGapOut = true; }
    const auto plain = documentJson(e.d); CHECK(plain["schemaVersion"] == 91); (void)parseDocument(plain); // forcing: legal without them
    const std::string c = "/definition/signalControllers/0", at = "definition.signalControllers[0]";
    for (const auto& [pointer, path, value] : std::vector<std::tuple<std::string, std::string, Json>>{
             {c + "/rings", at + ".rings", 2},
             {c + "/groups/1/actuation/dualEntry", at + ".groups[1].actuation.dualEntry", true},
             {c + "/groups/1/actuation/simultaneousGapOut", at + ".groups[1].actuation.simultaneousGapOut", false}})
        for (const auto& written : {value, Json(nullptr)}) {
            auto j = plain; j[Json::json_pointer(pointer)] = written;
            try { (void)parseDocument(j); CHECK(false); }
            catch (const ValidationError& error) { CHECK(has(error.issues, "EDIT_UNSUPPORTED_FIELD", path)); }
        }
    ProjectDocument bare; bare.definition = AuthoringDefinition{}; putSignalController(bare, {"", "", 60, 0, {{1, "", 0, 30, 3}}});
    auto old = documentJson(bare); CHECK(old["schemaVersion"] < 91); old["definition"]["signalControllers"][0]["rings"] = 2;
    try { (void)parseDocument(old); CHECK(false); }
    catch (const ValidationError& error) { CHECK(has(error.issues, "EDIT_UNSUPPORTED_FIELD", at + ".rings")); }
}
TEST(signalrings, rng12_faults_are_refused_at_their_path) { // RNG12
    const auto e = eight();
    const auto told = [&](auto change) { auto d = e.d; change(controller(d)); return signalControlIssues(d.network, *d.definition); };
    CHECK(told([](auto&) {}).empty());
    CHECK(has(told([](auto& c) { c.rings = 3; }), "INVALID_SIGNAL_RING", "signalControllers[0].rings"));
    CHECK(has(told([](auto& c) { c.groups[7].number = 9; }), "INVALID_SIGNAL_RING", "signalControllers[0].groups[7].number"));
    CHECK(!has(told([](auto& c) { c.groups[7].number = 9; c.rings = 1; }), "INVALID_SIGNAL_RING", "signalControllers[0].groups[7].number"));
    CHECK(has(told([](auto& c) { c.groups[7].number = 1; }), "DUPLICATE_SIGNAL_GROUP", "signalControllers[0].groups[7].number"));
    auto j = documentJson(e.d);
    for (const auto& rings : {Json(1.5), Json(0), Json(3)}) {
        j["definition"]["signalControllers"][0]["rings"] = rings; test::throws([&] { (void)parseDocument(j); }, "INVALID_SIGNAL_RING");
    }
}
TEST(signalrings, rng12_the_number_gives_the_ring_and_the_side) { // RNG12
    auto e = eight(); auto compiled = actuatedController(controller(e.d));
    const std::map<int, std::pair<int, int>> places{{1, {0, 0}}, {2, {0, 0}}, {3, {0, 1}}, {4, {0, 1}}, {5, {1, 0}}, {6, {1, 0}}, {7, {1, 1}}, {8, {1, 1}}};
    for (std::size_t i = 0; i < 8; ++i) {
        const auto& p = compiled.phases[i]; const int n = controller(e.d).groups[i].number;
        CHECK(p.id == signalGroupProgramId(controller(e.d).id, n) && p.ring == places.at(n).first && p.side == places.at(n).second);
        CHECK(p.dualEntry == (n % 2 == 0) && p.simultaneousGapOut == (n != 6));
    }
    controller(e.d).rings = 1; // the two settings are of two rings only
    for (const auto& p : actuatedController(controller(e.d)).phases) CHECK(!p.ring && !p.side && !p.dualEntry && p.simultaneousGapOut);
}
TEST(signalrings, rng12_a_saved_project_runs_two_phases_at_once) { // RNG12
    const auto d = parseDocument(documentJson(eight().d)); auto s = createSimulation(compileDocument(d, test::root() / "data").scenario, 42);
    std::map<std::string, int> number; for (const auto& h : d.network.signalHeads) number[h.id] = h.groupNumber;
    std::set<int> served; bool both = false;
    while (s.time < 400 - 1e-9) {
        s = stepSimulation(std::move(s)); std::vector<int> lit;
        for (std::size_t h = 0; h < s.scenario->signalHeads.size(); ++h)
            if (headColorNow(s, h) != SignalColor::red) lit.push_back(number.at(s.scenario->signalHeads[h].id));
        served.insert(lit.begin(), lit.end()); both = both || lit.size() == 2;
        CHECK(lit.size() <= 2);
        if (lit.size() == 2) CHECK((lit[0] - 1) / 4 != (lit[1] - 1) / 4 && (lit[0] - 1) % 4 / 2 == (lit[1] - 1) % 4 / 2);
    }
    CHECK(both && served.size() == 8);
}
TEST(signalrings, rng13_phases_whose_traffic_meets_are_named) { // RNG13
    ProjectDocument d; d.definition = AuthoringDefinition{};
    const auto main = addLink(d, {{0, 0}, {200, 0}}, 1, 3.5), side = addLink(d, {{100, -100}, {100, 100}}, 1, 3.5);
    SignalController c; c.actuated = true; c.rings = 2; for (const int n : {1, 2, 4, 6}) c.groups.push_back({n, "", 0, 0, 3, PhaseActuation{5, 20, 2, 1}});
    const auto id = putSignalController(d, c);
    putSignalHead(d, {"", {main, editableLink(d, main).lanes[0].id}, 90, "", "", "", id, 2});
    putSignalHead(d, {"", {side, editableLink(d, side).lanes[0].id}, 90, "", "", "", id, 6});
    const auto named = [&](int first, int second, double at = 90, int rings = 2) {
        auto heads = d.network.signalHeads; heads[0].groupNumber = first; heads[1].groupNumber = second; heads[1].position = at;
        auto now = controller(d); now.rings = rings; return crossingPhases(d.network, now, heads);
    };
    using Pairs = std::vector<std::pair<int, int>>;
    CHECK(named(2, 6) == (Pairs{{2, 6}}) && named(6, 1) == (Pairs{{1, 6}}));
    CHECK(named(1, 2).empty() && named(4, 6).empty()); // one ring; across the barrier
    CHECK(named(2, 6, 150).empty() && named(2, 6, 90, 1).empty()); // the crossing is behind the head; one ring only
    // Apart, but into one lane: a merge is told as well.
    const auto a = addLink(d, {{0, 200}, {100, 200}}, 1, 3.5), b = addLink(d, {{0, 230}, {100, 230}}, 1, 3.5), out = addLink(d, {{140, 215}, {300, 215}}, 1, 3.5);
    for (const auto& from : {a, b}) addConnector(d, {from, editableLink(d, from).lanes[0].id}, {out, editableLink(d, out).lanes[0].id});
    d.network.signalHeads[0].lane = {a, editableLink(d, a).lanes[0].id}; d.network.signalHeads[1].lane = {b, editableLink(d, b).lanes[0].id};
    CHECK(named(2, 6) == (Pairs{{2, 6}}));
}
TEST(signalrings, rng15_the_eight_phase_example_is_its_builder) { // RNG15
    std::ifstream file(test::root() / "data/projects/four-leg-eight-phase.traffic.json"); Json j; file >> j;
    CHECK(j == documentJson(fixture::eightPhaseFourLeg()) && parseDocument(j) == fixture::eightPhaseFourLeg());
}
TEST(signalrings, rng15_the_eight_phase_example_runs_and_serves_every_phase) { // RNG15
    auto d = fixture::eightPhaseFourLeg(); const auto fixed = fixture::shippedFourLeg();
    CHECK(runDiagnostics(d, test::root() / "data").size() == runDiagnostics(fixed, test::root() / "data").size());
    CHECK(crossingPhases(d.network, controller(d), d.network.signalHeads).empty());
    CHECK(d.definition->inputs == fixed.definition->inputs && d.network.links == fixed.network.links); // one demand, one drawing
    const auto snapshot = compileDocument(d, test::root() / "data"); const auto spec = evaluationSpec(d, snapshot, test::root() / "data");
    for (const std::uint32_t seed : {42, 43, 44}) {
        const auto run = runSeed(snapshot.scenario, spec, seed); const auto& phases = run.report.signalPhases;
        CHECK(!run.overloaded && run.report.safetyClamps == 0 && phases.size() == 8 && !run.report.movements.empty());
        for (const auto& p : phases) CHECK(p.greens > 3 && p.greens == p.gapOuts + p.maxOuts);
    }
}
