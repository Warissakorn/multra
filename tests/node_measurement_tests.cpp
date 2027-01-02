#include "test.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "../src/model/network/node_measurement.hpp"
#include "../src/project/batch_output.hpp"
#include "../src/project/document.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/json.hpp"
#include "../src/project/los_output.hpp"
#include "../src/runner/batch.hpp"
#include <fstream>
#include <iostream>

using namespace multra;
// M5.1 R1 (docs/reference/NODE_REPORT.md §5, D900): a Node's figures do not depend on its polygon.
namespace {
ProjectDocument shipped(const char* project) {
    std::ifstream file(test::root() / "data/projects" / project); Json j; file >> j; return parseDocument(j);
}
Node box(const char* name, double x0, double y0, double x1, double y1) { return {"", name, {{x0, y0}, {x1, y0}, {x1, y1}, {x0, y1}}, false}; }
ProjectDocument m26(double half) { // the shipped study template, or with a square Node of ± half metres
    auto d = shipped("m2.6-study-template.traffic.json"); d.network.nodes.clear();
    if (half > 0) putNode(d, box("J", -half, -half, half, half));
    return d;
}
struct Run { RunSnapshot snapshot; EvaluationSpec spec; };
Run compiled(const ProjectDocument& d) {
    const auto data = test::root() / "data";
    auto snapshot = compileDocument(d, data); auto spec = evaluationSpec(d, snapshot, data);
    return {std::move(snapshot), std::move(spec)};
}
BatchReport batch(const ProjectDocument& d) {
    const auto c = compiled(d); return aggregate(runSeeds(c.snapshot.scenario, c.spec, {42, 43}));
}
const NodeLegMeasure& legOf(const NodeMembership& m, const std::vector<NodeLegMeasure>& measures, const std::string& link) {
    const auto leg = std::find_if(m.inLegs.begin(), m.inLegs.end(), [&](const auto& l) { return l.linkId == link; });
    CHECK(leg != m.inLegs.end());
    return measures[static_cast<std::size_t>(leg - m.inLegs.begin())];
}
// A straight one-lane road a -> b -> c along x, 100 m each and joined end to end, and a side road
// s crossing c's exit so that a Node over the crossing has a turn.
Link road(const char* id, std::vector<Point> line) {
    Link l; l.id = id; l.geometry = std::move(line); l.lanes = {{std::string(id) + "-1", 3.5}}; return l;
}
void join(Network& n, const char* id, const char* from, const char* to) {
    Connector c; c.id = id; c.from.linkId = from; c.from.laneId = std::string(from) + "-1"; c.to.linkId = to; c.to.laneId = std::string(to) + "-1";
    const auto at = [&](const char* link) -> const Link& { return *std::find_if(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == link; }); };
    c.geometry = {at(from).geometry.back(), at(to).geometry.front()};
    c.fromLaneCount = c.toLaneCount = 1; n.connectors.push_back(c);
}
Network chain() {
    Network n;
    n.links = {road("a", {{0, 0}, {100, 0}}), road("b", {{110, 0}, {200, 0}}), road("c", {{210, 0}, {300, 0}}), road("d", {{320, 0}, {400, 0}})};
    join(n, "ab", "a", "b"); join(n, "bc", "b", "c"); join(n, "cd", "c", "d");
    return n;
}
SectionLine startOf(const Network& n, std::size_t node, const std::string& link) {
    std::vector<NodeMembership> all;
    for (const auto& x : n.nodes) all.push_back(nodeMembership(n, x));
    for (const auto& i : all[node].issues) std::cerr << i << "\n";
    CHECK(all[node].issues.empty());
    return legOf(all[node], nodeLegMeasures(n, all, node), link).start;
}
}
TEST(nodemeasurement, nr1_two_polygons_give_one_answer) { // NR1
    auto small = m26(30); const auto wide = m26(100);
    // The forcing: the small polygon's in-leg is the 44 m pocket, and timed from the pocket the West
    // through movement reads far lower.
    putTravelTimeSection(small, {"", "From the pocket", {"link-4", 0}, {"link-20", 14}, {}});
    const auto a = batch(small), b = batch(wide);
    CHECK(a.nodes.size() == 1 && a.nodes[0].legs.size() == 4 && b.nodes[0].legs.size() == 4);
    CHECK(a.nodes[0].legs[0].name != b.nodes[0].legs[0].name);
    CHECK(*a.nodes[0].turns[0].meanDelay.mean - *a.sections[0].meanDelay.mean > 5);
    const auto los = [](const BatchReport& r, const Estimate& e) { return losCell(e.mean, r.nodes[0].controlType, r.los); };
    for (std::size_t k = 0; k < 4; ++k) {
        const auto &x = a.nodes[0].legs[k], &y = b.nodes[0].legs[k];
        CHECK(x.vehicles.mean && *x.vehicles.mean > 0);
        CHECK(std::abs(*x.delay.mean - *y.delay.mean) < 1);
        CHECK(!los(a, x.delay).empty() && los(a, x.delay) == los(b, y.delay));
        CHECK(x.queueMean == y.queueMean && x.queueMax == y.queueMax && *x.queueMean.mean > 5);
    }
}
TEST(nodemeasurement, nr2_the_walk_ends_at_a_source_a_node_or_a_merge) { // NR2
    auto n = chain();
    n.nodes = {{"n1", "", box("", 290, -10, 330, 10).polygon, false}};
    CHECK((startOf(n, 0, "c") == SectionLine{"a", 0})); // two ordinary joins do not end it
    // Another Node on the way: from where the road leaves it.
    auto two = n; two.nodes.push_back({"n2", "", box("", 90, -10, 130, 10).polygon, false});
    CHECK((startOf(two, 0, "c") == SectionLine{"b", 20}));
    // A Node standing on the in-leg itself, which runs straight through it.
    auto through = n; through.links.push_back(road("s", {{240, -50}, {240, -6}})); join(through, "sc", "s", "c");
    through.connectors.back().to.station = 40; through.connectors.back().geometry = {{240, -6}, {250, 0}};
    through.nodes.push_back({"n3", "", box("", 230, -10, 260, 10).polygon, false});
    CHECK((startOf(through, 0, "c") == SectionLine{"c", 50}));
    // Without that Node the side road joins part-way: a merge, so the walk stays on the Link.
    auto partWay = through; partWay.nodes.pop_back();
    CHECK((startOf(partWay, 0, "c") == SectionLine{"c", 0}));
    // Two Links feeding the start of b.
    auto merge = n; merge.links.push_back(road("e", {{0, 20}, {100, 20}})); join(merge, "eb", "e", "b");
    CHECK((startOf(merge, 0, "c") == SectionLine{"b", 0}));
    // A ring ends where it began instead of walking for ever.
    auto ring = n; join(ring, "ca", "c", "a"); ring.connectors.back().from.station = 20;
    ring.connectors.back().geometry = {{230, 0}, {230, 50}, {-10, 50}, {0, 0}};
    CHECK(startOf(ring, 0, "c").station == 0);
}
TEST(nodemeasurement, nr3_the_queue_is_counted_at_the_stop_line) { // NR3
    const auto d = m26(30);
    const auto r = batch(d);
    CHECK(r.queues.size() == 4); // the head-derived counters of the same approaches
    for (const auto& leg : r.nodes[0].legs) {
        const auto q = std::find_if(r.queues.begin(), r.queues.end(), [&](const auto& x) { return x.name == leg.name; });
        CHECK(q != r.queues.end() && *q->meanLength.mean > 5);
        CHECK(leg.queueMean == q->meanLength && leg.queueMax == q->maxLength);
    }
    // The T-junction: the minor road has placed waiting lines, the major roads have none.
    auto t = shipped("t-junction-priority.traffic.json");
    putNode(t, box("T", -25, -18, 25, 8));
    const std::vector<NodeMembership> all{nodeMembership(t.network, t.network.nodes[0])};
    const auto measures = nodeLegMeasures(t.network, all, 0);
    CHECK(!t.network.rightOfWay.waitingLines.empty() && measures.size() == 3);
    const auto& minor = legOf(all[0], measures, "link-5");
    CHECK(minor.signalHeads.empty() && !minor.waitingLines.empty());
    const auto& major = legOf(all[0], measures, "link-1");
    CHECK(major.signalHeads.empty() && major.waitingLines.empty());
    // M2.6's left turns leave before the head: they meet no stop line and bring no edge line in.
    const std::vector<NodeMembership> junction{nodeMembership(d.network, d.network.nodes[0])};
    const auto west = legOf(junction[0], nodeLegMeasures(d.network, junction, 0), "link-4");
    CHECK(west.signalHeads.size() == 3 && west.waitingLines.empty());
}
TEST(nodemeasurement, nr4_a_node_changes_no_other_figure) { // NR4
    const auto a = batch(m26(0)), b = batch(m26(30));
    CHECK(a.nodes.empty() && b.nodes.size() == 1);
    CHECK(a.movements == b.movements && a.queues == b.queues && a.sections == b.sections);
    CHECK(a.meanDelay == b.meanDelay && a.completed == b.completed && a.safetyClamps == b.safetyClamps);
}
TEST(nodemeasurement, nr5_an_in_leg_at_a_source_is_timed_from_its_start) { // NR5
    auto t = shipped("t-junction-priority.traffic.json");
    putNode(t, box("T", -25, -18, 25, 8));
    for (const auto& c : t.network.connectors) CHECK(c.to.linkId != "link-1" || c.to.station.value_or(0) > 0); // a source
    CHECK((startOf(t.network, 0, "link-5") == SectionLine{"link-5", 0}));
    CHECK((startOf(t.network, 0, "link-1") == SectionLine{"link-1", 0}));
}
