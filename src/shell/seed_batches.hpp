#pragma once
#include "../project/comparison_output.hpp"
#include "../project/export_marking.hpp"
#include "../project/node_report.hpp"
#include "../project/run.hpp"
#include "../project/study_area_run.hpp"
#include <atomic>
#include <cstdint>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <vector>

namespace multra {
// The editor's `--seeds` and `--compare` (M5.6, M5.8b, BATCH §6-§7), D717: N seeds of one project,
// or of the open project against a chosen file, on one worker thread over value copies, with the
// result Results and Export read. No Qt: the window passes `post`, which runs a function on its own
// thread later (QMetaObject::invokeMethod), and is told of progress and of the end of a job.
// A generation number discards whatever a cancelled or replaced job posts back, so no table ever
// shows fewer runs than its n.
class SeedBatches {
public:
    using Post = std::function<void(std::function<void()>)>;
    // `progress` follows each seed done, `finished(error)` the end of a job (empty error: its result
    // is installed); neither for a cancelled or replaced job. Both run through `post`.
    SeedBatches(Post post, std::function<void()> progress, std::function<void(const std::string& error)> finished);
    ~SeedBatches(); // stops and joins every worker
    SeedBatches(const SeedBatches&) = delete;
    SeedBatches& operator=(const SeedBatches&) = delete;

    // One side, compiled on the caller's thread: its snapshot, evaluation and export marking.
    struct Input { RunSnapshot snapshot; EvaluationSpec spec; ExportMarking marking; };
    static Input compile(const ProjectDocument&, const std::filesystem::path& data, const StudyAreaSources&);

    struct BatchResult { BatchReport report; std::vector<SeedRun> runs; };
    struct ComparisonResult { Comparison comparison; ComparedBatch base, alternative; };
    // Each replaces whatever runs or is on show. The caller has checked the seeds and, for a
    // comparison, the evaluation periods and random streams.
    void startBatch(Input, std::vector<std::uint32_t> seeds);
    void startComparison(Input base, std::string baseName, Input alternative, std::string alternativeName,
                         std::vector<std::uint32_t> seeds);
    void cancel(); // stops a running job and discards a finished one
    void stopAll(); // cancel, then join every worker (teardown)

    bool running() const { return total_ > 0; }
    bool comparing() const { return comparing_; } // the running job is a comparison
    std::size_t done() const { return done_; }
    std::size_t total() const { return total_; } // seeds to run, both sides of a comparison
    std::uint64_t generation() const { return generation_; } // the next job's is one more
    const std::optional<BatchResult>& batch() const { return batch_; }
    const std::optional<ComparisonResult>& comparison() const { return comparison_; }
    bool shown() const { return running() || batch_ || comparison_; } // one table at a time with the single run
    // The CLI's batch or comparison CSV with its export markings; throws EDIT_CSV_UNFINISHED with neither.
    std::string csv() const;
    // M5.1 R2: the batch's table per Node, as the CLI's --report; throws EDIT_REPORT_UNFINISHED without a
    // batch and EDIT_REPORT_NO_NODE when no Node was measured.
    NodeReport nodeReport() const;
    bool reportable() const; // a finished batch with a measured Node
private:
    struct Marking { ExportMarking marking; std::optional<StudyAreaProvenance> flows; };
    // `job` runs on the worker, reports runs done through `progress` (false once cancelled) and
    // returns what installs its result on the owner's thread.
    using Job = std::function<std::function<void()>(const std::function<bool(std::size_t)>& progress,
                                                  const std::function<bool()>& cancelled)>;
    void start(std::size_t total, bool comparing, Job job);
    void finish(std::uint64_t generation, const std::function<void()>& install, const std::string& error);
    Post post_;
    std::function<void()> progress_;
    std::function<void(const std::string&)> finished_;
    struct Worker { std::thread thread; std::shared_ptr<std::atomic<bool>> cancel; };
    std::map<std::uint64_t, Worker> workers_; // every live worker, joined by its own finish or at teardown
    std::shared_ptr<std::atomic<bool>> cancel_;
    std::uint64_t generation_{};
    std::size_t done_{}, total_{};
    bool comparing_{};
    std::optional<BatchResult> batch_;
    std::optional<ComparisonResult> comparison_;
    std::vector<NodeReportNames> batchNames_;
    Marking batchMarking_, baseMarking_, alternativeMarking_;
};
}
