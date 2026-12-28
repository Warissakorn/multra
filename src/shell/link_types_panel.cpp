#include "form_values.hpp"
#include "link_types_panel.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/catalog_commands.hpp"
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
#include <cmath>
#include <stdexcept>

// S2.4 (MACRO_NETWORK §4, §9, D277): the Link types tab, its own panel since D521. Installed types
// (data/link-types/; none ship) are listed read-only until the first Add owns them; each change is
// one History step. Micro never reads a type, so no edit here moves a Micro output. S3.2 (D304): the
// installed types are HCM's; the capacity basis is shown and kept, not edited here.
namespace multra {
std::vector<LinkType> linkTypeRowsOf(const ProjectDocument& d, const std::filesystem::path& data) {
    std::vector<LinkType> rows;
    try { for (auto& r : resolveLinkTypes(d.definition.value_or(AuthoringDefinition{}), data)) rows.push_back(std::move(r.type)); }
    catch (const std::exception&) {} // an unreadable catalog leaves the list empty; Run Macro reports it
    return rows;
}
namespace {
bool ownsLinkTypes(const ProjectDocument& d) { return d.definition && !d.definition->externalLinkTypes; }
QString joined(const std::vector<std::string>& items) {
    QStringList out; for (const auto& i : items) out << QString::fromStdString(i); return out.join(", ");
}
}
LinkTypesPanel::LinkTypesPanel(QWidget* parent, ObjectTabContext context) : ObjectTabPanel(parent, std::move(context)) {
    auto* body = this; auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(body); layout->addWidget(bar);
    const auto owned = [](const ProjectDocument& d) -> const std::vector<LinkType>& { return d.definition->linkTypes; };
    const auto field = [&](std::function<void(LinkType&, const QString&)> set) {
        return fieldEdit<LinkType>(owned, [](auto& d, LinkType t) { putLinkType(d, std::move(t), {}); }, std::move(set)); };
    const char* undo = "editorEditLinkType";
    auto model = objectTableModel(ObjectTableSpec<LinkType>{
        [this](const ProjectDocument&) -> const std::vector<LinkType>& { return rows_; }, [](const LinkType& t) { return t.id; },
        {{"id", "editorColumnId", CellKind::id, [](const LinkType& t) { return QString::fromStdString(t.id); }},
         {"name", "editorColumnName", CellKind::text, [](const LinkType& t) { return QString::fromStdString(t.name); },
          field([](auto& t, const auto& v) { t.name = v.toStdString(); }), undo},
         {"capacity", "editorLinkTypeCapacity", CellKind::number, [](const LinkType& t) { return editorDesign::formatValue(t.capacityPerLane, 0); },
          field([](auto& t, const auto& v) { t.capacityPerLane = std::round(cellNumber(v, 1, 100000)); }), undo},
         {"speed", "editorLinkTypeSpeed", CellKind::number, [](const LinkType& t) { return editorDesign::formatValue(t.freeSpeed * 3.6, 1); },
          field([](auto& t, const auto& v) { t.freeSpeed = cellNumber(v, 1, 300) / 3.6; }), undo},
         {"vdf", "editorLinkTypeVdf", CellKind::text, [](const LinkType& t) { return QString::fromStdString(t.vdfId); }},
         {"modes", "editorLinkTypeModes", CellKind::text, [this](const LinkType& t) { return t.modes.empty() ? text("editorLinkTypeAllModes") : joined(t.modes); }},
         {"source", "editorLinkTypeSource", CellKind::text, [](const LinkType& t) { return QString::fromStdString(t.source); },
          field([](auto& t, const auto& v) { t.source = v.toStdString(); }), undo},
         {"basis", "editorLinkTypeBasis", CellKind::text, [this](const LinkType& t) {
             return text(t.capacityBasis == "ultimate" ? "editorCapacityBasisUltimate" : "editorCapacityBasisPractical"); }},
         {"rank", "editorLinkTypeRank", CellKind::number, [](const LinkType& t) { return t.rank ? QString::number(*t.rank) : QString(); },
          field([](auto& t, const auto& v) {
              if (v.trimmed().isEmpty()) { t.rank.reset(); return; } // unranked
              const double rank = cellNumber(v, 0, 99); if (rank != std::floor(rank)) throw std::runtime_error("editorTableNumberInvalid");
              t.rank = static_cast<int>(rank); }), undo}}});
    model.owned = ownsLinkTypes;
    layout->addWidget(objectTable("editorLinkTypeTable", std::move(model)));
    rowsEditable_ = [this] { return ownsLinkTypes(context_.document()); };
    bar->addAction(action("editorAddLinkType", [this] { edit({}); }));
    bar->addAction(editAction("editorEditLinkType", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEach("editorDeleteLinkType", [](auto& d, const auto& id) { deleteLinkType(d, id); }));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] { context_.selectionChanged(); });
}
void LinkTypesPanel::translate() { objects_->translate(); }
void LinkTypesPanel::refresh() {
    if (tab_.revision != context_.revision()) {
        rows_ = linkTypeRowsOf(context_.document(), context_.data); tab_.revision = context_.revision(); objects_->invalidate();
    }
    refreshObjects();
}
void LinkTypesPanel::edit(const std::string& id) {
    const auto& d = context_.document();
    const auto installed = linkTypeRowsOf(d, context_.data);
    const auto vdfs = [&] { try { return resolveVdfs(context_.data); } catch (const std::exception&) { return std::vector<Vdf>{}; } }();
    LinkType value{"", "", 1800, 50 / 3.6, vdfs.empty() ? std::string{} : vdfs.front().id, {}, ""};
    if (!id.empty()) {
        if (!ownsLinkTypes(d)) return;
        const auto found = std::find_if(installed.begin(), installed.end(), [&](const auto& t) { return t.id == id; });
        if (found == installed.end()) return;
        value = *found;
    }
    FormDialog dialog(this); dialog.setObjectName("editorLinkTypeDialog");
    dialog.setWindowTitle(text(id.empty() ? "editorAddLinkType" : "editorEditLinkType"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3, editorDesign::space3, editorDesign::space3, editorDesign::space3);
    auto* name = new QLineEdit(QString::fromStdString(value.name), &dialog); name->setObjectName("editorLinkTypeName");
    auto* capacity = new QDoubleSpinBox(&dialog); capacity->setObjectName("editorLinkTypeCapacity");
    capacity->setRange(1, 100000); capacity->setDecimals(0); setFormNumber(capacity, value.capacityPerLane);
    auto* speed = new QDoubleSpinBox(&dialog); speed->setObjectName("editorLinkTypeSpeed");
    speed->setRange(1, 300); speed->setDecimals(1); setFormNumber(speed, value.freeSpeed * 3.6);
    auto* vdf = new QComboBox(&dialog); vdf->setObjectName("editorLinkTypeVdf");
    for (const auto& v : vdfs) vdf->addItem(QString::fromStdString(v.id), QString::fromStdString(v.id));
    vdf->setCurrentIndex(std::max(0, vdf->findData(QString::fromStdString(value.vdfId))));
    auto* modes = new QLineEdit(joined(value.modes), &dialog); modes->setObjectName("editorLinkTypeModes");
    modes->setPlaceholderText(text("editorLinkTypeAllModes"));
    auto* source = new QLineEdit(QString::fromStdString(value.source), &dialog); source->setObjectName("editorLinkTypeSource");
    // S3.6a (STREET_SEGMENTS §6, D310): the priority hierarchy; the lowest value is "none" (unranked).
    auto* rank = new QSpinBox(&dialog); rank->setObjectName("editorLinkTypeRank");
    rank->setRange(-1, 99); rank->setSpecialValueText(text("editorLinkTypeRankNone")); rank->setValue(value.rank.value_or(-1));
    form->addRow(text("editorColumnName"), name); form->addRow(text("editorLinkTypeCapacity"), capacity);
    form->addRow(text("editorLinkTypeSpeed"), speed); form->addRow(text("editorLinkTypeVdf"), vdf);
    form->addRow(text("editorLinkTypeModes"), modes); form->addRow(text("editorLinkTypeSource"), source);
    form->addRow(text("editorLinkTypeRank"), rank);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    // Committed while the dialog is open: a refusal after it closed threw away what was typed (D891).
    std::string created;
    validateDialog(dialog, buttons, [&] {
        auto next = value;
        next.name = name->text().toStdString();
        next.capacityPerLane = formNumber(capacity);
        if (formNumber(speed) != value.freeSpeed * 3.6) next.freeSpeed = formNumber(speed) / 3.6; // untouched keeps the stored m/s
        next.vdfId = vdf->currentData().toString().toStdString();
        next.modes.clear();
        for (const auto& m : modes->text().split(',', Qt::SkipEmptyParts)) next.modes.push_back(m.trimmed().toStdString());
        next.source = source->text().toStdString();
        next.rank = rank->value() < 0 ? std::nullopt : std::optional(rank->value());
        if (source->text().trimmed().isEmpty()) { source->setFocus(); throw std::invalid_argument("editorSourceRequired"); }
        context_.commitChange(id.empty() ? "editorAddLinkType" : "editorEditLinkType", [&](auto& doc) { created = putLinkType(doc, next, installed); });
    }, [this](const char* key) { return text(key); });
    if (dialog.exec() != QDialog::Accepted) return;
    context_.show(this);
    selectRow(created);
}
}
