#pragma once
#include <QString>
#include <functional>
#include <optional>
#include <string>
#include <vector>
class QAbstractButton;
class QTableView;
class QMimeData;
class QObject;
namespace multra {
// D852: Ctrl+V in a table whose cells are edited, from Excel or another table here. table_grid calls it for the table
// with the focus; a field or cell editor that is open keeps its own Ctrl+V.
//   - The block goes in from the top left selected cell, hidden rows and columns passed over; one value fills every
//     selected cell. A first line or column that repeats the table's own headers is left out.
//   - All or nothing: every value is checked first (a number in its field's range, a list's own entry, TRUE or FALSE for
//     a tick), and one that does not fit leaves the table as it was, selects its cell and says why beside it.
//   - An empty value leaves its cell alone. A cell that is not edited passes a figure over (a derived column) and must
//     otherwise say the same (a row's name), so values cannot land on the wrong row.
void pasteIntoTable(QTableView*, const QMimeData*);
// What Ctrl+C puts on the clipboard: tableSelectionText() for Excel, and the cells alone for a table here.
QMimeData* tableSelectionData(const QTableView*);

// Rows past the table's end are made with its own Add button, so a new row is the one the author would add. The row must
// come last: a table that orders its rows reads the button's "multraPasting" and orders them after the paste (D864).
void pasteAddsRows(QTableView*, QAbstractButton* add);
// A table whose cells commit to the document takes a paste as one change (one Undo step) instead of cell by cell.
struct PastedCell { int row{}, column{}; QString text; };
void pasteCommits(QTableView*, std::function<void(const std::vector<PastedCell>&)> commit);
// A number as Excel shows it: 1800, 1,800.5, -3e2; empty for anything else, "0,5" too.
std::optional<double> cellFigure(const QString& text);
// The program's texts for the refusals, while `owner` lives.
void setPasteTexts(QObject* owner, std::function<QString(const std::string&)> text);
}
