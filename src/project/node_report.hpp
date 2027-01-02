#pragma once
// M5.1 R2 (docs/reference/NODE_REPORT.md §6, D901): one table per Node for a study report, from a batch.
// The CLI's --report and the editor's Copy report table use this alone, so both give the same bytes.
// Simulated delay, NOT HCM control delay, not validated (M6): the notes say so above every table.
#include "export_marking.hpp"
#include "../model/network/network.hpp"
#include "../runner/batch.hpp"

namespace multra {
// What the batch's rows do not hold: each turn's in-leg, and compass and movement names.
struct NodeReportNames {
    struct Leg { std::string name; int order{}; };  // "Northbound"; the Link's name without a compass layout
    struct Turn { std::size_t leg{}; std::string name; int order{}; }; // "Left"; "in → out" without one
    std::vector<Leg> legs; std::vector<Turn> turns; // as the batch Node's legs and turns
};
// One per Node nodeSpecs gives a spec, in the same order. `network` is the run's (RunSnapshot::network).
std::vector<NodeReportNames> nodeReportNames(const Network&);

struct NodeReport {
    struct Row { enum class Kind { approach, turn, node } kind{}; std::vector<std::string> cells; };
    struct Table { std::string title; std::vector<Row> rows; };
    std::vector<std::string> notes, columns; std::vector<Table> tables;
};
// Throws REPORT_NO_NODE when the batch has no Node with a turn.
NodeReport nodeReport(const std::vector<NodeReportNames>&, const BatchReport&, const std::vector<SeedRun>&,
                      const ExportMarking&, const std::optional<StudyAreaProvenance>&);
std::string nodeReportHtml(const NodeReport&); // a whole document, every name escaped
std::string nodeReportText(const NodeReport&); // the same cells, tab-separated
}
