# Contract: the metadata-driven object table (ObjectTable, D525)

2026-11-12. The owner asked for object lists as Vissim and SUMO build them: each object type
declares its columns, and one table serves every type. This contract fixed that table before any
code, with Study periods as the pilot. On 2026-12-27 the owner accepted it: "ย้ายตาราง คงการลบ Connector ตามแนะนำ"
(D890).

## Where the tabs are

| Tabs | State |
|---|---|
| Study periods, Link types, Modes, Speed decisions, Reduced-speed areas, Queue counters, Travel-time sections, Routes, Vehicle inputs, Routing decisions, OD matrices, Signal controllers, Detectors, Cross-sections, Street segments, Zones | On `ObjectTable` |
| Links, Connectors, Signal heads (`NetworkTables`) | On `ObjectTable`; the canvas's selection is theirs (`follow()`) |
| Conflict groups, the Nodes Study-area tick, Zones' connector table | Not one object per row: they wait for a revision of this contract |

## Owner's choices for the first version

1. The table looks as it does now (rows, headers, formats, selection).
2. Cells can be edited in place.
3. Columns can be hidden and shown.
4. Rows can be filtered.

Header sorting stays out (D490: code writes rows by position).

## Column metadata (`src/shell/object_columns.hpp`)

```cpp
enum class CellKind { id, text, number };   // id, number: tabular digits; number right-aligned
template <class T> struct ObjectColumn {
    std::string key;     // stable attribute name ("name", "start"); the column's identity
    std::string header;  // locale key of the header ("editorColumnName")
    CellKind kind;
    std::function<QString(const T&)> display;
    // Empty: read-only. Otherwise an in-place edit: one History step named `undo`; it may throw
    // (a parse or validation refusal), and the cell then shows the stored value again.
    std::function<void(ProjectDocument&, const std::string& id, const QString&)> edit;
    std::string undo;
};
template <class T> struct ObjectTableSpec {
    std::function<const std::vector<T>&(const ProjectDocument&)> objects;
    std::function<std::string(const T&)> id;
    std::vector<ObjectColumn<T>> columns;
};
```

## ObjectTable (`src/shell/object_table.hpp`)

A widget that holds the tab's existing `QTableWidget`, so object names and every test that finds
it are unchanged. Typed rows reach it as `{id, cells}` through a template adapter.

**Owns:** headers and their translation; rebuilding the rows only when the revision moves or the
row count differs (the `ObjectTab` rule); the id in `Qt::UserRole` on every cell; keeping the
selected id across a rebuild; formatting by `CellKind`; `fitTableColumns`; `selected()`,
`selectedIds()`, `selectRow(id)`, `clearSelection()`, as `ObjectTabPanel`'s.

**Stays with the panel:** its toolbar, actions and their enabled states; its dialogs; a
double-click on a read-only cell, which opens the dialog as now.

**In-place edit:** only a cell whose column has `edit` is editable (double-click, F2 or typing).
Committing runs the window's `execute(undo, ...)`, one Undo step. A refusal shows its error as the
window does and the cell shows the stored value again. An unchanged text commits nothing.
Enter commits and goes to the same column of the next row shown, as in Excel; it stays on the last
row and on a refused cell (D890). A number is read as a paste reads it (`1,800`) and refused outside
its dialog's range. An installed catalog's cells (`ObjectTableModel::owned`) take no edit until the
project owns it.

**The canvas's selection** (Links, Connectors, Signal heads, Detectors): `follow()` selects its rows
without sending a signal. A row the filter hides is shown, the filter cleared, when the canvas picks
it anew; a row whose own edit took it out of the filter stays hidden.

**Column width:** a longer text, or a new object's, widens its column up to the 320 px cap, or past it where the table has room (D890);
otherwise the width stays the user's.

**Hide and show columns:** right-click a header for a checkable list of the columns (titled by
`editorTableColumns`). The id column cannot be hidden. The choice lasts for the session, per
table. Copy already leaves hidden columns out (`tableSelectionText`).

**Row filter:** a field above the table, named after it with `Filter` appended, placeholder
`editorTableFilter`. It hides the rows where no visible cell contains the text, ignoring case,
and never reorders rows. A hidden row loses its selection. `selectRow(id)` from outside (canvas,
diagnostics) clears the filter first, so a selected row is always visible.

## Out of scope

Sorting; column choices saved in the project. A list cell (a Mode's composition, a Link type's VDF)
is still changed in the dialog.

## Moving a tab

One tab per commit: `objectTable(name, objectTableModel(...))` in its panel in place of `rowTable`,
`fieldEdit` for each column edited in place, and its checks in `checkMovedTables` of
`tests/object_table_ui_tests.cpp`. A double click on an edited cell opens the cell, not the dialog.
A tab whose cells need the whole document at once gives its `ObjectTableModel` its own `rows`
(`tableRows()`) instead of a spec's `display`.

Return to [the plans index](README.md).
