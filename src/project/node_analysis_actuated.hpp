#pragma once
#include "node_analysis_run.hpp"
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

// M13 A8.2 (docs/reference/NODE_ANALYSIS_A8.md, D873): a Node under one actuated controller, analysed on the average
// plan of HCM 7 Ch. 31 §2 (analysis/actuated.hpp). Analytical, not simulated, not validated.
namespace multra {
// What an analysis reads instead of the document's own signals. `phases` is empty for a fixed plan.
struct NodeSignals {
    std::vector<SignalController> controllers;
    std::vector<SignalProgram> programs;
    // held: on maximum recall. A head with a second phase (PERMITTED_TURNS) has an entry of its own: the turn's phase, and
    // when both show in the plan the displayed greens of the two.
    struct Pair { double ownStart{}, ownGreen{}, secondStart{}, secondGreen{}; };
    struct Phase { double passage{}, maxGreen{}; bool held{}; std::optional<Pair> pair; };
    std::map<std::string, Phase> phases; // by program id
    std::set<std::string> uncalled;      // phases no demand ever calls: without a green
};
// The Node as NODE_ANALYSIS §3-§5, §11 and NODE_ANALYSIS_A3 analyse it, under these signals.
AnalysedNode analyseNode(const ProjectDocument&, std::size_t node, const NodeSignals&, const SignalisedLosPack&);
// `fixed`: its analysis under the document's signals, whose actuated turns are refused. Either the whole Node on the average
// plan, or no lane group at all and the codes of §5: the phases share one cycle, so one missing would make the others wrong.
AnalysedNode analyseActuatedNode(const ProjectDocument&, std::size_t node, AnalysedNode fixed, const SignalisedLosPack&);
}
