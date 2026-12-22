#pragma once
#include "object_tab.hpp"
#include "object_tab_context.hpp"
#include "row_table.hpp"
#include <QAction>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QWidget>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace multra {
// D521: the base of an object tab's panel. It keeps the context, the table and revision, and the
// panel's own actions by key (registered with the window through the context), so a tab's code reads
// as it did on the window: action(), text(), actions_.at(key).
// D849: it also owns what every object tab's rows do. rowTable() builds the table; editAction() is the toolbar's Edit, a
// double click and Enter; deleteAction() is Delete and the Delete key, on every selected row as one Undo step. Both
// follow the selection by themselves. A panel's refresh() asks stale() and hands showRows() its rows; that keeps the
// selection, formats the cells and leaves the actions right.
class ObjectTabPanel : public QWidget {
public:
    void invalidate() { tab_.invalidate(); }
    QTableWidget* table() const { return tab_.table; }
    // Clears both selection and current row, signals blocked: table commands must not revive an old target.
    void clearSelection() {
        if (!tab_.table) return;
        const QSignalBlocker block(tab_.table);
        tab_.table->clearSelection(); tab_.table->setCurrentItem(nullptr);
        updateRowActions();
    }
    // The id of the one selected row; empty for none or several.
    std::string selected() const { return tab_.table ? selectedRowId(tab_.table) : std::string{}; }
    std::vector<std::string> selectedIds() const { return tab_.table ? selectedRowIds(tab_.table) : std::vector<std::string>{}; }
    // Selects the row whose id is `id`; false when no row has it.
    bool selectRow(const std::string& id) {
        for (int r = 0; tab_.table && r < tab_.table->rowCount(); ++r)
            if (rowId(tab_.table, r) == id) { selectOneRow(tab_.table, r); return true; }
        return false;
    }
protected:
    ObjectTabPanel(QWidget* parent, ObjectTabContext context) : QWidget(parent), context_(std::move(context)) {}
    // D522: this tab's selection follows a canvas selection being cleared (the tabs whose objects the
    // canvas selects; the others keep their row, as before).
    void followCanvasClear() { if (context_.selectionHub) context_.selectionHub->onCleared([this] { clearSelection(); }); }
    QAction* action(const std::string& key, const std::function<void()>& run) { return actions_[key] = context_.action(key, run); }
    QString text(const std::string& key) const { return context_.text(key); }
    // The tab's table; the panel's own row signals are connected after it, so they see the actions already followed.
    QTableWidget* rowTable(const QString& name, const std::vector<CellKind>& columns) {
        followTable(makeRowTable(this, name, static_cast<int>(columns.size())), columns); return tab_.table;
    }
    void followTable(QTableWidget* table, const std::vector<CellKind>& columns) {
        tab_.table = table; columns_ = columns;
        connect(table, &QTableWidget::itemSelectionChanged, this, [this] { updateRowActions(); });
    }
    // Whether the rows are older than the document, or are not `count` (when given).
    bool stale(std::size_t count) const { return stale() || tab_.table->rowCount() != static_cast<int>(count); }
    bool stale() const { return tab_.revision != context_.revision(); }
    void showRows(const std::vector<TableRow>& rows) {
        multra::showRows(tab_.table, columns_, rows);
        tab_.revision = context_.revision();
        updateRowActions();
    }
    QAction* editAction(const std::string& key, const std::function<void(const std::string& id)>& edit) {
        edit_ = action(key, [this, edit] { if (const auto id = selected(); !id.empty()) edit(id); });
        openRowOn(tab_.table, this, [this] { edit_->trigger(); });
        updateRowActions(); return edit_;
    }
    QAction* deleteAction(const std::string& key, const std::function<void(const std::vector<std::string>& ids)>& remove) {
        delete_ = action(key, [this, remove] { if (const auto ids = selectedIds(); !ids.empty()) remove(ids); });
        deleteRowOn(tab_.table, delete_);
        updateRowActions(); return delete_;
    }
    // The usual delete: each selected object, one Undo step; one refusal leaves them all (D385).
    QAction* deleteEach(const std::string& key, const std::function<void(ProjectDocument&, const std::string& id)>& remove) {
        return deleteAction(key, [this, key, remove](const auto& ids) {
            context_.execute(key, [&](auto& d) { for (const auto& id : ids) remove(d, id); }); });
    }
    void updateRowActions() {
        const bool may = !rowsEditable_ || rowsEditable_();
        if (edit_) edit_->setEnabled(may && !selected().empty());
        if (delete_) delete_->setEnabled(may && !selectedIds().empty());
    }
    std::function<bool()> rowsEditable_; // unset: always. An installed catalog's rows are read-only.
    ObjectTabContext context_;
    ObjectTab tab_;
    std::map<std::string, QAction*> actions_;
private:
    std::vector<CellKind> columns_;
    QAction *edit_{}, *delete_{};
};
}
