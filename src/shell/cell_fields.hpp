#pragma once
#include <QObject>
#include <QString>

namespace multra {
// D779: everything a widget set on a table cell does, in one place. A field (line edit, list or number box set
// on a cell) is edited as Excel edits a cell (D770, D771, D778): a click selects the cell; a double click, F2 or
// typing makes the field the editor (typing replaces the value), Alt+Down or F4 opens a list; Enter keeps the
// value and Esc restores it, both back to the selected cell; the pointer alone selects nothing. Any other widget
// on a cell (a tick, a button, a delegate's editor) makes its cell current when clicked or focused (D681: by the
// table's own record). A field widens its column to the field's width (D683). Installed on the application by
// installEditorInteraction(), after the general rules, so it sees a cell's events first.
class CellFields : public QObject {
public:
    using QObject::QObject;
protected:
    bool eventFilter(QObject* object,QEvent* event) override;
};
// The style sheet's rules for a field on a cell and a delegate's editor (F8, D683, D765), with the editor
// style's @tokens, placed by editorStyleSheet() where they always stood.
QString cellFieldStyle();
// The minimum width a field asks for (EditorInteraction sets it; a field on a cell widens its column to it).
int fieldMinimumWidth(const QWidget* field);
}
