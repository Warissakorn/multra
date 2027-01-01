// M4.1 A3 (docs/reference/SIGNAL_ACTUATION.md §11, D855): detectors and actuated controllers in the editor,
// rows ACT35-ACT39, and Results (§12), ACT44. The dialogs over the fake context, then the tool, the grips and a run in the real window.
#include "panel_test_support.hpp"
#include "ui_test_storage.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/detector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/model/network/detectors.hpp"
#include "../src/shell/controllers_panel.hpp"
#include "../src/shell/detectors_panel.hpp"
#include "../src/shell/editor_window.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QDoubleSpinBox>
#include <QGraphicsItem>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <algorithm>
#include <cmath>
using namespace multra;
using namespace multra::test;
namespace {
struct Crossing { ProjectDocument d; std::string main, side, controller; };
// A two-lane and a one-lane Link, a stop line at 90 m of each lane, one fixed controller: green 0-30 and
// 35-60 of 65 s, amber 3 s, so all-red is 2 s after each.
Crossing crossing(bool withPlan = true) {
    Crossing c; auto& d = c.d; d.definition = AuthoringDefinition{}; d.definition->duration = 300; d.definition->timeStep = 0.1;
    c.main = addLink(d, {{0, 0}, {200, 0}}, 2, 3.5); c.side = addLink(d, {{100, -100}, {100, 100}}, 1, 3.5);
    if (!withPlan) return c;
    c.controller = putSignalController(d, {"", "Junction", 65, 0, {{1, "Main", 0, 30, 3}, {2, "Side", 35, 60, 3}}});
    for (const auto& lane : editableLink(d, c.main).lanes) putSignalHead(d, {"", {c.main, lane.id}, 90, "", "", "", c.controller, 1});
    putSignalHead(d, {"", {c.side, editableLink(d, c.side).lanes[0].id}, 90, "", "", "", c.controller, 2});
    putInput(d, {"", putRoute(d, {"", {c.main}}), "car", 0, 0, 300});
    putInput(d, {"", putRoute(d, {"", {c.side}}), "car", 120, 0, 300});
    return c;
}
template <class T> T* field(QWidget* in, const char* name) { auto* out = in->findChild<T*>(name); require(out, name); return out; }
QPushButton* ok(QDialog* d) { return d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok); }
QStringList ticked(QListWidget* list) {
    QStringList out; for (int i = 0; i < list->count(); ++i) if (list->item(i)->checkState() == Qt::Checked) out << list->item(i)->text();
    return out;
}
const std::vector<SignalGroup>& groups(const ProjectDocument& d) { return d.definition->signalControllers[0].groups; }
void settle(int ms = 30) { QApplication::processEvents(); QTest::qWait(ms); }

void detectorDialog(const std::filesystem::path& data) { // ACT35
    const auto c = crossing();
    test::FakeObjectTabContext fake(c.d, data); double offered = 0; std::vector<std::string> selected; bool ran = false;
    DetectorsPanel panel(nullptr, fake.context(), {[&](const auto& ids) { selected = ids; }, [&](double m) { offered = m; }});
    fake.refresh = [&] { panel.refresh(); }; panel.translate(); panel.refresh();
    auto original = c.d; const auto lanes = editableLink(original, c.main).lanes;
    const NetworkDetector here{{}, {}, {c.main, lanes[1].id}, {}, 80, 2};
    onDialog("editorDetectorDialog", [&](QDialog* d) {
        auto* list = field<QListWidget>(d, "editorDetectorPhaseList"); auto* every = field<QCheckBox>(d, "editorDetectorEveryLane");
        require(list->count() == 2 && ticked(list).size() == 1 && list->item(0)->checkState() == Qt::Checked, "The lane's own phase is not pre-ticked");
        require(every->isVisible() && !every->isChecked(), "Every lane is not offered, or is on by default");
        // Another lane brings its own phase until the user ticks one.
        auto* lane = field<QComboBox>(d, "editorDetectorLane"); const int was = lane->currentIndex(); lane->setCurrentIndex(lane->count() - 1);
        require(list->item(1)->checkState() == Qt::Checked && list->item(0)->checkState() == Qt::Unchecked, "Another lane kept the first lane's phase");
        require(!every->isVisible(), "Every lane is offered on a one-lane Link");
        lane->setCurrentIndex(was); list->item(1)->setCheckState(Qt::Checked); lane->setCurrentIndex(lane->count() - 1); lane->setCurrentIndex(was);
        require(ticked(list).size() == 2, "Changing the lane undid the user's own ticks");
        list->item(1)->setCheckState(Qt::Unchecked);
        field<QLineEdit>(d, "editorDetectorName")->setText("Main"); field<QDoubleSpinBox>(d, "editorDetectorLength")->setValue(6);
        require(field<QDoubleSpinBox>(d, "editorDetectorDelay")->value() == 0, "A new detector has a delay nobody entered"); field<QDoubleSpinBox>(d, "editorDetectorDelay")->setValue(5);
        every->setChecked(true); ok(d)->click();
    }, ran);
    const auto before = fake.history.revision(); panel.place(here);
    const auto& n = network(fake);
    require(ran && n.detectors.size() == 2 && fake.history.revision() == before + 1, "Every lane did not make one detector a lane in one step");
    require(n.detectors[0].name == "Main 1" && n.detectors[1].name == "Main 2" && n.detectors[0].lane.laneId != n.detectors[1].lane.laneId, "The two are not one a lane");
    for (const auto& x : n.detectors) require(std::abs(x.position - 80) < 1e-6 && x.length == 6 && x.delay == 5, "A detector is elsewhere, or lost its delay");
    require(groups(fake.history.document())[0].actuation->detectorIds.size() == 2 && !groups(fake.history.document())[1].actuation, "The ticked phase does not hold both");
    require(offered == 6 && selected.size() == 2 && panel.table()->rowCount() == 2, "The length, the selection or the rows did not follow");
    // Editing: unticking takes it from the phase; Cancel writes nothing.
    const auto id = n.detectors[0].id; ran = false;
    onDialog("editorDetectorDialog", [&](QDialog* d) {
        auto* list = field<QListWidget>(d, "editorDetectorPhaseList"); require(ticked(list).size() == 1, "The dialog does not show the detector's phase");
        require(!field<QCheckBox>(d, "editorDetectorEveryLane")->isVisible(), "An existing detector offers every lane");
        list->item(0)->setCheckState(Qt::Unchecked); field<QDoubleSpinBox>(d, "editorDetectorPosition")->setValue(70); ok(d)->click();
    }, ran);
    panel.edit(id);
    require(ran && network(fake).detectors[0].position == 70 && groups(fake.history.document())[0].actuation->detectorIds.size() == 1, "The edit was not kept");
    const auto kept = fake.history.revision(); ran = false;
    onDialog("editorDetectorDialog", [](QDialog* d) { field<QDoubleSpinBox>(d, "editorDetectorPosition")->setValue(1); d->reject(); }, ran);
    panel.edit(id); require(ran && fake.history.revision() == kept, "Cancel changed the detector");
    // A zone that does not fit is told in the dialog, which stays open.
    onDialog("editorDetectorDialog", [](QDialog* d) {
        field<QDoubleSpinBox>(d, "editorDetectorPosition")->setValue(199); ok(d)->click(); require(d->isVisible(), "A zone past the lane's end was accepted"); d->reject();
    }, ran);
    panel.edit(id); require(fake.history.revision() == kept, "A refused zone was written");
    // Round a bend the lanes differ in length: each zone is the same distance from its own lane's end.
    auto bent = crossing(false); const auto road = addLink(bent.d, {{0, 300}, {60, 300}, {60, 240}}, 2, 3.5);
    test::FakeObjectTabContext curve(bent.d, data); DetectorsPanel other(nullptr, curve.context(), {}); other.translate();
    const auto sides = editableLink(bent.d, road).lanes; ran = false;
    onDialog("editorDetectorDialog", [](QDialog* d) { field<QCheckBox>(d, "editorDetectorEveryLane")->setChecked(true); ok(d)->click(); }, ran);
    other.place({{}, {}, {road, sides[0].id}, {}, 100, 4});
    const auto& both = network(curve).detectors; require(ran && both.size() == 2, "The bent Link did not get two");
    const auto length = [&](int i) { return slotLength(*detectorSlot(network(curve), both[i])); };
    require(std::abs(length(0) - length(1)) > 1, "The fixture's lanes are equally long"); // forcing
    require(std::abs((length(0) - both[0].position) - (length(1) - both[1].position)) < 1e-6, "The two are not at the same distance from the end");
}
// Owner's check of package #202: from the toolbar a new zone stood past the stop line, so no phase was proposed either.
void newDetectorAtStopLine(const std::filesystem::path& data) {
    auto d = test::fixture(data); auto& c = d.definition->signalControllers[0];
    // The approach's third lane shows another phase, so "every lane" has two proposals to keep apart.
    const auto first = d.network.signalHeads[0]; const auto link = first.lane.linkId; const auto lanes = editableLink(d, link).lanes;
    for (auto& h : d.network.signalHeads) if (h.lane.laneId == lanes[2].id) h.groupNumber = 2;
    test::FakeObjectTabContext fake(d, data); auto shown = fake.context();
    shown.text = [](const std::string& key) { return QString::fromStdString(key == "editorDetectorCallsEach" ? "A sentence far wider than the dialog, as the Thai one is: the ticks are for the chosen lane, every other lane gets its own" : key); }; // its real length
    DetectorsPanel panel(nullptr, shown, {}); fake.refresh = [&] { panel.refresh(); }; panel.translate(); panel.refresh(); bool ran = false;
    onDialog("editorDetectorDialog", [&](QDialog* dialog) {
        auto* lane = field<QComboBox>(dialog, "editorDetectorLane"); auto* position = field<QDoubleSpinBox>(dialog, "editorDetectorPosition");
        lane->setCurrentIndex(lane->findData(QString::fromStdString(lanes[0].id)));
        require(std::abs(position->value() + 2 - first.position) < 1e-6, "A new zone does not end at the stop line");
        require(ticked(field<QListWidget>(dialog, "editorDetectorPhaseList")).size() == 1, "The lane's phase is not proposed");
        position->setValue(20); const int was = lane->currentIndex(); lane->setCurrentIndex(was + 1); require(position->value() == 20, "A typed place was moved"); lane->setCurrentIndex(was);
        QLabel* title{}; for (auto* l : dialog->findChildren<QLabel*>()) if (l->buddy() == field<QListWidget>(dialog, "editorDetectorPhaseList")) title = l;
        dialog->resize(dialog->minimumSizeHint()); settle(); const auto one = title->text(); const int wide = dialog->width(); field<QCheckBox>(dialog, "editorDetectorEveryLane")->setChecked(true);
        require(title->text() != one, "Every lane does not say whose phases are ticked"); // D896
        settle(); require(dialog->width() == wide, "Every lane widened the dialog"); // D898
        require(title->height() >= title->heightForWidth(title->width()), "The lanes' note is cut");
        ok(dialog)->click();
    }, ran);
    fake.actions.at("editorAddDetector")->trigger(); const auto now = fake.history.document(); require(ran && now.network.detectors.size() == lanes.size(), "Every lane did not get one");
    const auto holds = [&](int number) { for (const auto& g : now.definition->signalControllers[0].groups) if (g.number == number) return g.actuation ? g.actuation->detectorIds.size() : 0; return std::size_t{}; };
    require(c.groups.size() >= 2 && holds(first.groupNumber) == lanes.size() - 1 && holds(2) == 1, "A lane's zone does not call the lane's own phase");
}
QDoubleSpinBox* seconds(QDialog* d, int row, int column) {
    return qobject_cast<QDoubleSpinBox*>(field<QTableWidget>(d, "editorActuatedPhases")->cellWidget(row, column));
}
void controllerDialog(const std::filesystem::path& data) { // ACT36
    auto c = crossing();
    putDetector(c.d, {"", "Main", {c.main, editableLink(c.d, c.main).lanes[0].id}, "", 80, 6});
    const auto side = putDetector(c.d, {"", "Side", {c.side, editableLink(c.d, c.side).lanes[0].id}, "", 80, 6});
    test::FakeObjectTabContext fake(c.d, data); bool ran = false;
    ControllersPanel panel(nullptr, fake.context()); fake.refresh = [&] { panel.refresh(); }; panel.translate(); panel.refresh();
    onDialog("editorControllerDialog", [&](QDialog* d) {
        auto* mode = field<QComboBox>(d, "editorControllerMode"); auto* status = field<QLabel>(d, "editorControllerStatus");
        require(mode->currentIndex() == 0 && field<QWidget>(d, "editorSignalGroups")->isVisible(), "A fixed controller does not open as one");
        mode->setCurrentIndex(1);
        require(!field<QWidget>(d, "editorSignalGroups")->isVisible() && field<QWidget>(d, "editorPhaseRanges")->isVisible(), "The other form did not take over");
        for (int row : {0, 1}) {
            require(seconds(d, row, 4)->value() == (row ? 25 : 30) && seconds(d, row, 7)->value() == 3 && seconds(d, row, 8)->value() == 2, "Maximum, amber or all-red is not the plan's");
            for (int column : {3, 6}) require(seconds(d, row, column)->value() < 0 && seconds(d, row, column)->text() == "editorEnterValue", "A minimum or a passage time was guessed");
        }
        require(!ok(d)->isEnabled() && status->text().count("editorPhaseMissing") == 2, "Blank times could be saved");
        for (int row : {0, 1}) { seconds(d, row, 3)->setValue(5); seconds(d, row, 6)->setValue(0); }
        // Nothing calls either phase yet: said, and allowed.
        require(ok(d)->isEnabled() && status->text().count("editorPhaseUncalled") == 2 && status->property("status") == "warning", "A phase nothing calls is not a warning");
        auto* table = field<QTableWidget>(d, "editorActuatedPhases"); auto* list = field<QListWidget>(d, "editorPhaseDetectorList");
        qobject_cast<QComboBox*>(table->cellWidget(0, 9))->setCurrentIndex(1); // minimum recall
        table->selectRow(1);
        for (int i = 0; i < list->count(); ++i) if (list->item(i)->data(Qt::UserRole).toString().toStdString() == side) list->item(i)->setCheckState(Qt::Checked);
        require(status->text() == "editorActuatedOk" && table->item(1, 13)->text() == "1", "A whole plan is not told as one");
        // Fixed time and back keeps what was typed.
        mode->setCurrentIndex(0); require(ok(d)->isEnabled() && status->text() == "editorTimingOk", "The fixed plan came back changed");
        mode->setCurrentIndex(1); require(seconds(d, 1, 3)->value() == 5 && seconds(d, 1, 6)->value() == 0 && table->item(1, 13)->text() == "1", "A mode change lost the times");
        // A minimum over the maximum is the model's refusal, in the dialog.
        seconds(d, 0, 3)->setValue(40); require(!ok(d)->isEnabled() && status->property("status") == "error", "A minimum over the maximum could be saved");
        seconds(d, 0, 3)->setValue(6); ok(d)->click();
    }, ran);
    panel.edit(c.controller);
    const auto saved = fake.history.document().definition->signalControllers[0];
    require(ran && saved.actuated && saved.cycle == 65 && saved.groups[1].greenStart == 35 && saved.groups[1].greenEnd == 60, "The fixed plan was not kept");
    require((*saved.groups[0].actuation == PhaseActuation{6, 30, 0, 2, PhaseRecall::minimum, true, {}}), "Phase 1 is not what was entered");
    require((*saved.groups[1].actuation == PhaseActuation{5, 25, 0, 2, PhaseRecall::none, true, {side}}), "Phase 2 is not what was entered");
    // It opens as it was saved; the order of the rows is the order of service.
    ran = false;
    onDialog("editorControllerDialog", [&](QDialog* d) {
        require(field<QComboBox>(d, "editorControllerMode")->currentIndex() == 1 && seconds(d, 0, 3)->value() == 6, "It does not open on its phases");
        field<QTableWidget>(d, "editorActuatedPhases")->selectRow(1); field<QPushButton>(d, "editorActuatedPhaseUp")->click(); ok(d)->click();
    }, ran);
    panel.edit(c.controller);
    const auto moved = fake.history.document().definition->signalControllers[0];
    require(ran && moved.groups[0] == saved.groups[1] && moved.groups[1] == saved.groups[0], "Moving a phase changed more than the order");
    fake.history.undo(); fake.history.undo(); require(fake.history.document() == c.d, "Two Undo steps are not the way back");
    // Left on fixed time with the phases unfinished: nothing half-written stays.
    ran = false;
    onDialog("editorControllerDialog", [&](QDialog* d) {
        auto* mode = field<QComboBox>(d, "editorControllerMode"); mode->setCurrentIndex(1); mode->setCurrentIndex(0); ok(d)->click();
    }, ran);
    panel.edit(c.controller); require(ran && fake.history.document().definition->signalControllers == c.d.definition->signalControllers, "A look at the other mode left something behind");
}
int items(EditorCanvas& c, const char* tag, const std::string& id = {}) {
    int n = 0; for (auto* i : c.scene()->items()) if (i->data(0).toString() == tag && (id.empty() || i->data(1).toString().toStdString() == id)) ++n;
    return n;
}
void execute(EditorWindow& w, const std::string& id, double position) {
    for (const auto& x : w.history().document().network.detectors) if (x.id == id) { w.canvas()->hooks.detectorChanged(id, position, x.length); break; }
    settle();
}
void window(const std::filesystem::path& data) { // ACT37-ACT39
    const auto c = crossing(); QTemporaryDir dir; const auto path = dir.filePath("a.traffic.json");
    { std::ofstream out(path.toStdString()); out << documentJson(c.d).dump(); }
    EditorWindow w(data, "en"); w.resize(1400, 900); w.show(); w.openFile(path); settle();
    auto& canvas = *w.canvas(); bool ran = false;
    const auto at = [&](double x, double y) { return canvas.mapFromScene(QPointF(x, y)); };
    const auto detectors = [&]() -> const std::vector<NetworkDetector>& { return w.history().document().network.detectors; };
    const auto look = [&] { canvas.resetTransform(); canvas.scale(8, -8); canvas.centerOn(85, 0); settle(); };
    canvas.setTool(EditorCanvas::Tool::detector); look();
    double y = 0; for (const double t : {-1.75, 1.75}) if (const auto head = canvas.mapFromScene(QPointF(70, t)); canvas.viewport()->rect().contains(head)) y = t;
    QTest::mouseMove(canvas.viewport(), at(70, y)); settle();
    require(items(canvas, "detector-preview") == 1, "The tool shows no zone under the pointer"); // ACT37
    QTest::mouseClick(canvas.viewport(), Qt::RightButton, Qt::NoModifier, at(70, y)); settle();
    require(detectors().empty() && !QApplication::activeModalWidget(), "A right-click without Ctrl authored");
    onDialog("editorDetectorDialog", [](QDialog* d) { ok(d)->click(); }, ran);
    QTest::mouseClick(canvas.viewport(), Qt::RightButton, Qt::ControlModifier, at(70, y)); settle();
    require(ran && detectors().size() == 1 && std::abs(detectors()[0].position - 70) < .2 && std::abs(detectors()[0].length - 2) < 1e-9, "The zone is not from the pointer, 2 m downstream");
    require(groups(w.history().document())[0].actuation->detectorIds.size() == 1, "The placed detector calls no phase");
    // Select: drag the zone along its lane, then its downstream end; each is one Undo step. ACT38
    const auto id = detectors()[0].id; canvas.setTool(EditorCanvas::Tool::select); canvas.select(id); look();
    const auto drag = [&](QPoint from, QPoint to) {
        QTest::mousePress(canvas.viewport(), Qt::LeftButton, {}, from);
        for (int i = 1; i <= 4; ++i) { QTest::mouseMove(canvas.viewport(), from + (to - from) * i / 4); settle(5); }
        QTest::mouseRelease(canvas.viewport(), Qt::LeftButton, {}, to); settle();
    };
    require(items(canvas, "detector") == 1 && items(canvas, "detector-grip") == 2, "A selected zone has no grips");
    const auto placed = detectors()[0];
    drag(at(placed.position + 2, y), at(placed.position + 10, y));
    require(std::abs(detectors()[0].length - 10) < .3 && detectors()[0].position == placed.position, "Dragging its end did not set the length");
    require(w.history().undoName() == "editorMoveDetector", "The drag is not one named step");
    const auto longer = detectors()[0];
    drag(at(longer.position + 5, y), at(longer.position + 10, y));
    require(std::abs(detectors()[0].position - longer.position - 5) < .3 && detectors()[0].length == longer.length, "Dragging the zone did not slide it");
    field<QAction>(&w, "editorUndo")->trigger(); require(detectors()[0] == longer, "One Undo did not take the slide back");
    // D864: a zone a few pixels long slides by its middle; a click beside its end chooses what is there.
    canvas.select(id); canvas.resetTransform(); canvas.scale(1.2, -1.2); canvas.centerOn(85, 0); settle();
    const auto small = detectors()[0]; const auto middle = at(small.position + small.length / 2, y);
    drag(middle, middle + QPoint(24, 0));
    require(std::abs(detectors()[0].position - small.position - 20) < 1.5 && detectors()[0].length == small.length, "A small zone changed length instead of sliding");
    field<QAction>(&w, "editorUndo")->trigger(); settle();
    const auto& heads = w.history().document().network.signalHeads; const auto head = std::find_if(heads.begin(), heads.end(), [&](const auto& h) { return h.lane == small.lane; });
    require(head != heads.end(), "No head on the zone's lane");
    execute(w, id, head->position - small.length - 1); look(); canvas.resetTransform(); canvas.scale(4, -4); canvas.centerOn(85, 0); settle();
    canvas.select(id); settle(); QTest::mouseClick(canvas.viewport(), Qt::LeftButton, Qt::ShiftModifier, at(head->position, y)); settle();
    require(canvas.selection().size() == 2, "Shift-click beside a zone's end added nothing");
    canvas.select(id); settle(); QTest::mouseClick(canvas.viewport(), Qt::LeftButton, {}, at(head->position, y)); settle();
    require(canvas.selection() == std::vector<std::string>{head->id}, "A click beside a zone's end did not choose the head");
    // D894: the end of a chosen Link is its own handle, also under a zone that reaches it.
    execute(w, id, 200 - small.length); canvas.select(c.main); canvas.centerOn(185, 0); settle();
    const auto zone = detectors()[0]; const auto roadEnd = [&] { const auto& links = w.history().document().network.links; return std::find_if(links.begin(), links.end(), [&](const auto& l) { return l.id == c.main; })->geometry.back(); };
    require(std::abs(roadEnd().x - 200) < 1e-9, "Fixture: the Link's end is elsewhere");
    drag(at(199.9, y > 0 ? .4 : -.4), at(209.9, y > 0 ? .4 : -.4));
    require(std::abs(roadEnd().x - 210) < 1.5 && detectors()[0].length == zone.length, "The end of a chosen Link under a zone did not move");
    field<QAction>(&w, "editorUndo")->trigger(); settle();
    // A row and the canvas are one selection, both ways.
    canvas.clearSelection(); settle(); auto* table = field<QTableWidget>(&w, "editorDetectorTable");
    require(table->rowCount() == 1 && table->selectedItems().isEmpty(), "The row outlived the canvas selection");
    table->selectRow(0); settle(); require(canvas.selection() == std::vector<std::string>{id}, "A row did not select its zone");
}
void running(const std::filesystem::path& data) { // ACT39
    auto c = crossing(); auto& d = c.d;
    const auto side = putDetector(d, {"", "", {c.side, editableLink(d, c.side).lanes[0].id}, "", 80, 6});
    const auto main = putDetector(d, {"", "", {c.main, editableLink(d, c.main).lanes[0].id}, "", 80, 6});
    d.definition->inputs[0].vehiclesPerHour = 1200; // so the main street extends its green against a call
    auto control = d.definition->signalControllers[0]; control.actuated = true;
    control.groups[0].actuation = PhaseActuation{5, 30, 3, 2, PhaseRecall::minimum, true, {main}};
    control.groups[1].actuation = PhaseActuation{5, 25, 2, 2, PhaseRecall::none, true, {side}};
    putSignalController(d, control);
    QTemporaryDir dir; const auto write = [&](const ProjectDocument& doc, const char* name) {
        const auto path = dir.filePath(name); std::ofstream out(path.toStdString()); out << documentJson(doc).dump(); return path; };
    EditorWindow w(data, "en"); w.resize(1400, 900); w.show(); w.openFile(write(d, "run.traffic.json")); settle();
    auto* status = field<QWidget>(&w, "editorSignalStatus"); auto& canvas = *w.canvas();
    require(status->isHidden(), "The status is shown with no run");
    auto* step = field<QAction>(&w, "editorStep"); auto* phases = field<QTableWidget>(&w, "editorSignalStatusPhases");
    auto* phase = field<QLabel>(&w, "editorSignalStatusPhase"); auto* why = field<QLabel>(&w, "editorSignalStatusWhy"); auto* maximum = field<QLabel>(&w, "editorSignalStatusMaximum");
    step->trigger();
    require(!status->isHidden() && phases->rowCount() == 2 && phase->text().startsWith("1 Main"), "A run does not show its controller");
    require(why->toolTip() == "No other phase is called, so this green stays." && maximum->text() == QString::fromUtf8("–"), "A green nobody ends is not told so");
    require(items(canvas, "run-phase") == 2, "The canvas does not name both phases");
    bool waited = false, occupied = false, served = false;
    for (int i = 0; i < 1500 && !(waited && occupied && served); ++i) {
        step->trigger(); const auto& s = w.runState(); const auto& now = s.actuated[0].rings[0];
        const bool on = items(canvas, "run-detector", side) == 1;
        require(on == (phases->item(1, 2)->text() == "1 / 1"), "The canvas and the table disagree on the detector");
        occupied = occupied || on;
        if (now.interval == PhaseInterval::green && now.phase == 0 && now.conflictSince) {
            waited = true; const double seconds = double(s.tick - *now.conflictSince) * .1;
            require(maximum->text().startsWith(QString::number(std::min(30., seconds)) + " / 30") || maximum->text().startsWith(QString::number(std::min(30., seconds), 'f', 1) + " / 30"), "The maximum timer is not the run's");
            require(phases->item(1, 1)->text() == QString::fromUtf8("Red · next") && why->text().contains("2 Side"), "The called phase is not next");
        }
        served = served || (now.phase == 1 && now.interval == PhaseInterval::green && phase->text().startsWith("2 Side"));
    }
    require(waited && occupied && served, "The run never called, saw or served the side street"); // forcing
    // ACT44: Results -> Signal phases shows the run's rows; a batch shows its own; without a controller it has no tab.
    auto* results = field<QTableWidget>(&w, "editorSignalPhaseTable"); auto* tabs = field<QTabWidget>(&w, "editorResultsTabs");
    const auto tab = [&] { for (int i = 0; i < tabs->count(); ++i) if (tabs->widget(i)->isAncestorOf(results)) return i; return -1; };
    const auto open = [&] { for (QWidget* p = tabs; p; p = p->parentWidget()) if (auto* dock = qobject_cast<QDockWidget*>(p)) { dock->show(); dock->raise(); }
        for (QWidget *p = tabs->parentWidget(), *child = tabs; p; child = p, p = p->parentWidget()) if (auto* outer = qobject_cast<QTabWidget*>(p)) for (int i = 0; i < outer->count(); ++i) if (outer->widget(i)->isAncestorOf(child) || outer->widget(i) == child) outer->setCurrentIndex(i);
        settle(); tabs->setCurrentIndex(tab()); settle(); };
    open(); step->trigger(); settle();
    require(tabs->isTabVisible(tab()) && results->isVisible() && results->rowCount() == 2 && results->item(1, 1)->text() == "2 Side", "Results does not show the phases");
    require(results->item(0, 2)->text().toInt() >= 1 && results->item(0, 2)->text().toInt() == results->item(0, 6)->text().toInt() + results->item(0, 7)->text().toInt(), "Greens are not gap-outs and max-outs");
    field<QLineEdit>(&w, "editorSeeds")->setText("1-2"); field<QAction>(&w, "editorRunSeeds")->trigger();
    for (int i = 0; i < 600; ++i) { settle(20); if (i % 10 == 9) open(); if (results->rowCount() == 2 && results->item(0, 2)->text() == "2") break; }
    open(); require(results->rowCount() == 2 && results->item(0, 2)->text() == "2" && !results->item(0, 4)->text().isEmpty(), "A batch does not show its phases");
    tabs->setCurrentIndex(0);
    // The rows and the tags are read from the state: showing them changes nothing. Another project hides them.
    auto still = crossing(); w.openFile(write(still.d, "fixed.traffic.json")); settle(); require(status->isHidden(), "The status outlived its run");
    require(!tabs->isTabVisible(tab()), "A project without an actuated controller has the tab");
    step->trigger(); require(status->isHidden() && items(canvas, "run-phase") == 0, "A fixed-time run shows an actuated status");
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try {
        require(argc > 1, "Expected data directory"); const std::filesystem::path data(argv[1]);
        detectorDialog(data); newDetectorAtStopLine(data); controllerDialog(data); window(data); running(data);
        std::cout << "detector ui tests passed\n"; return 0;
    } catch (const std::exception& e) { std::cerr << "detector ui tests failed: " << e.what() << "\n"; return 1; }
}
