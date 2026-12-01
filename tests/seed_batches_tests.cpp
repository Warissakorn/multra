#include "../src/shell/seed_batches.hpp"
#include "../src/project/batch_output.hpp"
#include "../src/project/json.hpp"
#include "../src/runner/batch.hpp"
#include "../src/runner/compare.hpp"
#include <nlohmann/json.hpp>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <mutex>
#include <stdexcept>
#include <thread>
using namespace multra;
// D717: the editor's batch and comparison jobs as their own module, tested without a window or Qt.
// `post` is a queue this thread drains, as the window's event loop would.
namespace {
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
struct Loop {
    std::mutex mutex; std::condition_variable ready; std::deque<std::function<void()>> queue;
    void post(std::function<void()> f) { { std::lock_guard lock(mutex); queue.push_back(std::move(f)); } ready.notify_one(); }
    // Runs posted functions until `done` holds; throws after 60 s.
    template<class F> void until(F done) {
        const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(60);
        while (!done()) {
            std::function<void()> f;
            {
                std::unique_lock lock(mutex);
                if (!ready.wait_until(lock, deadline, [&] { return !queue.empty(); })) throw std::runtime_error("Timed out waiting for the worker");
                f = std::move(queue.front()); queue.pop_front();
            }
            f();
        }
    }
    void drain() { std::deque<std::function<void()>> rest; { std::lock_guard lock(mutex); rest.swap(queue); } for (auto& f : rest) f(); }
};
template<class F> std::string thrown(F action) {
    try { action(); } catch (const std::exception& e) { return e.what(); }
    return {};
}
}
int main(int argc, char** argv) {
    try {
        require(argc >= 2, "Expected data directory");
        const std::filesystem::path data(argv[1]);
        std::ifstream file(data / "projects/four-leg-signalised.traffic.json"); Json j; file >> j;
        const auto document = parseDocument(j);
        const StudyAreaSources none;
        const std::vector<std::uint32_t> seeds{42, 43};

        Loop loop; std::size_t progress = 0, finished = 0; std::string error;
        SeedBatches batches([&](std::function<void()> f) { loop.post(std::move(f)); }, [&] { ++progress; },
                            [&](const std::string& e) { ++finished; error = e; });
        require(!batches.shown() && thrown([&] { (void)batches.csv(); }) == "EDIT_CSV_UNFINISHED", "An empty session exported");

        // A batch: running until its end, then the CLI's runs, aggregate and marked CSV.
        auto input = SeedBatches::compile(document, data, none);
        const auto scenario = input.snapshot.scenario; const auto spec = input.spec;
        batches.startBatch(std::move(input), seeds);
        require(batches.running() && batches.total() == 2 && !batches.comparing() && batches.generation() == 1, "Batch did not start");
        loop.until([&] { return finished == 1; });
        require(error.empty() && !batches.running() && progress == 2, "Batch did not report each seed and its end");
        const auto runs = runSeeds(scenario, spec, seeds);
        require(batches.batch() && batches.batch()->runs == runs && batches.batch()->report == aggregate(runs), "Batch differs from runSeeds");
        require(batches.csv() == markedCsv(batchCsv(aggregate(runs), runs), exportMarking(document, std::nullopt)), "Batch CSV is not the CLI's");

        // Cancel discards the result at once, and a cancelled job never reports.
        batches.cancel();
        require(!batches.shown() && !batches.batch(), "Cancel kept the batch");
        batches.startBatch(SeedBatches::compile(document, data, none), {42, 43, 44, 45});
        batches.cancel();
        const auto before = finished;
        batches.stopAll(); loop.drain();
        require(finished == before && !batches.batch() && !batches.running(), "A cancelled batch installed or reported");

        // A comparison of the project with itself: zero difference, each side named, its CSV.
        progress = 0;
        batches.startComparison(SeedBatches::compile(document, data, none), "base.json", SeedBatches::compile(document, data, none),
                                "alternative.json", seeds);
        require(batches.comparing() && batches.total() == 4, "Comparison did not start over both sides");
        loop.until([&] { return finished == before + 1; });
        const auto& c = batches.comparison();
        require(error.empty() && c && progress == 4 && !batches.batch(), "Comparison did not finish alone");
        require(c->base.name == "base.json" && c->alternative.name == "alternative.json" && c->base.runs == runs, "Comparison sides differ");
        require(c->comparison == compareBatches(aggregate(runs), aggregate(runs)), "Comparison is not compareBatches'");
        const auto marking = exportMarking(document, std::nullopt);
        require(batches.csv() == markedComparisonCsv(comparisonCsv(c->comparison, c->base, c->alternative), marking, marking),
                "Comparison CSV is not the CLI's");

        // A replaced job's late post is dropped: the newer job's result alone is shown.
        const auto generation = batches.generation();
        batches.startBatch(SeedBatches::compile(document, data, none), {42});
        batches.startBatch(SeedBatches::compile(document, data, none), seeds);
        require(batches.generation() == generation + 2 && !batches.comparison(), "Replacing did not move to a new job");
        loop.until([&] { return finished == before + 2; });
        require(batches.batch() && batches.batch()->runs == runs, "A replaced batch's result was shown");
        std::cout << "Seed batches: batch, cancel, comparison, replacement, CSVs passed\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
