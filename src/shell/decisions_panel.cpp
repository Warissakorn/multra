#include "decisions_panel.hpp"
#include "../commands/demand_commands.hpp"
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
DecisionsPanel::DecisionsPanel(QWidget* parent, ObjectTabContext context) : ObjectTabPanel(parent, std::move(context)) {
    followCanvasClear(); // as before: a cleared canvas selection clears the decision row
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(this); layout->addWidget(bar);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<RoutingDecision>& {
        static const std::vector<RoutingDecision> none; return d.definition ? d.definition->routingDecisions : none; };
    ObjectTableModel model{
        {{"id", "editorColumnId", CellKind::id, {}, {}},
         {"name", "editorDecisionName", CellKind::text, fieldEdit<RoutingDecision>(objects, [](auto& d, RoutingDecision x) { putRoutingDecision(d, std::move(x)); }, [](auto& x, const auto& v) { x.name = v.toStdString(); }), "editorEditDecision"},
         {"routes", "editorDecisionRoutes", CellKind::number, {}, {}}},
        [objects](const ProjectDocument& d) { return objects(d).size(); }, [this](const ProjectDocument&) { return tableRows(); }};
    layout->addWidget(objectTable("editorDecisionTable", std::move(model)));
    bar->addAction(action("editorAddDecision", [this] { edit({}); }));
    bar->addAction(editAction("editorEditDecision", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEachAsked("editorDeleteDecision", deleteRoutingDecision));
}
void DecisionsPanel::translate() {
    objects_->translate();
}
std::vector<TableRow> DecisionsPanel::tableRows() const {
    std::vector<TableRow> shown;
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
            shown.push_back({x.id, {QString::fromStdString(x.id), QString::fromStdString(x.name), flows.join(", ")}});
        }
    }
    return shown;
}
void DecisionsPanel::refresh() {
    refreshObjects();
}
}
