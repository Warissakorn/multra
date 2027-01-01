// The urban corridor example (tools/urban_corridor_network.hpp, urban_corridor_traffic.hpp,
// urban_corridor_measures.hpp; D876-D878): its roads, junctions, signals, traffic and measurements.
#include "test.hpp"
#include "../tools/urban_corridor_measures.hpp"
#include "../src/model/network/node_membership.hpp"
#include "../src/model/network/right_of_way.hpp"
#include "../src/core/simulation.hpp"
#include "../src/project/run.hpp"
#include "../src/project/document.hpp"
#include "../src/project/json.hpp"
#include "../src/project/node_analysis_run.hpp"
#include <cmath>
#include <fstream>
#include <set>
using namespace multra;
namespace {
const ProjectDocument& corridor() { static const auto d = fixture::urbanCorridor(test::root() / "data"); return d; }
// Structure and strings exactly, numbers to a micrometre: the station where two lane surfaces part at a glancing angle
// moves by 1e-9 m with the last bit of a platform's hypot (D880).
bool same(const Json& a, const Json& b) {
    if (a.is_number() && b.is_number()) return std::abs(a.get<double>() - b.get<double>()) <= 1e-6;
    if (a.type() != b.type() || a.size() != b.size()) return false;
    if (a.is_object()) {
        for (auto it = a.begin(); it != a.end(); ++it) if (!b.contains(it.key()) || !same(it.value(), b.at(it.key()))) return false;
        return true;
    }
    if (a.is_array()) { for (std::size_t i = 0; i < a.size(); ++i) if (!same(a[i], b[i])) return false; return true; }
    return a == b;
}
}
TEST(urbancorridor, committed_file_is_the_builder_output) {
    std::ifstream file(test::root() / "data/projects/urban-corridor.traffic.json"); Json committed; file >> committed;
    CHECK(same(committed, documentJson(corridor())));
    CHECK(documentJson(parseDocument(committed)) == committed);
}
// The file the program opens, not the builder's document in memory: its stations were measured where it was made, and
// package #199 refused to Run it on Windows (D881).
TEST(urbancorridor, committed_file_runs) {
    std::ifstream file(test::root() / "data/projects/urban-corridor.traffic.json"); Json committed; file >> committed;
    auto d = parseDocument(committed);
    const std::set<std::string> corners{"WARN_SHORT_CONNECTOR", "WARN_CONNECTOR_ALIGNMENT", "TIGHT_CONNECTOR_RADIUS"};
    const auto runs = [&] {
        for (const auto& i : runDiagnostics(d, test::root() / "data")) CHECK(corners.contains(i.code));
        compileDocument(d, test::root() / "data");
    };
    runs();
    for (auto& a : d.network.rightOfWay.conflictAreas) for (auto* side : {&a.first, &a.second}) side->exitStation += 1e-9;
    runs();
    for (auto& a : d.network.rightOfWay.conflictAreas) for (auto* side : {&a.first, &a.second}) side->exitStation -= 2e-9;
    runs();
}
TEST(urbancorridor, eight_junctions_with_every_turn) {
    const auto& d = corridor();
    CHECK(d.network.nodes.size() == 8 && d.network.drivingSide == DrivingSide::left);
    std::size_t signals = 0;
    for (const auto& n : d.network.nodes) {
        const auto m = nodeMembership(d.network, n);
        const bool soi = n.junction->templateId == "soi";
        CHECK(m.issues.empty());
        CHECK(m.inLegs.size() == (soi ? 3 : 4) && m.outLegs.size() == m.inLegs.size());
        CHECK(m.turns.size() == (soi ? 6 : 12));
        signals += n.junction->signal.has_value();
    }
    CHECK(signals == 4 && d.definition->signalControllers.size() == 4);
    CHECK(documentJson(parseDocument(documentJson(d))) == documentJson(d));
}
// A right-turn pocket widens into the median: on a road whose median is too narrow it lies on the opposite lanes.
TEST(urbancorridor, no_link_lies_on_another) {
    const auto& n = corridor().network;
    for (std::size_t i = 0; i < n.links.size(); ++i) for (std::size_t k = i + 1; k < n.links.size(); ++k)
        for (const auto& a : n.links[i].lanes) for (const auto& b : n.links[k].lanes)
            for (const auto& o : surfaceOverlaps(n, {n.links[i].id, a.id}, {n.links[k].id, b.id})) {
                double area = 0;
                for (const auto& p : o.polygons) for (std::size_t v = 0; v < p.size(); ++v) {
                    const auto &q = p[v], &r = p[(v + 1) % p.size()];
                    area += (q.x * r.y - r.x * q.y) / 2;
                }
                CHECK(std::abs(area) < 0.5); // two pieces of one road may touch where they join
            }
}
TEST(urbancorridor, every_road_end_is_an_entry_and_an_exit) {
    const auto& n = corridor().network;
    std::set<std::string> from, to;
    for (const auto& c : n.connectors) { from.insert(c.from.linkId); to.insert(c.to.linkId); }
    std::size_t entries = 0, exits = 0;
    for (const auto& l : n.links) { entries += !to.contains(l.id); exits += !from.contains(l.id); }
    CHECK(entries == 12 && exits == 12); // both ends of five roads, the open end of two Soi
}
TEST(urbancorridor, trips_meet_both_totals_of_every_road_end) {
    const auto& g = fixture::urbanGates();
    const auto t = fixture::urbanTrips();
    double all = 0;
    for (std::size_t i = 0; i < g.size(); ++i) {
        double out = 0, in = 0;
        for (std::size_t k = 0; k < g.size(); ++k) { out += t[i][k]; in += t[k][i]; }
        CHECK(t[i][i] == 0 && std::abs(out - g[i].in) < 0.01 && std::abs(in - g[i].out) < 0.01);
        all += out;
    }
    test::near(all, 3920, 0.1);
    const auto& d = *corridor().definition;
    CHECK(d.inputs.size() == 12 && d.routingDecisions.size() == 12);
    for (const auto& decision : d.routingDecisions) CHECK(decision.routes.size() >= 11);
}
TEST(urbancorridor, main_road_greens_follow_the_drive_and_junction_7_is_actuated) {
    const auto& d = corridor();
    std::map<std::string, SignalController> by;
    for (const auto& c : d.definition->signalControllers) by[c.name.substr(0, 1)] = c;
    // The main road's green (phase 2 starts at second 0) begins 28 s later at 3 and 52 s later at 5.
    CHECK(by["1"].offset == 0 && by["3"].offset == 72 && by["5"].offset == 48);
    for (const char* n : {"1", "3", "5"}) CHECK(!by[n].actuated && by[n].cycle == 100);
    const auto& c = by["7"];
    CHECK(c.actuated && c.rings == 2 && c.groups.size() == 8 && c.secondMaxTimes.size() == 1);
    for (const auto& g : c.groups) CHECK(!g.actuation->detectorIds.empty() && g.actuation->secondMaxGreen > g.actuation->maxGreen);
    std::size_t stops = 0, yields = 0;
    for (const auto& s : d.network.rightOfWay.stopControls) (s.mode == StopMode::stop ? stops : yields)++;
    CHECK(stops > 0 && yields > 0);
}
TEST(urbancorridor, traffic_flows) {
    auto d = corridor();
    // Only the corners: a junction template cuts the legs where their edges meet, so the kerb turns are short and tight.
    const std::set<std::string> corners{"WARN_SHORT_CONNECTOR", "WARN_CONNECTOR_ALIGNMENT", "TIGHT_CONNECTOR_RADIUS"};
    for (const auto& i : runDiagnostics(d, test::root() / "data")) CHECK(corners.contains(i.code));
    changeEvaluationPeriod(d, 0, std::nullopt, 0);
    for (auto i : std::vector<VehicleInput>(d.definition->inputs)) { i.intervals.resize(1); i.endTime = 900; putInput(d, i); }
    changeRunSettings(d, 900, 0.1);
    std::set<std::string> arrived;
    std::size_t trips = 0;
    const auto end = runSimulation(compileDocument(d, test::root() / "data").scenario, 42, [&](const SimEvent& e) {
        if (const auto* a = std::get_if<ArrivedEvent>(&e)) { ++trips; arrived.insert(a->routeId); }
    }, false);
    // 735 vehicles are due in the quarter hour; those on the road at its end are the last few minutes' worth.
    CHECK(trips > 450 && arrived.size() > 80);
    std::size_t waiting = 0;
    for (const auto& i : end.inputs) waiting += i.queue.size();
    CHECK(waiting < 10); // no road end backs up
}
TEST(urbancorridor, no_turn_is_tighter_than_its_lane) { // D879: each corner has a kerb radius
    const auto issues = connectorShapeIssues(corridor().network);
    CHECK(std::none_of(issues.begin(), issues.end(), [](const auto& i) { return i.code == "TIGHT_CONNECTOR_RADIUS"; }));
}
TEST(urbancorridor, every_signalised_junction_is_analysed_below_capacity) {
    const auto& d = corridor();
    CHECK(d.network.travelTimeSections.size() == 6);
    CHECK(d.network.queueCounters.size() == 22); // four signalised junctions by four, two Stops by two, two Soi
    const auto run = runNodeAnalysis(d, test::root() / "data");
    CHECK(run.nodes.size() == 4);
    std::size_t averaged = 0;
    for (const auto& n : run.nodes) {
        CHECK(n.los && *n.los != 'F' && *n.los != 'E');
        for (const auto& g : n.groups) CHECK(!g.issue && g.result && g.result->ratio < 0.9);
        averaged += n.average.has_value();
        // The turns of the Node carry the vehicles of the routes through it: the four legs balance to rounding.
        const auto& node = *std::find_if(d.network.nodes.begin(), d.network.nodes.end(), [&](const auto& x) { return x.id == n.id; });
        CHECK(node.analysis->turns.size() == 12);
        for (const auto& t : node.analysis->turns) CHECK(t.vehiclesPerHour > 0);
    }
    CHECK(averaged == 1); // junction 7, by HCM 7's average phase durations
}
