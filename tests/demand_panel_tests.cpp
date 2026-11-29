#include "panel_test_support.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/shell/controllers_panel.hpp"
#include "../src/shell/decisions_panel.hpp"
#include "../src/shell/inputs_panel.hpp"
#include "../src/shell/routes_panel.hpp"
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QLineEdit>
#include <QListWidget>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QToolBar>
#include <algorithm>
#include <iostream>
#include <stdexcept>
using namespace multra;
using namespace multra::test;
// D696-D699: the demand object tabs (Routes, Inputs, Routing decisions, Signal controllers) built over
// FakeObjectTabContext with no EditorWindow, each read through its table, actions and dialogs and the
// History it commits to. The window's part -- the shared delete confirmation, the Routes/Inputs row
// exclusion, the highlighted route and the canvas selection -- is a hook here and stays in the window suites.
namespace {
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
// Signal controllers (D699): the row, an edit as one step, Add from the four-phase template returning its
// id (the head dialog's "new controller"), Cancel returning none, a legacy program's row opening its own
// dialog, and Delete handed to the window.
void controllers(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto controllers = [&]() -> const std::vector<SignalController>& { return fake.history.document().definition->signalControllers; };
    std::vector<std::string> removed;
    ControllersPanel panel(nullptr, fake.context(), [&](const std::string& id) { removed.push_back(id); });
    fake.refresh = [&] { panel.refresh(); };
    panel.translate(); panel.refresh();
    auto* table = panel.table();
    require(table->rowCount() == 1 && table->item(0, 0)->text() == "controller-61" && table->item(0, 1)->text() == "Four-leg",
            "The row is not the fixture's controller");
    for (const auto* key : {"editorAddController", "editorEditController", "editorDeleteController"})
        require(fake.actions.count(key) == 1, "A panel action was not registered through the context");

    // Edit: the name, one History step, shown in the row.
    panel.selectRow("controller-61");
    const auto revision = fake.history.revision();
    bool ran = false;
    onDialog("editorControllerDialog", [](QDialog* d) {
        require(d->findChild<QDoubleSpinBox*>("editorControllerCycle")->value() == 120, "Edit does not show the cycle");
        d->findChild<QLineEdit*>("editorControllerName")->setText("Main");
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    }, ran);
    fake.actions.at("editorEditController")->trigger();
    require(ran && controllers().front().name == "Main" && fake.history.revision() == revision + 1 &&
            fake.history.undoName() == "editorEditController", "Edit was not one History step");
    require(table->item(0, 1)->text() == "Main" && fake.shown.size() == 1, "The row does not show the name, or the page was not shown");

    // Add from the four-phase template returns its id, selected; Cancel returns none and writes nothing.
    ran = false;
    onDialog("editorControllerDialog", [](QDialog* d) {
        d->findChild<QComboBox*>("editorControllerTemplate")->setCurrentIndex(1);
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    }, ran);
    const auto made = panel.editController();
    require(ran && !made.empty() && controllers().size() == 2 && controllers().back().id == made && controllers().back().groups.size() == 4,
            "Add did not make the four-phase controller");
    require(panel.selected() == made && fake.shown.size() == 2, "The new controller is not shown and selected");
    const auto kept = fake.history.revision(); ran = false;
    onDialog("editorControllerDialog", [](QDialog* d) { d->reject(); }, ran);
    require(panel.editController().empty() && ran && fake.history.revision() == kept, "A cancelled dialog returned an id or wrote");

    // A legacy program an older file carries is listed after the controllers and opens its own dialog.
    std::string program;
    fake.context().execute("legacy", [&](auto& d) { program = putProgram(d, {{}, 0, {{30, SignalColor::red}, {30, SignalColor::green}}}); });
    require(table->rowCount() == 3 && table->item(2, 0)->text() == QString::fromStdString(program) &&
            table->item(2, 1)->text() == "editorLegacyProgram", "The legacy program is not listed last");
    panel.selectRow(program); ran = false;
    onDialog("editorProgramDialog", [](QDialog* d) {
        d->findChild<QDoubleSpinBox*>("editorProgramOffset")->setValue(5);
        d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
    }, ran);
    fake.actions.at("editorEditController")->trigger();
    require(ran && fake.history.document().definition->signalPrograms.front().offset == 5 && fake.history.undoName() == "editorEditProgram",
            "The legacy program's row did not open its dialog");

    // The canvas-clear hub clears the row; Delete is the window's, for the selected row only.
    fake.hub.clear();
    require(panel.selected().empty(), "Clearing the canvas left the row selected");
    fake.actions.at("editorDeleteController")->trigger();
    require(removed.empty(), "Delete with no row asked the window");
    panel.selectRow(made); fake.actions.at("editorDeleteController")->trigger();
    require(removed == std::vector<std::string>{made}, "Delete did not hand the selected controller to the window");
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    try {
        require(argc > 1, "Expected data directory");
        const std::filesystem::path data(argv[1]);
        routes(data);
        inputs(data);
        decisions(data);
        controllers(data);
        std::cout << "demand panel tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "demand panel tests failed: " << e.what() << "\n";
        return 1;
    }
}
