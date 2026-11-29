#include "panel_test_support.hpp"
#include "../src/shell/counters_panel.hpp"
#include "../src/shell/decisions_panel.hpp"
#include "../src/shell/inputs_panel.hpp"
#include "../src/shell/routes_panel.hpp"
#include "../src/shell/sections_panel.hpp"
#include "../src/shell/speed_areas_panel.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <QToolBar>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace multra;
using namespace multra::test;
// D685: object tabs' panels built over FakeObjectTabContext, with no EditorWindow, each read through the
// panel's own table, actions and dialog and the History it commits to. What needs the window (the canvas
// tools, drawing, a run, Save, translation) stays in the panel's window suite. The Properties pages are
// properties_panel_tests.cpp (D691).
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

    // Refusals change nothing: an inverted stretch (validation) and no lane (the dialog itself).
    panel.selectRow(made.id);
    auto kept = fake.history.revision(); auto errors = fake.errors.size();
    speedAreaDialog([&] { fake.actions.at("editorEditReducedSpeedArea")->trigger(); }, [](QDialog& d) {
        in<QDoubleSpinBox>(d, "editorReducedSpeedAreaTo")->setValue(10);
    });
    require(fake.errors.size() == errors + 1 && fake.history.revision() == kept && areas().front().to == 60, "An inverted stretch was accepted");
    errors = fake.errors.size();
    speedAreaDialog([&] { fake.actions.at("editorEditReducedSpeedArea")->trigger(); }, [&](QDialog& d) {
        for (const auto& lane : lanes) in<QCheckBox>(d, "lane." + lane.id)->setChecked(false);
    });
    require(fake.errors.size() == errors + 1 && fake.errors.back() == "INVALID_LANE", "No lane was not reported");
    require(fake.history.revision() == kept, "No lane changed the area");

    // Delete: one step.
    panel.selectRow(made.id);
    fake.actions.at("editorDeleteReducedSpeedArea")->trigger();
    require(areas().empty() && fake.history.undoName() == "editorDeleteReducedSpeedArea" && table->rowCount() == 0, "Delete was not one step");
}
// Routes (D696): the rows, the dialog's path (append and remove last) as one step, Cancel, what a row
// change tells the window, the canvas-clear hub, and Delete handed to the window's confirmed delete.
void routes(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto routes = [&]() -> const std::vector<Route>& { return fake.history.document().definition->routes; };
    std::vector<std::string> removed, lastCanvas; int changes = 0; bool lastChosen = false;
    RoutesPanel panel(nullptr, fake.context(), {[&](const std::string& id) { removed.push_back(id); },
        [&](const std::vector<std::string>& canvas, bool chosen) { ++changes; lastCanvas = canvas; lastChosen = chosen; }});
    fake.refresh = [&] { panel.refresh(); };
    panel.translate(); panel.refresh();
    auto* table = panel.table();
    require(table->rowCount() == static_cast<int>(routes().size()) && routes().size() == 12, "The rows are not the fixture's twelve routes");
    require(table->horizontalHeaderItem(2)->text() == "editorColumnLength", "Headers are not the context's text");
    require(table->item(0, 1)->text().startsWith("link-1 → connector-11"), "A row does not show the authored ids");
    require(table->item(0, 2)->text().toDouble() > 0, "A row shows no compiled length");
    for (const auto* key : {"editorAddRoute", "editorEditRoute", "editorDeleteRoute"})
        require(fake.actions.count(key) == 1, "A panel action was not registered through the context");

    // A row tells the window what to select on the canvas: the route's Links and Connectors.
    panel.selectRow("route-77");
    require(changes == 1 && lastChosen && !lastCanvas.empty(), "Choosing a row did not tell the window");
    require(std::find(lastCanvas.begin(), lastCanvas.end(), "link-1") != lastCanvas.end(), "The canvas selection misses link-1");

    // Add: a path built in the dialog, with the last step taken back, is one History step; its row is selected.
    const auto revision = fake.history.revision();
    std::vector<std::string> path;
    bool ran = false;
    onDialog("editorRouteDialog", [&](QDialog* d) {
        auto* next = d->findChild<QComboBox*>("editorRouteNext"); auto* append = d->findChild<QPushButton*>("editorAppendSegment");
        auto* back = d->findChild<QPushButton*>("editorRemoveLast"); auto* list = d->findChild<QListWidget*>("editorRoutePath");
        require(list->count() == 0 && !back->isEnabled() && next->count() > 0, "A new route's dialog is not empty");
        next->setCurrentIndex(next->findData("link-1")); append->click();
        for (int i = 0; i < 3 && next->count() > 0; ++i) append->click();
        require(list->count() == 4, "Append did not grow the path");
        back->click(); require(list->count() == 3, "Remove last did not shorten the path");
        for (int i = 0; i < list->count(); ++i) path.push_back(list->item(i)->text().toStdString());
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    }, ran);
    fake.actions.at("editorAddRoute")->trigger();
    require(ran && routes().size() == 13 && fake.history.revision() == revision + 1 && fake.history.undoName() == "editorEditRoute",
            "Add was not one History step");
    const auto made = routes().back();
    require(made.segmentIds == path && path.front() == "link-1", "The route is not the dialog's path");
    require(fake.shown.size() == 1 && fake.shown.front() == &panel && panel.selected() == made.id, "The new route is not shown and selected");

    // Cancel writes nothing.
    ran = false;
    onDialog("editorRouteDialog", [](QDialog* d) { d->findChild<QPushButton*>("editorRemoveLast")->click(); d->reject(); }, ran);
    fake.actions.at("editorEditRoute")->trigger();
    require(ran && fake.history.revision() == revision + 1 && routes().back().segmentIds == path, "A cancelled dialog changed the route");

    // D522: the canvas-clear hub clears the row, and the window hears no row is chosen.
    fake.hub.clear();
    require(panel.selected().empty(), "Clearing the canvas left the row selected");
    // Delete is the window's (its confirmation is shared by every demand tab), for the selected route only.
    fake.actions.at("editorDeleteRoute")->trigger();
    require(removed.empty(), "Delete with no row asked the window");
    panel.selectRow(made.id); fake.actions.at("editorDeleteRoute")->trigger();
    require(removed == std::vector<std::string>{made.id}, "Delete did not hand the selected route to the window");
}
// Inputs (D697): the rows with their per-lane split, what a row change tells the window, the dialog's edit
// as one step, an input placed on a Link with no route, refused counts kept in the dialog, and Delete
// handed to the window's confirmed delete.
void inputs(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto inputs = [&]() -> const std::vector<VehicleInput>& { return fake.history.document().definition->inputs; };
    std::vector<std::string> removed; std::vector<bool> changes;
    InputsPanel panel(nullptr, fake.context(), {[&](const std::string& id) { removed.push_back(id); },
        [&](bool chosen) { changes.push_back(chosen); }});
    fake.refresh = [&] { panel.refresh(); };
    panel.translate(); panel.refresh();
    auto* table = panel.table();
    require(table->rowCount() == 12 && inputs().size() == 12, "The rows are not the fixture's twelve inputs");
    require(table->horizontalHeaderItem(1)->text() == "editorInputRoute", "Headers are not the context's text");
    require(table->item(0, 1)->text() == "route-77", "A row does not name its route");
    require(table->item(0, 2)->text().startsWith("500") && table->item(0, 2)->text().contains("[0, 900]"), "A row lost its volume or period");
    for (const auto* key : {"editorAddInput", "editorEditInput", "editorDeleteInput"})
        require(fake.actions.count(key) == 1, "A panel action was not registered through the context");
    require(panel.toolbar() && panel.toolbar()->actions().size() == 3, "The toolbar is not the window's to extend");

    // A row tells the window it is chosen; the canvas-clear hub clears it.
    panel.selectRow("input-78");
    require(changes == std::vector<bool>{true}, "Choosing a row did not tell the window");
    fake.hub.clear();
    require(panel.selected().empty(), "Clearing the canvas left the row selected");

    // Edit: the volume, one History step, shown in the row.
    panel.selectRow("input-78");
    const auto revision = fake.history.revision();
    bool ran = false;
    onDialog("editorInputDialog", [](QDialog* d) {
        require(d->findChild<QComboBox*>("editorInputRoute")->currentData().toString() == "route:route-77", "Edit did not open on the route");
        d->findChild<QDoubleSpinBox*>("editorInputVolume")->setValue(640);
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    }, ran);
    fake.actions.at("editorEditInput")->trigger();
    require(ran && inputs().front().vehiclesPerHour == 640 && fake.history.revision() == revision + 1 &&
            fake.history.undoName() == "editorEditInput", "Edit was not one History step");
    require(table->item(0, 2)->text().startsWith("640") && fake.shown.size() == 1, "The row does not show the new volume, or the page was not shown");

    // Placed on a Link with no route: the dialog opens on following the network from it.
    ran = false;
    onDialog("editorInputDialog", [](QDialog* d) {
        require(d->findChild<QComboBox*>("editorInputRoute")->currentData().toString() == "link:link-13", "The dialog did not open on the Link");
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    }, ran);
    panel.edit({}, {}, "link-13");
    require(ran && inputs().size() == 13 && inputs().back().linkId == "link-13" && inputs().back().routeId.empty(), "The Link input was not made");
    require(fake.shown.size() == 2 && fake.shown.back() == &panel && panel.selected() == inputs().back().id, "The new input is not shown and selected");

    // Refused counts: the dialog stays open with its error, and nothing is written.
    const auto kept = fake.history.revision(); ran = false; bool stayed = false;
    onDialog("editorInputDialog", [&](QDialog* d) {
        d->findChild<QPlainTextEdit*>("editorInputCounts")->setPlainText("12 abc");
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        stayed = d->isVisible() && !d->findChild<QWidget*>("editorFormError")->isHidden();
        d->reject();
    }, ran);
    fake.actions.at("editorEditInput")->trigger();
    require(ran && stayed && fake.history.revision() == kept, "Refused counts closed the dialog or changed the input");

    // Delete is the window's, for the selected input only.
    const auto made = inputs().back().id;
    panel.clearSelection(); fake.actions.at("editorDeleteInput")->trigger();
    require(removed.empty(), "Delete with no row asked the window");
    panel.selectRow(made); fake.actions.at("editorDeleteInput")->trigger();
    require(removed == std::vector<std::string>{made}, "Delete did not hand the selected input to the window");
}
// Routing decisions (D698): Add with two route flows as one step and its row, counts of unequal length
// refused inside the dialog, Cancel, the canvas-clear hub, and Delete handed to the window.
void decisions(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto decisions = [&]() -> const std::vector<RoutingDecision>& { return fake.history.document().definition->routingDecisions; };
    require(decisions().empty(), "The fixture already has a decision");
    std::vector<std::string> removed;
    DecisionsPanel panel(nullptr, fake.context(), [&](const std::string& id) { removed.push_back(id); });
    fake.refresh = [&] { panel.refresh(); };
    panel.translate(); panel.refresh();
    auto* table = panel.table();
    require(table->rowCount() == 0 && table->horizontalHeaderItem(2)->text() == "editorDecisionRoutes", "The empty tab is wrong");
    for (const auto* key : {"editorAddDecision", "editorEditDecision", "editorDeleteDecision"})
        require(fake.actions.count(key) == 1, "A panel action was not registered through the context");

    // Add: rows 0 and 1 are route-77 and route-79, both leaving link-1.
    const auto revision = fake.history.revision();
    bool ran = false;
    onDialog("editorDecisionDialog", [](QDialog* d) {
        d->findChild<QLineEdit*>("editorDecisionNameField")->setText("West split");
        auto* flows = d->findChild<QTableWidget*>("editorDecisionFlows");
        require(flows->item(0, 0)->text() == "route-77" && flows->item(1, 0)->text() == "route-79", "The flow rows are not the routes");
        d->findChild<QDoubleSpinBox*>("editorDecisionFlow0")->setValue(2);
        d->findChild<QDoubleSpinBox*>("editorDecisionFlow1")->setValue(1);
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    }, ran);
    fake.actions.at("editorAddDecision")->trigger();
    require(ran && decisions().size() == 1 && fake.history.revision() == revision + 1 && fake.history.undoName() == "editorEditDecision",
            "Add was not one History step");
    const auto made = decisions().front();
    require(made.name == "West split" && made.routes.size() == 2 && made.routes[0].routeId == "route-77" && made.routes[0].relativeFlow == 2,
            "The decision is not the dialog's");
    require(fake.shown.size() == 1 && panel.selected() == made.id, "The new decision is not shown and selected");
    require(table->item(0, 1)->text() == "West split" && table->item(0, 2)->text().contains("route-77 × 2"), "The row does not show the flows");

    // Counts of unequal length are refused inside the dialog, which stays open; nothing is written.
    const auto kept = fake.history.revision(); ran = false; bool stayed = false;
    onDialog("editorDecisionDialog", [&](QDialog* d) {
        d->findChild<QLineEdit*>("editorDecisionCounts0")->setText("10 20");
        d->findChild<QLineEdit*>("editorDecisionCounts1")->setText("5");
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        stayed = d->isVisible() && !d->findChild<QWidget*>("editorFormError")->isHidden();
        d->reject();
    }, ran);
    fake.actions.at("editorEditDecision")->trigger();
    require(ran && stayed && fake.history.revision() == kept && decisions().front().intervals.empty(), "Unequal counts were accepted");

    // The canvas-clear hub clears the row; Delete is the window's, for the selected decision only.
    fake.hub.clear();
    require(panel.selected().empty(), "Clearing the canvas left the row selected");
    fake.actions.at("editorDeleteDecision")->trigger();
    require(removed.empty(), "Delete with no row asked the window");
    panel.selectRow(made.id); fake.actions.at("editorDeleteDecision")->trigger();
    require(removed == std::vector<std::string>{made.id}, "Delete did not hand the selected decision to the window");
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
        routes(data);
        inputs(data);
        decisions(data);
        std::cout << "object tab panel tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "object tab panel tests failed: " << e.what() << "\n";
        return 1;
    }
}
