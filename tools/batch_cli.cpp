#include "batch_cli.hpp"
#include "../src/model/network/network.hpp"
#include "../src/project/batch_output.hpp"
#include "../src/project/build_metadata.hpp"
#include "../src/project/comparison_output.hpp"
#include "../src/project/document.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/export_marking.hpp"
#include "../src/project/node_report.hpp"
#include "../src/project/parallel_seeds.hpp"
#include "../src/project/run.hpp"
#include "../src/project/side_files.hpp"
#include "dynamic_assignment_cli.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <fstream>
#include <iostream>

namespace multra {
namespace {
// --seeds (M5.2): the same compiled project and evaluation spec for every seed, then the aggregate.
struct Prepared { RunSnapshot snapshot; EvaluationSpec spec; ExportMarking marking; };
// Refuses an existing --csv after the project compiles and before any run, as runProject does.
Prepared prepare(const std::filesystem::path& file, const std::filesystem::path& data, const std::filesystem::path& csvFile,
                 const std::filesystem::path& reportFile = {}, const std::filesystem::path& routeCostsFile = {}) {
    std::ifstream stream(file);
    if (!stream) throw std::runtime_error("Cannot read project: " + file.string());
    const auto document = withRouteCostsFile(parseDocument(Json::parse(stream)), routeCostsFile);
    const auto sources = readStudyAreaSources(file); // S5.5b (D332)
    auto snapshot = compileDocument(document, data, nullptr, &sources);
    if (!csvFile.empty() && std::filesystem::exists(csvFile))
        throw std::invalid_argument("CSV output already exists: " + csvFile.string());
    if (!reportFile.empty() && std::filesystem::exists(reportFile))
        throw std::invalid_argument("Report output already exists: " + reportFile.string());
    auto spec = evaluationSpec(document, snapshot, data);
    auto marking = exportMarking(document, snapshot.studyArea);
    return {std::move(snapshot), std::move(spec), std::move(marking)};
}
// BATCH §3: the flag also goes to stderr. `side` is empty for a batch, else "base" or "alternative".
void warnOverloaded(const BatchReport& report, const std::string& side) {
    if (report.overloadedSeeds.empty()) return;
    std::cerr << "MULTRA: warning: " << (side.empty() ? "" : side + ": ") << report.overloadedSeeds.size()
              << " overloaded seed(s) are included in the means; see " << (side.empty() ? "" : side + ".") << "overloadedSeeds\n";
}
std::vector<SeedRun> runAll(const Prepared& p, const std::vector<std::uint32_t>& seeds, const std::string& label,
                            unsigned threads) {
    return runSeedsParallel(p.snapshot.scenario, p.spec, seeds, [&](std::size_t done) {
        std::cerr << label << "seed " << done << "/" << seeds.size() << '\n';
        return true;
    }, threads);
}
}
void writeCsv(const std::filesystem::path& csvFile, const std::string& text) {
    if (csvFile.empty()) return;
    std::ofstream csv(csvFile);
    csv << text;
    if (!csv) throw std::runtime_error("Failed writing CSV output");
}
void stamp(Json& result) {
    addBuildMetadata(result);
}
int runBatch(const std::filesystem::path& file, const std::filesystem::path& csvFile,
             const std::filesystem::path& reportFile, const std::filesystem::path& routeCostsFile,
             const std::filesystem::path& data, const std::vector<std::uint32_t>& seeds, unsigned threads) {
    const auto prepared = prepare(file, data, csvFile, reportFile, routeCostsFile);
    // Refused before any run, as a CSV that exists is.
    if (!reportFile.empty() && std::all_of(prepared.spec.nodes.begin(), prepared.spec.nodes.end(), [](const auto& n) { return n.turns.empty(); }))
        throw std::invalid_argument("--report needs a Node with at least one turn");
    const auto runs = runAll(prepared, seeds, "", threads);
    const auto report = aggregate(runs);
    writeCsv(csvFile, markedCsv(batchCsv(report, runs), prepared.marking, prepared.snapshot.studyArea));
    if (!reportFile.empty()) {
        std::ofstream out(reportFile, std::ios::binary); // the editor's bytes on every platform
        out << nodeReportHtml(nodeReport(nodeReportNames(prepared.snapshot.network), report, runs, prepared.marking, prepared.snapshot.studyArea));
        if (!out) throw std::runtime_error("Failed writing report output");
    }
    auto result = batchJson(report, runs);
    addMarkingJson(result, prepared.marking, prepared.snapshot.studyArea);
    stamp(result);
    std::cout << result.dump(2) << '\n';
    warnOverloaded(report, "");
    return std::cout ? 0 : 1;
}
// --compare (M5.8a, BATCH §7): both projects compiled and their windows checked before any run.
int runComparison(const std::filesystem::path& baseFile, const std::filesystem::path& alternativeFile,
                  const std::filesystem::path& csvFile, const std::filesystem::path& data,
                  const std::vector<std::uint32_t>& seeds, unsigned threads) {
    const auto base = prepare(baseFile, data, csvFile), alternative = prepare(alternativeFile, data, csvFile);
    requireSameEvaluationPeriod(base.spec, base.snapshot.scenario.duration, alternative.spec, alternative.snapshot.scenario.duration);
    requireSameRandomStreams(base.snapshot.scenario, alternative.snapshot.scenario); // IS8
    ComparedBatch b{baseFile.filename().string(), {}, runAll(base, seeds, "base ", threads)};
    ComparedBatch a{alternativeFile.filename().string(), {}, runAll(alternative, seeds, "alternative ", threads)};
    b.report = aggregate(b.runs);
    a.report = aggregate(a.runs);
    const auto comparison = compareBatches(b.report, a.report);
    const auto& bf = base.snapshot.studyArea; const auto& af = alternative.snapshot.studyArea;
    writeCsv(csvFile, markedComparisonCsv(comparisonCsv(comparison, b, a), base.marking, alternative.marking, bf, af));
    auto result = comparisonJson(comparison, b, a);
    addComparisonMarkingJson(result, base.marking, alternative.marking, bf, af);
    stamp(result);
    std::cout << result.dump(2) << '\n';
    warnOverloaded(b.report, "base");
    warnOverloaded(a.report, "alternative");
    return std::cout ? 0 : 1;
}
}
