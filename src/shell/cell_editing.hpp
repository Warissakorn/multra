#pragma once
#include <QObject>

namespace multra {
// D770 (owner: "แบบ Excel"): a line edit, combo or spin box set on a table cell is edited as Excel edits a
// cell. A click selects the cell (the table's current-cell frame); a double click, F2 or typing makes the
// field the editor (typing replaces the value); Enter keeps the value and Esc restores it, both back to the
// selected cell. Focus that reaches a field any other way (Tab, the view moving its current cell) selects
// the cell instead. Installed on the application by installEditorInteraction().
class CellEditing : public QObject {
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject* object,QEvent* event) override;
};
}
