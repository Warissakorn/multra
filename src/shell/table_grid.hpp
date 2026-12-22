#pragma once
#include <QLine>
#include <QString>
#include <vector>
class QAbstractItemView;
class QModelIndex;
class QTableView;
namespace multra {
// The spreadsheet behaviour every table view gets with the table recipe (D490): a numbered row
// header, Ctrl+C / Ctrl+V (table_paste) / Ctrl+A that a window shortcut cannot take from a focused table, and
// cell-by-cell selection in a table that allows several selected cells (a single-selection table
// keeps selecting its row). Idempotent; applyTableRecipe calls it.
void makeSpreadsheetTable(QTableView* table);
// The rows holding at least one selected cell, ascending and without repeats. Use this, not
// selectionModel()->selectedRows(), which returns only rows with every cell selected.
std::vector<int> selectedTableRows(const QAbstractItemView* view);
// The selection as Excel reads it from the clipboard: tab-separated, one line per row, the
// column headers first; the bounding block of the selected cells with unselected cells empty,
// hidden rows and columns left out, and row labels first when the table names its rows.
// Without `headers`, the cells alone.
QString tableSelectionText(const QTableView* table, bool headers = true);
// What the cell shows: the field set on it first, else its text, else its tick as TRUE or FALSE.
QString tableCellText(const QTableView* table, const QModelIndex& index);
// D605 (owner, E35): the outline Excel draws around a selection -- every edge of a selected cell
// whose neighbour across it is not selected (hidden rows and columns skipped), in viewport pixels.
// A block gives its perimeter only; the overlay of makeSpreadsheetTable draws these over a tint.
std::vector<QLine> tableSelectionOutline(const QTableView* table);
}
