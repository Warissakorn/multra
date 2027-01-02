#include "test.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/project/document.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/json.hpp"
#include "../src/project/los_output.hpp"
#include "../src/project/node_report.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>

using namespace multra;
// M5.1 R2 (docs/reference/NODE_REPORT.md §5-§6, D901): the report table of a batch.
namespace {
struct Batch { ProjectDocument document; RunSnapshot snapshot; std::vector<SeedRun> runs; BatchReport report; };
Batch batch(const char* project, const std::string& name) {
    std::ifstream file(test::root() / "data/projects" / project); Json j; file >> j;
    auto d = parseDocument(j);
    if (d.network.nodes.empty()) CHECK(suggestNodes(d).size() == 1);
    if (!name.empty()) d.network.nodes[0].name = name;
    const auto data = test::root() / "data";
    auto snapshot = compileDocument(d, data); const auto spec = evaluationSpec(d, snapshot, data);
    auto runs = runSeeds(snapshot.scenario, spec, {42, 43, 45}); auto report = aggregate(runs);
    return {std::move(d), std::move(snapshot), std::move(runs), std::move(report)};
}
NodeReport reportOf(const Batch& b) {
    return nodeReport(nodeReportNames(b.snapshot.network), b.report, b.runs, exportMarking(b.document, b.snapshot.studyArea), b.snapshot.studyArea);
}
std::string one(double v) { char text[32]; std::snprintf(text, sizeof text, "%.1f", v); return text; }
std::string interval(const Estimate& e) { return one(*e.mean) + " ± " + one(*e.halfWidth95); }
std::size_t count(const std::string& text, const std::string& part) {
    std::size_t n = 0; for (auto at = text.find(part); at != std::string::npos; at = text.find(part, at + 1)) ++n; return n;
}
}
TEST(nodereport, nr6_every_figure_is_the_batchs) { // NR6
    const auto b = batch("signalised-node-analysis.traffic.json", "");
    const auto names = nodeReportNames(b.snapshot.network);
    const auto r = reportOf(b);
    const auto& node = b.report.nodes[0];
    CHECK(r.tables.size() == 1 && node.legs.size() == 4 && node.turns.size() == 12);
    const auto& rows = r.tables[0].rows;
    CHECK(rows.size() == 4 * 4 + 1 && r.columns.size() == 7);
    std::size_t at = 0;
    for (const auto* approach : {"Northbound", "Southbound", "Eastbound", "Westbound"}) {
        const auto leg = static_cast<std::size_t>(std::find_if(names[0].legs.begin(), names[0].legs.end(), [&](const auto& l) { return l.name == approach; }) - names[0].legs.begin());
        CHECK(leg < 4);
        for (const auto* movement : {"Left", "Through", "Right"}) {
            const auto t = static_cast<std::size_t>(std::find_if(names[0].turns.begin(), names[0].turns.end(), [&](const auto& x) { return x.leg == leg && x.name == movement; }) - names[0].turns.begin());
            CHECK(t < 12 && node.turns[t].name.starts_with(node.legs[leg].name + " → "));
            const auto& c = rows[at++].cells;
            CHECK(c[0] == approach && c[1] == movement && c[2] == std::to_string(std::lround(*node.turns[t].vehicles.mean)));
            CHECK(c[3] == interval(node.turns[t].meanDelay) && c[4] == losCell(node.turns[t].meanDelay.mean, node.controlType, b.report.los) && c[4].size() == 1);
            CHECK(c[5].empty() && c[6].empty());
        }
        const auto& c = rows[at++].cells;
        CHECK(c[0] == approach && c[1] == "All" && c[3] == interval(node.legs[leg].delay));
        CHECK(c[5] == interval(node.legs[leg].queueMean) && c[6] == interval(node.legs[leg].queueMax));
    }
    CHECK(rows[at].cells[0] == "Junction" && rows[at].cells[3] == interval(node.delay));
    CHECK(r.notes[0].starts_with("Not yet validated (M6).") && nodeReportHtml(r).find("Not yet validated (M6).") != std::string::npos);
    const auto text = nodeReportText(r);
    CHECK(text.find("3 runs, seeds 42, 43, 45: mean") != std::string::npos && text.find("generated objects") != std::string::npos);
    CHECK(text.find("Evaluation period 300 s to 1200 s; cool-down 300 s.") != std::string::npos);
}
TEST(nodereport, nr7_both_forms_hold_the_same_cells_and_names_are_escaped) { // NR7
    const auto b = batch("t-junction-priority.traffic.json", "A<b> & \"c\"\td");
    const auto r = reportOf(b);
    const auto html = nodeReportHtml(r), text = nodeReportText(r);
    CHECK(html.find("A&lt;b&gt; &amp; &quot;c&quot;") != std::string::npos && html.find("A<b>") == std::string::npos);
    CHECK(text.find("A<b> & \"c\" d (unsignalised)\n") != std::string::npos);
    CHECK(count(html, "<tr>") == 1 + r.tables[0].rows.size() && r.tables[0].rows.size() == 3 + 4 + 1);
    for (const auto& row : r.tables[0].rows) {
        std::string line;
        for (const auto& c : row.cells) line += (line.empty() ? "" : "\t") + c;
        CHECK(row.cells.size() == 7 && text.find(line + "\n") != std::string::npos);
    }
}
TEST(nodereport, nr6_a_turn_without_a_compass_name_keeps_its_links) { // NR6
    auto b = batch("t-junction-priority.traffic.json", "");
    auto names = nodeReportNames(b.snapshot.network);
    CHECK(names[0].legs[0].name.ends_with("bound")); // the forcing: it has one
    auto network = b.snapshot.network;
    for (const auto& leg : b.report.nodes[0].legs) for (const auto& l : network.links) if (l.name == leg.name || l.id == leg.name) network.nodes[0].approachDirections[l.id] = ApproachDirection::north;
    names = nodeReportNames(network); // two approaches claim one direction
    for (std::size_t i = 0; i < names[0].legs.size(); ++i) CHECK(names[0].legs[i].name == b.report.nodes[0].legs[i].name);
    for (std::size_t i = 0; i < names[0].turns.size(); ++i) CHECK(names[0].turns[i].name == b.report.nodes[0].turns[i].name);
}
TEST(nodereport, a_batch_without_a_measured_node_has_no_table) {
    auto b = batch("t-junction-priority.traffic.json", "");
    b.report.nodes.clear();
    bool refused = false;
    try { nodeReport({}, b.report, b.runs, {}, {}); } catch (const std::runtime_error& e) { refused = std::string(e.what()) == "REPORT_NO_NODE"; }
    CHECK(refused);
}
TEST(nodereport, nr9_the_study_template_gives_a_letter_per_movement_as_shipped) { // NR9
    const auto b = batch("m2.6-study-template.traffic.json", "");
    CHECK(b.document.network.nodes[0].name == "Junction" && !b.document.network.nodes[0].generated);
    CHECK(b.runs[0].report.warmup == 900 && b.runs[0].report.evaluationEnd == 3600 && b.runs[0].report.cooldown == 900);
    const auto r = reportOf(b);
    int turns = 0;
    for (const auto& row : r.tables[0].rows) {
        CHECK(row.cells[4].size() == 1);
        turns += row.kind == NodeReport::Row::Kind::turn;
    }
    CHECK(turns == 12);
    // Without the Node, the movements of the same period are the same.
    auto bare = b.document; bare.network.nodes.clear();
    const auto data = test::root() / "data";
    const auto snapshot = compileDocument(bare, data);
    const auto runs = runSeeds(snapshot.scenario, evaluationSpec(bare, snapshot, data), {42, 43, 45});
    const auto report = aggregate(runs);
    CHECK(report.nodes.empty() && report.movements.size() == b.report.movements.size() && !report.movements.empty());
    for (std::size_t i = 0; i < report.movements.size(); ++i)
        CHECK(report.movements[i].vehicles.mean == b.report.movements[i].vehicles.mean && report.movements[i].meanDelay.mean == b.report.movements[i].meanDelay.mean);
}
