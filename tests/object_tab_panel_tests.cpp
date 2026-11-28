#include "fake_object_tab_context.hpp"
#include "../src/shell/counters_panel.hpp"
#include "../src/shell/sections_panel.hpp"
#include "../src/shell/speed_areas_panel.hpp"
#include "../src/shell/connector_panel.hpp"
#include "../src/shell/link_panel.hpp"
#include "../src/project/document.hpp"
#include <nlohmann/json.hpp>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace multra;
// D685: object tabs' panels built over FakeObjectTabContext, with no EditorWindow, each read through the
// panel's own table, actions and dialog and the History it commits to. What needs the window (the canvas
// tools, drawing, a run, Save, translation) stays in the panel's window suite.
namespace {
void require(bool ok, const char* message) { if (!ok) { std::cerr << message << "\n"; throw std::runtime_error(message); } }
ProjectDocument fixture(const std::filesystem::path& data) {
    std::ifstream in(data / "projects/four-leg-signalised.traffic.json");
    require(in.good(), "Fixture missing");
    return parseDocument(nlohmann::json::parse(in));
}
// Answers the next modal dialog, which must be `name`; `ran` says it was reached.
void onDialog(const char* name, std::function<void(QDialog*)> answer, bool& ran) {
    QTimer::singleShot(0, [=, &ran] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        require(dialog && dialog->objectName() == name, name);
        answer(dialog); ran = true;
    });
}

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
// D689: stand-in Properties hooks: a plain labelled row named by its key, and records of what the page
// registered and reported.
struct StandIn {
    std::vector<std::function<void()>> validations; std::vector<std::string> translated; QString info;
    PropertiesHooks properties(std::function<void(const std::string&)> select) {
        return {[](QFormLayout* form, const std::string& key, QWidget* field) {
                    field->setObjectName(QString::fromStdString(key)); form->addRow(QString::fromStdString(key), field); },
                [this](QLabel*, const std::string& key) { translated.push_back(key); },
                [this](std::function<void()> validate) { validations.push_back(std::move(validate)); },
                std::move(select),
                [this](const QString& text) { info = text; }};
    }
};

// D688: the Connector Properties page over the fake context and stand-in hooks: what it shows for the
// selected connector, Apply's one step that keeps untouched stations, the widths check, intermediate
// points, the empty creation form, Create from a picked source, and Delete after its question.
void connectorPage(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto& network = [&]() -> const Network& { return fake.history.document().network; };
    StandIn hooks;
    ConnectorPanel panel(nullptr, fake.context(), hooks.properties([&](const std::string& id) { fake.selection = {id}; panel.refresh(); }),
                         [] { return std::string("editorConnectorCanvasHint"); });
    auto& validations = hooks.validations; auto& translated = hooks.translated; auto& info = hooks.info;
    fake.refresh = [&] { panel.refresh(); };
    const auto field = [&]<class T>(T*, const char* name) { auto* f = panel.findChild<T*>(name); require(f, name); return f; };
    auto* widths = field((QLineEdit*)nullptr, "editorConnectorWidths");
    auto* points = field((QSpinBox*)nullptr, "editorConnectorPoints");
    auto* fromCount = field((QSpinBox*)nullptr, "editorFromLaneCount");
    auto* hint = field((QLabel*)nullptr, "editorConnectorHint");
    require(validations.size() == 1 && translated.size() == 3, "The page did not register its check and labels through the hooks");

    // Nothing selected: the creation form only.
    panel.refresh();
    require(!panel.shown() && !fake.actions.at("editorApplyConnector")->isEnabled() && fake.actions.at("editorCreateConnector")->isEnabled(),
            "The empty page does not offer only Create");
    require(!widths->isEnabled() && !points->isEnabled() && fromCount->value() == 1, "The empty page is not a fresh creation form");
    require(hint->text() == "editorConnectorCanvasHint", "The hint does not follow the hook");

    // The selected connector is shown, with its counts, points and summary.
    fake.selection = {"connector-11"}; panel.refresh();
    const auto* shown = panel.shown();
    require(shown && shown->id == "connector-11" && fromCount->value() == shown->fromLaneCount, "The selected connector is not shown");
    require(points->value() == static_cast<int>(shown->geometry.size()) - 2 && !info.isEmpty(), "Points or the summary are not shown");
    require(fake.actions.at("editorApplyConnector")->isEnabled() && widths->isEnabled(), "The connector's actions are not offered");

    // The widths check: one width for two lanes is marked invalid; two are valid.
    widths->setText("3.5");
    require(widths->property("validationState").toString() == "invalid", "One width for two lanes is not marked");
    widths->setText("3.5, 3.25");
    require(widths->property("validationState").toString() == "valid", "Two widths for two lanes are marked");

    // Apply: one step; the widths are written and an untouched station is kept exactly.
    const auto before = *shown;
    fake.actions.at("editorApplyConnector")->trigger();
    const auto& applied = network().connectors.front();
    require(fake.history.undoName() == "editorApplyConnector" && applied.laneWidths == std::vector<double>{3.5, 3.25}, "Apply was not one step with the widths");
    require(applied.from == before.from && applied.to == before.to, "An untouched Apply rewrote an attachment");

    // Intermediate points: one step that re-lays the connector.
    points->setValue(points->value() + 1);
    require(fake.history.undoName() == "editorConnectorPoints" && network().connectors.front().geometry.size() == before.geometry.size() + 1,
            "Changing the points was not one step");

    // Delete asks first: No keeps it, Yes removes it in one step.
    for (const bool yes : {false, true}) {
        bool ran = false;
        QTimer::singleShot(0, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()); require(box, "Delete did not ask");
            box->button(yes ? QMessageBox::Yes : QMessageBox::No)->click(); ran = true;
        });
        fake.actions.at("editorDeleteConnector")->trigger();
        require(ran, "Delete did not ask");
        const bool gone = std::none_of(network().connectors.begin(), network().connectors.end(), [&](const auto& c) { return c.id == before.id; });
        require(gone == yes, yes ? "Yes did not delete the connector" : "No deleted the connector");
    }
    require(fake.history.undoName() == "editorDeleteConnector", "Delete was not one step");

    // Create from a picked source: one step, one lane, selected through the hook. While the deleted
    // connector is restored, the same lanes are a duplicate and are refused. The forcing first: it is back.
    fake.history.undo(); fake.selection.clear(); panel.refresh();
    require(network().connectors.front().id == before.id, "Undo did not restore the connector");
    const auto count = network().connectors.size(); const auto errors = fake.errors.size();
    panel.pickSource(before.from);
    require(fromCount->value() == 1, "A picked source did not start at one lane");
    panel.create(before.from, before.to);
    require(network().connectors.size() == count && fake.errors.size() == errors + 1 && fake.errors.back() == "DUPLICATE_CONNECTION",
            "A duplicate connection was not refused");
    fake.history.redo(); fake.refresh();
    panel.create(before.from, before.to);
    require(network().connectors.size() == count && fake.history.undoName() == "editorCreateConnector", "Create was not one step");
    require(panel.shown() && panel.shown()->id == network().connectors.back().id && panel.shown()->fromLaneCount == 1,
            "The created connector is not selected, or not one lane");
}
// D689: the Link Properties page over the fake context: the drawing lanes it reports and keeps, what it
// shows for the selected Link, Apply lanes (one width for every lane, a wrong count refused), a refused
// marking name, a geometry edit, and a split that selects the new Link.
void linkPage(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto& network = [&]() -> const Network& { return fake.history.document().network; };
    StandIn hooks; std::vector<std::pair<int, double>> drawn;
    LinkPanel panel(nullptr, fake.context(), hooks.properties([&](const std::string& id) { fake.selection = {id}; panel.refresh(); }),
                    LinkPanelHooks{[&](int lanes, double width) { drawn.push_back({lanes, width}); }});
    fake.refresh = [&] { panel.refresh(); };
    const auto field = [&]<class T>(T*, const char* name) { auto* f = panel.findChild<T*>(name); require(f, name); return f; };
    auto* widths = field((QLineEdit*)nullptr, "editorLaneWidths");
    auto* markings = field((QLineEdit*)nullptr, "editorLinkMarkings");
    auto* count = field((QSpinBox*)nullptr, "editorLaneCount");
    auto* split = field((QDoubleSpinBox*)nullptr, "editorSplitDistance");
    require(drawn.empty(), "The page reported lanes while being built");
    require(panel.laneCount() == 2 && panel.defaultWidth() == 3.5, "The drawing lanes do not start at two of 3.5 m");

    // The drawing lanes: set, kept and reported.
    panel.setDrawingLanes(3, 3.0);
    require(panel.laneCount() == 3 && panel.defaultWidth() == 3.0 && !drawn.empty() && drawn.back() == std::pair{3, 3.0},
            "Setting the drawing lanes was not kept or reported");

    // Nothing selected.
    panel.refresh();
    require(!panel.shown() && !fake.actions.at("editorApplyLanes")->isEnabled() && !widths->isEnabled(), "The empty page offers a Link edit");
    require(hooks.info == "editorNoSelection" && widths->text().isEmpty(), "The empty page is not cleared");

    // link-1 is shown.
    fake.selection = {"link-1"}; panel.refresh();
    const auto* link = panel.shown();
    require(link && link->id == "link-1" && count->value() == static_cast<int>(link->lanes.size()), "The selected Link is not shown");
    require(!widths->text().isEmpty() && !hooks.info.isEmpty() && hooks.info != "editorNoSelection", "Widths or the summary are not shown");
    const auto lanes = link->lanes.size();
    require(lanes >= 2, "link-1 needs two lanes");

    // Apply lanes: one width is every lane's, in one step.
    widths->setText("3.25");
    fake.actions.at("editorApplyLanes")->trigger();
    require(fake.history.undoName() == "editorApplyLanes", "Apply lanes was not one step");
    for (const auto& lane : network().links.front().lanes) require(lane.width == 3.25, "One width did not reach every lane");

    // A wrong count is marked and refused. The forcing first: the field is marked invalid.
    const auto kept = fake.history.revision(); auto errors = fake.errors.size();
    widths->setText("3, 3, 3, 3, 3");
    require(widths->property("validationState").toString() == "invalid", "Five widths for two lanes are not marked");
    fake.actions.at("editorApplyLanes")->trigger();
    require(fake.errors.size() == errors + 1 && fake.errors.back() == "EDIT_LANES" && fake.history.revision() == kept, "A wrong count was not refused");

    // An unknown marking name is refused and changes nothing.
    errors = fake.errors.size();
    markings->setText("zigzag");
    fake.actions.at("editorApplyLinkMarkings")->trigger();
    require(fake.errors.size() == errors + 1 && fake.history.revision() == kept, "An unknown marking was not refused");

    // A geometry edit on the shown Link: one step.
    panel.refresh();
    const auto points = network().links.front().geometry.size();
    fake.actions.at("editorAddLinkPoint")->trigger();
    require(fake.history.undoName() == "editorAddLinkPoint" && network().links.front().geometry.size() == points + 1, "Add point was not one step");

    // D690: the posted speed and Macro type act on every selected Link, as one step.
    auto* speed = field((QLineEdit*)nullptr, "editorLinkSpeed");
    auto* type = field((QComboBox*)nullptr, "editorLinkType");
    fake.selection = {"link-1", "link-20"}; panel.refresh();
    require(speed->isEnabled() && type->isEnabled(), "The type rows are disabled with Links selected");
    speed->setText("50"); emit speed->editingFinished();
    const auto speedOf = [&](const char* id) { for (const auto& l : network().links) if (l.id == id) return l.speedLimit; return std::optional<double>{}; };
    require(fake.history.undoName() == "editorApplyLinkSpeed" && speedOf("link-1") == 50 && speedOf("link-20") == 50,
            "The speed did not reach both Links in one step");
    errors = fake.errors.size(); const auto speedKept = fake.history.revision();
    speed->setText("fast"); emit speed->editingFinished();
    require(fake.errors.size() == errors + 1 && fake.errors.back() == "INVALID_LINK_SPEED" && fake.history.revision() == speedKept,
            "A speed that is not a number was not refused");
    require(speed->text() == "50", "A refused speed was not put back");
    require(type->count() >= 1 && type->itemData(0).toString().isEmpty(), "The type list does not start with none");
    require(type->count() > 1, "The installed link types are not listed"); // data/link-types ships several
    {
        type->setCurrentIndex(1); emit type->activated(1);
        const auto chosen = type->itemData(1).toString().toStdString();
        for (const auto* id : {"link-1", "link-20"})
            require(std::any_of(network().links.begin(), network().links.end(), [&](const auto& l) { return l.id == id && l.linkTypeId == chosen; }),
                    "The type did not reach both Links");
        require(fake.history.undoName() == "editorApplyLinkType", "The type was not one step");
    }
    fake.selection = {"link-1"}; panel.refresh();

    // Split: one step, and the new downstream Link becomes the selection.
    const auto linkCount = network().links.size();
    split->setValue(10);
    fake.actions.at("editorSplitHere")->trigger();
    require(fake.history.undoName() == "editorSplitHere" && network().links.size() == linkCount + 1, "Split was not one step");
    require(panel.shown() && panel.shown()->id != "link-1", "The split did not select the new Link");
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
        connectorPage(data);
        linkPage(data);
        std::cout << "object tab panel tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "object tab panel tests failed: " << e.what() << "\n";
        return 1;
    }
}
