#include "cross_sections_panel.hpp"
#include "form_values.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/street_segment_commands.hpp"
#include "../project/link_type_codec.hpp"
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>

// S3.3b (D307, docs/reference/STREET_SEGMENTS.md §16): the Cross-sections tab, its own panel since D521. Installed templates
// (data/cross-sections/; none ship, B12) are listed read-only until the first Add owns them, as on the
// Link types tab; each change is one History step and a template a StreetSegment names cannot be deleted.
namespace multra {
namespace {
bool ownsCrossSections(const ProjectDocument& d) { return d.definition && !d.definition->externalCrossSections; }
}
CrossSectionsPanel::CrossSectionsPanel(QWidget* parent, ObjectTabContext context, std::function<std::vector<CrossSection>()> rows)
    : ObjectTabPanel(parent, std::move(context)), rows_(std::move(rows)) {
    auto* body = this; auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(body); layout->addWidget(bar);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<CrossSection>& { return d.definition->crossSections; };
    const auto field = [&](std::function<void(CrossSection&, const QString&)> set) { // owned rows only
        return fieldEdit<CrossSection>(objects, [](auto& d, CrossSection s) { putCrossSection(d, std::move(s), {}); }, std::move(set)); };
    ObjectTableModel model{
        {{"id", "editorColumnId", CellKind::id, {}, {}},
         {"name", "editorColumnName", CellKind::text, field([](auto& s, const auto& v) { s.name = v.toStdString(); }), "editorEditCrossSection"},
         {"directions", "editorCrossSectionDirections", CellKind::number, {}, {}},
         {"lanes", "editorStreetSegmentLanes", CellKind::number, {}, {}},
         {"laneWidth", "editorStreetSegmentLaneWidth", CellKind::number, field([](auto& s, const auto& v) { s.laneWidth = cellNumber(v, .5, 10); }), "editorEditCrossSection"},
         {"median", "editorStreetSegmentMedian", CellKind::number, field([](auto& s, const auto& v) { s.median = cellNumber(v, 0, 100); }), "editorEditCrossSection"},
         {"linkType", "editorLinkType", CellKind::text, {}, {}},
         {"source", "editorLinkTypeSource", CellKind::text, field([](auto& s, const auto& v) { s.source = v.toStdString(); }), "editorEditCrossSection"}},
        [this](const ProjectDocument&) { return cached_.size(); }, [this](const ProjectDocument&) { return tableRows(); }};
    model.owned = ownsCrossSections;
    layout->addWidget(objectTable("editorCrossSectionTable", std::move(model)));
    rowsEditable_ = [this] { return ownsCrossSections(context_.document()); };
    bar->addAction(action("editorAddCrossSection", [this] { edit({}); }));
    bar->addAction(editAction("editorEditCrossSection", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEach("editorDeleteCrossSection", [](auto& d, const auto& id) { deleteCrossSection(d, id); }));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] { context_.selectionChanged(); });
}
void CrossSectionsPanel::translate() {
    objects_->translate();
}
std::vector<TableRow> CrossSectionsPanel::tableRows() const {
    std::vector<TableRow> shown;
    for (const auto& s : cached_) {
        shown.push_back({s.id, {QString::fromStdString(s.id), QString::fromStdString(s.name), QString::number(s.directions),
            s.directions == 2 ? QStringLiteral("%1 + %2").arg(s.lanesForward).arg(s.lanesBackward) : QString::number(s.lanesForward),
            editorDesign::formatValue(s.laneWidth, 2), editorDesign::formatValue(s.median, 2),
            QString::fromStdString(s.linkType.value_or("")), QString::fromStdString(s.source)}});
    }
    return shown;
}
void CrossSectionsPanel::refresh() {
    if (tab_.revision != context_.revision()) { cached_ = rows_(); tab_.revision = context_.revision(); objects_->invalidate(); }
    refreshObjects();
}
void CrossSectionsPanel::edit(const std::string& id) {
    const auto& d = context_.document();
    const auto installed = rows_();
    CrossSection value{"", "", 2, 1, 1, 3.5, {}, 0, std::nullopt, "", std::nullopt};
    if (!id.empty()) {
        if (!ownsCrossSections(d)) return;
        const auto found = std::find_if(installed.begin(), installed.end(), [&](const auto& s) { return s.id == id; });
        if (found == installed.end()) return;
        value = *found;
    }
    FormDialog dialog(this); dialog.setObjectName("editorCrossSectionDialog");
    dialog.setWindowTitle(text(id.empty() ? "editorAddCrossSection" : "editorEditCrossSection"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3, editorDesign::space3, editorDesign::space3, editorDesign::space3);
    auto* name = new QLineEdit(QString::fromStdString(value.name), &dialog); name->setObjectName("editorCrossSectionName");
    auto* directions = new QComboBox(&dialog); directions->setObjectName("editorCrossSectionDirections");
    directions->addItem(text("editorCrossSectionOneWay"), 1); directions->addItem(text("editorCrossSectionTwoWay"), 2);
    directions->setCurrentIndex(value.directions == 2 ? 1 : 0);
    const auto count = [&](const char* object, int low, int number) {
        auto* box = new QSpinBox(&dialog); box->setObjectName(object); box->setRange(low, 12); box->setValue(number); return box;
    };
    auto* forward = count("editorCrossSectionLanesForward", 1, value.lanesForward);
    auto* backward = count("editorCrossSectionLanesBackward", 1, std::max(1, value.lanesBackward));
    auto* width = new QDoubleSpinBox(&dialog); width->setObjectName("editorCrossSectionLaneWidth");
    width->setRange(0.5, 10); width->setDecimals(2); width->setSingleStep(0.25); width->setSuffix(" m"); width->setValue(value.laneWidth);
    auto* median = new QDoubleSpinBox(&dialog); median->setObjectName("editorCrossSectionMedian");
    median->setRange(0, 100); median->setDecimals(2); median->setSingleStep(0.5); median->setSuffix(" m"); median->setValue(value.median);
    auto* type = new QComboBox(&dialog); type->setObjectName("editorCrossSectionLinkType");
    type->addItem(text("editorLinkTypeNone"), QString());
    try {
        for (const auto& t : resolveLinkTypes(d.definition.value_or(AuthoringDefinition{}), context_.data))
            type->addItem(QString::fromStdString(t.type.name.empty() ? t.type.id : t.type.name + " (" + t.type.id + ")"), QString::fromStdString(t.type.id));
    } catch (const std::exception&) {}
    const auto currentType = QString::fromStdString(value.linkType.value_or(""));
    if (type->findData(currentType) < 0) type->addItem(currentType + " " + text("editorBehaviourMissing"), currentType);
    type->setCurrentIndex(type->findData(currentType));
    // J1 (D390): the posted speed copied onto generated Links; 0 shows "(none)" and leaves theirs alone.
    auto* speed = new QDoubleSpinBox(&dialog); speed->setObjectName("editorCrossSectionSpeed");
    speed->setRange(0, 200); speed->setDecimals(1); speed->setSingleStep(5); speed->setSuffix(" km/h");
    speed->setSpecialValueText(text("editorLinkTypeNone")); speed->setValue(value.speedLimit.value_or(0));
    auto* source = new QLineEdit(QString::fromStdString(value.source), &dialog); source->setObjectName("editorCrossSectionSource");
    backward->setEnabled(value.directions == 2);
    connect(directions, &QComboBox::currentIndexChanged, &dialog, [=](int index) { backward->setEnabled(index == 1); });
    form->addRow(text("editorColumnName"), name); form->addRow(text("editorCrossSectionDirections"), directions);
    form->addRow(text("editorStreetSegmentLanesForward"), forward); form->addRow(text("editorStreetSegmentLanesBackward"), backward);
    form->addRow(text("editorStreetSegmentLaneWidth"), width); form->addRow(text("editorStreetSegmentMedian"), median);
    form->addRow(text("editorLinkType"), type); form->addRow(text("editorLinkSpeed"), speed);
    form->addRow(text("editorLinkTypeSource"), source);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    // Committed while the dialog is open: a refusal after it closed threw away what was typed (D891).
    std::string created;
    validateDialog(dialog, buttons, [&] {
        auto next = value;
        next.name = name->text().toStdString();
        next.directions = directions->currentData().toInt();
        next.lanesForward = forward->value();
        next.lanesBackward = next.directions == 2 ? backward->value() : 0;
        if (width->value() != value.laneWidth) next.laneWidth = width->value(); // untouched keeps the stored metres
        if (median->value() != value.median) next.median = median->value();
        // Per-lane widths are kept only while the lanes and the uniform width are unchanged.
        if (next.lanesForward != value.lanesForward || next.lanesBackward != value.lanesBackward || next.laneWidth != value.laneWidth)
            next.laneWidths.clear();
        const auto chosen = type->currentData().toString().toStdString();
        next.linkType = chosen.empty() ? std::nullopt : std::optional(chosen);
        if (speed->value() != value.speedLimit.value_or(0)) next.speedLimit = speed->value() > 0 ? std::optional(speed->value()) : std::nullopt;
        next.source = source->text().toStdString();
        if (source->text().trimmed().isEmpty()) { source->setFocus(); throw std::invalid_argument("editorSourceRequired"); }
        context_.commitChange(id.empty() ? "editorAddCrossSection" : "editorEditCrossSection", [&](auto& doc) { created = putCrossSection(doc, next, installed); });
    }, [this](const char* key) { return text(key); });
    if (dialog.exec() != QDialog::Accepted) return;
    context_.show(this);
    selectRow(created);
}
}
