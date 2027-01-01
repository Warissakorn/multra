#include "panel_test_support.hpp"
#include "../src/shell/table_grid.hpp"
#include "../src/shell/counters_panel.hpp"
#include "../src/shell/network_tables.hpp"
#include "../src/shell/sections_panel.hpp"
#include "../src/shell/speed_areas_panel.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace multra;
using namespace multra::test;
// D685: object tabs' panels built over FakeObjectTabContext, with no EditorWindow, each read through the
// panel's own table, actions and dialog and the History it commits to. What needs the window (the canvas
// tools, drawing, a run, Save, translation) stays in the panel's window suite. The Properties pages are
// properties_panel_tests.cpp (D691), the demand tabs demand_panel_tests.cpp (D699).
namespace {
// Queue counters: Add over the selected heads, refusal, the canvas-clear hub and Delete.
void counters(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    require(fake.history.document().network.queueCounters.empty(), "The fixture already has a counter");
    std::vector<std::string> heads;
    for (const auto& h : fake.history.document().network.signalHeads) if (h.lane.linkId == "link-4") heads.push_back(h.id);
    require(heads.size() == 3, "The pocket does not have three heads");

    CountersPanel panel(nullptr, fake.context());
    fake.refresh = [&] { panel.refresh(); };
    panel.translate(); panel.refresh();
    auto* table = panel.table();
    require(table && table->rowCount() == 0, "An empty document listed a counter");
    require(table->horizontalHeaderItem(2)->text() == "editorCounterLines", "Headers are not the context's text");
    for (const auto* key : {"editorAddCounter", "editorEditCounter", "editorDeleteCounter"})
        require(fake.actions.count(key) == 1, "A panel action was not registered through the context");
    require(!fake.actions.at("editorAddCounter")->isEnabled(), "Add is enabled with nothing selected");

    // Add over the selected heads: one History step, the page shown, its row selected.
    fake.selection = heads; panel.refresh();
    require(fake.actions.at("editorAddCounter")->isEnabled(), "Add is disabled with heads selected");
    const auto before = fake.history.revision();
    fake.actions.at("editorAddCounter")->trigger();
    require(fake.history.revision() != before && fake.history.undoName() == "editorAddCounter", "Add was not one History step");
    const auto& counters = fake.history.document().network.queueCounters;
    require(counters.size() == 1 && counters.front().lines.size() == 3, "The counter does not hold the three heads");
    require(fake.shown.size() == 1 && fake.shown.front() == &panel, "Add did not show its page");
    require(table->rowCount() == 1 && panel.selected() == counters.front().id, "The new counter's row is not selected");
    require(fake.actions.at("editorDeleteCounter")->isEnabled(), "Delete is disabled with a row selected");

    // A refused command changes nothing and shows nothing. The forcing first: the context refuses.
    fake.refuse = true;
    const auto kept = fake.history.revision();
    fake.actions.at("editorAddCounter")->trigger();
    require(!fake.errors.empty(), "The context did not refuse");
    require(fake.history.revision() == kept && fake.shown.size() == 1, "A refused Add changed the document or the page");
    fake.refuse = false;

    // D522: the canvas-clear hub clears the tab's row.
    fake.hub.clear();
    require(panel.selected().empty(), "Clearing the canvas left the row selected");
    panel.selectRow(counters.front().id); panel.refresh();

    // Delete: one more History step, and the table follows.
    fake.actions.at("editorDeleteCounter")->trigger();
    require(fake.history.document().network.queueCounters.empty() && fake.history.undoName() == "editorDeleteCounter",
            "Delete was not one History step");
    require(table->rowCount() == 0, "The deleted counter is still listed");
}

// Travel-time sections (M5.4b TT11, M5.5 L7): the tool's commit, the dialog's name and control type in
// one step, the table's control column and Delete. Moved here from section_ui_tests.cpp (D686).
void sections(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto& network = [&]() -> const Network& { return fake.history.document().network; };
    require(network().travelTimeSections.empty(), "The fixture already has a section");
    SectionsPanel panel(nullptr, fake.context());
    fake.refresh = [&] { panel.refresh(); };
    panel.translate(); panel.refresh();
    auto* table = panel.table();
    require(table && table->rowCount() == 0, "An empty document listed a section");
    for (const auto* key : {"editorEditSection", "editorDeleteSection"})
        require(!fake.actions.at(key)->isEnabled(), "A row action is enabled with no row");

    // The tool's commit: west approach (link-1) to east exit (link-20), one History step, the row selected.
    const auto revision = fake.history.revision();
    panel.commitTool({"link-1", 10}, {"link-20", 10});
    require(network().travelTimeSections.size() == 1 && fake.history.undoName() == "editorSectionTool", "The tool's commit was not one step");
    const auto& made = network().travelTimeSections.front();
    require(made.start == SectionLine{"link-1", 10} && made.end == SectionLine{"link-20", 10}, "The section's lines are not the tool's");
    require(fake.shown.size() == 1 && fake.shown.front() == &panel, "The commit did not show its page");
    require(table->rowCount() == 1 && panel.selected() == made.id, "The new section's row is not selected");
    require(table->item(0, 2)->text() == "editorSectionControlNone", "A new section shows a control type");
    fake.history.undo(); fake.refresh();
    require(network().travelTimeSections.empty() && fake.history.revision() == revision, "Placing was not one Undo step");
    fake.history.redo(); fake.refresh(); panel.selectRow(network().travelTimeSections.front().id);

    // The dialog: name and control type in one step, shown in the table.
    bool ran = false;
    onDialog("editorSectionDialog", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("editorSectionName")->setText("West through");
        auto* control = dialog->findChild<QComboBox*>("editorSectionControl"); require(control, "No control type field");
        require(control->currentData().toInt() == -1, "A new section already has a control type");
        control->setCurrentIndex(control->findData(static_cast<int>(SectionControl::signalised)));
        dialog->accept();
    }, ran);
    fake.actions.at("editorEditSection")->trigger();
    require(ran, "Edit opened no dialog");
    require(network().travelTimeSections.front().name == "West through", "The section was not renamed");
    require(network().travelTimeSections.front().controlType == SectionControl::signalised, "The control type was not set");
    require(table->item(0, 2)->text() == "editorSectionSignalised", "The tab does not show the control type");
    fake.history.undo(); fake.refresh();
    require(network().travelTimeSections.front().name.empty() && !network().travelTimeSections.front().controlType,
            "Rename and control type were not one Undo step");
    fake.history.redo(); fake.refresh();

    // Cancel writes nothing.
    panel.selectRow(network().travelTimeSections.front().id);
    const auto kept = fake.history.revision(); ran = false;
    onDialog("editorSectionDialog", [](QDialog* dialog) {
        dialog->findChild<QLineEdit*>("editorSectionName")->setText("Discarded"); dialog->reject();
    }, ran);
    fake.actions.at("editorEditSection")->trigger();
    require(ran && fake.history.revision() == kept, "A cancelled dialog changed the section");

    // Delete: one step.
    panel.selectRow(network().travelTimeSections.front().id);
    fake.actions.at("editorDeleteSection")->trigger();
    require(network().travelTimeSections.empty() && fake.history.undoName() == "editorDeleteSection", "Delete was not one step");
    require(table->rowCount() == 0, "The deleted section is still listed");
}
template<class T> T* in(QDialog& d, const std::string& name) { auto* v = d.findChild<T*>(QString::fromStdString(name)); require(v, name.c_str()); return v; }
// Fills the reduced-speed area dialog that `open` raises, then presses OK.
void speedAreaDialog(const std::function<void()>& open, const std::function<void(QDialog&)>& fill) {
    bool ran = false;
    onDialog("editorReducedSpeedAreaDialog", [&](QDialog* d) { fill(*d); d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click(); }, ran);
    open();
    require(ran, "No reduced-speed area dialog");
}

// Reduced-speed areas (B-6 §7, D225): Add needs one selected Link; the dialog's stretch, deceleration,
// lanes and per-type speeds round-trip in one step; every lane ticked writes no lane list; an inverted
// stretch and no lane are refused. Moved here from speed_area_ui_tests.cpp (D687).
void speedAreas(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto areas = [&]() -> const std::vector<ReducedSpeedAreaSpec>& { return fake.history.document().definition->reducedSpeedAreas; };
    require(areas().empty(), "The fixture already has an area");
    SpeedAreasPanel panel(nullptr, fake.context());
    fake.refresh = [&] { panel.refresh(); };
    panel.translate(); panel.refresh();
    auto* table = panel.table();
    auto* add = fake.actions.at("editorAddReducedSpeedArea");
    // Add needs exactly one selected Link: the forcing first.
    require(!add->isEnabled(), "Add is offered without a Link");
    fake.selection = {"link-1", "link-20"}; panel.refresh();
    require(!add->isEnabled(), "Add is offered for two Links");
    fake.selection = {"link-1"}; panel.refresh();
    require(add->isEnabled(), "Add is not offered for a selected Link");
    const auto lanes = fake.history.document().network.links.front().lanes;
    require(fake.history.document().network.links.front().id == "link-1" && lanes.size() >= 2, "link-1 needs two lanes");

    const auto revision = fake.history.revision();
    speedAreaDialog([&] { add->trigger(); }, [&](QDialog& d) {
        in<QLineEdit>(d, "editorReducedSpeedAreaName")->setText("School zone");
        in<QDoubleSpinBox>(d, "editorReducedSpeedAreaFrom")->setValue(20);
        in<QDoubleSpinBox>(d, "editorReducedSpeedAreaTo")->setValue(60);
        require(!in<QCheckBox>(d, "editorReducedSpeedAreaDecelerationOn")->isChecked(), "Deceleration is pre-ticked");
        in<QCheckBox>(d, "editorReducedSpeedAreaDecelerationOn")->setChecked(true);
        in<QDoubleSpinBox>(d, "editorReducedSpeedAreaDeceleration")->setValue(1.5);
        for (const auto& lane : lanes) require(in<QCheckBox>(d, "lane." + lane.id)->isChecked(), "A lane is not pre-ticked");
        in<QCheckBox>(d, "lane." + lanes.front().id)->setChecked(false);
        require(!in<QCheckBox>(d, "speed.car.on")->isChecked(), "A type row is pre-ticked");
        in<QCheckBox>(d, "speed.car.on")->setChecked(true);
        in<QDoubleSpinBox>(d, "speed.car.min")->setValue(8);
        in<QDoubleSpinBox>(d, "speed.car.max")->setValue(9);
    });
    require(areas().size() == 1 && fake.history.revision() == revision + 1 && fake.history.undoName() == "editorAddReducedSpeedArea",
            "Add did not make one area in one step");
    const auto made = areas().front();
    require(made.linkId == "link-1" && made.from == 20 && made.to == 60 && made.name == "School zone", "Placement or name lost");
    require(made.deceleration == 1.5 && made.speeds == std::vector<TypeSpeed>{{"car", 8, 9}}, "Deceleration or speeds lost");
    require(made.laneIds.size() == lanes.size() - 1 && std::find(made.laneIds.begin(), made.laneIds.end(), lanes.front().id) == made.laneIds.end(),
            "The lanes were not kept");
    require(fake.shown.size() == 1 && table->rowCount() == 1 && panel.selected() == made.id, "The new area's row is not selected");

    // Edit shows the values; ticking every lane writes no lane list; one step.
    speedAreaDialog([&] { fake.actions.at("editorEditReducedSpeedArea")->trigger(); }, [&](QDialog& d) {
        require(in<QCheckBox>(d, "speed.car.on")->isChecked() && in<QDoubleSpinBox>(d, "speed.car.max")->value() == 9, "Edit does not show the values");
        require(!in<QCheckBox>(d, "lane." + lanes.front().id)->isChecked(), "Edit does not show the lanes");
        in<QCheckBox>(d, "lane." + lanes.front().id)->setChecked(true);
        in<QCheckBox>(d, "editorReducedSpeedAreaDecelerationOn")->setChecked(false);
    });
    require(areas().front().laneIds.empty() && !areas().front().deceleration && fake.history.undoName() == "editorEditReducedSpeedArea", "Edit lost");
    fake.history.undo(); fake.refresh();
    require(areas().front().laneIds.size() == lanes.size() - 1, "Edit was not one Undo step");

    // Refusals change nothing, name the reason in the dialog and leave it open with what was typed (D893).
    panel.selectRow(made.id);
    const auto kept = fake.history.revision();
    const auto refused = [&](const std::function<void(QDialog&)>& fill, const char* code) {
        bool ran = false, held = false;
        onDialog("editorReducedSpeedAreaDialog", [&](QDialog* d) {
            fill(*d); d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            held = d->isVisible() && d->findChild<QLabel*>("editorFormError")->text().startsWith(code); d->reject();
        }, ran);
        fake.actions.at("editorEditReducedSpeedArea")->trigger();
        require(ran && held && fake.history.revision() == kept && areas().front().to == 60, code);
    };
    refused([](QDialog& d) { in<QDoubleSpinBox>(d, "editorReducedSpeedAreaTo")->setValue(10); }, "editorReducedSpeedAreaOrder");
    refused([&](QDialog& d) { for (const auto& lane : lanes) in<QCheckBox>(d, "lane." + lane.id)->setChecked(false); }, "editorReducedSpeedAreaNoLane");

    // Delete: one step.
    panel.selectRow(made.id);
    fake.actions.at("editorDeleteReducedSpeedArea")->trigger();
    require(areas().empty() && fake.history.undoName() == "editorDeleteReducedSpeedArea" && table->rowCount() == 0, "Delete was not one step");
}
// The network tables (D701): their rows, a chosen row selecting its object on the canvas, the canvas
// selection followed back without echoing, a commit rebuilding the rows, and the selected head.
void networkTables(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    std::vector<std::vector<std::string>> selected;
    NetworkTables tables(nullptr, fake.context(), [&](const std::vector<std::string>& ids) { selected.push_back(ids); });
    fake.refresh = [&] { tables.refresh(false); };
    tables.translate(); tables.refresh(true);
    const auto& n = network(fake);
    require(tables.links()->rowCount() == static_cast<int>(n.links.size()) && tables.connectors()->rowCount() == static_cast<int>(n.connectors.size()) &&
            tables.heads()->rowCount() == static_cast<int>(n.signalHeads.size()), "The rows are not the network's");
    require(tables.links()->horizontalHeaderItem(4)->text() == "editorColumnHeads", "Headers are not the context's text");
    require(tables.links()->item(0, 1)->text() == "West approach", "A Link row does not show its name");
    require(tables.heads()->item(0, 4)->text() == QString::fromUtf8("Four-leg · 1 West"), "A head row does not show its group");
    require(selected.empty() && selectedRowId(tables.heads()).empty(), "Building the rows selected something");

    // A chosen row selects its object on the canvas.
    tables.links()->selectRow(0);
    require(selected.size() == 1 && selected.back() == std::vector<std::string>{"link-1"}, "Choosing a Link row did not select it on the canvas");
    tables.heads()->selectRow(0);
    require(selectedRowId(tables.heads()) == "head-62" && selected.back() == std::vector<std::string>{"head-62"}, "The head row is not the selected head");

    // The canvas selection is followed back, and following it selects nothing on the canvas again.
    const auto before = selected.size();
    fake.selection = {"connector-11"}; tables.refresh(false);
    require(selected.size() == before && !tables.syncing(), "Following the canvas echoed back to it");
    const auto rows = selectedTableRows(tables.connectors());
    require(rows.size() == 1 && tables.connectors()->item(rows.front(), 0)->text() == "connector-11", "The Connector row does not follow the canvas");
    require(selectedTableRows(tables.links()).empty() && selectedRowId(tables.heads()).empty(), "Rows the canvas left are still selected");

    // A commit rebuilds the rows.
    fake.context().execute("rename", [](auto& d) { d.network.links.front().name = "Renamed"; });
    require(tables.links()->item(0, 1)->text() == "Renamed", "A commit did not rebuild the rows");
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    try {
        require(argc > 1, "Expected data directory");
        const std::filesystem::path data(argv[1]);
        counters(data);
        sections(data);
        speedAreas(data);
        networkTables(data);
        std::cout << "object tab panel tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "object tab panel tests failed: " << e.what() << "\n";
        return 1;
    }
}
