#include "decisions_panel.hpp"
#include "table_layout.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../project/counted_volumes.hpp"
#include <QAction>
#include <QHeaderView>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>

// D698: the Routing decisions tab, moved off EditorWindow (editor_demand.cpp; the dialog was
// editor_decision.cpp) behind ObjectTabContext. Its behaviour is unchanged.
namespace multra {
DecisionsPanel::DecisionsPanel(QWidget* parent, ObjectTabContext context, std::function<void(const std::vector<std::string>&)> remove)
    : ObjectTabPanel(parent, std::move(context)), remove_(std::move(remove)) {
    followCanvasClear(); // as before: a cleared canvas selection clears the decision row
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(this); layout->addWidget(bar);
    layout->addWidget(rowTable("editorDecisionTable", 3));
    bar->addAction(action("editorAddDecision", [this] { edit({}); }));
    bar->addAction(editAction("editorEditDecision", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteAction("editorDeleteDecision", [this](const auto& ids) { remove_(ids); }));
}
void DecisionsPanel::translate() {
    tab_.table->setHorizontalHeaderLabels({text("editorColumnId"), text("editorDecisionName"), text("editorDecisionRoutes")});
}
void DecisionsPanel::refresh() {
    const QSignalBlocker block(tab_.table);
    const auto keep = selectedIds();
    tab_.table->setRowCount(0);
    if (const auto& definition = context_.document().definition) {
        const auto& def = *definition;
        for (const auto& x : def.routingDecisions) {
            QStringList flows;
            for (const auto& r : x.routes)
                flows << QString::fromStdString(r.destinationLinkId.empty() ? r.routeId : "→ " + r.destinationLinkId)
                         + " × " + QString::number(r.relativeFlow);
            // A placed decision (M2.1.1) says where it sits.
            if (!x.linkId.empty()) flows.prepend(text("editorDecisionAtLink").arg(QString::fromStdString(x.linkId)));
            if (!x.intervals.empty()) flows << text("editorDecisionIntervalCount").arg(static_cast<int>(x.intervals.size())); // M2.1.2
            // D142: these counts are also the volume of every input that takes it from them.
            const auto feeds = std::count_if(def.inputs.begin(), def.inputs.end(), [&](const auto& i) {
                const auto* counted = i.volumeFromCounts ? countedDecision(def, i) : nullptr; return counted && counted->id == x.id; });
            if (feeds > 0) flows << text("editorDecisionFeedsVolume").arg(static_cast<int>(feeds));
            const QStringList values{QString::fromStdString(x.id), QString::fromStdString(x.name), flows.join(", ")};
            const int n = tab_.table->rowCount(); tab_.table->insertRow(n);
            for (int c = 0; c < values.size(); ++c) {
                auto* cell = new QTableWidgetItem(values[c]); cell->setData(Qt::UserRole, QString::fromStdString(x.id));
                if (c == 0 || c == 2) editorDesign::setNumericText(cell, c == 2);
                tab_.table->setItem(n, c, cell);
            }
        }
    }
    selectRowIds(tab_.table, keep);
    fitTableColumns(tab_.table);
    updateRowActions();
}
}
