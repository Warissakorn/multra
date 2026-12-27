#include "routes_panel.hpp"
#include "editor_interaction.hpp"
#include "../commands/demand_commands.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/network/diagnostics.hpp"
#include "../model/network/network.hpp"
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QHeaderView>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>

// D696: the Routes tab, moved off EditorWindow (editor_demand.cpp) behind ObjectTabContext and
// RoutesPanelHooks. Its behaviour is unchanged.
namespace multra {
RoutesPanel::RoutesPanel(QWidget* parent, ObjectTabContext context, RoutesPanelHooks hooks)
    : ObjectTabPanel(parent, std::move(context)), hooks_(std::move(hooks)) {
    followCanvasClear(); // as before: a cleared canvas selection clears the route row
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(this); layout->addWidget(bar);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<Route>& {
        static const std::vector<Route> none; return d.definition ? d.definition->routes : none; };
    ObjectTableModel model{
        {{"id", "editorColumnId", CellKind::id, {}, {}},
         {"segments", "editorRouteSegments", CellKind::text, {}, {}},
         {"length", "editorColumnLength", CellKind::number, {}, {}}},
        [objects](const ProjectDocument& d) { return objects(d).size(); }, [this](const ProjectDocument&) { return tableRows(); }};
    layout->addWidget(objectTable("editorRouteTable", std::move(model)));
    bar->addAction(action("editorAddRoute", [this] { edit({}); }));
    bar->addAction(editAction("editorEditRoute", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEachAsked("editorDeleteRoute", deleteRoute));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] {
        const auto ids = selectedIds();
        std::vector<std::string> canvas;
        const auto& document = context_.document();
        if (document.definition)
            for (const auto& r : document.definition->routes) if (std::find(ids.begin(), ids.end(), r.id) != ids.end())
                for (const auto& s : r.segmentIds) { auto found = selectableFor(document.network, s); if (!found.empty()) canvas.push_back(found); }
        hooks_.rowChanged(canvas, !ids.empty());
    });
}
void RoutesPanel::translate() {
    objects_->translate();
}
std::vector<TableRow> RoutesPanel::tableRows() const {
    std::vector<TableRow> shown;
    const auto& document = context_.document();
    if (document.definition) {
        CompiledRouteOrigins origins;
        const auto scenario = buildScenario(document.network, *document.definition, &origins);
        for (const auto& r : document.definition->routes) {
            QStringList ids;
            for (const auto& id : r.segmentIds) ids << QString::fromStdString(id);
            // D863: where the route leads first, by the roads' names; then the ids.
            const auto named = [&](const std::string& id) { for (const auto& l : document.network.links) if (l.id == id) return QString::fromStdString(l.name); return QString(); };
            const auto from = r.segmentIds.empty() ? QString() : named(r.segmentIds.front()), to = r.segmentIds.empty() ? QString() : named(r.segmentIds.back());
            const auto path = ids.join(" → "), shownPath = from.isEmpty() || to.isEmpty() ? path : from + " → " + to + "  (" + path + ")";
            // The author sees the ids they stored; the length comes from the COMPILED route, which is
            // the expanded chain of sections. Summing the authored ids instead would charge a route
            // that turns off part way along a lane for the whole lane. One full lane chain's
            // distance, never a stub's (authoredRouteLength).
            shown.push_back({r.id, {QString::fromStdString(r.id), shownPath,
                                     editorDesign::formatValue(authoredRouteLength(scenario, origins, r.id), 2)}});
        }
    }
    return shown;
}
void RoutesPanel::refresh() {
    refreshObjects();
}
void RoutesPanel::edit(const std::string& id) {
    Route value{id, {}};
    if (context_.document().definition) for (const auto& r : context_.document().definition->routes) if (r.id == id) value = r;
    QDialog dialog(this); dialog.setObjectName("editorRouteDialog"); dialog.setWindowTitle(text("editorEditRoute"));
    auto* layout = new QVBoxLayout(&dialog);
    layout->setContentsMargins(editorDesign::space3, editorDesign::space3, editorDesign::space3, editorDesign::space3);
    layout->setSpacing(editorDesign::space2);
    auto* help = new ReflowLabel(text("editorRouteHelp"), &dialog); help->setWordWrap(true); layout->addWidget(help);
    auto* list = new QListWidget(&dialog); list->setObjectName("editorRoutePath"); layout->addWidget(list);
    auto* next = new QComboBox(&dialog); next->setObjectName("editorRouteNext"); layout->addWidget(next);
    auto* add = new QPushButton(text("editorAppendSegment"), &dialog); add->setObjectName("editorAppendSegment"); layout->addWidget(add);
    auto* back = new QPushButton(text("editorRemoveLast"), &dialog); back->setObjectName("editorRemoveLast"); layout->addWidget(back);
    const auto refill = [&] {
        list->clear(); next->clear();
        for (const auto& s : value.segmentIds) list->addItem(QString::fromStdString(s));
        // Links and Connectors, never a lane and never a derived section id: a route is stored in the
        // project file and belongs to the carriageway, so narrowing a Connector must not be able to
        // invalidate it. The rule lives in the model, where the canvas reads the same one.
        for (const auto& s : routeContinuations(context_.document().network, value.segmentIds))
            next->addItem(QString::fromStdString(s), QString::fromStdString(s));
        add->setEnabled(next->count() > 0); back->setEnabled(!value.segmentIds.empty());
    };
    connect(add, &QPushButton::clicked, &dialog, [&] { value.segmentIds.push_back(next->currentData().toString().toStdString()); refill(); });
    connect(back, &QPushButton::clicked, &dialog, [&] { if (!value.segmentIds.empty()) value.segmentIds.pop_back(); refill(); });
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog); layout->addWidget(buttons);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    refill(); dialog.resize(500, 430); if (dialog.exec() != QDialog::Accepted) return;
    std::string created;
    if (context_.execute("editorEditRoute", [&](auto& d) { created = putRoute(d, value); })) { context_.show(this); selectRow(created); }
}
}
