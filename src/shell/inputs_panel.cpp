#include "inputs_panel.hpp"
#include "../commands/demand_commands.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/network/network.hpp"
#include <QAction>
#include <QHeaderView>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <vector>

// D697: the Inputs tab, moved off EditorWindow (editor_demand.cpp; the dialog was editor_input.cpp) behind
// ObjectTabContext and InputsPanelHooks. Its behaviour is unchanged.
namespace multra {
InputsPanel::InputsPanel(QWidget* parent, ObjectTabContext context, InputsPanelHooks hooks)
    : ObjectTabPanel(parent, std::move(context)), hooks_(std::move(hooks)) {
    followCanvasClear(); // as before: a cleared canvas selection clears the input row
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    bar_ = new QToolBar(this); layout->addWidget(bar_);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<VehicleInput>& {
        static const std::vector<VehicleInput> none; return d.definition ? d.definition->inputs : none; };
    ObjectTableModel model{
        {{"id", "editorColumnId", CellKind::id, {}, {}},
         {"route", "editorInputRoute", CellKind::text, {}, {}},
         {"volume", "editorInputVolume", CellKind::number, {}, {}}},
        [objects](const ProjectDocument& d) { return objects(d).size(); }, [this](const ProjectDocument&) { return tableRows(); }};
    layout->addWidget(objectTable("editorInputTable", std::move(model)));
    bar_->addAction(action("editorAddInput", [this] { edit({}); }));
    bar_->addAction(editAction("editorEditInput", [this](const auto& id) { edit(id); }));
    bar_->addAction(deleteEachAsked("editorDeleteInput", deleteInput));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] { hooks_.rowChanged(!selectedIds().empty()); });
}
void InputsPanel::translate() {
    objects_->translate();
}
std::vector<TableRow> InputsPanel::tableRows() const {
    std::vector<TableRow> shown;
    const auto& document = context_.document();
    const auto& network = document.network;
    if (document.definition) {
        const auto& def = *document.definition;
        const ConnectorPathTable drawn(network); // one drawing for every row
        for (const auto& i : def.inputs) {
            // The authored number is the Link total. What the run receives is that total divided
            // across the Link's lanes (M3.2.8b: a lane that cannot reach the end changes lanes), so
            // the row says both -- an author reading only the total would not know what each gets.
            // The split is laneSplit's, the compiler's own rule, so weights show as they are set.
            std::vector<std::size_t> chainLanes; std::size_t shareCount = 0;
            for (const auto& r : def.routes) if (r.id == i.routeId) {
                for (const auto& c : routeLaneFamily(network, drawn, r.segmentIds)) if (!c.joined) chainLanes.push_back(c.lane); // D459
                shareCount = routeLaneShareCount(network, drawn, r.segmentIds);
            }
            // M2.1.1: a routeless input names its Link, and splits across that Link's lanes.
            auto target = QString::fromStdString(i.routeId.empty() ? i.routingDecisionId : i.routeId);
            if (!i.linkId.empty()) {
                target = text("editorInputLinkItem").arg(QString::fromStdString(i.linkId));
                chainLanes.clear();
                for (const auto& l : network.links) if (l.id == i.linkId)
                    for (std::size_t k = 0; k < l.lanes.size(); ++k) chainLanes.push_back(k);
                shareCount = chainLanes.size();
                // A decision placed on this Link chooses the lanes by destination, so no split to show.
                for (const auto& x : def.routingDecisions) if (x.linkId == i.linkId) chainLanes.clear();
            }
            auto volume = QString::number(i.vehiclesPerHour);
            // B-7 (D234): an owned type's kerbLanes limit, as the compiler applies it.
            const auto split = laneSplit(chainLanes, shareCount, i.laneShares, entryKerbLanes(network, def, i));
            const auto lanes = split.fraction.size();
            if (lanes > 1 && !split.weighted) volume += " = " + QString::number(lanes) + QString::fromUtf8(" × ") +
                editorDesign::formatValue(i.vehiclesPerHour / static_cast<double>(lanes), 1);
            else if (lanes > 1) {
                QStringList perLane;
                for (const double f : split.fraction) perLane << editorDesign::formatValue(i.vehiclesPerHour * f, 1);
                volume += " = " + perLane.join(" + ");
            }
            // With counted intervals (M2.2) the figure is their mean over the span; say so.
            auto period = " [" + QString::number(i.startTime) + ", " + QString::number(i.endTime) + "]";
            if (!i.intervals.empty()) period += " · " + text("editorInputIntervalCount").arg(static_cast<int>(i.intervals.size()));
            if (i.volumeFromCounts) period += " · " + text("editorInputFromCountsTag"); // D142
            shown.push_back({i.id, {QString::fromStdString(i.id), target, volume + period}});
        }
    }
    return shown;
}
void InputsPanel::refresh() {
    refreshObjects();
}
}
