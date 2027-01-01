#include "field_memory.hpp"
#include "form_values.hpp"
#include "speed_areas_panel.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/demand_commands.hpp"
#include "../project/demand_catalog.hpp"
#include <QAction>
#include <QCheckBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>

// B-6 §7 (docs/reference/SPEED_DECISIONS.md §7.4, D225): the Reduced-speed areas tab, the pattern of
// editor_speed_decisions.cpp. Add places one on the selected Link through a dialog (stretch, optional
// deceleration, lanes, one min/max row per vehicle type); each edit goes through context_.execute(), so each
// is one Undo step and invalidates the run.
namespace multra {
namespace {
const Link* findLink(const Network& n, const std::string& id) {
    const auto link = std::find_if(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == id; });
    return link == n.links.end() ? nullptr : &*link;
}
QString speeds(const ReducedSpeedAreaSpec& a) {
    QStringList parts;
    for (const auto& s : a.speeds)
        parts << QString("%1 %2–%3").arg(QString::fromStdString(s.vehicleTypeId)).arg(s.min, 0, 'f', 2).arg(s.max, 0, 'f', 2);
    return parts.join(", ");
}
}
SpeedAreasPanel::SpeedAreasPanel(QWidget* parent, ObjectTabContext context) : ObjectTabPanel(parent, std::move(context)) {
    auto* body = this; auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(body); layout->addWidget(bar);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<ReducedSpeedAreaSpec>& {
        static const std::vector<ReducedSpeedAreaSpec> none; return d.definition ? d.definition->reducedSpeedAreas : none; };
    layout->addWidget(objectTable("editorReducedSpeedAreaTable", objectTableModel(ObjectTableSpec<ReducedSpeedAreaSpec>{
        objects, [](const ReducedSpeedAreaSpec& x) { return x.id; },
        {{"id", "editorColumnId", CellKind::id, [](const ReducedSpeedAreaSpec& x) { return QString::fromStdString(x.id); }},
         {"name", "editorColumnName", CellKind::text, [](const ReducedSpeedAreaSpec& x) { return QString::fromStdString(x.name); },
          fieldEdit<ReducedSpeedAreaSpec>(objects, [](auto& d, ReducedSpeedAreaSpec x) { putReducedSpeedArea(d, std::move(x)); }, [](auto& x, const auto& v) { x.name = v.toStdString(); }), "editorEditReducedSpeedArea"},
         {"place", "editorReducedSpeedAreaPlace", CellKind::number, [this](const ReducedSpeedAreaSpec& a) { return place(a); }},
         {"speeds", "editorSpeedDecisionSpeeds", CellKind::number, [](const ReducedSpeedAreaSpec& x) { return speeds(x); }}}})));
    bar->addAction(action("editorAddReducedSpeedArea", [this] {
        const auto& selection = context_.selection();
        if (selection.size() == 1 && findLink(context_.document().network, selection.front())) edit({}, selection.front());
    }));
    bar->addAction(editAction("editorEditReducedSpeedArea", [this](const auto& id) { edit(id, {}); }));
    bar->addAction(deleteEach("editorDeleteReducedSpeedArea", [](auto& d, const auto& id) { deleteReducedSpeedArea(d, id); }));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] { context_.selectionChanged(); });
}
void SpeedAreasPanel::translate() { objects_->translate(); }
QString SpeedAreasPanel::place(const ReducedSpeedAreaSpec& a) const {
    const auto* link = findLink(context_.document().network, a.linkId);
    QStringList lanes;
    for (const auto& id : a.laneIds) {
        const auto at = link ? std::find_if(link->lanes.begin(), link->lanes.end(), [&](const auto& l) { return l.id == id; }) : std::vector<Lane>::const_iterator{};
        lanes << (link && at != link->lanes.end() ? text("editorReducedSpeedAreaLane").arg(at - link->lanes.begin() + 1) : QString::fromStdString(id));
    }
    return QString("%1 %2–%3 m, %4").arg(QString::fromStdString(!link || link->name.empty() ? a.linkId : link->name)).arg(a.from, 0, 'f', 1).arg(a.to, 0, 'f', 1)
        .arg(lanes.isEmpty() ? text("editorReducedSpeedAreaAllLanes") : lanes.join(", "));
}
void SpeedAreasPanel::refresh() {
    const auto& d = context_.document();
    refreshObjects();
    const auto& selection = context_.selection();
    actions_.at("editorAddReducedSpeedArea")->setEnabled(selection.size() == 1 && findLink(d.network, selection.front()));
}
void SpeedAreasPanel::edit(const std::string& id, const std::string& linkId) {
    const auto& document = context_.document();
    ReducedSpeedAreaSpec edited{{}, {}, linkId, 0, 0, {}, {}, {}};
    if (!id.empty()) {
        const auto& all = document.definition->reducedSpeedAreas;
        const auto found = std::find_if(all.begin(), all.end(), [&](const auto& x) { return x.id == id; });
        if (found == all.end()) return;
        edited = *found;
    }
    const auto* link = findLink(document.network, edited.linkId);
    if (!link) return;
    const double length = polylineLength(link->geometry);
    if (id.empty()) { edited.from = length / 4; edited.to = 3 * length / 4; }
    std::vector<VehicleType> types;
    try { types = resolveDemandCatalog(document.definition.value_or(AuthoringDefinition{}), context_.data, false).vehicleTypes; }
    catch (const std::exception& e) { context_.showError(e); return; }
    FormDialog dialog(this); dialog.setObjectName("editorReducedSpeedAreaDialog");
    dialog.setWindowTitle(text(id.empty() ? "editorAddReducedSpeedArea" : "editorEditReducedSpeedArea"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3, editorDesign::space3, editorDesign::space3, editorDesign::space3);
    form->setHorizontalSpacing(editorDesign::space2); form->setVerticalSpacing(editorDesign::space1);
    auto* name = new QLineEdit(QString::fromStdString(edited.name), &dialog); name->setObjectName("editorReducedSpeedAreaName");
    form->addRow(text("editorColumnName"), name);
    const auto station = [&](const char* object, double value) {
        auto* s = new QDoubleSpinBox(&dialog); s->setObjectName(object);
        s->setRange(0, length); s->setDecimals(2); s->setSuffix(" m"); s->setFont(editorDesign::numericFont()); setFormNumber(s, value);
        return s;
    };
    auto* from = station("editorReducedSpeedAreaFrom", edited.from); form->addRow(text("editorReducedSpeedAreaFrom"), from);
    auto* to = station("editorReducedSpeedAreaTo", edited.to); form->addRow(text("editorReducedSpeedAreaTo"), to);
    auto* braking = new QCheckBox(text("editorReducedSpeedAreaDeceleration"), &dialog);
    braking->setObjectName("editorReducedSpeedAreaDecelerationOn"); braking->setChecked(edited.deceleration.has_value());
    auto* deceleration = new QDoubleSpinBox(&dialog); deceleration->setObjectName("editorReducedSpeedAreaDeceleration");
    deceleration->setRange(0.1, 10); deceleration->setDecimals(2); deceleration->setSuffix(" m/s²");
    deceleration->setFont(editorDesign::numericFont()); setFormNumber(deceleration, edited.deceleration.value_or(2));
    deceleration->setEnabled(braking->isChecked()); connect(braking, &QCheckBox::toggled, deceleration, &QWidget::setEnabled);
    form->addRow(braking, deceleration);
    const auto scope = "speedArea/" + QString::fromStdString(id) + "/"; // F12: unticked numbers kept (field_memory.hpp)
    if (!id.empty()) rememberField(braking, deceleration, scope + "deceleration");
    // Every lane ticked writes no lane list: the area then also covers lanes added later.
    auto* laneRow = new QWidget(&dialog); auto* laneBox = new QHBoxLayout(laneRow); laneBox->setContentsMargins(0, 0, 0, 0);
    std::vector<std::pair<std::string, QCheckBox*>> lanes;
    for (std::size_t i = 0; i < link->lanes.size(); ++i) {
        const auto& lane = link->lanes[i];
        auto* box = new QCheckBox(text("editorReducedSpeedAreaLane").arg(i + 1), laneRow);
        box->setObjectName(QString::fromStdString("lane." + lane.id));
        box->setChecked(edited.laneIds.empty() || std::find(edited.laneIds.begin(), edited.laneIds.end(), lane.id) != edited.laneIds.end());
        laneBox->addWidget(box); lanes.push_back({lane.id, box});
    }
    form->addRow(text("editorReducedSpeedAreaLanes"), laneRow);
    struct Row { std::string type; QCheckBox* on; QDoubleSpinBox *min, *max; };
    std::vector<Row> rows;
    for (const auto& t : types) {
        const auto set = std::find_if(edited.speeds.begin(), edited.speeds.end(), [&](const auto& s) { return s.vehicleTypeId == t.id; });
        auto* on = new QCheckBox(QString::fromStdString(t.id), &dialog); on->setObjectName(QString::fromStdString("speed." + t.id + ".on"));
        on->setChecked(set != edited.speeds.end());
        auto* line = new QWidget(&dialog); auto* box = new QHBoxLayout(line); box->setContentsMargins(0, 0, 0, 0);
        const auto spin = [&](const char* end, double value) {
            auto* s = new QDoubleSpinBox(line); s->setObjectName(QString::fromStdString("speed." + t.id + "." + end));
            s->setRange(0, 100); s->setDecimals(2); s->setSuffix(" m/s"); s->setFont(editorDesign::numericFont());
            setFormNumber(s, value); s->setEnabled(on->isChecked()); box->addWidget(s);
            connect(on, &QCheckBox::toggled, s, &QWidget::setEnabled);
            return s;
        };
        auto* min = spin("min", set != edited.speeds.end() ? set->min : t.desiredSpeed.min);
        auto* max = spin("max", set != edited.speeds.end() ? set->max : t.desiredSpeed.max);
        if (!id.empty()) { rememberField(on, min, scope + QString::fromStdString(t.id) + "/min"); rememberField(on, max, scope + QString::fromStdString(t.id) + "/max"); }
        form->addRow(on, line); rows.push_back({t.id, on, min, max});
    }
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    // Validation names an inverted stretch, an empty range or no lane, in the dialog, which stays open (D893).
    std::string made;
    validateDialog(dialog, buttons, [&] {
        auto next = edited;
        if (!(formNumber(from) < formNumber(to))) { to->setFocus(); throw std::invalid_argument("editorReducedSpeedAreaOrder"); }
        next.name = name->text().toStdString(); next.from = formNumber(from); next.to = formNumber(to);
        next.deceleration = braking->isChecked() ? std::optional<double>(formNumber(deceleration)) : std::nullopt;
        next.laneIds.clear();
        for (const auto& [lane, box] : lanes) if (box->isChecked()) next.laneIds.push_back(lane);
        if (next.laneIds.empty()) throw std::invalid_argument("editorReducedSpeedAreaNoLane"); // empty would mean every lane
        if (next.laneIds.size() == lanes.size()) next.laneIds.clear();
        else keepOrder(edited.laneIds, next.laneIds, [](const auto& lane) { return lane; });
        next.speeds.clear();
        for (const auto& row : rows)
            if (row.on->isChecked()) next.speeds.push_back({row.type, formNumber(row.min), formNumber(row.max)});
        keepOrder(edited.speeds, next.speeds, [](const auto& s) { return s.vehicleTypeId; });
        context_.commitChange(id.empty() ? "editorAddReducedSpeedArea" : "editorEditReducedSpeedArea", [&](auto& d) { made = putReducedSpeedArea(d, next); });
    }, [this](const char* key) { return text(key); });
    if (dialog.exec() != QDialog::Accepted) return;
    context_.show(this);
    refresh();
    selectRow(made);
}
}
