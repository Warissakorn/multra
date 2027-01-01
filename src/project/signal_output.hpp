#pragma once
#include "json.hpp"
#include "../runner/batch.hpp"
#include <iosfwd>

namespace multra {
// M4.1 A4 (SIGNAL_ACTUATION §12): the phases of actuated controllers in a single run's and a batch's JSON and CSV.
// Each writes nothing without such a controller, so every other project keeps its bytes.
Json signalPhaseRowsJson(const std::vector<SignalPhaseRow>&);
void addSignalPhasesJson(Json&, const MovementReport&);
void writeSignalPhasesCsv(std::ostream&, const MovementReport&);
void addBatchSignalPhasesJson(Json&, const BatchReport&);
// The rows over seeds, then the same figures of each seed (`runs` in seed order).
void writeBatchSignalPhasesCsv(std::ostream&, const BatchReport&, const std::vector<SeedRun>& runs);
}
