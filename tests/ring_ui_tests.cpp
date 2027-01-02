// M4.1 slice B1.3 (docs/reference/SIGNAL_RINGS.md §4.2, D860): two rings in the editor, row RNG13. The controller dialog
// over the fake context, the drawn plan's waits, then a run and Problems in the real window.
#include "dialog_fit_support.hpp"
#include "panel_test_support.hpp"
#include "ui_test_storage.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/core/signal_actuation.hpp"
#include "../src/model/demand/signal_control.hpp"
#include "../src/shell/clock_spans.hpp"
#include "../src/shell/controllers_panel.hpp"
#include "../src/shell/editor_window.hpp"
#include "../src/shell/ring_views.hpp"
#include "../src/shell/signal_head_editor.hpp"
#include "../src/shell/table_paste.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QGraphicsItem>
#include <QDockWidget>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QMessageBox>
#include <QMimeData>
#include <QScreen>
#include <QSpinBox>
#include <QTemporaryDir>
#include <QTest>
#include <algorithm>
#include <cmath>
using namespace multra;
using namespace multra::test;
namespace {
enum Column { number, place, name, minimum, maximum, second, passage, amber, allRed, recall, lock, dual, together, detectors };
template <class T> T* field(QWidget* in, const QString& name) { auto* out = in->findChild<T*>(name); require(out, qPrintable(name)); return out; }
void settle(int ms = 20) { QApplication::processEvents(); QTest::qWait(ms); }
SignalController& control(ProjectDocument& d) { return d.definition->signalControllers[0]; }
// The shipped eight-phase example, its phases renamed P1-P8. West is 1 and 6, East 5 and 2, South 3 and 8, North 7 and 4.
ProjectDocument eight(const std::filesystem::path& data) {
    auto d = fixture(data, "four-leg-eight-phase");
    for (auto& g : control(d).groups) g.name = "P" + std::to_string(g.number);
    return d;
}
struct Form {
    QDialog* d; QTableWidget* table; QLabel* status;
    explicit Form(QDialog* dialog) : d(dialog), table(field<QTableWidget>(dialog, "editorActuatedPhases")), status(field<QLabel>(dialog, "editorControllerStatus")) {}
    QComboBox* list(int row) const { auto* out = qobject_cast<QComboBox*>(table->cellWidget(row, number)); require(out, "A phase number is not a list"); return out; }
    void renumber(int row, int to) { list(row)->setCurrentIndex(list(row)->findData(to)); settle(); }
    QCheckBox* box(int row, int column) const { return table->cellWidget(row, column)->findChild<QCheckBox*>(); }
    QDoubleSpinBox* seconds(int row, int column) const { return qobject_cast<QDoubleSpinBox*>(table->cellWidget(row, column)); }
    QString phases() const { // number:name of every row, in table order
        QStringList out; for (int r = 0; r < table->rowCount(); ++r) out << list(r)->currentText() + ":" + qobject_cast<QLineEdit*>(table->cellWidget(r, name))->text();
        return out.join(" ");
    }
    void rings(int count) { field<QComboBox>(d, "editorControllerRings")->setCurrentIndex(count - 1); settle(); }
    QPushButton* ok() const { return d->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok); }
};
// Heads by the name of the phase they show: what must not change when phases are renumbered.
std::map<std::string, std::string> shown(ProjectDocument d) {
    std::map<std::string, std::string> out;
    for (const auto& h : d.network.signalHeads) for (const auto& g : control(d).groups) if (g.number == h.groupNumber) out[h.id] = g.name;
    return out;
}
void fromOneRing(const std::filesystem::path& data) {
    auto d = fixture(data); auto& c = control(d); c.actuated = true;
    for (auto& g : c.groups) { g.name = std::string(1, "WESN"[g.number - 1]); g.actuation = PhaseActuation{5, 20, 2, 2, PhaseRecall::minimum, true, {}}; }
    const auto before = shown(d); FakeObjectTabContext fake(d, data); bool ran = false;
    ControllersPanel panel(nullptr, fake.context()); fake.refresh = [&] { panel.refresh(); }; panel.translate(); panel.refresh();
    onDialog("editorControllerDialog", [&](QDialog* dialog) {
        Form f(dialog); auto* up = field<QPushButton>(dialog, "editorActuatedPhaseUp"); auto* add = field<QPushButton>(dialog, "editorAddActuatedPhase");
        for (int column : {place, dual, together}) require(f.table->isColumnHidden(column), "One ring shows the settings of two");
        require(up->isVisible() && !field<QWidget>(dialog, "editorRingPlan")->isVisible() && f.status->text() == "editorActuatedOk", "One ring changed");
        f.rings(2);
        require(f.phases() == "1:W 2:E 3:S 4:N" && !up->isVisible() && field<QWidget>(dialog, "editorRingPlan")->isVisible(), "Two rings lost the phases or kept one ring's form");
        for (int r = 0; r < 4; ++r) require(f.box(r, dual)->isChecked() == (r % 2 == 1) && f.box(r, together)->isChecked(), "Dual entry is not proposed on 2 and 4 alone");
        require(f.table->item(1, place)->text() == QString::fromUtf8("1 · A") && f.table->item(2, place)->text() == QString::fromUtf8("1 · B"), "The number does not place the phase");
        require(f.ok()->isEnabled() && f.status->text() == "editorRingEmpty" && f.status->property("status") == "warning", "An empty ring is not told, or refused");
        // East joins ring 2 on side A: green with West, whose turn crosses it.
        f.renumber(1, 6);
        require(f.phases() == "1:W 3:S 4:N 6:E" && f.table->item(3, place)->text() == QString::fromUtf8("2 · A"), "A new number did not move the phase to its place");
        require(f.status->text() == "editorPhasesCross" && f.ok()->isEnabled(), "Crossing traffic of two phases is not told");
        // Across the barrier it is never green with West; with South and North's ring, it may meet both.
        f.renumber(0, 6); require(f.phases() == "1:E 3:S 4:N 6:W", "A number in use did not swap the two");
        f.renumber(0, 4); require(f.phases() == "1:N 3:S 4:E 6:W", "The second swap is wrong");
        // A tick taken off stays off over one ring and back; the first free number is given, in its place.
        f.box(2, dual)->setChecked(false); f.box(3, dual)->setChecked(true); f.rings(1); f.rings(2);
        require(!f.box(2, dual)->isChecked() && f.box(3, dual)->isChecked(), "One ring and back changed dual entry");
        // D895: dragged as narrow as it goes, no field runs out of the form; on a screen too small for that it scrolls sideways.
        { const auto size = dialog->size(); dialog->resize(1, size.height()); settle();
          auto* mode = field<QComboBox>(dialog, "editorControllerMode"); auto* page = dialog->findChild<QScrollArea*>();
          require(page && page->isAncestorOf(mode) && page->widget()->width() - page->viewport()->width() <= page->horizontalScrollBar()->maximum() &&
                  (page->horizontalScrollBar()->maximum() == 0 || page->widget()->minimumSizeHint().width() > dialog->screen()->availableGeometry().width() * 0.8 - 20),
                  "The narrowed controller dialog hides its right side"); dialog->resize(size); settle(); }
        add->click(); settle();
        require(f.phases().startsWith("1:N 2:") && f.table->rowCount() == 5 && f.box(1, dual)->isChecked() && !f.ok()->isEnabled(), "The added phase is not the first free number with blank times");
        for (int column : {minimum, maximum, passage, allRed}) f.seconds(1, column)->setValue(5);
        qobject_cast<QComboBox*>(f.table->cellWidget(1, recall))->setCurrentIndex(1);
        // Over the fixed plan and back, the heads still follow.
        auto* mode = field<QComboBox>(dialog, "editorControllerMode"); mode->setCurrentIndex(0); mode->setCurrentIndex(1); settle();
        require(f.phases().startsWith("1:N 2:") && f.ok()->isEnabled(), "The fixed plan's form lost the phases"); f.ok()->click();
    }, ran);
    panel.edit(c.id); auto saved = fake.history.document();
    require(ran && control(saved).rings == 2 && control(saved).groups.size() == 5 && control(saved).groups[2].number == 3, "Two rings were not saved in number order");
    require(shown(saved) == before, "A signal head does not show the phase it showed");
    require(crossingPhases(saved.network, control(saved), saved.network.signalHeads) == std::vector<std::pair<int, int>>{{1, 6}}, "The model and the drawing disagree");
    fake.history.undo(); require(fake.history.document() == d, "One Undo does not take back the phases and the heads");
}
// RNG15, the way the gate's exercise goes: the fixed four-leg's controller becomes the eight phases in one dialog. The heads
// of three lanes of an approach follow it to its through phase, so only the four right-turn heads are left to change.
// The times are a real junction's sheet, D867: docs/evidence/l2-timing-sheet.md.
constexpr std::array<std::array<double, 5>, 8> sheet{{{5, 15, 3, 4, 1}, {10, 40, 6, 4, 2}, {5, 15, 3, 4, 1}, {8, 40, 3, 4, 2},
    {5, 15, 3, 4, 1}, {10, 40, 6, 4, 2}, {5, 15, 3, 4, 1}, {8, 25, 3, 4, 2}}};
void fromFixedToEight(const std::filesystem::path& data) {
    const auto d = fixture(data); FakeObjectTabContext fake(d, data); bool ran = false;
    ControllersPanel panel(nullptr, fake.context()); fake.refresh = [&] { panel.refresh(); }; panel.translate(); panel.refresh();
    onDialog("editorControllerDialog", [&](QDialog* dialog) {
        field<QComboBox>(dialog, "editorControllerMode")->setCurrentIndex(1); Form f(dialog); f.rings(2);
        const auto rowOf = [&](int n) { for (int r = 0; r < f.table->rowCount(); ++r) if (f.list(r)->currentData().toInt() == n) return r; return -1; };
        f.renumber(rowOf(1), 6); f.renumber(rowOf(3), 8);
        require(f.box(rowOf(6), dual)->isChecked() && f.box(rowOf(8), dual)->isChecked(), "Dual entry did not follow the new numbers");
        f.box(rowOf(6), dual)->setChecked(false); f.renumber(rowOf(6), 5); f.renumber(rowOf(5), 6); // by hand: off for 6 stays off for 5, then is 5's own
        require(f.box(rowOf(6), dual)->isChecked(), "The tick is not the number's again");
        for (int k = 0; k < 4; ++k) { field<QPushButton>(dialog, "editorAddActuatedPhase")->click(); settle(); }
        require(f.table->rowCount() == 8 && !field<QPushButton>(dialog, "editorAddActuatedPhase")->isEnabled(), "Four added phases do not fill 1 to 8");
        for (int r = 0; r < 8; ++r) {
            require(f.list(r)->currentData().toInt() == r + 1 && f.box(r, dual)->isChecked() == (r % 2 == 1), "The eight are not in order, dual entry on the through phases");
            for (std::size_t k = 0; k < 5; ++k) f.seconds(r, std::array{minimum, maximum, passage, amber, allRed}[k])->setValue(sheet[r][k]);
            qobject_cast<QComboBox*>(f.table->cellWidget(r, recall))->setCurrentIndex(r == 1 || r == 5); f.box(r, lock)->setChecked(r == 1 || r == 5);
        }
        require(f.ok()->isEnabled(), "Eight whole phases cannot be saved"); f.ok()->click();
    }, ran);
    panel.edit(d.definition->signalControllers[0].id); auto now = fake.history.document(); const auto sound = eight(data);
    require(ran && control(now).groups.size() == 8, "The eight phases were not saved");
    for (std::size_t r = 0; r < 8; ++r) { const auto& g = control(now).groups[r]; const auto& a = *g.actuation; const bool main = r == 1 || r == 5;
        require(std::array{a.minGreen, a.maxGreen, a.passage, g.amber, a.allRed} == sheet[r] && a.lockCalls == main && a.dualEntry == (r % 2 == 1)
            && a.recall == (main ? PhaseRecall::minimum : PhaseRecall::none), "The saved plan is not the sheet's"); }
    int changed = 0;
    for (std::size_t h = 0; h < now.network.signalHeads.size(); ++h) if (now.network.signalHeads[h].groupNumber != sound.network.signalHeads[h].groupNumber) {
        ++changed; now.network.signalHeads[h].groupNumber = sound.network.signalHeads[h].groupNumber; }
    require(changed == 4, "More than the four right-turn heads are left to change");
    require(signalControlIssues(now.network, *now.definition).empty() && crossingPhases(now.network, control(now), now.network.signalHeads).empty(), "The plan is not sound");
}
void eightPhases(const std::filesystem::path& data) {
    auto d = eight(data); std::swap(control(d).groups[0], control(d).groups[1]); // ring 1 serves 2 before 1: a lagging turn
    FakeObjectTabContext fake(d, data); bool ran = false;
    ControllersPanel panel(nullptr, fake.context()); fake.refresh = [&] { panel.refresh(); }; panel.translate(); panel.refresh();
    onDialog("editorControllerDialog", [&](QDialog* dialog) {
        Form f(dialog);
        require(f.status->text() == "editorActuatedOk", "A sound eight-phase plan is told to cross");
        require(!field<QPushButton>(dialog, "editorAddActuatedPhase")->isEnabled(), "A ninth phase is offered");
        require(f.phases().startsWith("2:P2 1:P1 3:P3"), "The dialog reordered the file");
        f.table->selectRow(1); settle(); require(field<QLabel>(dialog, "editorRingPartners")->text() == "editorRingPartners", "The partners are not told");
        f.ok()->click();
    }, ran);
    panel.edit(d.definition->signalControllers[0].id); require(ran && fake.history.document().definition->signalControllers == d.definition->signalControllers, "Opening and confirming changed the plan");
    ran = false;
    onDialog("editorControllerDialog", [&](QDialog* dialog) {
        Form f(dialog); f.renumber(0, 6); require(f.phases() == "6:P2 1:P1 3:P3 4:P4 5:P5 2:P6 7:P7 8:P8", "A lagging order was lost to a renumbering"); f.ok()->click();
    }, ran);
    panel.edit(d.definition->signalControllers[0].id); require(ran && shown(fake.history.document()) == shown(d), "The heads did not follow a swap");
}
// D864, a session's review: numbers changed in either form keep heads, times and detectors with their phase.
void numbersKeepTheirPhase(const std::filesystem::path& data) {
    const auto d = eight(data); const auto id = d.definition->signalControllers[0].id;
    const auto edit = [&](const ProjectDocument& from, const std::function<void(QDialog*)>& act) {
        FakeObjectTabContext fake(from, data); ControllersPanel panel(nullptr, fake.context()); fake.refresh = [&] { panel.refresh(); }; panel.translate(); panel.refresh();
        bool ran = false; onDialog("editorControllerDialog", act, ran); panel.edit(id); require(ran, "The dialog did not open"); return fake.history.document(); };
    // Swapped by detectors, then confirmed on fixed time.
    const auto swapped = edit(d, [](QDialog* dialog) { Form f(dialog); f.renumber(0, 2); field<QComboBox>(dialog, "editorControllerMode")->setCurrentIndex(0); settle(); f.ok()->click(); });
    require(!swapped.definition->signalControllers[0].actuated && swapped != d && shown(swapped) == shown(d), "Heads did not follow a swap confirmed on fixed time");
    // Phase 2 removed and its number given to 6: its heads must not join 6's.
    const auto taken = edit(d, [](QDialog* dialog) {
        Form f(dialog); f.table->selectRow(1); field<QPushButton>(dialog, "editorRemoveActuatedPhase")->click(); settle(); f.renumber(4, 2); require(f.phases().contains("2:P6"), "The number was not given");
        f.ok()->click(); require(dialog->isVisible() && field<QLabel>(dialog, "editorFormError")->text().startsWith("EDIT_SIGNAL_GROUP_TAKEN"), "Heads of a removed phase joined another"); dialog->reject(); });
    require(taken == d, "A refused change was written");
    // The fixed form: a swap of two numbers takes each row's own detector times along.
    auto fixed = d; control(fixed).actuated = false; control(fixed).groups[0].actuation->minGreen = 7;
    const auto after = edit(fixed, [](QDialog* dialog) {
        auto* groups = field<QTableWidget>(dialog, "editorSignalGroups"); const auto number = [&](int r) { return qobject_cast<QSpinBox*>(groups->cellWidget(r, 0)); };
        number(0)->setValue(99); number(1)->setValue(1); number(0)->setValue(2); settle(); Form(dialog).ok()->click(); });
    const auto& now = after.definition->signalControllers[0].groups; const auto& was = control(fixed).groups;
    require(now[0].number == 2 && now[0].actuation == was[0].actuation && now[1].number == 1 && now[1].actuation == was[1].actuation, "A changed number lost or swapped the detector times");
    require(after.network.signalHeads != fixed.network.signalHeads && shown(after) == shown(fixed), "Heads did not follow a number changed on fixed time");
    // D866: each form goes on from what the other did. A swap by detectors, undone on fixed time, leaves the heads alone.
    const auto swapBack = [](QDialog* dialog) {
        Form f(dialog); f.renumber(0, 2); auto* mode = field<QComboBox>(dialog, "editorControllerMode"); mode->setCurrentIndex(0); settle();
        auto* groups = field<QTableWidget>(dialog, "editorSignalGroups"); std::vector<QSpinBox*> two;
        for (int r = 0; r < groups->rowCount(); ++r) if (auto* n = qobject_cast<QSpinBox*>(groups->cellWidget(r, 0)); n->value() < 3) two.push_back(n);
        const int a = two[0]->value(), b = two[1]->value(); two[0]->setValue(99); two[1]->setValue(a); two[0]->setValue(b); settle(); return mode; };
    const auto undone = edit(d, [&](QDialog* dialog) { swapBack(dialog); Form(dialog).ok()->click(); });
    require(!undone.definition->signalControllers[0].actuated && undone.network.signalHeads == d.network.signalHeads, "A swap undone on fixed time still moved the heads");
    const auto returned = edit(d, [&](QDialog* dialog) { swapBack(dialog)->setCurrentIndex(1); settle(); Form(dialog).ok()->click(); });
    require(returned.network.signalHeads == d.network.signalHeads && shown(returned) == shown(d), "A swap undone on fixed time came back by detectors");
}
void manyGroupsFit(const std::filesystem::path& data) { // D866: OK stays on a laptop's screen however many groups there are
    auto d = eight(data); auto& c = control(d); c.actuated = false; c.cycle = 200; c.groups.clear();
    for (int k = 0; k < 24; ++k) c.groups.push_back({k + 1, "G", k * 8., k * 8. + 3, 3});
    for (auto& h : d.network.signalHeads) h.groupNumber = 1;
    FakeObjectTabContext fake(d, data); ControllersPanel panel(nullptr, fake.context()); panel.translate(); panel.refresh(); bool ran = false;
    onDialog("editorControllerDialog", [&](QDialog* dialog) {
        settle(); require(dialog->minimumSizeHint().height() <= 660, ("The dialog asks for " + std::to_string(dialog->minimumSizeHint().height())).c_str());
        dialog->resize(dialog->width(), 660); settle(); auto* ok = Form(dialog).ok();
        require(dialog->height() <= 660 && dialog->rect().contains(QRect(ok->mapTo(dialog, QPoint()), ok->size())), "OK is off the dialog"); dialog->reject();
    }, ran);
    panel.edit(c.id); require(ran, "The dialog did not open");
}
// Owner's check of package #202: with two rings the dialog ran off a 1536 x 816 screen, and eight unfinished phases left one row in view.
void eightFitWhileFilledIn(const std::filesystem::path& data) {
    const auto d = fixture(data); FakeObjectTabContext fake(d, data); bool ran = false;
    ControllersPanel panel(nullptr, fake.context()); panel.translate(); panel.refresh();
    onDialog("editorControllerDialog", [&](QDialog* dialog) {
        field<QComboBox>(dialog, "editorControllerMode")->setCurrentIndex(1); Form f(dialog);
        const auto area = dialog->screen()->availableGeometry(); dialog->move(area.bottomRight() - QPoint(300, 200)); settle(); // where it cannot grow in place
        f.rings(2); require(dialog->frameGeometry().right() <= area.right() || dialog->frameGeometry().left() == area.left(), "Two rings push the dialog off the right of the screen");
        require(dialog->frameGeometry().bottom() <= area.bottom() || dialog->frameGeometry().top() == area.top(), "Two rings push the dialog off the bottom of the screen");
        const int height = dialog->height();
        for (int k = 0; k < 4; ++k) {
            field<QPushButton>(dialog, "editorAddActuatedPhase")->click(); settle();
            const auto row = f.table->visualRect(f.table->selectionModel()->selectedIndexes().front());
            require(f.table->selectionModel()->selectedIndexes().front().row() == f.table->rowCount() - 1 && f.table->viewport()->rect().contains(row.center()), "An added phase is out of view");
        }
        require(f.table->viewport()->height() >= 3 * f.table->rowHeight(0) - 2, "Fewer than three phases are in view");
        requireFitsScreen(*dialog); // D888: on a short screen the body scrolls and Confirm stays
        require(f.status->text().split('\n').size() >= 12 && dialog->height() <= height, "The messages made the dialog taller"); // forcing: sixteen lines
        require(field<QWidget>(dialog, "editorControllerStatusScroll")->height() <= 5 * f.status->fontMetrics().lineSpacing(), "The messages took the table's room");
        dialog->reject();
    }, ran);
    panel.edit(d.definition->signalControllers[0].id); require(ran, "The dialog did not open");
}
// D896 (package #209): one Esc threw away eight phases typed in.
void leavingAsks(const std::filesystem::path& data) {
    const auto d = eight(data); FakeObjectTabContext fake(d, data); ControllersPanel panel(nullptr, fake.context()); panel.translate(); panel.refresh();
    const auto leave = [&](bool change, bool escape, QMessageBox::StandardButton answer) {
        int asked = 0; bool ran = false, stayed = false;
        onDialog("editorControllerDialog", [&](QDialog* dialog) {
            if (change) field<QLineEdit>(dialog, "editorControllerName")->setText("Changed");
            QTimer::singleShot(0, dialog, [&] { if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) { ++asked; box->button(answer)->click(); } });
            if (escape) QTest::keyClick(dialog, Qt::Key_Escape); else dialog->close();
            settle(); stayed = dialog->isVisible(); if (stayed) dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Cancel)->click();
        }, ran);
        const auto before = fake.history.revision(); panel.edit(d.definition->signalControllers[0].id);
        require(ran && fake.history.revision() == before, "Leaving the dialog wrote something"); return std::pair{asked, stayed};
    };
    for (const bool escape : {true, false}) {
        require(leave(false, escape, QMessageBox::No) == std::pair{0, false}, "Leaving an unchanged dialog asks");
        require(leave(true, escape, QMessageBox::No) == std::pair{1, true}, "A changed dialog closed without the author's yes"); // and Cancel then closes it unasked
        require(leave(true, escape, QMessageBox::Yes) == std::pair{1, false}, "The author's yes did not close the dialog");
    }
}
void pasteKeepsRows(const std::filesystem::path& data) { // D864: rows a paste adds are ordered after it, not under it
    auto d = eight(data); auto& all = control(d).groups; std::erase_if(all, [](const auto& g) { return g.number != 1 && g.number != 2 && g.number != 6; });
    for (auto& h : d.network.signalHeads) h.groupNumber = 1;
    FakeObjectTabContext fake(d, data); bool ran = false; ControllersPanel panel(nullptr, fake.context()); panel.translate(); panel.refresh();
    onDialog("editorControllerDialog", [&](QDialog* dialog) {
        Form f(dialog); f.table->clearSelection(); f.table->setCurrentCell(0, minimum); f.table->selectionModel()->select(f.table->model()->index(0, minimum), QItemSelectionModel::ClearAndSelect);
        QMimeData sheet; sheet.setText("11\t31\n12\t32\n16\t36\n13\t33\n"); pasteIntoTable(f.table, &sheet); settle();
        require(f.table->rowCount() == 4 && f.phases().startsWith("1:P1 2:P2 3:") && f.phases().endsWith("6:P6"), "The added phase is not in its place");
        const double wanted[] = {11, 12, 13, 16}; for (int r = 0; r < 4; ++r) require(f.seconds(r, minimum)->value() == wanted[r] && f.seconds(r, maximum)->value() == wanted[r] + 20, "Pasted times are on another phase");
        dialog->reject();
    }, ran);
    panel.edit(d.definition->signalControllers[0].id); require(ran, "The dialog did not open");
}
void plan() { // worked by hand: ring 1 is 15+5+30 = 50 s to its last green's end, ring 2 20+5+30 = 55 s; side B 30 s and none
    RingPlanView view(nullptr, {});
    view.setPhases({{1, "", 5, 15, 3, 2}, {2, "", 5, 30, 3, 2}, {5, "", 5, 20, 3, 2}, {6, "", 5, 30, 4, 1}, {4, "", 5, 30, 3, 2}}, 2);
    const auto waits = view.waits();
    require(waits[0][0] && std::abs(*waits[0][0] - 5) < 1e-9 && waits[1][0] && std::abs(*waits[1][0]) < 1e-9, "The shorter ring does not wait for the other");
    require(waits[0][1] && std::abs(*waits[0][1]) < 1e-9 && !waits[1][1], "A side without a phase has a wait");
    view.resize(view.sizeHint()); require(!view.grab().isNull(), "The plan does not draw");
}
void running(const std::filesystem::path& data) {
    const auto d = eight(data); QTemporaryDir dir; const auto path = dir.filePath("eight.traffic.json");
    { std::ofstream out(path.toStdString()); out << documentJson(d).dump(); }
    EditorWindow w(data, "en"); w.resize(1440, 900); w.show(); w.openFile(path); settle();
    auto* step = field<QAction>(&w, "editorStep"); auto* why1 = field<QLabel>(&w, "editorSignalStatusRing1Why"); auto* why2 = field<QLabel>(&w, "editorSignalStatusRing2Why");
    auto* head1 = field<QLabel>(&w, "editorSignalStatusRing1Phase"); auto* head2 = field<QLabel>(&w, "editorSignalStatusRing2Phase"); auto* cross = field<QLabel>(&w, "editorSignalStatusCross");
    RingPhaseGrid* grid = nullptr; for (auto* x : w.findChildren<QWidget*>("editorSignalStatusGrid")) grid = dynamic_cast<RingPhaseGrid*>(x);
    w.canvas()->resetTransform(); w.canvas()->scale(6, -6); w.canvas()->centerOn(0, 0); // near enough that the four approaches are apart
    step->trigger();
    require(grid && grid->isVisible() && !field<QTableWidget>(&w, "editorSignalStatusPhases")->isVisible() && grid->cells().size() == 8, "Two rings are not shown as two rows of cells");
    bool held = false, pair = false, entered = false, stacked = false; std::string promised;
    for (int i = 0; i < 2500 && !(held && pair && entered); ++i) {
        step->trigger(); const auto& s = w.runState(); const auto& a = s.actuated[0]; const auto& c = s.scenario->actuatedControllers[0];
        for (std::size_t p = 0; p < 8; ++p) require(grid->cells()[p].color == phaseColor(a, p) && grid->cells()[p].number == static_cast<int>(p) + 1, "A cell is not the run's colour");
        const auto& r1 = a.rings[0]; const auto& r2 = a.rings[1];
        if (r1.interval == PhaseInterval::green && r2.interval == PhaseInterval::green) {
            pair = pair || (head1->text().startsWith(QString::fromUtf8("Ring 1 · %1 P").arg(r1.phase + 1)) && head2->text().startsWith(QString::fromUtf8("Ring 2 · %1 P").arg(r2.phase + 1)));
            const auto done = [&](const RingState& r) { const auto& p = c.phases[r.phase]; const auto t = [&](double x) { return static_cast<std::uint64_t>(std::llround(x / .1)); };
                return r.conflictSince && s.tick - r.since >= t(p.minGreen) && (s.tick - r.lastPresence >= t(p.passage) || s.tick - *r.conflictSince >= t(p.maxGreen)); };
            const bool leaving = [&] { for (std::size_t r : {0, 1}) { const auto n = nextCalled(c, a, r); if (n != noPhase && c.phases[n].side == a.side) return false; } return true; }();
            if (leaving && done(r1) != done(r2)) { // one is done and stays green for the other
                const auto& waits = done(r1) ? *why1 : *why2; const auto& other = done(r1) ? r2 : r1;
                require(waits.toolTip() == "Ready to end. Waits for phase " + QString("%1 P%1").arg(other.phase + 1) + " at the barrier.", "The ring that is done does not say what it waits for");
                require((done(r1) ? why2 : why1)->toolTip().startsWith("Ends in "), "The other ring does not say when it ends"); held = true;
            }
            if (leaving) require(cross->toolTip().startsWith("Both rings cross the barrier together."), "The crossing is not told");
        }
        if (a.crossing) for (std::size_t r : {0, 1}) if (a.rings[r].next != noPhase) { entered = true; require(grid->cells()[a.rings[r].next].next, "The phase after the barrier is not marked"); }
        if (!stacked) { // two phases of an approach never cover each other
            std::vector<QRectF> tags; for (auto* item : w.canvas()->scene()->items()) if (item->data(0).toString() == "run-phase")
                tags.push_back(item->deviceTransform(w.canvas()->viewportTransform()).mapRect(item->boundingRect()));
            require(tags.size() == 8, "Not every phase is named on the canvas");
            for (std::size_t k = 0; k < tags.size(); k += 1) for (std::size_t m = k + 1; m < tags.size(); ++m) {
                const auto over = tags[k].intersected(tags[m]); require(over.width() < 3 || over.height() < 3, "Two phase names cover each other"); }
            // D863: near, the words; far, where they would cover each other, the numbers alone, and still apart.
            const auto widest = [&] { double wide = 0; std::vector<QRectF> at; for (auto* item : w.canvas()->scene()->items()) if (item->data(0).toString() == "run-phase") {
                    at.push_back(item->deviceTransform(w.canvas()->viewportTransform()).mapRect(item->boundingRect())); wide = std::max(wide, at.back().width()); }
                require(at.size() == 8, "A zoom lost a phase"); return wide; };
            const auto held = w.canvas()->transform(); w.canvas()->setTransform(QTransform::fromScale(6, -6)); w.canvas()->centerOn(0, 0); settle(); const double near = widest();
            w.canvas()->setTransform(QTransform::fromScale(1, -1)); w.canvas()->centerOn(0, 0); settle(); const double far = widest();
            require(near > 60 && far < 40, "The phase tags do not fit their words to the zoom");
            w.canvas()->setTransform(held); settle();
            stacked = true;
        }
    }
    require(pair && held && entered, "The run never showed a pair, a wait at the barrier or a crossing"); // forcing
    // Problems: none for the sound plan; swapping the through phases of East and North makes them meet.
    const auto told = [&] { field<QAction>(&w, "editorRecheck")->trigger(); settle(); int n = 0; auto* t = field<QTableWidget>(&w, "editorProblemTable");
        for (int r = 0; r < t->rowCount(); ++r) for (int k = 0; k < t->columnCount(); ++k) if (t->item(r, k) && t->item(r, k)->text().contains("two-ring signal")) ++n;
        return n; };
    require(told() == 0, "Problems names a crossing in a sound plan");
    auto wrong = d; for (auto& h : wrong.network.signalHeads) if (h.groupNumber == 2 || h.groupNumber == 4) h.groupNumber = 6 - h.groupNumber;
    { std::ofstream out(path.toStdString()); out << documentJson(wrong).dump(); }
    w.openFile(path); settle(); require(told() >= 1, "Problems does not name phases whose traffic meets");
}
// Owner on package 193: "กดเริ่มจำลอง มีการเปลี่ยนสถานะ window จากเต็มจอ เป็นไม่เต็ม และขยายใหญ่ขึ้น" (D862). The status asked the
// window for its whole height; it now scrolls in the panel. Both kinds of controller, on a laptop's height.
void windowKeepsItsSize(const std::filesystem::path& data) {
    for (const bool two : {true, false}) {
        EditorWindow w(data, "th"); w.resize(1366, 700); w.show(); settle();
        auto d = eight(data); if (!two) { auto& c = control(d); c.rings = 1; for (auto& g : c.groups) g.actuation->dualEntry = false; }
        const auto path = QDir::temp().filePath("multra-ring-window.traffic.json"); { std::ofstream out(path.toStdString()); out << documentJson(d).dump(); }
        w.openFile(path); settle(); const auto size = w.size(); const int canvas = w.canvas()->width();
        for (int i = 0; i < 30; ++i) field<QAction>(&w, "editorStep")->trigger();
        settle(); auto* scroll = field<QWidget>(&w, "editorSignalStatusScroll"); auto* status = field<QWidget>(&w, "editorSignalStatus");
        require(scroll->isVisible() && status->isVisible(), "The run status is not shown");
        require(w.size() == size && w.minimumSizeHint().height() <= 560, "Starting a run changed the window's size");
        // D863: its own panel above Properties, which keeps room; the canvas keeps its width.
        auto* dock = field<QDockWidget>(&w, "editorSignalStatusDock"); auto* properties = field<QDockWidget>(&w, "editorInspectorDock");
        require(properties->isVisible() && properties->height() > 150 && dock->x() == properties->x() && dock->geometry().bottom() < properties->y(), "The status is not above Properties");
        require(w.canvas()->width() == canvas, "The status took width from the canvas");
        w.resize(1250, 700); settle(); w.resize(1366, 700); settle();
        require(std::abs(w.canvas()->width() - canvas) <= 2, "A window resize did not give the canvas its width back");
        // Focus hides it with the others and gives it back; closed by hand it stays closed until View opens it.
        auto* focus = field<QAction>(&w, "editorFocusCanvas"); focus->trigger(); settle(); require(!dock->isVisible(), "Focus left the status");
        field<QAction>(&w, "editorStep")->trigger(); settle(); require(!dock->isVisible() && focus->isChecked(), "A step ended focus");
        focus->trigger(); settle(); require(dock->isVisible(), "Focus did not give the status back");
        dock->close(); settle(); field<QAction>(&w, "editorStep")->trigger(); settle(); require(!dock->isVisible(), "The status opened again by itself");
        w.openFile(path); settle(); field<QAction>(&w, "editorStep")->trigger(); settle(); require(!dock->isVisible(), "A new run opened the closed status");
        auto* view = dock->toggleViewAction(); require(view->isEnabled(), "View cannot open the status"); view->trigger(); settle(); require(scroll->isVisible(), "View did not open the status");
        w.openFile(path); settle(); require(!dock->isVisible() && !view->isEnabled(), "The empty status keeps its place after the run");
        field<QAction>(&w, "editorStep")->trigger(); settle(); require(dock->isVisible() && w.size() == size, "The next run does not show the status");
        // D864: Results hides it, and View opens it there for as long as that layout is kept.
        field<QAction>(&w, "editorWorkspaceResults")->trigger(); settle(); require(!dock->isVisible(), "Results shows the status unasked");
        view->trigger(); settle(); field<QAction>(&w, "editorStep")->trigger(); settle(); require(dock->isVisible(), "The status opened in Results closed at the next step");
        dock->close(); settle(); field<QAction>(&w, "editorStep")->trigger(); settle(); require(!dock->isVisible(), "The status closed in Results came back"); view->trigger(); settle();
        field<QAction>(&w, "editorWorkspaceDrawing")->trigger(); settle(); require(dock->isVisible(), "Drawing lost the status");
        // Selected objects, by kind: a head says its signal.
        const auto& head = w.history().document().network.signalHeads.front(); w.canvas()->select(head.id); settle();
        auto* shows = field<QLabel>(&w, "editorPlacedSignal"); require(shows->isVisible() && shows->text().contains(QString::number(head.groupNumber)), "A selected head does not say its signal");
        require(!field<QWidget>(&w, "editorLaneCount")->isVisible(), "A selected head shows a Link's lanes");
    }
}
// ACT55 (SIGNAL_ACTUATION §14, D870): the second maximum's times as text, its column, and what is told of them.
void secondMaximum(const std::filesystem::path& data) {
    const auto read = [](const char* text) { return clockSpans(QString::fromUtf8(text)); };
    require(read("6:00-08:00, 16:00–18:00:30") == std::vector<ClockSpan>{{21600, 28800}, {57600, 64830}} && read(" ")->empty(), "Times of day are not read");
    require(read("22:00-06:00") == std::vector<ClockSpan>{{79200, 86400}, {0, 21600}} && read("22:00-24:00")->size() == 1, "A span over midnight is not its two parts");
    for (const char* bad : {"6-8", "06:00", "06:00-06:00", "06:60-07:00", "06:00-25:00", "06:00-07:00-08:00", "x"}) require(!read(bad), bad);
    require(clockSpansText({{21600, 28800}, {57600, 86400}}) == "06:00-08:00, 16:00-24:00" && clockSpansText({{0, 30}}) == "00:00-00:00:30", "Times of day are not written");
    auto d = eight(data); d.definition->clockStart = 21600; FakeObjectTabContext fake(d, data); bool ran = false;
    ControllersPanel panel(nullptr, fake.context()); fake.refresh = [&] { panel.refresh(); }; panel.translate(); panel.refresh();
    onDialog("editorControllerDialog", [&](QDialog* dialog) {
        Form f(dialog); auto* times = field<QLineEdit>(dialog, "editorSecondMaxTimes");
        require(times->isVisible() && times->text().isEmpty() && f.table->isColumnHidden(second), "Without times there is a second maximum");
        times->setText("06:00-"); require(!f.ok()->isEnabled() && f.status->text() == "editorSecondMaxTimesWrong", "Half a time could be saved");
        times->setText("16:00-18:00"); require(f.ok()->isEnabled() && !f.table->isColumnHidden(second) && f.status->text() == "editorSecondMaxNone\neditorSecondMaxOutside", "Times without a value, or out of the run, are not told");
        times->setText("06:00-08:00"); settle(); const int least = f.table->cellWidget(0, name)->sizeHint().width();
        for (const int width : {720, 1500, 720}) { dialog->resize(width, 720); settle(); require(f.table->columnWidth(name) >= least, "The names are squeezed by the other columns"); }
        require(f.seconds(1, second)->text() == "editorSecondMaxSame", "An unset second maximum looks like a value");
        f.seconds(1, second)->setValue(3); require(!f.ok()->isEnabled(), "A second maximum under the minimum could be saved");
        f.seconds(1, second)->setValue(80); require(f.ok()->isEnabled() && f.status->text() == "editorActuatedOk", "A sound second maximum is told");
        f.renumber(1, 1); require(f.seconds(0, second)->value() == 80 && f.seconds(1, second)->value() < 0, "The second maximum did not follow its phase"); f.renumber(0, 2);
        field<QComboBox>(dialog, "editorControllerMode")->setCurrentIndex(0); require(!times->isVisible(), "Fixed time asks for a second maximum's times"); field<QComboBox>(dialog, "editorControllerMode")->setCurrentIndex(1); settle();
        f.ok()->click();
    }, ran);
    panel.edit(d.definition->signalControllers[0].id); auto want = d; control(want).secondMaxTimes = {{21600, 28800}}; control(want).groups[1].actuation->secondMaxGreen = 80;
    require(ran && fake.history.document().definition->signalControllers == want.definition->signalControllers, "The second maximum is not what was entered, or something else changed");
}
// PMT10 (PERMITTED_TURNS §6, D869): a turn's second phase and its giving way, in one confirmation of the head's dialog.
void secondPhase(const std::filesystem::path& data) {
    const auto d = eight(data); FakeObjectTabContext fake(d, data);
    const auto id = std::find_if(d.network.signalHeads.begin(), d.network.signalHeads.end(), [](const auto& h) { return h.groupNumber == 1; })->id;
    const auto head = [&] { const auto& all = fake.history.document().network.signalHeads; return *std::find_if(all.begin(), all.end(), [&](const auto& h) { return h.id == id; }); };
    const auto areas = [&] { return fake.history.document().network.rightOfWay.conflictAreas.size(); };
    SignalHeadEditor editor(nullptr, fake.context(), [] { return std::string{}; }, [] { return PriorityDefaults{3, 7}; }, 6.2);
    const auto choose = [&](int phase, bool yields, auto look) {
        bool ran = false;
        onDialog("editorHeadDialog", [&](QDialog* dialog) {
            auto* also = field<QComboBox>(dialog, "editorHeadPermitted"); auto* yield = field<QCheckBox>(dialog, "editorHeadYields");
            look(dialog, also, yield); also->setCurrentIndex(also->findData(phase)); settle();
            require(yield->isVisible() == (phase != 0), "Giving way is not offered with a second phase alone");
            yield->setChecked(yields); dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        }, ran);
        editor.edit(id); require(ran, "The head's dialog did not open");
    };
    choose(6, true, [](QDialog* dialog, QComboBox* also, QCheckBox* yield) {
        require(also->count() == 8 && also->currentData().toInt() == 0 && also->findData(1) < 0 && !yield->isVisible() && yield->isChecked(), "The second phase does not start at none, without the head's own");
        auto* own = field<QComboBox>(dialog, "editorHeadSignal"); const int kept = own->currentIndex(); // another own phase: the list follows, the choice stays
        also->setCurrentIndex(also->findData(6)); own->setCurrentIndex(own->currentIndex() + 1); settle();
        require(also->findData(2) < 0 && also->findData(1) > 0 && also->currentData().toInt() == 6, "The list did not follow the head's own phase"); own->setCurrentIndex(kept); settle();
    });
    require(head().permittedGroup == 6 && head().groupNumber == 1 && areas() == 2, "The second phase and its two conflict areas were not made");
    require(headLabel(fake.history.document(), [](const char* key) { return QString(key) + " %1 %2"; }, head()).contains("6"), "The head does not say its second phase");
    require(unyieldedCrossings(fake.history.document().network, fake.history.document().definition->signalControllers, head()).empty(), "The turn does not give way");
    fake.history.undo(); require(fake.history.document() == d, "One Undo does not take back the phase and the areas");
    choose(6, false, [](auto...) {}); require(head().permittedGroup == 6 && areas() == 0, "Areas were made unasked");
    choose(6, true, [](QDialog*, QComboBox* also, QCheckBox*) { require(also->currentData().toInt() == 6, "The saved second phase is not shown"); });
    require(areas() == 2, "Confirming the head again did not make the areas");
    choose(0, true, [](auto...) {}); require(head().permittedGroup == 0 && areas() == 2, "The second phase was not taken off, or its areas went");
    // TURN_ON_RED §6 (D905): offered with the gap from the data, kept, shown, and taken off in one Undo each.
    const auto onRed = [&](bool wanted, double gap) {
        bool ran = false;
        onDialog("editorHeadDialog", [&](QDialog* dialog) {
            auto* box = field<QCheckBox>(dialog, "editorHeadTurnOnRed"); auto* spin = field<QDoubleSpinBox>(dialog, "editorHeadRedGap");
            require(box->isChecked() == (head().turnOnRed > 0) && spin->isVisible() == box->isChecked(), "The dialog does not show the head's turn on red");
            require(std::abs(spin->value() - (head().turnOnRed > 0 ? head().turnOnRed : 6.2)) < 1e-9, "The gap does not start at the head's or the data's");
            box->setChecked(wanted); settle(); require(spin->isVisible() == wanted, "The gap is not shown with the permission alone");
            if (wanted) spin->setValue(gap);
            dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
        }, ran);
        editor.edit(id); require(ran, "The head's dialog did not open");
    };
    onRed(true, 6.9); require(head().turnOnRed == 6.9, "The turn on red was not kept");
    require(headLabel(fake.history.document(), [](const char* key) { return QString(key) + " %1 %2"; }, head()).contains("editorHeadOnRed"), "The head does not say it");
    fake.history.undo(); require(head().turnOnRed == 0, "One Undo does not take the turn on red back");
    onRed(true, 6.9); onRed(false, 0); require(head().turnOnRed == 0, "The turn on red was not taken off");
    // Problems tells a second phase without giving way.
    auto open = fake.history.document(); open.network.rightOfWay = {}; for (auto& h : open.network.signalHeads) if (h.id == id) h.permittedGroup = 6;
    QTemporaryDir dir; const std::filesystem::path path = dir.filePath("open.json").toStdString();
    { std::ofstream out(path); out << documentJson(open).dump(); }
    EditorWindow w(data, "en"); w.show(); w.openFile(QString::fromStdString(path.string())); settle(); field<QAction>(&w, "editorRecheck")->trigger(); settle();
    int told = 0; auto* table = field<QTableWidget>(&w, "editorProblemTable");
    for (int r = 0; r < table->rowCount(); ++r) for (int c = 0; c < table->columnCount(); ++c)
        if (const auto* item = table->item(r, c); item && item->text().contains("also goes in a second phase")) ++told;
    require(told == 1, "Problems does not tell the turn that gives way to nobody");
    // A lane's name wraps in Properties, and is shown whole the first time a head is selected.
    w.canvas()->select(id); settle(60);
    for (const char* name : {"editorPlacedLane", "editorPlacedSignal"}) { const auto* l = field<QLabel>(&w, name); require(l->isVisible() && l->height() >= l->heightForWidth(l->width()), "A wrapped text in Properties is cut"); }
    require(field<QLabel>(&w, "editorPlacedLane")->heightForWidth(field<QLabel>(&w, "editorPlacedLane")->width()) > 30, "The lane's name does not wrap here"); // forcing
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try {
        require(argc > 1, "Expected data directory"); const std::filesystem::path data(argv[1]);
        plan(); fromOneRing(data); fromFixedToEight(data); numbersKeepTheirPhase(data); manyGroupsFit(data); eightFitWhileFilledIn(data); leavingAsks(data); pasteKeepsRows(data); eightPhases(data); running(data); windowKeepsItsSize(data); secondPhase(data); secondMaximum(data);
        std::cout << "ring ui tests passed\n"; return 0;
    } catch (const std::exception& e) { std::cerr << "ring ui tests failed: " << e.what() << "\n"; return 1; }
}
