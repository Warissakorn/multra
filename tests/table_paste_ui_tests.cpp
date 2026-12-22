#include "../src/shell/editor_window.hpp"
#include "../src/commands/zone_commands.hpp"
#include "../src/project/json.hpp"
#include "../src/shell/table_grid.hpp"
#include "../src/shell/table_paste.hpp"
#include "ui_test_storage.hpp"
#include <nlohmann/json.hpp>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QComboBox>
#include <QDialog>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QMimeData>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QToolTip>
#include <QVBoxLayout>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace multra;
// D852: Ctrl+V from Excel or another table, into a table whose cells are edited: all of it or none.
namespace {
void require(bool ok, const std::string& message) { if (!ok) throw std::runtime_error(message); }
void settle() { QApplication::processEvents(); QTest::qWait(10); }
void excel(const QString& text) { QApplication::clipboard()->setText(text); }
void select(QTableWidget* t, int top, int left, int bottom, int right) {
    t->clearSelection(); t->setCurrentCell(top, left); t->setRangeSelected({top, left, bottom, right}, true); t->setFocus(); settle();
}
void paste(QTableWidget* t) { QToolTip::hideText(); settle(); QTest::keyClick(t, Qt::Key_V, Qt::ControlModifier); settle(); }
// Three rows: a name that is not edited, a number 0..100, a list, a line, a derived figure and a tick.
struct Sheet {
    QDialog dialog; QTableWidget* t{}; QPushButton* add{};
    Sheet() {
        auto* layout = new QVBoxLayout(&dialog); t = new QTableWidget(0, 6, &dialog); layout->addWidget(t);
        t->setHorizontalHeaderLabels({"Name", "Flow", "Colour", "Note", "Sum", "On"});
        add = new QPushButton(&dialog); layout->addWidget(add);
        QObject::connect(add, &QPushButton::clicked, &dialog, [this] { row(QString("r%1").arg(t->rowCount() + 1)); });
        for (int r = 0; r < 3; ++r) add->click();
        dialog.resize(760, 320); dialog.show(); dialog.activateWindow(); require(QTest::qWaitForWindowActive(&dialog), "The dialog is not active"); settle();
    }
    void row(const QString& name) {
        const int r = t->rowCount(); t->insertRow(r);
        auto* label = new QTableWidgetItem(name); label->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable); t->setItem(r, 0, label);
        auto* flow = new QDoubleSpinBox(t); flow->setRange(0, 5000); flow->setValue(r); flow->setSuffix(" veh"); t->setCellWidget(r, 1, flow);
        auto* colour = new QComboBox(t); colour->addItems({"Red", "Amber", "Green"}); t->setCellWidget(r, 2, colour);
        t->setCellWidget(r, 3, new QLineEdit(t));
        auto* sum = new QTableWidgetItem("7"); sum->setFlags(Qt::ItemIsEnabled | Qt::ItemIsSelectable); t->setItem(r, 4, sum);
        t->setCellWidget(r, 5, new QCheckBox(t));
    }
    double flow(int r) const { return qobject_cast<QDoubleSpinBox*>(t->cellWidget(r, 1))->value(); }
    QString colour(int r) const { return qobject_cast<QComboBox*>(t->cellWidget(r, 2))->currentText(); }
    QString note(int r) const { return qobject_cast<QLineEdit*>(t->cellWidget(r, 3))->text(); }
    bool on(int r) const { return qobject_cast<QCheckBox*>(t->cellWidget(r, 5))->isChecked(); }
};
void block() {
    Sheet s;
    select(s.t, 0, 1, 0, 1); excel("1,800.5\tgreen\t\"a \"\"b\"\"\nc\"\r\n12\tAmber\t\r\n"); paste(s.t);
    require(s.flow(0) == 1800.5 && s.flow(1) == 12 && s.flow(2) == 2, "A block of numbers did not go in from the selected cell");
    require(s.colour(0) == "Green" && s.colour(1) == "Amber", "A list did not take its own entries");
    require(s.note(0).startsWith("a \"b\""), "A quoted cell was not read as Excel writes it");
    require(selectedTableRows(s.t) == std::vector<int>{0, 1}, "The pasted block is not selected");
    // An empty cell leaves what is there; one value fills the selection.
    select(s.t, 0, 1, 0, 1); excel("\tRed\n"); paste(s.t);
    require(s.flow(0) == 1800.5 && s.colour(0) == "Red", "An empty cell was not left alone");
    select(s.t, 0, 1, 2, 1); excel("40"); paste(s.t);
    require(s.flow(0) == 40 && s.flow(1) == 40 && s.flow(2) == 40, "One value did not fill the selected cells");
    // The whole line with its name and derived figure, and the headers above it, as copied in Excel.
    select(s.t, 0, 0, 0, 0); excel("Name\tFlow\tColour\tNote\tSum\tOn\nr1\t5\tAmber\tx\t99\tTRUE\n"); paste(s.t);
    require(s.flow(0) == 5 && s.note(0) == "x" && s.on(0) && s.t->item(0, 4)->text() == "7", "A line with headers and a derived figure did not go in");
}
void refusals() {
    Sheet s;
    const auto refused = [&](const QString& text, int row, int column, const std::string& what, const char* why) {
        select(s.t, 0, column, 0, column); excel(text); paste(s.t);
        require(s.flow(0) == 0 && s.flow(1) == 1 && s.flow(2) == 2 && s.colour(0) == "Red" && s.t->rowCount() == 3, what + ": something was pasted");
        require(QToolTip::text().contains(why), what + ": the refusal is not said, but " + QToolTip::text().toStdString());
        require(s.t->currentRow() == row, what + ": the cell at fault is not shown");
    };
    refused("5\tGreen\n6000\tRed\n", 1, 1, "Out of range", "editorPasteBadValue");
    refused("5\tGreen\n0,5\tRed\n", 1, 1, "A decimal comma", "editorPasteBadValue");
    refused("5\tBlue\n", 0, 1, "Not in the list", "editorPasteBadValue");
    refused("r1\t5\nr3\t6\n", 1, 0, "Another row's name", "editorPasteBadValue");
    refused("5\n6\n7\n8\n", 0, 1, "Too many rows", "editorPasteTooLarge");
    refused("1\t2\t3\t4\t5\t6\t7\n", 0, 0, "Too many columns", "editorPasteTooLarge");
    refused("3\n", 0, 4, "A derived figure", "editorPasteReadOnly");
    // With its Add button a table grows, and a bad value among the new rows still leaves it alone.
    pasteAddsRows(s.t, s.add);
    refused("5\n6\n7\n8\nx\n", 2, 1, "A bad value past the end", "editorPasteBadValue");
    select(s.t, 1, 1, 1, 1); excel("5\n6\n7\n8\n"); paste(s.t);
    require(s.t->rowCount() == 5 && s.flow(0) == 0 && s.flow(1) == 5 && s.flow(4) == 8, "The rows past the end were not added");
    s.t->setRowCount(0); s.t->setFocus(); excel("9\n10\n"); // nothing selected: from the first cell, here a name
    paste(s.t); require(s.t->rowCount() <= 1, "Names were pasted over");
}
// A curve's Add puts its point before the last one, not after it; a pasted curve still reads as it was copied.
void curve() {
    QDialog dialog; auto* layout = new QVBoxLayout(&dialog); auto* t = new QTableWidget(0, 2, &dialog); layout->addWidget(t);
    QPushButton add(&dialog);
    const auto point = [&](int at, const QString& x) { t->insertRow(at); t->setItem(at, 0, new QTableWidgetItem(x)); t->setItem(at, 1, new QTableWidgetItem("0")); };
    point(0, "30"); point(1, "90");
    QObject::connect(&add, &QPushButton::clicked, [&] { const int at = std::clamp(t->currentRow(), 0, t->rowCount() - 2); point(at + 1, "?"); t->setCurrentCell(at + 1, 0); });
    pasteAddsRows(t, &add); dialog.show(); dialog.activateWindow(); settle();
    select(t, 0, 0, 0, 0); excel("40\t0\n50\t10\n60\t50\n1,070\t100\n"); paste(t);
    QStringList read; for (int r = 0; r < t->rowCount(); ++r) read << t->item(r, 0)->text() + "/" + t->item(r, 1)->text();
    require(read == QStringList({"40/0", "50/10", "60/50", "1070/100"}), "A longer curve did not go in in order: " + read.join(' ').toStdString());
}
// Between tables here: Excel gets the headers, a table does not.
void ownCells() {
    Sheet from, to; to.dialog.activateWindow(); settle();
    qobject_cast<QDoubleSpinBox*>(from.t->cellWidget(1, 1))->setValue(77);
    from.dialog.activateWindow(); select(from.t, 0, 1, 1, 2); QTest::keyClick(from.t, Qt::Key_C, Qt::ControlModifier); settle();
    require(QApplication::clipboard()->text().startsWith("Flow\tColour\n"), "Excel no longer gets the headers");
    to.dialog.activateWindow(); select(to.t, 1, 1, 1, 1); paste(to.t);
    require(to.flow(1) == 0 && to.flow(2) == 77, "Cells copied here did not go in without their headers");
}
// An OD grid from Excel, with zones named 1 and 2 above and beside.
void namedGrid() {
    QDialog dialog; auto* layout = new QVBoxLayout(&dialog); auto* t = new QTableWidget(2, 2, &dialog); layout->addWidget(t);
    t->setHorizontalHeaderLabels({"1", "2"}); t->setVerticalHeaderLabels({"1", "2"});
    for (int r = 0; r < 2; ++r) for (int c = 0; c < 2; ++c) { auto* f = new QDoubleSpinBox(t); f->setRange(0, 1e6); t->setCellWidget(r, c, f); }
    dialog.show(); dialog.activateWindow(); settle();
    const auto at = [&](int r, int c) { return qobject_cast<QDoubleSpinBox*>(t->cellWidget(r, c))->value(); };
    select(t, 0, 0, 0, 0); excel("O/D\t1\t2\n1\t10\t20\n2\t30\t40\n"); paste(t);
    require(at(0, 0) == 10 && at(0, 1) == 20 && at(1, 0) == 30 && at(1, 1) == 40, "A matrix with its zones did not go in");
    select(t, 0, 0, 0, 0); excel("5\t6\n7\t8\n"); paste(t);
    require(at(0, 0) == 5 && at(1, 1) == 8, "A bare matrix did not go in");
    select(t, 0, 0, 0, 0); excel("O/D\t1\t2\n2\t1\t1\n1\t1\t1\n"); paste(t);
    require(at(0, 0) == 5 && at(1, 1) == 8, "Zones in another order were pasted as if in this one");
}
// A table that commits to the document: one Undo step, all or none.
void document(const std::filesystem::path& data) {
    std::ifstream in(data / "projects/four-leg-signalised.traffic.json"); auto doc = parseDocument(Json::parse(in));
    putStudyPeriod(doc, {"am", "AM", 7 * 3600, 9 * 3600}); putStudyPeriod(doc, {"pm", "PM", 16 * 3600, 18 * 3600});
    QTemporaryDir temp; const auto file = temp.filePath("paste.traffic.json");
    { std::ofstream out(file.toStdString()); out << documentJson(doc).dump(1); }
    EditorWindow w{data}; w.show(); w.openFile(file); settle();
    auto* t = w.findChild<QTableWidget*>("editorPeriodTable"); auto* undo = w.findChild<QAction*>("editorUndo"); require(t && undo, "No period table");
    const auto periods = [&] { return w.history().document().zones.studyPeriods; };
    const auto put = [&](const QString& text) { t->clearSelection(); t->setCurrentCell(0, 0); t->item(0, 0)->setSelected(true); excel(text); pasteIntoTable(t, QApplication::clipboard()->mimeData()); settle(); };
    put("am\tMorning\t10:00:00\t12:00:00\npm\tEvening\t19:00:00\t21:00:00\n");
    require(periods()[0].name == "Morning" && periods()[0].start == 10 * 3600 && periods()[1].end == 21 * 3600, "The periods were not pasted");
    require(w.history().undoName() == "editorEditPeriod", "The paste is not named as the edit");
    undo->trigger(); settle();
    require(periods()[0].name == "AM" && periods()[0].start == 7 * 3600 && periods()[1].name == "PM" && periods()[1].end == 18 * 3600, "The paste was not one Undo step");
    put("am\tMorning\t10:00:00\tnoon\n");
    require(periods()[0].name == "AM" && periods()[0].start == 7 * 3600 && t->item(0, 1)->text() == "AM", "A refused value left part of the paste");
    // The window's texts, not their keys.
    put("zz\tX\n");
    require(!QToolTip::text().isEmpty() && !QToolTip::text().contains("editorPaste") && QToolTip::text().contains("zz"), "The refusal has no text of its own");
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try {
        { EditorWindow recipe{std::filesystem::path(argv[1])}; } // installs the table recipe on the application
        block(); refusals(); curve(); ownCells(); namedGrid(); document(argv[1]);
        std::cout << "table-paste-ui passed\n";
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
    return 0;
}
