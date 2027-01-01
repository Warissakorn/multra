#pragma once
#include "document.hpp"
#include "input_manifest.hpp"
#include "../model/demand/node_analysis_compile.hpp"
#include "../analysis/actuated.hpp"
#include "../analysis/critical.hpp"
#include "../analysis/queue.hpp"
#include "node_analysis_permitted.hpp"
#include <array>
#include <filesystem>
#include <nlohmann/json.hpp>

namespace multra {
// M13 A1 (NODE_ANALYSIS §3-§5, D371): HCM 7 Ch. 19 on every Node that carries `analysis`. Analytical,
// not simulated, not validated. Shared by the CLI and editor through node_analysis_report.
// The LOS pack: data/los/hcm7-signalised.json, HCM 7 Exhibit 19-8 (PDF p. 1422) — five increasing
// upper bounds of A-E in s/veh, F above or when a lane group's X > 1. EDIT_CATALOG_READ otherwise.
// data/los/hcm.json (6th edition, Micro) is a different pack and stays untouched (D371, 7a).
struct SignalisedLosPack { std::string id; std::array<double, 5> bounds{}; };
SignalisedLosPack loadSignalisedLosPack(const std::filesystem::path& dataDirectory, InputManifest* = nullptr);
struct AnalysedLaneGroup {
    AnalysisLaneGroup group;
    // v in veh/h (hourly volume / PHF; on a coupled approach, from approachLaneFlows), its far- and
    // kerb-turn parts, and its flow-weighted %HV.
    double flowRate{}, farTurns{}, kerbTurns{}, heavyPercent{};
    std::optional<std::string> issue; // signalisedRangeIssue; then there is no result
    std::optional<SignalisedResult> result;
    std::optional<char> los;
    // Back of queue (Ch. 31 §4) with its storage ratios, when the approach states a speed limit.
    std::optional<BackOfQueue> queue;
    std::optional<double> storageRatio, storageRatio95;
    // A3: a permitted or protected-permitted far-turn lane group's terms (NODE_ANALYSIS_A3); its result
    // above is the same one. g_s, the queue service time from the start of its effective green (s), feeds
    // the opposing queue G_q2 of the far turns it opposes.
    std::optional<PermittedLaneGroupResult> permitted;
    std::optional<double> serviceTime;
    std::optional<double> delayFactor; // A8: k of an actuated phase (Eqs. 19-22 to 19-25)
};
struct AnalysedApproach { std::string inLink, name; double flow{}; std::optional<double> delay; std::optional<char> los; };
// A8 (NODE_ANALYSIS_A8): the average plan of the actuated controller, its phases' numbers and names in the plan's order.
struct AnalysedAverage { std::string controllerId; AveragePlan plan; std::vector<int> numbers; std::vector<std::string> names; };
struct AnalysedNode {
    std::string id, name;
    double peakHourFactor{}, analysisPeriod{}, baseSaturationFlow{}; std::string baseSaturationSource;
    std::vector<std::string> defaults; // the Exhibit 19-11 defaults this Node used
    std::vector<std::string> turnNames; // the membership's turn names, which lane groups index
    std::vector<AnalysedLaneGroup> groups;
    std::vector<AnalysedApproach> approaches;
    double flow{}; std::optional<double> delay; std::optional<char> los;
    // Critical v/c (Eqs. 19-30, 19-31 over a non-overlapping chain, §11); none, with NODE_ANALYSIS_PARTIAL,
    // unless every turn of the Node is in a lane group with a result. Its chain indexes `groups`.
    std::optional<CriticalResult> critical;
    // The compile's, then NODE_ANALYSIS_NO_VOLUME per turn without a row (a coupled approach then has no
    // lane group) and NODE_ANALYSIS_NO_CONVERGENCE per approach whose lane flows did not converge. When the
    // Node has turns (D383): NODE_ANALYSIS_STALE_TURN at .analysis.turns[k] naming no turn of it, and
    // NODE_ANALYSIS_STALE_APPROACH at .analysis.approaches[k] naming no in-leg.
    std::vector<ValidationIssue> advisories;
    std::optional<NodeAnalysisModelSource> modelSource;
    std::optional<AnalysedAverage> average;
};
struct NodeAnalysisRun {
    std::uint64_t revision{};
    std::string losPack;
    std::vector<AnalysedNode> nodes;
    Json inputManifest; // the files read; null without a manifest
};
NodeAnalysisRun runNodeAnalysis(const ProjectDocument&, const std::filesystem::path& dataDirectory, InputManifest* = nullptr);
Json nodeAnalysisJson(const NodeAnalysisRun&);
std::string nodeAnalysisCsv(const NodeAnalysisRun&);
}
