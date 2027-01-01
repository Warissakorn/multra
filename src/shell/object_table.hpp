#pragma once
#include "object_columns.hpp"
#include "object_tab_context.hpp"
#include <QWidget>
#include <cstdint>
#include <string>
#include <vector>

class QAbstractItemView;
class QLineEdit;
class QMenu;
class QTableWidget;
namespace multra {
// D525 (docs/plans/OBJECT_TABLE.md): one object tab's table, built from its columns' metadata. It
// owns the headers, the rows (rebuilt when the revision moves), the id on every cell, the kept
// selection and the cell formats; the panel keeps its toolbar, actions and dialogs.
class ObjectTable final : public QWidget {
public:
    ObjectTable(QWidget* parent, ObjectTabContext, ObjectTableModel, const QString& objectName);
    QTableWidget* table() const { return table_; }
    void translate();  // headers; the rows follow on the next refresh
    void refresh();    // rebuilds when the revision moved or the row count differs
    void invalidate() { revision_ = UINT64_MAX; }
    bool stale() const;
    bool selectRow(const std::string& id);     // false when no row has it
    void clearSelection();
    // Selects exactly the rows whose objects are in the canvas's `selection`, and sends no signal. A row the filter hides
    // is shown when that selection is new; one hidden by its own edit since stays hidden.
    void follow(const std::vector<std::string>& selection);
    // In-place edit (D525): whether a column's cells take an edit; a double-click elsewhere is the panel's.
    bool editable(int column) const;
    // Hide and show columns (D525): the header's menu (right-click), one checkable entry per column;
    // the id column cannot be hidden. The choice lasts for the session.
    void setColumnShown(const std::string& key, bool shown);
    bool columnShown(const std::string& key) const;
    QMenu* columnMenu() const { return columnMenu_; }
    // Row filter (D525): the field above the table hides the rows where no shown cell contains its
    // text (ignoring case); rows are never reordered. selectRow() clears it when the row is hidden.
    QLineEdit* filter() const { return filter_; }
private:
    void applyFilter();
    void goDown(int row, int column); // Enter in a cell editor, as in Excel; a refused edit stays on its cell
    void widenChanged(const std::vector<TableRow>& before);
    bool refused_{};
    std::vector<std::string> followed_;
    void commit(const std::string& id, int column, const QString& text);
    std::vector<TableRow> shown_; // the texts the cells were built with, to tell an edit from none
    ObjectTabContext context_;
    ObjectTableModel model_;
    QTableWidget* table_{};
    std::uint64_t revision_{UINT64_MAX};
    QMenu* columnMenu_{};
    QLineEdit* filter_{};
};
}
