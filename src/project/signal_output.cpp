#include "signal_output.hpp"
#include "batch_output.hpp"
#include "csv_format.hpp"
#include <nlohmann/json.hpp>
#include <ostream>

namespace multra {
namespace {
Json value(const std::optional<double>& v) { return v ? Json(*v) : Json(nullptr); }
std::optional<double> percent(const std::optional<double>& share) { return share ? std::optional(100 * *share) : std::nullopt; }
constexpr const char* columns = "controller,phase,greens,greenMean_s,greenMin_s,greenMax_s,gapOuts,maxOuts,skipped,green_percent\n";
void writeRow(std::ostream& out, const SignalPhaseRow& p) {
    out << csvQuoted(p.controller) << ',' << csvQuoted(p.phase) << ',' << p.greens << ',' << csvNumber(p.greenMean) << ','
        << csvNumber(p.greenMin) << ',' << csvNumber(p.greenMax) << ',' << p.gapOuts << ',' << p.maxOuts << ',' << p.skipped << ','
        << csvNumber(percent(p.greenShare)) << '\n';
}
}
Json signalPhaseRowsJson(const std::vector<SignalPhaseRow>& phases) {
    Json rows = Json::array();
    for (const auto& p : phases)
        rows.push_back({{"controller", p.controller}, {"phase", p.phase}, {"greens", p.greens}, {"greenMean", value(p.greenMean)},
                        {"greenMin", value(p.greenMin)}, {"greenMax", value(p.greenMax)}, {"gapOuts", p.gapOuts},
                        {"maxOuts", p.maxOuts}, {"skipped", p.skipped}, {"greenShare", value(p.greenShare)}});
    return rows;
}
void addSignalPhasesJson(Json& j, const MovementReport& r) {
    if (r.signalPhases.empty()) return;
    j["signalPhases"] = {{"validated", false},
                         {"measure", "simulated greens of actuated phases that ended in the evaluation period, and the share of it each was green; one run"},
                         {"rows", signalPhaseRowsJson(r.signalPhases)}};
}
void writeSignalPhasesCsv(std::ostream& out, const MovementReport& r) {
    if (r.signalPhases.empty()) return;
    out << '\n' << columns;
    for (const auto& p : r.signalPhases) writeRow(out, p);
}
void addBatchSignalPhasesJson(Json& j, const BatchReport& r) {
    if (r.signalPhases.empty()) return;
    Json rows = Json::array();
    for (const auto& p : r.signalPhases)
        rows.push_back({{"controller", p.controller}, {"phase", p.phase}, {"greens", estimateJson(p.greens)},
                        {"greenMean", estimateJson(p.greenMean)}, {"greenMin", estimateJson(p.greenMin)}, {"greenMax", estimateJson(p.greenMax)},
                        {"gapOuts", estimateJson(p.gapOuts)}, {"maxOuts", estimateJson(p.maxOuts)}, {"skipped", estimateJson(p.skipped)},
                        {"greenShare", estimateJson(p.greenShare)}});
    j["signalPhases"] = {{"validated", false},
                         {"measure", "simulated greens of actuated phases; mean over seeds of each seed's figure, 95% CI of the mean"},
                         {"rows", rows}};
}
void writeBatchSignalPhasesCsv(std::ostream& out, const BatchReport& r, const std::vector<SeedRun>& runs) {
    if (r.signalPhases.empty()) return;
    out << "\ncontroller,phase,n,greenMean_s,ci95_s,sd_s,greenMin_mean_s,greenMax_mean_s,greens_mean,gapOuts_mean,maxOuts_mean,skipped_mean,"
           "green_percent_mean\n";
    for (const auto& p : r.signalPhases)
        out << csvQuoted(p.controller) << ',' << csvQuoted(p.phase) << ',' << p.greenMean.n << ',' << csvNumber(p.greenMean.mean) << ','
            << csvNumber(p.greenMean.halfWidth95) << ',' << csvNumber(p.greenMean.sd) << ',' << csvNumber(p.greenMin.mean) << ','
            << csvNumber(p.greenMax.mean) << ',' << csvNumber(p.greens.mean) << ',' << csvNumber(p.gapOuts.mean) << ','
            << csvNumber(p.maxOuts.mean) << ',' << csvNumber(p.skipped.mean) << ',' << csvNumber(percent(p.greenShare.mean)) << '\n';
    out << "\nseed," << columns;
    for (const auto& run : runs) for (const auto& p : run.report.signalPhases) { out << run.seed << ','; writeRow(out, p); }
}
}
