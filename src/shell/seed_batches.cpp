#include "seed_batches.hpp"
#include "../project/batch_output.hpp"
#include "../project/evaluation.hpp"
#include "../project/parallel_seeds.hpp"
#include <algorithm>
#include <stdexcept>

namespace multra {
SeedBatches::SeedBatches(Post post, std::function<void()> progress, std::function<void(const std::string&)> finished)
    : post_(std::move(post)), progress_(std::move(progress)), finished_(std::move(finished)) {}
SeedBatches::~SeedBatches() { stopAll(); }
SeedBatches::Input SeedBatches::compile(const ProjectDocument& document, const std::filesystem::path& data,
                                        const StudyAreaSources& sources) {
    auto snapshot = compileDocument(document, data, nullptr, &sources);
    auto spec = evaluationSpec(document, snapshot, data);
    auto marking = exportMarking(document, snapshot.studyArea); // S5.5b
    return {std::move(snapshot), std::move(spec), std::move(marking)};
}
void SeedBatches::startBatch(Input input, std::vector<std::uint32_t> seeds) {
    batchMarking_ = {std::move(input.marking), input.snapshot.studyArea};
    batchNames_ = nodeReportNames(input.snapshot.network);
    const auto total = seeds.size();
    start(total, false, [this, scenario = std::move(input.snapshot.scenario), spec = std::move(input.spec),
                         seeds = std::move(seeds)](const auto& progress, const auto& cancelled) -> std::function<void()> {
        auto runs = runSeedsParallel(scenario, spec, seeds, progress, 0, cancelled);
        if (runs.empty()) return {}; // cancelled
        auto report = aggregate(runs);
        auto result = std::make_shared<BatchResult>(BatchResult{std::move(report), std::move(runs)});
        return [this, result] { batch_ = std::move(*result); };
    });
}
void SeedBatches::startComparison(Input base, std::string baseName, Input alternative, std::string alternativeName,
                                  std::vector<std::uint32_t> seeds) {
    baseMarking_ = {std::move(base.marking), base.snapshot.studyArea};
    alternativeMarking_ = {std::move(alternative.marking), alternative.snapshot.studyArea};
    const auto total = 2 * seeds.size();
    start(total, true, [this, names = std::pair{std::move(baseName), std::move(alternativeName)}, seeds = std::move(seeds),
                        baseScenario = std::move(base.snapshot.scenario), baseSpec = std::move(base.spec),
                        alternativeScenario = std::move(alternative.snapshot.scenario), alternativeSpec = std::move(alternative.spec)](
                           const auto& progress, const auto& cancelled) -> std::function<void()> {
        auto baseRuns = runSeedsParallel(baseScenario, baseSpec, seeds, progress, 0, cancelled);
        if (baseRuns.empty()) return {}; // cancelled
        auto alternativeRuns = runSeedsParallel(alternativeScenario, alternativeSpec, seeds,
            [&](std::size_t done) { return progress(seeds.size() + done); }, 0, cancelled);
        if (alternativeRuns.empty()) return {};
        auto result = std::make_shared<ComparisonResult>();
        result->base.name = names.first; result->base.report = aggregate(baseRuns); result->base.runs = std::move(baseRuns);
        result->alternative.name = names.second; result->alternative.report = aggregate(alternativeRuns);
        result->alternative.runs = std::move(alternativeRuns);
        result->comparison = compareBatches(result->base.report, result->alternative.report);
        return [this, result] { comparison_ = std::move(*result); };
    });
}
void SeedBatches::start(std::size_t total, bool comparing, Job job) {
    // A replaced worker is told to stop here and retires through its own finish; starting a
    // replacement never joins a seed on the owner's thread.
    if (cancel_) *cancel_ = true;
    batch_.reset(); comparison_.reset(); // one table at a time
    auto cancel = std::make_shared<std::atomic<bool>>(false); cancel_ = cancel;
    const auto generation = ++generation_;
    done_ = 0; total_ = total; comparing_ = comparing;
    auto& worker = workers_[generation]; worker.cancel = cancel;
    worker.thread = std::thread([this, cancel, generation, job = std::move(job)]() mutable {
        std::function<void()> install; std::string error;
        try {
            install = job([&](std::size_t done) {
                if (*cancel) return false;
                post_([this, generation, done] {
                    if (generation != generation_) return;
                    done_ = done; progress_();
                });
                return true;
            }, [&] { return cancel->load(); });
        } catch (const std::exception& e) { error = e.what(); }
        job = {}; // release scenario copies on the worker before posting completion
        post_([this, generation, install, error] { finish(generation, install, error); });
    });
}
void SeedBatches::finish(std::uint64_t generation, const std::function<void()>& install, const std::string& error) {
    if (const auto worker = workers_.find(generation); worker != workers_.end()) {
        if (worker->second.thread.joinable()) worker->second.thread.join(); // it posted this as its last act
        workers_.erase(worker);
    }
    if (generation != generation_) return; // cancelled or replaced: whatever it carries is not shown
    total_ = 0; done_ = 0;
    if (error.empty() && install) install();
    finished_(error);
}
void SeedBatches::cancel() {
    if (cancel_) *cancel_ = true;
    ++generation_;
    total_ = 0; done_ = 0; batch_.reset(); comparison_.reset();
}
void SeedBatches::stopAll() {
    for (auto& [generation, worker] : workers_) *worker.cancel = true;
    for (auto& [generation, worker] : workers_) if (worker.thread.joinable()) worker.thread.join();
    workers_.clear();
}
bool SeedBatches::reportable() const {
    return batch_ && std::any_of(batch_->report.nodes.begin(), batch_->report.nodes.end(), [](const auto& n) { return !n.turns.empty(); });
}
NodeReport SeedBatches::nodeReport() const {
    if (!batch_) throw std::runtime_error("EDIT_REPORT_UNFINISHED");
    if (!reportable()) throw std::runtime_error("EDIT_REPORT_NO_NODE");
    return multra::nodeReport(batchNames_, batch_->report, batch_->runs, batchMarking_.marking, batchMarking_.flows);
}
std::string SeedBatches::csv() const {
    if (batch_) return markedCsv(batchCsv(batch_->report, batch_->runs), batchMarking_.marking, batchMarking_.flows);
    if (comparison_)
        return markedComparisonCsv(comparisonCsv(comparison_->comparison, comparison_->base, comparison_->alternative),
                                   baseMarking_.marking, alternativeMarking_.marking, baseMarking_.flows, alternativeMarking_.flows);
    throw std::runtime_error("EDIT_CSV_UNFINISHED");
}
}
