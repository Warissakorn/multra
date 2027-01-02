#include "test.hpp"
#include "../tools/kedron_study_network.hpp"
#include "../src/model/demand/signal_control.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/json.hpp"
#include "../src/project/node_report.hpp"
#include "../src/project/run.hpp"
#include "../src/runner/batch.hpp"
#include <cmath>
#include <fstream>

using namespace multra;
// The M5.7 rehearsal's junction (studies/spring-hill-kedron, D904): the committed file is the builder's, its demand is the
// count, and it runs to a table with a letter per movement. Nothing here says the figures are right (rule 4).
namespace {
std::filesystem::path folder() { return test::root() / "studies/spring-hill-kedron"; }
Json committed() { std::ifstream file(folder() / "spring-hill-kedron.traffic.json"); Json j; file >> j; return j; }
bool same(const Json& a, const Json& b) { // as m26study: another platform may round the last bit
    if (a.is_number() && b.is_number()) return std::abs(a.get<double>() - b.get<double>()) <= 1e-6;
    if (a.type() != b.type() || a.size() != b.size()) return false;
    if (a.is_object()) {
        for (auto it = a.begin(); it != a.end(); ++it) if (!b.contains(it.key()) || !same(it.value(), b.at(it.key()))) return false;
        return true;
    }
    if (a.is_array()) {
        for (std::size_t i = 0; i < a.size(); ++i) if (!same(a[i], b[i])) return false;
        return true;
    }
    return a == b;
}
}
TEST(kedronstudy, the_committed_file_is_what_the_builder_writes) {
    CHECK(same(committed(), documentJson(fixture::kedronStudy(folder()))));
    CHECK(documentJson(parseDocument(committed())) == committed());
}
TEST(kedronstudy, the_peak_hour_is_the_count) {
    const auto d = parseDocument(committed());
    const std::array<double, 4> sheet{854, 700, 294, 150}; // page A-15, PM peak hour by approach
    CHECK(d.definition->inputs.size() == 4 && d.definition->evaluation->warmup == 900 && d.definition->duration == 4500);
    for (std::size_t k = 0; k < 4; ++k) {
        double counted = 0;
        for (std::size_t i = 1; i < 5; ++i) counted += d.definition->inputs[k].intervals[i].vehiclesPerHour / 4;
        test::near(counted, sheet[k], 1e-9);
    }
}
TEST(kedronstudy, it_runs_to_a_letter_per_movement) {
    const auto d = parseDocument(committed()); const auto data = test::root() / "data";
    CHECK(runDiagnostics(d, data).empty());
    const auto& controllers = d.definition->signalControllers;
    for (const auto& h : d.network.signalHeads) CHECK(unyieldedCrossings(d.network, controllers, h).empty());
    CHECK(controllers.size() == 1 && crossingPhases(d.network, controllers[0], d.network.signalHeads).empty());
    const auto snapshot = compileDocument(d, data);
    const auto runs = runSeeds(snapshot.scenario, evaluationSpec(d, snapshot, data), {42, 43});
    const auto report = aggregate(runs);
    const auto names = nodeReportNames(snapshot.network);
    CHECK(names.size() == 1 && names[0].legs.size() == 4 && names[0].turns.size() == 12);
    for (const auto& leg : names[0].legs) CHECK(leg.name.ends_with("bound"));
    const auto table = nodeReport(names, report, runs, {}, {});
    for (const auto& row : table.tables[0].rows) CHECK(row.cells[4].size() == 1);
    for (const auto& turn : report.nodes[0].turns) CHECK(turn.unfinished.mean == 0);
}
