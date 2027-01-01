#include "counters_panel.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/right_of_way_commands.hpp"
#include "../project/evaluation.hpp"
#include <QAction>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>

// M3.2.6c: the Queue counters tab. The tool's Enter (pointer) and Add queue counter over the
// selected heads (keyboard) submit the same command inside context_.execute(), so each is one Undo step
// and invalidates the run. What a row replaces is read from the rule evaluation applies.
namespace multra {
namespace {
QString describe(const MeasurementLine& l) {
    if (!l.point) return QString::fromStdString(l.referenceId);
    return QString("%1/%2 @ %3 m").arg(QString::fromStdString(l.point->path.linkId), QString::fromStdString(l.point->path.laneId))
                                  .arg(l.point->station, 0, 'f', 1);
}
}
CountersPanel::CountersPanel(QWidget* parent, ObjectTabContext context) : ObjectTabPanel(parent, std::move(context)) {
    followCanvasClear(); // D522
    auto* body = this; auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(body); layout->addWidget(bar);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<AuthoredQueueCounter>& { return d.network.queueCounters; };
    layout->addWidget(objectTable("editorCounterTable", objectTableModel(ObjectTableSpec<AuthoredQueueCounter>{
        objects, [](const AuthoredQueueCounter& x) { return x.id; },
        {{"id", "editorColumnId", CellKind::id, [](const AuthoredQueueCounter& x) { return QString::fromStdString(x.id); }},
         {"name", "editorColumnName", CellKind::text, [](const AuthoredQueueCounter& x) { return QString::fromStdString(x.name); },
          fieldEdit<AuthoredQueueCounter>(objects, [](auto& d, AuthoredQueueCounter x) { putQueueCounter(d, std::move(x)); }, [](auto& x, const auto& v) { x.name = v.toStdString(); }), "editorEditCounter"},
         {"lines", "editorCounterLines", CellKind::number, [](const AuthoredQueueCounter& c) {
             QStringList lines; for (const auto& l : c.lines) lines << describe(l);
             return QString("%1: %2").arg(c.lines.size()).arg(lines.join(", ")); }},
         {"replaces", "editorCounterReplaces", CellKind::number, [this](const AuthoredQueueCounter& c) {
             const auto& n = context_.document().network; QStringList replaced;
             for (const auto& id : replacedApproaches(n, c)) {
                 const auto link = std::find_if(n.links.begin(), n.links.end(), [&](const auto& x) { return x.id == id; });
                 replaced << QString::fromStdString(link->name.empty() ? id : link->name);
             }
             return replaced.join(", "); }}}})));
    bar->addAction(action("editorAddCounter", [this] {
        std::vector<MeasurementLine> lines;
        const auto& heads = context_.document().network.signalHeads;
        for (const auto& id : context_.selection())
            if (std::any_of(heads.begin(), heads.end(), [&](const auto& h) { return h.id == id; })) lines.push_back({id, std::nullopt});
        add(std::move(lines));
    }));
    bar->addAction(editAction("editorEditCounter", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEach("editorDeleteCounter", [](auto& d, const auto& id) { deleteQueueCounter(d, id); }));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] { context_.selectionChanged(); });
}
void CountersPanel::translate() { objects_->translate(); }
void CountersPanel::refresh() {
    const auto& n = context_.document().network;
    refreshObjects();
    const auto& heads = n.signalHeads;
    const auto& sel = context_.selection();
    actions_.at("editorAddCounter")->setEnabled(std::any_of(sel.begin(), sel.end(), [&](const auto& id) {
        return std::any_of(heads.begin(), heads.end(), [&](const auto& h) { return h.id == id; }); }));
}
void CountersPanel::add(std::vector<MeasurementLine> lines) {
    if (lines.empty()) return;
    std::string id;
    if (!context_.execute("editorAddCounter", [&](auto& d) { id = putQueueCounter(d, {"", "", std::move(lines)}); })) return;
    context_.show(this);
    selectRow(id);
}
void CountersPanel::edit(const std::string& id) {
    const auto& counters = context_.document().network.queueCounters;
    const auto c = std::find_if(counters.begin(), counters.end(), [&](const auto& x) { return x.id == id; });
    if (c == counters.end()) return;
    QDialog dialog(this); dialog.setObjectName("editorCounterDialog"); dialog.setWindowTitle(text("editorEditCounter"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3,editorDesign::space3,editorDesign::space3,editorDesign::space3);
    form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);
    auto* name = new QLineEdit(QString::fromStdString(c->name), &dialog); name->setObjectName("editorCounterName");
    form->addRow(text("editorColumnName"), name);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    auto edited = *c; edited.name = name->text().toStdString();
    context_.execute("editorEditCounter", [&](auto& d) { putQueueCounter(d, edited); });
}
}
