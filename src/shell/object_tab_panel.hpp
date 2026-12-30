#pragma once
#include "confirm.hpp"
#include "object_tab.hpp"
#include "object_tab_context.hpp"
#include "object_table.hpp"
#include "row_table.hpp"
#include <QAction>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QWidget>
#include <functional>
#include <map>
#include <string>
#include <utility>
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
    void invalidate() { tab_.invalidate(); if (objects_) objects_->invalidate(); }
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
        if (objects_) return objects_->selectRow(id); // clears a filter that hides it
        for (int r = 0; tab_.table && r < tab_.table->rowCount(); ++r)
            if (rowId(tab_.table, r) == id) { selectOneRow(tab_.table, r); return true; }
        return false;
    }
    // The tab's own Delete on these objects, asking where it asks (the canvas menu's Delete).
    void deleteObjects(const std::vector<std::string>& ids) { if (remove_ && !ids.empty()) remove_(ids); }
protected:
    ObjectTabPanel(QWidget* parent, ObjectTabContext context) : QWidget(parent), context_(std::move(context)) {}
    // D522: this tab's selection follows a canvas selection being cleared (the tabs whose objects the
    // canvas selects; the others keep their row, as before).
    void followCanvasClear() { if (context_.selectionHub) context_.selectionHub->onCleared([this] { clearSelection(); }); }
    // A toolbar button takes no focus, so a click on one gives it to the scroll area around the page; the table's keys
    // (Enter, Delete, P) then did nothing until a row was clicked again (D895).
    QAction* action(const std::string& key, const std::function<void()>& run) {
        return actions_[key] = context_.action(key, [this, run] {
            run();
            if (auto* at = window()->focusWidget(); tab_.table && tab_.table->isVisible() && at && at->isAncestorOf(tab_.table)) tab_.table->setFocus();
        });
    }
    QString text(const std::string& key) const { return context_.text(key); }
    // The tab's table; the panel's own row signals are connected after it, so they see the actions already followed.
    QTableWidget* rowTable(const QString& name, const std::vector<CellKind>& columns) {
        followTable(makeRowTable(this, name, static_cast<int>(columns.size())), columns); return tab_.table;
    }
    // The tab's table as an ObjectTable (D525), which has its own headers and rows; the panel calls translate() and refresh() on it.
    ObjectTable* objectTable(const QString& name, ObjectTableModel model) {
        objects_ = new ObjectTable(this, context_, std::move(model), name); followTable(objects_->table(), {}); return objects_;
    }
    void refreshObjects() { objects_->refresh(); updateRowActions(); }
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
        remove_ = remove;
        delete_ = action(key, [this] { deleteObjects(selectedIds()); });
        deleteRowOn(tab_.table, delete_);
        updateRowActions(); return delete_;
    }
    // Several rows are asked for once: Ctrl+A and Delete, which empties a spreadsheet's cells, took a whole table (D891).
    bool mayDelete(const std::string& key, const std::vector<std::string>& ids) {
        return ids.size() < 2 || confirm(this, context_.text, key, text("editorDeleteRowsWarning").arg(ids.size()));
    }
    // The usual delete: each selected object, one Undo step; one refusal leaves them all (D385).
    QAction* deleteEach(const std::string& key, const std::function<void(ProjectDocument&, const std::string& id)>& remove) {
        return deleteAction(key, [this, key, remove](const auto& ids) {
            if (!mayDelete(key, ids)) return;
            context_.execute(key, [&](auto& d) { for (const auto& id : ids) remove(d, id); }); });
    }
    // deleteEach() for objects that others follow (a route's inputs): one question for all the rows first.
    QAction* deleteEachAsked(const std::string& key, const std::function<void(ProjectDocument&, const std::string& id)>& remove) {
        return deleteAction(key, [this, key, remove](const auto& ids) {
            if (!confirm(this, context_.text, key, text("editorDeleteDemandWarning").arg(ids.size()))) return;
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
    ObjectTable* objects_{};
    std::map<std::string, QAction*> actions_;
private:
    std::vector<CellKind> columns_;
    std::function<void(const std::vector<std::string>&)> remove_;
    QAction *edit_{}, *delete_{};
};
}
