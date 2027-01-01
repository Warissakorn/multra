#include "object_table.hpp"
#include "table_paste.hpp"
#include "row_table.hpp"
#include "table_grid.hpp"
#include "table_layout.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAbstractItemDelegate>
#include <QAction>
#include <QHeaderView>
#include <QLineEdit>
#include <QMenu>
#include <QMetaObject>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <exception>
#include <set>
#include <stdexcept>
#include <unordered_map>
#include <utility>

// D525 (docs/plans/OBJECT_TABLE.md): the metadata-driven object table.
namespace multra {
double cellNumber(const QString& text) {
    if (const auto number = cellFigure(text)) return *number;
    throw std::runtime_error("editorTableNumberInvalid");
}
double cellNumber(const QString& text, double least, double most) {
    const double number = cellNumber(text);
    if (number < least || number > most) throw std::runtime_error("editorTableNumberInvalid");
    return number;
}
ObjectTable::ObjectTable(QWidget* parent, ObjectTabContext context, ObjectTableModel model, const QString& objectName)
    : QWidget(parent), context_(std::move(context)), model_(std::move(model)) {
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    filter_ = new QLineEdit(this); filter_->setObjectName(objectName + "Filter"); filter_->setClearButtonEnabled(true);
    layout->addWidget(filter_);
    connect(filter_, &QLineEdit::textChanged, this, [this] { applyFilter(); });
    table_ = makeRowTable(this, objectName, static_cast<int>(model_.columns.size()));
    layout->addWidget(table_);
    columnMenu_ = new QMenu(this); columnMenu_->setObjectName(objectName + "Columns");
    for (std::size_t i = 0; i < model_.columns.size(); ++i) {
        const auto& c = model_.columns[i];
        auto* entry = columnMenu_->addAction(QString()); entry->setObjectName(QString::fromStdString(c.key));
        entry->setCheckable(true); entry->setChecked(true); entry->setEnabled(c.kind != CellKind::id);
        connect(entry, &QAction::toggled, this, [this, key = c.key](bool on) { setColumnShown(key, on); });
    }
    table_->horizontalHeader()->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(table_->horizontalHeader(), &QWidget::customContextMenuRequested, this, [this](const QPoint& at) {
        columnMenu_->popup(table_->horizontalHeader()->mapToGlobal(at)); });
    // An edit commits after the editor closes: the commit rebuilds the rows, the cell included.
    if (std::any_of(model_.columns.begin(), model_.columns.end(), [](const auto& c) { return bool(c.edit); }))
        table_->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed | QAbstractItemView::AnyKeyPressed);
    makeSpreadsheetTable(table_); // its delegate from the start
    connect(table_->itemDelegate(), &QAbstractItemDelegate::closeEditor, this, [this](QWidget*, QAbstractItemDelegate::EndEditHint hint) {
        // Queued: the edit commits first.
        if (hint == QAbstractItemDelegate::SubmitModelCache) QMetaObject::invokeMethod(this, [this, row = table_->currentRow(), column = table_->currentColumn()] { goDown(row, column); }, Qt::QueuedConnection);
    });
    connect(table_, &QTableWidget::itemChanged, this, [this](QTableWidgetItem* cell) {
        const auto id = cell->data(Qt::UserRole).toString().toStdString(); const int column = cell->column(); const auto text = cell->text();
        QMetaObject::invokeMethod(this, [this, id, column, text] { commit(id, column, text); }, Qt::QueuedConnection);
    });
    // A paste is one Undo step; a value one cell refuses leaves them all (D852).
    pasteCommits(table_, [this](const std::vector<PastedCell>& cells) {
        std::vector<PastedCell> changed;
        for (const auto& cell : cells)
            if (editable(cell.column) && !cell.text.isEmpty() && table_->item(cell.row, cell.column)->text() != cell.text) changed.push_back(cell);
        if (changed.empty()) return;
        context_.execute(model_.columns[static_cast<std::size_t>(changed.front().column)].undo, [&](ProjectDocument& d) {
            // A cell may wait for another of its row: a start past the old end, until the new end is in.
            for (auto left = changed; !left.empty();) {
                std::vector<PastedCell> waiting; std::exception_ptr why;
                for (const auto& cell : left)
                    try { model_.columns[static_cast<std::size_t>(cell.column)].edit(d, shown_[static_cast<std::size_t>(cell.row)].id, cell.text); }
                    catch (...) { waiting.push_back(cell); if (!why) why = std::current_exception(); }
                if (waiting.size() == left.size()) std::rethrow_exception(why);
                left = std::move(waiting);
            }
        });
    });
}
void ObjectTable::setColumnShown(const std::string& key, bool shown) {
    for (std::size_t i = 0; i < model_.columns.size(); ++i) {
        if (model_.columns[i].key != key || model_.columns[i].kind == CellKind::id) continue;
        table_->setColumnHidden(static_cast<int>(i), !shown);
        applyFilter(); // a hidden column no longer matches
        auto* entry = columnMenu_->actions().value(static_cast<int>(i));
        if (entry && entry->isChecked() != shown) { const QSignalBlocker block(entry); entry->setChecked(shown); }
    }
}
bool ObjectTable::columnShown(const std::string& key) const {
    for (std::size_t i = 0; i < model_.columns.size(); ++i)
        if (model_.columns[i].key == key) return !table_->isColumnHidden(static_cast<int>(i));
    return false;
}
bool ObjectTable::editable(int column) const {
    return column >= 0 && column < static_cast<int>(model_.columns.size()) && bool(model_.columns[static_cast<std::size_t>(column)].edit) &&
           (!model_.owned || model_.owned(context_.document()));
}
void ObjectTable::commit(const std::string& id, int column, const QString& text) {
    if (!editable(column)) return;
    const auto row = std::find_if(shown_.begin(), shown_.end(), [&](const auto& r) { return r.id == id; });
    if (row == shown_.end() || row->cells.value(column) == text) return; // unchanged: nothing to commit
    const auto& c = model_.columns[static_cast<std::size_t>(column)];
    // A refusal (a parse error included) is shown by execute(); the cell then reads the stored value.
    if (!context_.execute(c.undo, [&](ProjectDocument& d) { c.edit(d, id, text); })) { refused_ = true; invalidate(); refresh(); }
}
void ObjectTable::goDown(int row, int column) {
    if (std::exchange(refused_, false)) return;
    for (int r = row + 1; r < table_->rowCount(); ++r)
        if (!table_->isRowHidden(r)) { table_->setCurrentCell(r, column); return; }
}
// A column is sized once and then the user's (fitTableColumns), so a longer text or a new row in it was cut: it grows, up to the same cap.
void ObjectTable::widenChanged(const std::vector<TableRow>& before) {
    std::unordered_map<std::string, const TableRow*> was;
    for (const auto& row : before) was.emplace(row.id, &row);
    for (int c = 0; c < table_->columnCount(); ++c) {
        bool changed = false;
        for (const auto& row : shown_) {
            const auto old = was.find(row.id);
            if ((changed = old == was.end() || old->second->cells.value(c) != row.cells.value(c))) break;
        }
        if (changed) widenTableColumn(table_, c);
    }
}
bool ObjectTable::stale() const {
    return revision_ != context_.revision() || table_->rowCount() != static_cast<int>(model_.count(context_.document()));
}
void ObjectTable::translate() {
    QStringList headers;
    for (const auto& c : model_.columns) headers << context_.text(c.header);
    columnMenu_->setTitle(context_.text("editorTableColumns"));
    filter_->setPlaceholderText(context_.text("editorTableFilter"));
    const auto entries = columnMenu_->actions();
    for (int i = 0; i < entries.size(); ++i) entries[i]->setText(headers.value(i));
    table_->setHorizontalHeaderLabels(headers);
    invalidate(); // translated cells are rebuilt on the next refresh
}
bool ObjectTable::selectRow(const std::string& id) {
    for (int r = 0; r < table_->rowCount(); ++r)
        if (rowId(table_, r) == id) {
            if (table_->isRowHidden(r)) filter_->clear(); // a selected row is always shown
            selectOneRow(table_, r); return true;
        }
    return false;
}
void ObjectTable::follow(const std::vector<std::string>& selection) {
    const std::set<std::string> chosen(selection.begin(), selection.end());
    const bool moved = selection != followed_; followed_ = selection;
    std::vector<std::string> wanted; bool hidden = false;
    for (int r = 0; r < table_->rowCount(); ++r)
        if (auto id = rowId(table_, r); chosen.count(id)) {
            if (table_->isRowHidden(r) && !moved) continue;
            hidden = hidden || table_->isRowHidden(r); wanted.push_back(std::move(id));
        }
    if (wanted == selectedRowIds(table_)) return; // a cell block over the same rows stays as drawn (D490)
    const QSignalBlocker block(table_);
    if (hidden) filter_->clear(); // a selected row is always shown
    selectRowIds(table_, wanted);
}
void ObjectTable::applyFilter() {
    const auto text = filter_->text().trimmed();
    for (int r = 0; r < table_->rowCount(); ++r) {
        bool match = text.isEmpty();
        for (int c = 0; !match && c < table_->columnCount(); ++c)
            if (!table_->isColumnHidden(c)) if (const auto* cell = table_->item(r, c)) match = cell->text().contains(text, Qt::CaseInsensitive);
        table_->setRowHidden(r, !match);
    }
    const auto rows = selectedTableRows(table_); // a hidden row loses its selection
    if (std::any_of(rows.begin(), rows.end(), [this](int r) { return table_->isRowHidden(r); })) { table_->clearSelection(); table_->setCurrentItem(nullptr); }
}
void ObjectTable::clearSelection() {
    const QSignalBlocker block(table_);
    table_->clearSelection(); table_->setCurrentItem(nullptr);
}
void ObjectTable::refresh() {
    if (!stale()) { fitTableColumns(table_); return; } // the density may have changed
    const auto rows = model_.rows(context_.document());
    std::vector<CellKind> kinds; std::vector<bool> readOnly;
    for (std::size_t c = 0; c < model_.columns.size(); ++c) { kinds.push_back(model_.columns[c].kind); readOnly.push_back(!editable(static_cast<int>(c))); }
    showRows(table_, kinds, rows, readOnly);
    const auto before = std::exchange(shown_, rows);
    widenChanged(before);
    revision_ = context_.revision();
    applyFilter();
}
}
