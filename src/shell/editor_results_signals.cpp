#include "editor_window.hpp"
#include "editor_batch_cells.hpp"
#include "editor_batch_state.hpp"
#include <QLabel>
#include <QTableWidget>

// M4.1 A4 (docs/reference/SIGNAL_ACTUATION.md §12.3): Results -> Signal phases, the rows of the single run, or of
// the batch, in the CSV block's order. A comparison has none.
namespace multra {
void EditorWindow::refreshSignalPhases() {
    auto* t = signalPhaseTable_;
    if (!t || !t->isVisible()) return;
    const auto say = [&](const char* key) { t->setRowCount(0); signalPhaseNote_->setText(text("editorSignalPhasesNote") + " " + text(key)); };
    const auto& batch = batches_->batch();
    if (batchRunning()) return say("editorNodeResultsRunning");
    if (batches_->comparison()) return say("editorSignalPhasesNotCompared");
    const auto percent = [](const std::optional<double>& share) { return share ? std::optional(100 * *share) : std::nullopt; };
    const auto put = [&](int row, std::initializer_list<QTableWidgetItem*> cells) { int c = 0; for (auto* cell : cells) t->setItem(row, c++, cell); };
    const auto name = [](const std::string& s) { return batchCells::cell(QString::fromStdString(s), false); };
    if (batch) {
        t->setHorizontalHeaderLabels({text("editorProgramTable"), text("editorActuatedPhase"), text("editorResultsN"), text("editorGreenMean"),
            text("editorGreenCi"), text("editorGreenCount"), text("editorGapOuts"), text("editorMaxOuts"), text("editorSkipped"), text("editorGreenShare")});
        const auto& rows = batch->report.signalPhases;
        t->setRowCount(static_cast<int>(rows.size()));
        using batchCells::number;
        for (int r = 0; r < t->rowCount(); ++r) {
            const auto& p = rows[static_cast<std::size_t>(r)];
            put(r, {name(p.controller), name(p.phase), batchCells::count(p.greenMean.n), number(p.greenMean.mean), number(p.greenMean.halfWidth95),
                    number(p.greens.mean), number(p.gapOuts.mean), number(p.maxOuts.mean), number(p.skipped.mean), number(percent(p.greenShare.mean))});
        }
        signalPhaseNote_->setText(text("editorSignalPhasesNote") + " " + text("editorNodeResultsBatch").arg(batch->runs.size()));
        return;
    }
    const auto report = runReport();
    if (!report) return say("editorResultsEmpty");
    if (report->signalPhases.empty()) return say("editorSignalPhasesNone");
    t->setHorizontalHeaderLabels({text("editorProgramTable"), text("editorActuatedPhase"), text("editorGreenCount"), text("editorGreenMean"),
        text("editorGreenMin"), text("editorGreenMax"), text("editorGapOuts"), text("editorMaxOuts"), text("editorSkipped"), text("editorGreenShare")});
    t->setRowCount(static_cast<int>(report->signalPhases.size()));
    using batchCells::count; using batchCells::number;
    for (int r = 0; r < t->rowCount(); ++r) {
        const auto& p = report->signalPhases[static_cast<std::size_t>(r)];
        put(r, {name(p.controller), name(p.phase), count(p.greens), number(p.greenMean), number(p.greenMin), number(p.greenMax),
                count(p.gapOuts), count(p.maxOuts), count(p.skipped), number(percent(p.greenShare))});
    }
    signalPhaseNote_->setText((runFinished() ? QString() : text("editorResultsPartial").arg(report->time, 0, 'f', 1) + " ") + text("editorSignalPhasesNote"));
}
}
