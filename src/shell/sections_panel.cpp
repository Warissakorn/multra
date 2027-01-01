#include "sections_panel.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/right_of_way_commands.hpp"
#include <QAction>
#include <QComboBox>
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

// M5.4b (D133): the Travel-time sections tab. The Section tool's second Ctrl+right-click commits
// through context_.execute(), so a placed section is one Undo step and invalidates the run, as rename and
// delete are. M5.5 (D134): the dialog also sets the control type LOS reads, in the same step.
namespace multra {
namespace {
QString describe(const Network& n, const SectionLine& l) {
    const auto link = std::find_if(n.links.begin(), n.links.end(), [&](const auto& x) { return x.id == l.linkId; });
    const auto name = link == n.links.end() || link->name.empty() ? l.linkId : link->name;
    return QString("%1 @ %2 m").arg(QString::fromStdString(name)).arg(l.station, 0, 'f', 1);
}
}
SectionsPanel::SectionsPanel(QWidget* parent, ObjectTabContext context) : ObjectTabPanel(parent, std::move(context)) {
    followCanvasClear(); // D522
    auto* body = this; auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(body); layout->addWidget(bar);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<TravelTimeSection>& { return d.network.travelTimeSections; };
    layout->addWidget(objectTable("editorSectionTable", objectTableModel(ObjectTableSpec<TravelTimeSection>{
        objects, [](const TravelTimeSection& x) { return x.id; },
        {{"id", "editorColumnId", CellKind::id, [](const TravelTimeSection& x) { return QString::fromStdString(x.id); }},
         {"name", "editorColumnName", CellKind::text, [](const TravelTimeSection& x) { return QString::fromStdString(x.name); },
          fieldEdit<TravelTimeSection>(objects, [](auto& d, TravelTimeSection x) { putTravelTimeSection(d, std::move(x)); }, [](auto& x, const auto& v) { x.name = v.toStdString(); }), "editorEditSection"},
         {"control", "editorSectionControl", CellKind::text, [this](const TravelTimeSection& s) {
             return !s.controlType ? text("editorSectionControlNone")
                 : text(*s.controlType == SectionControl::signalised ? "editorSectionSignalised" : "editorSectionUnsignalised"); }},
         {"start", "editorSectionStart", CellKind::number, [this](const TravelTimeSection& s) { return describe(context_.document().network, s.start); }},
         {"end", "editorSectionEnd", CellKind::number, [this](const TravelTimeSection& s) { return describe(context_.document().network, s.end); }}}})));
    bar->addAction(editAction("editorEditSection", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEach("editorDeleteSection", [](auto& d, const auto& id) { deleteTravelTimeSection(d, id); }));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] { context_.selectionChanged(); });
}
void SectionsPanel::translate() { objects_->translate(); }
void SectionsPanel::refresh() { refreshObjects(); }
void SectionsPanel::edit(const std::string& id) {
    const auto& sections = context_.document().network.travelTimeSections;
    const auto s = std::find_if(sections.begin(), sections.end(), [&](const auto& x) { return x.id == id; });
    if (s == sections.end()) return;
    QDialog dialog(this); dialog.setObjectName("editorSectionDialog"); dialog.setWindowTitle(text("editorEditSection"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3, editorDesign::space3, editorDesign::space3, editorDesign::space3);
    form->setHorizontalSpacing(editorDesign::space2); form->setVerticalSpacing(editorDesign::space1);
    auto* name = new QLineEdit(QString::fromStdString(s->name), &dialog); name->setObjectName("editorSectionName");
    form->addRow(text("editorColumnName"), name);
    auto* control = new QComboBox(&dialog); control->setObjectName("editorSectionControl");
    control->addItem(text("editorSectionControlNone"), -1);
    control->addItem(text("editorSectionSignalised"), static_cast<int>(SectionControl::signalised));
    control->addItem(text("editorSectionUnsignalised"), static_cast<int>(SectionControl::unsignalised));
    control->setCurrentIndex(control->findData(s->controlType ? static_cast<int>(*s->controlType) : -1));
    form->addRow(text("editorSectionControl"), control);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    auto edited = *s; edited.name = name->text().toStdString();
    const int chosen = control->currentData().toInt();
    edited.controlType = chosen < 0 ? std::nullopt : std::optional(static_cast<SectionControl>(chosen));
    context_.execute("editorEditSection", [&](auto& d) { putTravelTimeSection(d, edited); });
}
void SectionsPanel::commitTool(SectionLine start, SectionLine end) {
    std::string id;
    if (!context_.execute("editorSectionTool", [&](auto& d) { id = putTravelTimeSection(d, {"", "", start, end}); })) return;
    context_.show(this);
    selectRow(id);
}
}
