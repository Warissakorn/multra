#include "../src/shell/editor_window.hpp"
#include "../src/editor/canvas.hpp"
#include "../src/shell/row_table.hpp"
#include "../src/shell/table_grid.hpp"
#include "ui_test_storage.hpp"
#include <QAction>
#include <QApplication>
#include <QAbstractButton>
#include <QMessageBox>
#include <QTimer>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTest>
#include <QVBoxLayout>
#include <filesystem>
#include <iostream>
#include <stdexcept>
using namespace multra;
// D849: every table selects, copies, opens, deletes and removes by one set of rules (row_table, cell_fields).
namespace {
void require(bool ok, const std::string& message) { if (!ok) throw std::runtime_error(message); }
void settle() { QApplication::processEvents(); QTest::qWait(20); }
QPoint centre(const QTableWidget* t, int row, int column) { return t->visualRect(t->model()->index(row, column)).center(); }
// A real drag from one cell to another, given to the widget under the press as the window gives it.
void drag(QTableWidget* t, std::pair<int, int> from, std::pair<int, int> to) {
    const auto start = centre(t, from.first, from.second), end = centre(t, to.first, to.second);
    QWidget* under = t->viewport()->childAt(start);
    if (!under || under->objectName() == "editorTableSelectionOutline") under = t->viewport();
    const auto send = [&](QEvent::Type type, QPoint at, Qt::MouseButton button, Qt::MouseButtons buttons) {
        QMouseEvent event(type, QPointF(under->mapFrom(t->viewport(), at)), t->viewport()->mapToGlobal(QPointF(at)), button, buttons, Qt::NoModifier);
        QApplication::sendEvent(under, &event); };
    send(QEvent::MouseButtonPress, start, Qt::LeftButton, Qt::LeftButton);
    for (int step = 1; step <= 4; ++step) send(QEvent::MouseMove, start + (end - start) * step / 4, Qt::NoButton, Qt::LeftButton);
    send(QEvent::MouseButtonRelease, end, Qt::LeftButton, Qt::NoButton);
    settle();
}
// Every table of the window selects blocks; none keeps a selection rule of its own.
void windowTables(EditorWindow& w) {
    int seen = 0;
    for (auto* t : w.findChildren<QTableWidget*>()) {
        require(t->selectionMode() == QAbstractItemView::ExtendedSelection, t->objectName().toStdString() + " does not select a block of cells");
        ++seen;
    }
    require(seen > 25, "The window's tables were not found");
}
// An object table: drag, copy, what the toolbar offers, and Delete on every selected row as one Undo step.
void objectTable(EditorWindow& w) {
    const auto link = w.history().document().network.links.front();
    for (int i = 0; i < 3; ++i) {
        MeasurementLine line; line.point = ControlPoint{{link.id, link.lanes.front().id, {}, {}, {}}, 5.0 + 5 * i};
        w.canvas()->hooks.counterDraftCommitted({line}); settle();
    }
    auto* t = w.findChild<QTableWidget*>("editorCounterTable"); auto* edit = w.findChild<QAction*>("editorEditCounter");
    auto* remove = w.findChild<QAction*>("editorDeleteCounter");
    require(t && edit && remove && t->rowCount() == 3 && t->isVisible(), "The counters are not on show");
    t->clearSelection(); settle();
    require(!edit->isEnabled() && !remove->isEnabled(), "Edit or Delete is offered with no row selected");
    QTest::mouseClick(t->viewport(), Qt::LeftButton, {}, centre(t, 0, 1)); settle();
    require(edit->isEnabled() && remove->isEnabled(), "Edit and Delete are not offered on one row");
    drag(t, {0, 0}, {1, 1});
    require(t->selectionModel()->selectedIndexes().size() == 4, "A drag did not select a block of an object table");
    require(!edit->isEnabled() && remove->isEnabled(), "On two rows Edit is offered, or Delete is not");
    QTest::keyClick(t, Qt::Key_C, Qt::ControlModifier);
    require(QApplication::clipboard()->text().contains(t->item(0, 0)->text() + '\t' + t->item(0, 1)->text()), "Ctrl+C did not copy the block");
    const auto left = t->item(2, 0)->text();
    QTimer::singleShot(0, [] { if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) box->button(QMessageBox::Yes)->click(); }); // D891: two rows are asked for
    QTest::keyClick(t, Qt::Key_Delete); settle();
    require(t->rowCount() == 1 && t->item(0, 0)->text() == left, "The Delete key did not delete both selected rows");
    require(selectedTableRows(t).empty() && !remove->isEnabled(), "A row the author never chose was left selected after Delete");
    w.findChild<QAction*>("editorUndo")->trigger(); settle();
    require(w.history().document().network.queueCounters.size() == 3, "Deleting two rows was not one Undo step");
}
// Dialog tables: a drag over cells that hold fields, Remove on every selected row, buttons that follow the rows.
void dialogTable() {
    QDialog dialog; auto* layout = new QVBoxLayout(&dialog);
    auto* t = new QTableWidget(4, 2, &dialog); layout->addWidget(t);
    for (int r = 0; r < 4; ++r) {
        auto* spin = new QDoubleSpinBox(t); spin->setValue(r); t->setCellWidget(r, 0, spin);
        auto* combo = new QComboBox(t); combo->addItems({"a", "b"}); t->setCellWidget(r, 1, combo);
    }
    auto* remove = new QPushButton(&dialog); layout->addWidget(remove); int told = 0;
    removeRowsOn(remove, t, [&] { ++told; });
    dialog.resize(420, 320); dialog.show(); dialog.activateWindow(); require(QTest::qWaitForWindowActive(&dialog), "The dialog is not active"); settle();
    t->clearSelection();
    require(!remove->isEnabled(), "Remove is offered with no row selected");
    drag(t, {1, 0}, {2, 1});
    require(t->selectionModel()->selectedIndexes().size() == 4 && selectedTableRows(t) == std::vector<int>{1, 2}, "A drag over fields did not select their cells");
    require(!qobject_cast<QDoubleSpinBox*>(t->cellWidget(1, 0))->hasFocus() && t->hasFocus(), "A drag over fields opened one");
    QTest::mouseClick(t->cellWidget(3, 0), Qt::LeftButton, Qt::ShiftModifier); settle();
    require(selectedTableRows(t) == std::vector<int>{1, 2, 3}, "Shift+click on a field did not extend the selection");
    QTest::mouseClick(t->cellWidget(0, 1), Qt::LeftButton, {}); QTest::mouseClick(t->cellWidget(2, 0), Qt::LeftButton, Qt::ControlModifier); settle();
    require(selectedTableRows(t) == std::vector<int>{0, 2}, "Ctrl+click on a field did not add its cell");
    drag(t, {1, 0}, {2, 1});
    remove->click(); settle();
    require(t->rowCount() == 2 && told == 1 && qobject_cast<QDoubleSpinBox*>(t->cellWidget(1, 0))->value() == 3, "Remove did not take the selected rows");
    require(selectedTableRows(t) == std::vector<int>{1}, "The row after the removed ones is not selected");
    t->setEnabled(false); require(!remove->isEnabled(), "Remove is offered on a disabled table");
    t->setEnabled(true); require(remove->isEnabled(), "Remove did not come back with its table");
}
// A row chosen by the program is the only one, though Ctrl is still down from the gesture that made its object.
void programChoice() {
    QTableWidget t(3, 2); t.show(); settle();
    for (int r = 0; r < 3; ++r) for (int c = 0; c < 2; ++c) t.setItem(r, c, new QTableWidgetItem("x"));
    QTest::mouseClick(t.viewport(), Qt::LeftButton, Qt::ControlModifier, centre(&t, 0, 0)); settle();
    selectOneRow(&t, 2);
    require(selectedTableRows(&t) == std::vector<int>{2}, "Ctrl held down kept another row selected");
}
// Rows shown again keep the selection by id, not by place, and say nothing; each kind of column has its look.
void shownRows() {
    QWidget parent; auto* t = makeRowTable(&parent, "rows", 3); int told = 0;
    const std::vector<CellKind> kinds{CellKind::id, CellKind::text, CellKind::number};
    showRows(t, kinds, {{"a", {"a", "A", "1"}}, {"b", {"b", "B", "2"}, "tip"}});
    require(rowId(t, 1) == "b" && t->item(1, 2)->data(Qt::UserRole).toString() == "b", "A cell does not carry its row's id");
    require(t->item(1, 1)->toolTip() == "tip" && t->item(0, 1)->toolTip().isEmpty(), "A row's tooltip is not its own");
    require(t->item(0, 2)->textAlignment() & Qt::AlignRight && !(t->item(0, 0)->textAlignment() & Qt::AlignRight), "Only a number is right-aligned");
    require(t->item(0, 0)->font() == t->item(0, 2)->font() && t->item(0, 0)->font() != t->item(0, 1)->font(), "An id is not in tabular digits");
    selectOneRow(t, 1);
    QObject::connect(t, &QTableWidget::itemSelectionChanged, [&] { ++told; });
    showRows(t, kinds, {{"b", {"b", "B", "2"}}, {"c", {"c", "C", "3"}}});
    require(selectedRowIds(t) == std::vector<std::string>{"b"} && told == 0, "Rows shown again lost the selected object, or signalled");
    showRows(t, kinds, {{"c", {"c", "C", "3"}}});
    require(selectedRowIds(t).empty(), "A row whose object went left its neighbour selected");
}
// Enter on a read-only row opens it and does not confirm the dialog around it.
void enterInDialog() {
    QDialog dialog; auto* layout = new QVBoxLayout(&dialog);
    auto* t = makeRowTable(&dialog, "rows", 2); layout->addWidget(t); t->setRowCount(2);
    for (int r = 0; r < 2; ++r) for (int c = 0; c < 2; ++c) t->setItem(r, c, new QTableWidgetItem("x"));
    auto* box = new QDialogButtonBox(QDialogButtonBox::Ok, &dialog); layout->addWidget(box); box->button(QDialogButtonBox::Ok)->setDefault(true);
    QObject::connect(box, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    int opened = 0; openRowOn(t, &dialog, [&] { ++opened; });
    dialog.show(); settle(); t->setCurrentCell(1, 0); t->setFocus(); settle();
    QTest::keyClick(t, Qt::Key_Return); settle();
    require(opened == 1 && dialog.isVisible(), "Enter on a row did not open it, or confirmed the dialog");
    QTest::mouseClick(t->viewport(), Qt::LeftButton, {}, centre(t, 1, 0)); // QTest sends no first press with a double click
    QTest::mouseDClick(t->viewport(), Qt::LeftButton, {}, centre(t, 1, 0)); settle();
    require(opened == 2, "A double click did not open the row once");
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try {
        const std::filesystem::path data(argv[1]);
        EditorWindow w(data); w.resize(1600, 1000); w.show();
        w.openFile(QString::fromStdString((data / "scenarios/crossing.json").string())); settle();
        windowTables(w); objectTable(w); dialogTable(); programChoice(); shownRows(); enterInDialog();
        std::cout << "row-table-ui passed\n";
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
    return 0;
}
