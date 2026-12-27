#include "modes_panel.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/catalog_commands.hpp"
#include "../project/mode_codec.hpp"
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>

// S1.2 (D269, docs/reference/STUDY_PERIODS.md §6-§8): the Modes tab. Installed modes (data/modes/)
// are listed read-only; a project owning its modes adds, edits and deletes them, each one execute()
// step. The PCU column is derived (§7) and shows "—" when it is unknown. Its own panel since D521.
namespace multra {
namespace {
struct ModeRows { std::vector<Mode> modes; std::vector<Composition> compositions; std::vector<VehicleType> types; };
ModeRows modeRows(const ProjectDocument& d, const std::filesystem::path& data) {
    ModeRows rows;
    try {
        const auto authored = d.definition.value_or(AuthoringDefinition{});
        rows.modes = modesOf(resolveModes(authored, data));
        auto catalog = resolveDemandCatalog(authored, data);
        rows.compositions = std::move(catalog.compositions); rows.types = std::move(catalog.vehicleTypes);
    } catch (const std::exception&) {} // an unreadable catalog leaves the list empty; Run reports it
    return rows;
}
bool ownsModes(const ProjectDocument& d) { return d.definition && !d.definition->externalModes; }
}
ModesPanel::ModesPanel(QWidget* parent, ObjectTabContext context, std::function<Choices()> compositions)
    : ObjectTabPanel(parent, std::move(context)), compositions_(std::move(compositions)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(this); layout->addWidget(bar);
    // Installed or owned (rows_); only a project's own take an edit, and those are in its definition.
    const auto owned = [](const ProjectDocument& d) -> const std::vector<Mode>& { return d.definition->modes; };
    auto model = objectTableModel(ObjectTableSpec<Mode>{
        [this](const ProjectDocument&) -> const std::vector<Mode>& { return rows_; }, [](const Mode& m) { return m.id; },
        {{"id", "editorColumnId", CellKind::id, [](const Mode& m) { return QString::fromStdString(m.id); }},
         {"name", "editorColumnName", CellKind::text, [](const Mode& m) { return QString::fromStdString(m.name); },
          fieldEdit<Mode>(owned, [](auto& d, Mode m) { putMode(d, std::move(m)); }, [](auto& m, const auto& v) { m.name = v.toStdString(); }), "editorEditMode"},
         {"composition", "editorOdComposition", CellKind::text, [](const Mode& m) { return QString::fromStdString(m.compositionId); }},
         {"pcu", "editorModePcu", CellKind::number, [this](const Mode& m) {
             const auto pcu = modePcu(m, catalog_.compositions, catalog_.types);
             return pcu ? editorDesign::formatValue(*pcu, 2) : QStringLiteral("—"); }}}});
    model.owned = ownsModes;
    layout->addWidget(objectTable("editorModeTable", std::move(model)));
    rowsEditable_ = [this] { return ownsModes(context_.document()); };
    bar->addAction(action("editorAddMode", [this] { edit({}); }));
    bar->addAction(editAction("editorEditMode", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEach("editorDeleteMode", [](auto& d, const auto& id) { deleteMode(d, id); }));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] { context_.selectionChanged(); });
}
void ModesPanel::translate() { objects_->translate(); }
void ModesPanel::refresh() {
    if (tab_.revision != context_.revision()) {
        auto read = modeRows(context_.document(), context_.data);
        rows_ = std::move(read.modes); catalog_ = {std::move(read.compositions), std::move(read.types)};
        tab_.revision = context_.revision(); objects_->invalidate();
    }
    refreshObjects();
    actions_.at("editorAddMode")->setEnabled(ownsModes(context_.document()));
}
void ModesPanel::edit(const std::string& id) {
    const auto& text = context_.text;
    const auto& d = context_.document();
    if (!ownsModes(d)) return;
    const auto compositions = compositions_();
    Mode value{"", "", compositions.empty() ? std::string{} : compositions.front().first};
    if (!id.empty()) {
        const auto& modes = d.definition->modes;
        const auto found = std::find_if(modes.begin(), modes.end(), [&](const auto& m) { return m.id == id; });
        if (found == modes.end()) return;
        value = *found;
    }
    QDialog dialog(this); dialog.setObjectName("editorModeDialog");
    dialog.setWindowTitle(text(id.empty() ? "editorAddMode" : "editorEditMode"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3, editorDesign::space3, editorDesign::space3, editorDesign::space3);
    auto* name = new QLineEdit(QString::fromStdString(value.name), &dialog); name->setObjectName("editorModeName");
    auto* composition = new QComboBox(&dialog); composition->setObjectName("editorModeComposition");
    for (const auto& [cid, label] : compositions) composition->addItem(label, QString::fromStdString(cid));
    composition->setCurrentIndex(std::max(0, composition->findData(QString::fromStdString(value.compositionId))));
    form->addRow(text("editorColumnName"), name); form->addRow(text("editorOdComposition"), composition);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    value.name = name->text().toStdString();
    value.compositionId = composition->currentData().toString().toStdString();
    std::string created;
    if (context_.execute(id.empty() ? "editorAddMode" : "editorEditMode", [&](auto& doc) { created = putMode(doc, value); })) {
        context_.show(this);
        selectRow(created);
    }
}
Choices modeChoicesOf(const ProjectDocument& document, const std::filesystem::path& data) {
    std::vector<std::pair<std::string, QString>> choices;
    for (const auto& m : modeRows(document, data).modes)
        choices.push_back({m.id, QString::fromStdString(m.name.empty() ? m.id : m.name)});
    return choices;
}
}
