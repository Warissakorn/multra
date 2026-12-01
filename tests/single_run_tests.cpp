#include "../src/shell/single_run.hpp"
#include "../src/project/study_area_run.hpp"
#include "../src/runner/batch.hpp"
#include "../src/project/evaluation.hpp"
#include "../src/project/json.hpp"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace multra;
// D716: the editor's single run as its own module, tested without a window. Its observation must
// be the batch runner's (runSeed, "observed exactly as a single run"), and its CSV the CLI's.
namespace {
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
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
        // A refusing check stops before any run is seeded, and its error reaches the caller.
        require(thrown([&] { SingleRun::start(document, data, none, 42, [](const RunSnapshot&) { throw std::invalid_argument("refused"); }); })
                == "refused", "A refusing check did not stop the run");

        auto run = SingleRun::start(document, data, none, 42);
        require(run.state().tick == 0 && !run.finished() && run.totalTicks() > 100, "A new run is not at tick 0 of a real scenario");
        require(thrown([&] { (void)run.csv(); }) == "EDIT_CSV_UNFINISHED", "An unfinished run exported");
        // advance stops at its target, and at the first `more` that says no.
        require(run.advance(10) == 10 && run.state().tick == 10, "advance passed its target");
        int allowed = 3;
        require(run.advance(run.totalTicks(), [&] { return allowed-- > 0; }) == 3 && run.state().tick == 13, "advance ignored `more`");
        run.step();
        require(run.state().tick == 14, "step did not advance one tick");
        // To the end: capped there, and step is a no-op after it.
        run.advance(run.totalTicks() + 1000);
        require(run.finished() && run.state().tick == run.totalTicks(), "advance went past the end");
        run.step();
        require(run.state().tick == run.totalTicks(), "step moved a finished run");

        // The same seed through the batch runner gives the same report, bit for bit: one observer.
        const auto evaluation = evaluationSpec(document, run.snapshot(), data);
        const auto seed = runSeed(run.snapshot().scenario, evaluation, 42);
        require(seed.report.completed > 0, "Fixture completed no trips");
        require(run.report() == seed.report, "The single run's report differs from runSeed's");
        require(run.summary().completed == seed.report.completed, "Summary does not count the completed trips");
        // The CLI's movement CSV, with the run's export marking.
        const auto csv = run.csv();
        require(csv == markedCsv(movementCsv(seed.report), exportMarking(document, std::nullopt)), "CSV is not the marked movement CSV");
        // A signalised fixture gives discharge rows, each counting its greens.
        const auto discharge = run.discharge();
        require(discharge && !discharge->empty() && run.dischargeError().empty(), "Signalised run has no discharge rows");
        for (const auto& row : *discharge) require(row.greens > 0 && row.estimates <= row.greens, "Discharge row counts are inconsistent");
        std::cout << "Single run: start, check, advance, step, report, CSV and discharge passed\n";
        return 0;
    } catch (const std::exception& e) { std::cerr << e.what() << '\n'; return 1; }
}
