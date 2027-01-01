#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "../src/commands/detector_commands.hpp"
#include "../src/commands/street_segment_commands.hpp"
#include "../src/commands/zone_commands.hpp"
#include "../src/shell/link_types_panel.hpp"
#include "../src/project/json.hpp"
#include "../src/project/mode_codec.hpp"
#include "../src/project/demand_catalog.hpp"
#include <nlohmann/json.hpp>
#include <QAbstractItemView>
#include <QAction>
#include <QLabel>
#include <QApplication>
#include <QLineEdit>
#include <QClipboard>
#include <QDialog>
#include <QDialogButtonBox>
#include <QMessageBox>
#include <QPushButton>
#include <QTimer>
#include <QToolButton>
#include <QMenu>
#include "../src/shell/table_grid.hpp"
#include "../src/shell/object_table.hpp"
#include "../src/shell/row_table.hpp"
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTest>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <string_view>
using namespace multra;
// D525 (docs/plans/OBJECT_TABLE.md): the metadata-driven object table, piloted on Study periods:
// rows and headers as before, in-place edit as one Undo step, a refused edit reverting.
namespace {
void require(bool ok, const char* message) { if (!ok) { std::cerr << message << "\n"; throw std::runtime_error(message); } }
void settle() { for (int i = 0; i < 3; ++i) QApplication::processEvents(); }
void typeInto(QTableWidget* table, int row, int column, const char* text) {
    table->setCurrentCell(row, column); table->editItem(table->item(row, column)); settle();
    auto* editor = table->viewport()->findChild<QLineEdit*>(); require(editor, "No cell editor");
    editor->setText(text); QTest::keyClick(editor, Qt::Key_Return); settle();
}
// The tables moved after the pilot: each has the filter, takes its edits as one step named as its dialog's, and refuses as it does.
// Links and the canvas share one selection: Enter takes it down a row, and a row the filter hides is shown when the canvas picks it.
void checkCanvasSelection(const std::filesystem::path& data) {
    EditorWindow w{data}; w.show(); settle();
    w.openFile(QString::fromStdString((data / "projects/four-leg-signalised.traffic.json").string())); settle();
    auto* table = w.findChild<QTableWidget*>("editorLinkTable"); auto* filter = w.findChild<QLineEdit*>("editorLinkTableFilter");
    const auto id = [&](int row) { return rowId(table, row); };
    require(table->rowCount() >= 4, "Setup: too few links");
    selectOneRow(table, 0); settle(); require(w.canvas()->selected() == id(0), "A row did not select its Link");
    typeInto(table, 0, 1, "Named 0");
    require(w.canvas()->selection() == std::vector{id(1)} && table->currentRow() == 1, "Enter did not take the canvas's selection down a row");
    typeInto(table, 1, 1, "Named 1"); typeInto(table, 3, 1, "Named 3");
    filter->setText("named"); settle();
    require(!table->isRowHidden(0) && table->isRowHidden(2) && !table->isRowHidden(3), "Setup: the filter");
    typeInto(table, 1, 1, "Other"); // no longer matches: hidden, and Enter still goes to the next row shown
    require(filter->text() == "named" && table->isRowHidden(1), "An edit cleared the filter");
    require(table->currentRow() == 3 && w.canvas()->selection() == std::vector{id(3)}, "Enter did not go to the next row shown");
    w.canvas()->select(id(2)); settle();
    require(filter->text().isEmpty() && selectedRowIds(table) == std::vector{id(2)} && w.canvas()->selected() == id(2), "The canvas's Link stayed behind the filter");
    // D891: names pasted onto cells that have none.
    require(!w.history().document().network.links.empty() && table->rowCount() >= 6, "Setup: too few links");
    for (int r : {4, 5}) typeInto(table, r, 1, "");
    require(table->item(4, 1)->text().isEmpty() && table->item(5, 1)->text().isEmpty(), "Setup: the names are not empty");
    QApplication::clipboard()->setText("Pasted 4\nPasted 5"); table->setCurrentCell(4, 1); table->setFocus(); QTest::keySequence(table, QKeySequence::Paste); settle();
    require(table->item(4, 1)->text() == "Pasted 4" && table->item(5, 1)->text() == "Pasted 5", "Names were not pasted onto empty cells");
    filter->setText("named"); settle();
    require(selectedRowIds(table).empty() && w.canvas()->selection().empty(), "A row the filter hid kept the canvas's selection");
}
void checkMovedTables(const std::filesystem::path& data) {
    std::ifstream in(data / "projects/four-leg-signalised.traffic.json"); auto doc = parseDocument(Json::parse(in));
    const auto& link = doc.network.links.front();
    putTravelTimeSection(doc, {"s1", "North", {link.id, 5}, {link.id, 20}});
    putQueueCounter(doc, {"q1", "Queue", {{doc.network.signalHeads.front().id, std::nullopt}}});
    auto& demand = *doc.definition;
    const auto type = resolveDemandCatalog(demand, data).vehicleTypes.front().id;
    putSpeedDecision(doc, {"v1", "Slow", link.id, 5, {{type, 8, 10}}});
    ReducedSpeedAreaSpec area; area.id = "a1"; area.name = "Curve"; area.linkId = link.id; area.from = 2; area.to = 9; area.speeds = {{type, 5, 6}};
    putReducedSpeedArea(doc, area);
    demand.modes = modesOf(resolveModes(demand, data)); demand.externalModes = false;
    RoutingDecision decision; decision.id = "d1"; decision.name = "Split";
    decision.routes.push_back({demand.routes.front().id, 1}); putRoutingDecision(doc, decision);
    putZone(doc, {"z1", "Home", {{0, 0}, {10, 0}, {10, 10}}});
    StreetSegment road; road.id = "road1"; road.name = "Main"; road.centreline = {{0, 50}, {80, 50}}; putStreetSegment(doc, road);
    CrossSection section{"x1", "Two lanes", 2, 1, 1, 3.5, {}, 0, std::nullopt, "test", std::nullopt}; putCrossSection(doc, section, {});
    NetworkDetector zone; zone.id = "det1"; zone.name = "Loop"; zone.lane = {link.id, link.lanes.front().id}; zone.position = 1; zone.length = 2; putDetector(doc, zone);
    QTemporaryDir temp; const auto file = temp.filePath("moved.traffic.json");
    { std::ofstream out(file.toStdString()); out << documentJson(doc).dump(1); }
    EditorWindow w{data}; w.show(); settle(); w.openFile(file); settle();
    auto* undo = w.findChild<QAction*>("editorUndo");
    const auto tableOf = [&](const char* name) {
        auto* table = w.findChild<QTableWidget*>(name); require(table && table->rowCount() > 0, (std::string("No rows in ") + name).c_str());
        require(w.findChild<QLineEdit*>(QString(name) + "Filter"), "A moved table has no filter"); return table; };
    for (const auto& [name, step] : {std::pair{"editorLinkTable", "editorName"}, {"editorConnectorTable", "editorName"}, {"editorSignalTable", "editorName"},
                                     {"editorSectionTable", "editorEditSection"}, {"editorCounterTable", "editorEditCounter"},
                                     {"editorSpeedDecisionTable", "editorEditSpeedDecision"}, {"editorReducedSpeedAreaTable", "editorEditReducedSpeedArea"},
                                     {"editorModeTable", "editorEditMode"}, {"editorDecisionTable", "editorEditDecision"},
                                     {"editorProgramTable", "editorEditController"}, {"editorZoneTable", "editorEditZone"},
                                     {"editorStreetSegmentTable", "editorEditStreetSegment"}, {"editorCrossSectionTable", "editorEditCrossSection"},
                                     {"editorDetectorTable", "editorEditDetector"}}) {
        auto* table = tableOf(name); const auto was = table->item(0, 1)->text(); const auto revision = w.history().revision();
        const std::string_view key(name); // and beside the name:
        const std::vector<int> others = key == "editorCrossSectionTable" ? std::vector{4, 5, 7} : key == "editorDetectorTable" ? std::vector{5} : std::vector<int>{};
        for (int c = 0; c < table->columnCount(); ++c)
            require(bool(table->item(0, c)->flags() & Qt::ItemIsEditable) == (c == 1 || std::count(others.begin(), others.end(), c)),
                    (std::string(name) + ": another column than expected is edited").c_str());
        typeInto(table, 0, 1, "Renamed");
        require(table->item(0, 1)->text() == "Renamed" && w.history().revision() != revision && w.history().undoName() == step,
                (std::string(name) + ": the name is not one step").c_str());
        undo->trigger(); settle();
        require(table->item(0, 1)->text() == was, (std::string(name) + ": Undo did not restore the name").c_str());
    }
    for (const auto* name : {"editorRouteTable", "editorInputTable"}) { // nothing in them is one cell's value
        auto* table = tableOf(name);
        for (int c = 0; c < table->columnCount(); ++c) require(!(table->item(0, c)->flags() & Qt::ItemIsEditable), "A route or input cell is editable");
    }
    auto* sections = tableOf("editorCrossSectionTable");
    const auto lane = [&] { return w.history().document().definition->crossSections.front().laneWidth; };
    typeInto(sections, 0, 4, "3.25"); require(lane() == 3.25, "The lane width was not committed");
    typeInto(sections, 0, 4, "11"); require(lane() == 3.25 && sections->item(0, 4)->text() == "3.25", "A lane width past the dialog's range was committed");
    typeInto(tableOf("editorDetectorTable"), 0, 5, "1.5");
    require(w.history().document().network.detectors.front().delay == 1.5, "The detector's delay was not committed");
    // The installed Link types take no edit until the project owns them.
    auto* types = tableOf("editorLinkTypeTable");
    for (int c = 0; c < types->columnCount(); ++c) require(!(types->item(0, c)->flags() & Qt::ItemIsEditable), "An installed Link type is editable");
    auto owned = w.history().document(); const auto installed = linkTypeRowsOf(owned, data);
    putLinkType(owned, installed.front(), installed);
    { std::ofstream out(file.toStdString()); out << documentJson(owned).dump(1); }
    w.openFile(file); settle(); types = tableOf("editorLinkTypeTable");
    const auto first = [&]() -> const LinkType& { return w.history().document().definition->linkTypes.front(); };
    typeInto(types, 0, 2, "1,750"); require(first().capacityPerLane == 1750, "The capacity was not committed");
    typeInto(types, 0, 3, "72"); require(std::abs(first().freeSpeed - 20) < 1e-12, "The speed was not stored in m/s");
    typeInto(types, 0, 8, "3"); require(first().rank == 3, "The rank was not committed");
    typeInto(types, 0, 8, ""); require(!first().rank, "An empty rank did not clear it");
    const auto revision = w.history().revision(); // each refused as the dialog's fields refuse them
    for (const auto& [column, text] : {std::pair{2, "0"}, {2, "many"}, {3, "301"}, {8, "1.5"}, {8, "100"}}) typeInto(types, 0, column, text);
    require(w.history().revision() == revision && types->item(0, 2)->text() == "1750", "A value outside the dialog's range was committed");
    // D891: a refusal is said again after the user closed the same words, and Undo takes a message with it.
    auto* line = w.findChild<QLabel*>("editorError"); auto* close = line->findChild<QToolButton*>("editorMessageClose");
    require(line->isVisible() && !line->text().isEmpty(), "A refused cell says nothing");
    close->click(); settle(); require(!line->isVisible(), "Setup: the message did not close");
    typeInto(types, 0, 3, "301"); require(line->isVisible(), "A second refused cell says nothing after the first message was closed");
    undo->trigger(); settle(); require(line->text().isEmpty(), "Undo left the old message");
    // D891: Delete on several rows asks first; it took a whole table on Ctrl+A.
    const auto count = [&] { return w.history().document().definition->linkTypes.size(); }; const auto all = count();
    require(all > 1, "Setup: one Link type");
    const auto answer = [&](QMessageBox::StandardButton button) { QTimer::singleShot(0, [button] {
        auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()); require(box, "Several rows were deleted unasked"); box->button(button)->click(); }); };
    const auto deleteAll = [&](QMessageBox::StandardButton button) { types->setFocus(); types->selectAll(); settle(); answer(button); QTest::keyClick(types, Qt::Key_Delete); settle(); };
    deleteAll(QMessageBox::No); require(count() == all, "Cancel deleted the rows");
    deleteAll(QMessageBox::Yes); require(count() == 0, "Confirm did not delete the rows");
    undo->trigger(); settle(); require(count() == all, "The rows were not one step");
    // D891: a source left out keeps the dialog open, with what was typed.
    for (const auto& [action, prefix, table] : {std::tuple{"editorAddLinkType", "editorLinkType", "editorLinkTypeTable"}, {"editorAddCrossSection", "editorCrossSection", "editorCrossSectionTable"}}) {
        auto* rows = tableOf(table); const int before = rows->rowCount(); bool seen = false;
        QTimer::singleShot(0, [&, prefix] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget()); require(dialog, "No dialog");
            auto* name = dialog->findChild<QLineEdit*>(QString(prefix) + "Name"); name->setText("Typed");
            auto* ok = dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok); ok->click(); settle();
            auto* error = dialog->findChild<QLabel*>("editorFormError");
            seen = dialog->isVisible() && name->text() == "Typed" && error && error->isVisible() && !error->text().isEmpty();
            dialog->findChild<QLineEdit*>(QString(prefix) + "Source")->setText("Test"); ok->click(); if (dialog->isVisible()) dialog->reject();
        });
        w.findChild<QAction*>(action)->trigger(); settle();
        require(seen, "A missing source closed the dialog or said nothing"); require(rows->rowCount() == before + 1, "The named source was refused");
    }
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    useTestStorage();
    try {
        require(argc > 1, "Expected data directory");
        const std::filesystem::path data(argv[1]);
        std::ifstream in(data / "projects/four-leg-signalised.traffic.json"); auto doc = parseDocument(Json::parse(in));
        putStudyPeriod(doc, {"am", "AM", 7 * 3600, 9 * 3600});
        putStudyPeriod(doc, {"pm", "PM", 16 * 3600, 18 * 3600});
        QTemporaryDir temp; require(temp.isValid(), "Temporary directory unavailable");
        const auto file = temp.filePath("table.traffic.json");
        { std::ofstream out(file.toStdString()); out << documentJson(doc).dump(1); }
        EditorWindow w{data}; w.show(); settle();
        w.openFile(file); settle();
        auto* table = w.findChild<QTableWidget*>("editorPeriodTable"); require(table, "No period table");
        const auto periods = [&]() -> const std::vector<StudyPeriod>& { return w.history().document().zones.studyPeriods; };

        // Rows and headers as the hand-written table had them; the id on every cell.
        require(table->rowCount() == 2 && table->columnCount() == 4, "Rows or columns changed");
        require(table->item(0, 0)->text() == "am" && table->item(0, 1)->text() == "AM" && table->item(0, 2)->text() == "07:00:00" &&
                table->item(1, 3)->text() == "18:00:00", "Cell texts changed");
        for (int c = 0; c < 4; ++c) require(table->item(1, c)->data(Qt::UserRole).toString() == "pm", "A cell lost its id");
        require(!(table->item(0, 0)->flags() & Qt::ItemIsEditable) && (table->item(0, 1)->flags() & Qt::ItemIsEditable),
                "Only the columns with an edit are editable");

        // An edit through the cell editor: one step, named as the dialog's, undone as one.
        auto before = w.history().revision();
        table->setCurrentCell(0, 1); table->editItem(table->item(0, 1)); settle();
        auto* editor = table->viewport()->findChild<QLineEdit*>(); require(editor, "No cell editor");
        editor->setText("Morning"); QTest::keyClick(editor, Qt::Key_Return); settle();
        require(periods()[0].name == "Morning" && w.history().revision() == before + 1, "The name edit was not one step");
        require(w.history().undoName() == "editorEditPeriod", "The edit's Undo name is not the dialog's");
        require(table->item(0, 1)->text() == "Morning", "The row did not show the edit");
        require(table->currentRow() == 1 && table->currentColumn() == 1 && selectedRowId(table) == "pm", "Enter did not go down a row"); // D890
        auto* undo = w.findChild<QAction*>("editorUndo"); require(undo, "No Undo action"); undo->trigger(); settle();
        require(periods()[0].name == "AM" && table->item(0, 1)->text() == "AM", "Undo did not restore the name");

        // A clock time past midnight; an unchanged text commits nothing.
        before = w.history().revision();
        table->item(1, 3)->setText("25:30:00"); settle();
        require(periods()[1].end == 25.5 * 3600 && w.history().revision() != before, "The end edit was not committed");
        undo->trigger(); settle(); // a revision after an Undo skips numbers; one Undo restoring it is the step
        require(periods()[1].end == 18 * 3600 && table->item(1, 3)->text() == "18:00:00", "The end edit was not one step");
        table->item(1, 3)->setText("25:30:00"); settle();
        before = w.history().revision();
        table->item(1, 3)->setText("25:30:00"); settle();
        require(w.history().revision() == before, "An unchanged text committed");

        // A text that is not a time is refused, and the cell shows the stored value again.
        before = w.history().revision();
        table->item(0, 2)->setText("seven"); settle();
        require(w.history().revision() == before && periods()[0].start == 7 * 3600, "An invalid time was committed");
        require(table->item(0, 2)->text() == "07:00:00", "A refused edit did not revert the cell");
        typeInto(table, 0, 2, "seven");
        require(table->currentRow() == 0 && table->currentColumn() == 2, "Enter left a refused cell");
        typeInto(table, 1, 1, "PM peak");
        require(table->currentRow() == 1, "Enter left the last row");
        // D890: a longer name widens its column.
        typeInto(table, 0, 1, "Morning peak, school term");
        require(table->columnWidth(1) >= static_cast<QAbstractItemView*>(table)->sizeHintForColumn(1), "The name column cuts the new name");
        undo->trigger(); undo->trigger(); settle();
        require(periods()[0].name == "AM" && periods()[1].name == "PM", "Undo did not take both names back");

        // Hide and show columns: the header menu's entries; the id column cannot be hidden; Copy leaves
        // a hidden column out.
        auto* menu = w.findChild<QMenu*>("editorPeriodTableColumns"); require(menu, "No column menu");
        require(menu->actions().size() == 4 && !menu->actions()[0]->isEnabled(), "The id column can be hidden");
        menu->actions()[2]->trigger(); settle();
        require(table->isColumnHidden(2) && !table->isColumnHidden(0), "The start column did not hide");
        table->setFocus(); table->selectAll(); settle();
        const auto copied = tableSelectionText(table);
        require(!copied.contains("07:00:00") && copied.contains("AM"), "Copy kept the hidden column");
        table->clearSelection();
        menu->actions()[0]->trigger(); settle();
        require(!table->isColumnHidden(0), "The id column hid");
        menu->actions()[2]->trigger(); settle();
        require(!table->isColumnHidden(2), "The start column did not show again");

        // Row filter: hides rows without reordering them; a hidden row loses its selection; selecting
        // an object from outside clears the filter.
        auto* filter = w.findChild<QLineEdit*>("editorPeriodTableFilter"); require(filter, "No row filter");
        table->selectRow(0); settle();
        filter->setText("pm"); settle();
        require(table->isRowHidden(0) && !table->isRowHidden(1) && table->item(1, 0)->text() == "pm", "The filter did not hide the other row");
        require(table->selectedItems().isEmpty(), "A hidden row kept its selection");
        filter->setText("PM"); settle();
        require(!table->isRowHidden(1), "The filter is case-sensitive");
        auto* periodsAction = w.findChild<QAction*>("editorEditPeriod"); require(periodsAction && !periodsAction->isEnabled(), "Edit stayed enabled with no row");
        auto* objects = dynamic_cast<ObjectTable*>(table->parentWidget()); require(objects, "The table is not an ObjectTable");
        require(objects->selectRow("am") && filter->text().isEmpty() && !table->isRowHidden(0), "Selecting a filtered-out row did not clear the filter");
        require(selectedRowId(objects->table()) == "am", "The selected row is not the one asked for");
        filter->setText("x"); settle();
        filter->setText(""); settle();
        require(!table->isRowHidden(0) && !table->isRowHidden(1) && table->item(0, 0)->text() == "am", "Clearing the filter did not show every row in order");
        checkMovedTables(data);
        checkCanvasSelection(data);
        std::cout << "object table ui tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << e.what() << "\n";
        return 1;
    }
}
