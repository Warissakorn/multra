#include "row_table.hpp"
#include "table_grid.hpp"
#include "table_layout.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QHeaderView>
#include <QItemSelectionModel>
#include <QKeyEvent>
#include <QLabel>
#include <QSignalBlocker>
#include <QTableWidget>
#include <algorithm>
#include <set>

// D849: the tables' shared behaviour above the cell (selection's rows, open, delete, remove).
namespace multra {
namespace {
// Runs `act` on one of `keys` pressed in the table itself, not in an editor open on one of its cells.
class TableKeys final : public QObject {
public:
    TableKeys(QTableWidget* table, std::vector<int> keys, std::function<bool()> act)
        : QObject(table), table_(table), keys_(std::move(keys)), act_(std::move(act)) { table->installEventFilter(this); }
    bool eventFilter(QObject*, QEvent* event) override {
        if (event->type() != QEvent::ShortcutOverride && event->type() != QEvent::KeyPress) return false;
        const auto* key = static_cast<QKeyEvent*>(event);
        if (std::find(keys_.begin(), keys_.end(), key->key()) == keys_.end() || (key->modifiers() & ~Qt::KeypadModifier)) return false;
        if (const auto* focus = QApplication::focusWidget(); focus && focus != table_ && table_->isAncestorOf(focus)) return false;
        if (event->type() == QEvent::ShortcutOverride) { event->accept(); return true; }
        return act_();
    }
private:
    QTableWidget* table_;
    std::vector<int> keys_;
    std::function<bool()> act_;
};
class EnabledWatch final : public QObject {
public:
    EnabledWatch(QTableWidget* table, std::function<void()> act) : QObject(table), act_(std::move(act)) { table->installEventFilter(this); }
    bool eventFilter(QObject*, QEvent* event) override { if (event->type() == QEvent::EnabledChange) act_(); return false; }
private:
    std::function<void()> act_;
};
}
void setEmptyNote(QTableWidget* table, const QString& words) {
    struct Centred final : QObject {
        using QObject::QObject;
        bool eventFilter(QObject* watched, QEvent* event) override {
            if (event->type() == QEvent::Resize) static_cast<QWidget*>(parent())->resize(static_cast<QWidget*>(watched)->size());
            return false;
        }
    };
    auto* note = table->viewport()->findChild<QLabel*>("editorEmptyNote");
    if (!note) {
        if (words.isEmpty()) return;
        note = new QLabel(table->viewport()); note->setObjectName("editorEmptyNote"); note->setAlignment(Qt::AlignCenter); note->setWordWrap(true);
        note->setAttribute(Qt::WA_TransparentForMouseEvents); table->viewport()->installEventFilter(new Centred(note));
    }
    note->setText(words); note->resize(table->viewport()->size()); note->setVisible(!words.isEmpty() && table->rowCount() == 0);
}
QTableWidget* makeRowTable(QWidget* parent, const QString& name, int columns) {
    auto* table = new QTableWidget(0, columns, parent); table->setObjectName(name);
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    table->horizontalHeader()->setStretchLastSection(true);
    return table;
}
void showRows(QTableWidget* table, const std::vector<CellKind>& columns, const std::vector<TableRow>& rows, const std::vector<bool>& readOnly) {
    const auto keep = selectedRowIds(table);
    const QSignalBlocker block(table);
    table->setRowCount(static_cast<int>(rows.size()));
    for (int r = 0; r < table->rowCount(); ++r) {
        const auto& row = rows[static_cast<std::size_t>(r)];
        for (int c = 0; c < row.cells.size(); ++c) {
            auto* cell = new QTableWidgetItem(row.cells[c]); cell->setData(Qt::UserRole, QString::fromStdString(row.id));
            const auto kind = columns.at(static_cast<std::size_t>(c));
            if (kind != CellKind::text) editorDesign::setNumericText(cell, kind == CellKind::number);
            if (static_cast<std::size_t>(c) < readOnly.size() && readOnly[static_cast<std::size_t>(c)]) cell->setFlags(cell->flags() & ~Qt::ItemIsEditable);
            if (!row.toolTip.isEmpty()) cell->setToolTip(row.toolTip);
            table->setItem(r, c, cell);
        }
    }
    selectRowIds(table, keep);
    fitTableColumns(table);
}
int selectedRow(const QTableWidget* table) {
    const auto rows = selectedTableRows(table);
    return rows.size() == 1 ? rows.front() : -1;
}
std::string rowId(const QTableWidget* table, int row) {
    const auto* cell = table->item(row, 0);
    return cell ? cell->data(Qt::UserRole).toString().toStdString() : std::string{};
}
std::string selectedRowId(const QTableWidget* table) { return rowId(table, selectedRow(table)); }
std::vector<std::string> selectedRowIds(const QTableWidget* table) {
    std::vector<std::string> ids;
    for (const int row : selectedTableRows(table)) if (auto id = rowId(table, row); !id.empty()) ids.push_back(std::move(id));
    return ids;
}
void selectOneRow(QTableWidget* table, int row) {
    const auto* model = table->model(); auto* selection = table->selectionModel();
    selection->setCurrentIndex(model->index(row, std::max(0, table->currentColumn())), QItemSelectionModel::NoUpdate);
    selection->select(model->index(row, 0), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
}
void selectRowIds(QTableWidget* table, const std::vector<std::string>& ids) {
    const std::set<std::string> wanted(ids.begin(), ids.end());
    const int column = std::max(0, table->currentColumn());
    QItemSelection rows; int first = -1;
    for (int row = 0; row < table->rowCount(); ++row)
        if (wanted.count(rowId(table, row))) {
            rows.select(table->model()->index(row, 0), table->model()->index(row, table->columnCount() - 1));
            if (first < 0) first = row;
        }
    auto* selection = table->selectionModel();
    selection->setCurrentIndex(first < 0 ? QModelIndex() : table->model()->index(first, column), QItemSelectionModel::NoUpdate);
    selection->select(rows, QItemSelectionModel::ClearAndSelect);
}
void openRowOn(QTableWidget* table, QObject* receiver, std::function<void()> open) {
    QObject::connect(table, &QTableWidget::cellDoubleClicked, receiver, [table, open](int row, int column) {
        const auto* cell = table->item(row, column);
        if (cell && (cell->flags() & Qt::ItemIsEditable) && (table->editTriggers() & QAbstractItemView::DoubleClicked)) return;
        open();
    });
    new TableKeys(table, {Qt::Key_Return, Qt::Key_Enter}, [open] { open(); return true; });
}
void deleteRowOn(QTableWidget* table, QAction* remove) {
    new TableKeys(table, {Qt::Key_Delete}, [remove] { remove->trigger(); return true; }); // a disabled action does nothing
}
void followRows(QTableWidget* table, std::vector<QAbstractButton*> one, std::vector<QAbstractButton*> any) {
    const auto follow = [table, one, any] {
        const auto rows = table->isEnabled() ? selectedTableRows(table).size() : 0;
        for (auto* button : one) button->setEnabled(rows == 1);
        for (auto* button : any) button->setEnabled(rows > 0);
    };
    QObject::connect(table, &QTableWidget::itemSelectionChanged, any.empty() ? one.front() : any.front(), follow);
    new EnabledWatch(table, follow);
    follow();
}
void removeRowsOn(QAbstractButton* button, QTableWidget* table, std::function<void()> after) {
    followRows(table, {}, {button});
    QObject::connect(button, &QAbstractButton::clicked, table, [table, after] {
        const auto rows = selectedTableRows(table); if (rows.empty()) return;
        // Unselected first: a row on its way out has lost its fields already, and a listener would read them (D864).
        table->clearSelection();
        { const QSignalBlocker quiet(table); for (auto row = rows.rbegin(); row != rows.rend(); ++row) table->removeRow(*row); }
        if (table->rowCount()) selectOneRow(table, std::min(rows.front(), table->rowCount() - 1));
        if (after) after();
    });
}
}
