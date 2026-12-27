#pragma once
#include <QString>
#include <QStringList>
#include <functional>
#include <string>
#include <vector>
class QAbstractButton;
class QAction;
class QObject;
class QTableWidget;
class QWidget;
namespace multra {
// D849: how the program's tables behave, in one place. Every table selects as a spreadsheet does (table_grid: drag a
// block, Ctrl or Shift for more, Ctrl+C copies it). What a selection acts on is the rows it touches:
//   - an action on one object (Edit, Up, Export) needs exactly one row, and is dimmed for none or several;
//   - Delete and Remove act on every selected row.
// A row table shows objects or results and is read-only: a double click or Enter opens the row, the Delete key deletes.
// In a table whose cells are edited (cell_fields), Enter and typing belong to the cell; rows go by its Remove button.
// D863: words in the middle of a table that has no rows; empty words, or a row, take them away.
void setEmptyNote(QTableWidget* table, const QString& words);
QTableWidget* makeRowTable(QWidget* parent, const QString& name, int columns);

// What a column holds: an id or number in tabular digits, a number right-aligned.
enum class CellKind { id, text, number };
// One row: the id of its object, its cells' texts and, if any, every cell's tooltip.
struct TableRow { std::string id; QStringList cells; QString toolTip{}; };
// Shows exactly these rows. Each cell carries its row's id; the rows selected before stay selected by id, the columns
// are fitted, and no selection signal is sent. `readOnly`: the columns whose cells take no edit (none given: as the table is).
void showRows(QTableWidget*, const std::vector<CellKind>& columns, const std::vector<TableRow>& rows, const std::vector<bool>& readOnly = {});

// The one row a selected cell is on; -1 for none or several.
int selectedRow(const QTableWidget*);
// The object id a row's first cell carries (Qt::UserRole); empty for no such row.
std::string rowId(const QTableWidget*, int row);
std::string selectedRowId(const QTableWidget*);               // of selectedRow()
std::vector<std::string> selectedRowIds(const QTableWidget*); // table order
// Selects exactly this row, whole. QTableWidget::selectRow() reads the keyboard: with Ctrl still down from the gesture
// that made the object, it adds the row to the selection, or takes it out.
void selectOneRow(QTableWidget*, int row);
// Selects exactly the rows with these ids, whole; a table rebuilt from the document keeps its selection with it.
void selectRowIds(QTableWidget*, const std::vector<std::string>& ids);

// A double click or Enter opens the row, once (D587); Enter does not reach a dialog's default button. A cell that is
// edited in place keeps its double click (D525).
void openRowOn(QTableWidget*, QObject* receiver, std::function<void()> open);
// The Delete key runs `remove` while it is enabled.
void deleteRowOn(QTableWidget*, QAction* remove);

// A dialog's buttons follow its table: `one` need exactly one selected row, `any` at least one; a disabled table dims both.
void followRows(QTableWidget*, std::vector<QAbstractButton*> one, std::vector<QAbstractButton*> any);
// A Remove button takes away every selected row, then selects the row that took their place, and calls `after`.
void removeRowsOn(QAbstractButton*, QTableWidget*, std::function<void()> after = {});
}
