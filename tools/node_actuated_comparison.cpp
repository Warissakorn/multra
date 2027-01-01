// NODE_ANALYSIS_A8 row NA41 (D875): the eight-phase example analysed by HCM 7 beside its Micro run. Evidence, no pass mark:
// neither side is validated, and control delay and simulated Node delay are different quantities (NODE_ANALYSIS_MODEL).
//   multra-node-actuated-comparison <data directory> [seeds, default 10]
#include "eight_phase_network.hpp"
#include "../src/commands/node_analysis_commands.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/node_analysis_comparison.hpp"
#include "../src/project/node_analysis_fill.hpp"
#include "../src/runner/batch.hpp"
#include <iomanip>
#include <iostream>
#include <map>
#include <numeric>
using namespace multra;
namespace {
constexpr double kFrom = 300, kTo = 3900;
ProjectDocument example(double scale, bool waits) {
    auto d = fixture::eightPhaseFourLeg();
    putNode(d, {"", "Centre", {{-25, -25}, {25, -25}, {25, 25}, {-25, 25}}, false});
    for (const char* in : {"link-4", "link-16", "link-28", "link-40"}) setLinkSpeedLimit(d, in, 50);
    for (auto& input : d.definition->inputs) { input.vehiclesPerHour *= scale; input.endTime = kTo; }
    if (waits) {
        const std::map<int, int> beside{{1, 6}, {5, 2}, {3, 8}, {7, 4}};
        for (auto& h : d.network.signalHeads) if (beside.contains(h.groupNumber)) { h.permittedGroup = beside.at(h.groupNumber); }
        const char* pairs[][2]{{"connector-51", "connector-52"}, {"connector-54", "connector-49"}, {"connector-57", "connector-58"}, {"connector-60", "connector-55"}};
        for (const auto& p : pairs) addCrossingAreas(d, p[0], p[1], p[0], {3.0, 5.0});
    }
    changeRunSettings(d, kTo, 0.1);
    changeEvaluationPeriod(d, kFrom, kTo, 300);
    return d;
}
void compare(const std::filesystem::path& data, const std::vector<std::uint32_t>& seeds, double scale, bool waits) {
    auto d = example(scale, waits);
    const auto id = d.network.nodes[0].id;
    const NodeModelDemandRequest window{kFrom, kTo, {}};
    setNodeAnalysis(d, id, analysisFromModel({}, previewNodeModelDemand(documentJson(d).dump(), id, window, data), window));
    const auto analysis = analyseNodeAnalysisInput(documentJson(d).dump(), data);
    const auto compiled = compileDocument(d, data);
    const auto runs = runSeeds(compiled.scenario, evaluationSpec(d, compiled, data), seeds);
    const auto batch = aggregate(runs);
    const auto& node = analysis.run.nodes.at(0);
    std::cout << "\nDemand x " << scale << (waits ? ", right turns also in the through phase\n" : ", right turns in their own phase only\n");
    for (const auto& i : node.advisories) if (i.code != "NODE_ANALYSIS_NO_QUEUE") std::cout << i.code << " " << i.path << "\n";
    if (!node.average) return;
    std::cout << "average cycle, HCM 7: " << node.average->plan.cycle << " s\n| Phase | Green share, HCM | Green share, run | Green when called, HCM | Mean green, run |\n|---|---|---|---|---|\n";
    for (std::size_t i = 0; i < node.average->plan.phases.size(); ++i) {
        const auto& p = node.average->plan.phases[i]; const auto& r = batch.signalPhases.at(i);
        std::cout << "| " << r.phase << " | " << p.green / node.average->plan.cycle << " | " << r.greenShare.mean.value_or(0) << " +- " << r.greenShare.halfWidth95.value_or(0)
                  << " | " << (p.called > 0 ? p.green / p.called : 0) << " | " << r.greenMean.mean.value_or(0) << " +- " << r.greenMean.halfWidth95.value_or(0) << " |\n";
    }
    const auto result = compareNodeAnalysis(analysis, nodeAnalysisMicroSource(d, compiled.network), batch, runs.front().report);
    for (const auto& i : result.issues) std::cout << i.code << " " << i.path << "\n";
    std::cout << "| | Control delay, HCM (s) | Node delay, run (s) |\n|---|---|---|\n";
    for (const auto& row : result.rows) std::cout << "| " << (row.inLink.empty() ? "Node" : row.approachName) << " | " << row.analyticalDelay.value_or(0) << " | " << row.microDelay.mean.value_or(0) << " +- " << row.microDelay.halfWidth95.value_or(0) << " |\n";
}
}
int main(int argc, char** argv) {
    if (argc < 2 || argc > 3) { std::cerr << "usage: multra-node-actuated-comparison <data directory> [seeds]\n"; return 2; }
    try {
        std::vector<std::uint32_t> seeds(argc == 3 ? std::stoul(argv[2]) : 10); std::iota(seeds.begin(), seeds.end(), 42u);
        std::cout << std::fixed << std::setprecision(2) << "MULTRA, not yet validated. Seeds 42 to " << seeds.back() << ", " << kFrom << " to " << kTo << " s; +- is the 95 % interval of the mean.\n";
        for (const bool waits : {false, true}) for (const double scale : {0.5, 1.0, 1.5}) compare(argv[1], seeds, scale, waits);
    } catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
}
