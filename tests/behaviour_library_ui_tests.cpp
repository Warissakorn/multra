#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "../src/commands/behaviour_commands.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/core/lateral.hpp"
#include "../src/editor/canvas.hpp"
#include "dialog_fit_support.hpp"
#include <nlohmann/json.hpp>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>
using namespace multra;
// M3.3.2c (D128): BA19/BA20 automated evidence for the behaviour library dialog and road assignment.
namespace {
const char* kDefault = "wiedemann-inspired-prototype";
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
template<class T> T* item(QObject& parent, const char* name) { auto* v = parent.findChild<T*>(name); require(v, name); return v; }
void modal(const std::function<void()>& open, const std::function<void(QDialog&)>& inspect) {
    std::exception_ptr failure;
    QTimer::singleShot(0, [&] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        try { require(dialog, "Missing modal dialog"); inspect(*dialog); }
        catch (...) { failure = std::current_exception(); if (dialog) dialog->reject(); }
    });
    open(); if (failure) std::rethrow_exception(failure);
}
void select(QTableWidget& table, const std::string& id) {
    for (int r = 0; r < table.rowCount(); ++r) if (table.item(r, 0)->text().toStdString() == id) { table.selectRow(r); return; }
    require(false, "Missing library row");
}
void confirm(QDialog& d) { item<QDialogButtonBox>(d, "")->button(QDialogButtonBox::Ok)->click(); }
void click(QDialog& d, const char* table, const char* button, const std::string& row = {}) {
    if (!row.empty()) select(*item<QTableWidget>(d, table), row);
    item<QPushButton>(d, (std::string(table) + button).c_str())->click();
}
int rows(QDialog& d, const char* table) { return item<QTableWidget>(d, table)->rowCount(); }
// Library edits through the dialog: duplicate the default set, slow its copy, a heavy class, an urban type.
void buildLibrary(QDialog& d) {
    click(d, "editorBehaviours", "editorBehaviourDuplicate", kDefault);
    require(rows(d, "editorBehaviours") == 2, "Duplicate did not add an independent set");
    modal([&] { click(d, "editorBehaviours", "catalogEdit", std::string(kDefault) + "-copy"); }, [](QDialog& e) {
        require(item<QLabel>(e, "editorBehaviourUsers")->text().size() > 0, "Users are not shown first");
        requireFitsScreen(e); // a prototype behaviour: every key in four tabs, the buttons below them
        item<QLineEdit>(e, "editorBehaviourName")->setText("Slow");
        item<QDoubleSpinBox>(e, "followingTime")->setValue(2.5);
        // AM8 (M4.2, D147): the captured catalog's amber deceleration is shown and edited like any optional key.
        require(item<QCheckBox>(e, "amberDecelerationSet")->isChecked() && item<QDoubleSpinBox>(e, "amberDeceleration")->value() == 3,
                "Captured amber deceleration not shown");
        item<QDoubleSpinBox>(e, "amberDeceleration")->setValue(2.5);
        // D215: the kerb bias is an optional row beside the D95 keys it needs.
        require(!item<QCheckBox>(e, "kerbLaneBiasSet")->isChecked(), "Kerb bias row missing or pre-set");
        for (const char* key : {"discretionaryLaneChangeThreshold", "acceptedDecelerationTrailingVehicle", "kerbLaneBias"})
            item<QCheckBox>(e, (std::string(key) + "Set").c_str())->setChecked(true);
        item<QDoubleSpinBox>(e, "discretionaryLaneChangeThreshold")->setValue(0.5);
        item<QDoubleSpinBox>(e, "acceptedDecelerationTrailingVehicle")->setValue(1);
        item<QDoubleSpinBox>(e, "kerbLaneBias")->setValue(1.5);
        // D217: the keys for either model are rows too, off until ticked; lateral is one group.
        for (const char* key : {"lookAheadDistance", "observedVehiclesAhead", "lookBackDistance", "rearTimeToCollision",
                                "reactionTime", "lateral", "curveLateralAcceleration", "commitmentDeceleration",
                                "mandatoryDecelerationOwn", "mandatoryDecelerationTrailingVehicle", "stopDwellTime", "driverFactorSpread", "redRunningShare", "redRunningTime", "inattentionDuration", "inattentionProbability"})
            require(!item<QCheckBox>(e, (std::string(key) + "Set").c_str())->isChecked(), "Either-model row missing or pre-set");
        for (const char* key : {"lookAheadDistance", "observedVehiclesAhead", "reactionTime", "lateral", "curveLateralAcceleration",
                                "commitmentDeceleration", "mandatoryDecelerationOwn", "mandatoryDecelerationTrailingVehicle", "stopDwellTime", "driverFactorSpread", "redRunningShare", "redRunningTime", "inattentionDuration", "inattentionProbability"})
            item<QCheckBox>(e, (std::string(key) + "Set").c_str())->setChecked(true);
        for (const auto& [key, value] : std::vector<std::pair<const char*, double>>{{"lookAheadDistance", 150},
                 {"observedVehiclesAhead", 2}, {"reactionTime", .5}, {"lateralMinDistanceStanding", .5},
                 {"lateralMinDistanceAt50", 1}, {"maxLateralSpeed", 1}, {"curveLateralAcceleration", 3}, {"commitmentDeceleration", 4},
                 {"mandatoryDecelerationOwn", 3}, {"mandatoryDecelerationTrailingVehicle", 5}, {"stopDwellTime", 2.5}, {"driverFactorSpread", .3}, {"redRunningShare", .05}, {"redRunningTime", 2},
                 {"inattentionDuration", 1}, {"inattentionProbability", .05}})
            item<QDoubleSpinBox>(e, key)->setValue(value);
        confirm(e);
    });
    modal([&] { click(d, "editorVehicleClasses", "catalogAdd"); }, [](QDialog& e) {
        item<QLineEdit>(e, "editorClassName")->setText("Heavy");
        auto* types = item<QListWidget>(e, "editorClassTypes");
        for (int i = 0; i < types->count(); ++i) if (types->item(i)->text() == "heavy-vehicle") types->item(i)->setCheckState(Qt::Checked);
        confirm(e);
    });
    modal([&] { click(d, "editorBehaviourTypes", "catalogAdd"); }, [](QDialog& e) {
        item<QLineEdit>(e, "editorBehaviourTypeName")->setText("Urban");
        auto* overrides = item<QTableWidget>(e, "editorBehaviourTypeOverrides");
        require(overrides->rowCount() == 1, "Override table lacks the class");
        auto* choice = qobject_cast<QComboBox*>(overrides->cellWidget(0, 1));
        choice->setCurrentIndex(choice->findData(QString(kDefault) + "-copy")); confirm(e);
    });
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try {
        require(argc > 1, "Expected data directory"); QTemporaryDir temp; require(temp.isValid(), "Missing temp directory");
        ProjectDocument d; const auto a = addLink(d, {{0, 0}, {200, 0}}, 1, 3.5), b = addLink(d, {{220, 0}, {400, 0}}, 1, 3.5);
        addConnector(d, {a, d.network.links[0].lanes[0].id, {}}, {b, d.network.links[1].lanes[0].id, {}});
        const auto connector = d.network.connectors[0].id;
        const auto route = putRoute(d, {"route", {a, connector, b}}); changeRunSettings(d, 60, .1);
        putInput(d, {"in", route, "car", 600, 0, 60});
        const auto path = temp.filePath("library.traffic.json"); QFile f(path); require(f.open(QIODevice::WriteOnly), "Fixture write failed");
        f.write(QByteArray::fromStdString(documentJson(d).dump())); f.close();
        EditorWindow w(argv[1]); w.openFile(path); w.show(); QApplication::processEvents();
        const auto original = documentJson(w.history().document()); const auto revision = w.history().revision();
        require(w.history().document().definition->externalBehaviours, "Fixture should start with external catalogs");
        // Cancel discards every staged edit, including the catalog capture.
        modal([&] { item<QAction>(w, "editorBehaviourLibrary")->trigger(); }, [](QDialog& d) { buildLibrary(d); d.reject(); });
        require(documentJson(w.history().document()) == original, "Cancel leaked staged edits");
        // Confirm without an edit: no revision, catalogs stay external.
        modal([&] { item<QAction>(w, "editorBehaviourLibrary")->trigger(); }, [](QDialog& d) { confirm(d); });
        require(w.history().revision() == revision && documentJson(w.history().document()) == original, "No-op confirm made a revision");
        // An invalid set keeps the dialog open with the reason and commits nothing.
        modal([&] { item<QAction>(w, "editorBehaviourLibrary")->trigger(); }, [](QDialog& d) {
            modal([&] { click(d, "editorBehaviours", "catalogEdit", kDefault); }, [](QDialog& e) {
                item<QDoubleSpinBox>(e, "followingTime")->setValue(0); confirm(e);
            });
            confirm(d);
            require(d.isVisible() && !item<QLabel>(d, "editorBehaviourError")->text().isEmpty(), "Invalid behaviour was accepted");
            d.reject();
        });
        require(w.history().revision() == revision, "Invalid edit made a revision");
        // Capture + duplicate + edit + class + type: one revision.
        modal([&] { item<QAction>(w, "editorBehaviourLibrary")->trigger(); }, [](QDialog& d) { buildLibrary(d); confirm(d); });
        const auto built = w.history().document(); const auto& def = *built.definition;
        require(built.revision != revision && w.history().canUndo(), "Library confirm did not commit");
        require(!def.externalBehaviours && !def.externalVehicleTypes, "Catalogs were not captured");
        require(def.behaviours.size() == 2 && def.behaviourNames.at(std::string(kDefault) + "-copy") == "Slow", "Behaviour copy lost");
        require(def.behaviours[1].amberDeceleration == 2.5 && def.behaviours[0].amberDeceleration == 3, "Amber deceleration not edited");
        require(def.behaviours[1].kerbLaneBias == 1.5 && !def.behaviours[0].kerbLaneBias, "Kerb bias not edited (D215)");
        PerceptionParameters perceived; perceived.lookAheadDistance = 150; perceived.observedVehiclesAhead = 2; perceived.reactionTime = .5;
        require(def.behaviours[1].perception == perceived && def.behaviours[0].perception == PerceptionParameters{}, "Perception not edited (D217)");
        require(def.behaviours[1].lateral == LateralParameters{.5, 1., 1.} && !hasLateral(def.behaviours[0].lateral), "Lateral not edited (D217)");
        require(def.behaviours[1].curveLateralAcceleration == 3 && !def.behaviours[0].curveLateralAcceleration, "Curve not edited (D217)");
        require(def.behaviours[1].commitmentDeceleration == 4 && !def.behaviours[0].commitmentDeceleration, "Commitment not edited (D219)");
        require(def.behaviours[1].mandatoryDecelerationOwn == 3 && def.behaviours[1].mandatoryDecelerationTrailingVehicle == 5 &&
                !def.behaviours[0].mandatoryDecelerationOwn && !def.behaviours[0].mandatoryDecelerationTrailingVehicle, "Mandatory keys not edited (D221)");
        require(def.behaviours[1].stopDwellTime == 2.5 && !def.behaviours[0].stopDwellTime, "Stop dwell not edited (D231)");
        require(def.behaviours[1].driverFactorSpread == .3 && !def.behaviours[0].driverFactorSpread, "Driver-factor spread not edited (D236)");
        require(def.behaviours[1].redRunningShare == .05 && def.behaviours[1].redRunningTime == 2 && !def.behaviours[0].redRunningShare, "Red running not edited (D238)");
        require(def.behaviours[1].inattentionDuration == 1 && def.behaviours[1].inattentionProbability == .05 &&
                !def.behaviours[0].inattentionDuration, "Attention pair not edited (D608, SU8)");
        require(def.vehicleClasses.size() == 1 && def.linkBehaviourTypes.size() == 1, "Class or behaviour type lost");
        require(def.linkBehaviourTypes[0].overrides.size() == 1, "Override lost");
        item<QAction>(w, "editorUndo")->trigger();
        require(documentJson(w.history().document()) == original, "One Undo did not restore the library edit");
        item<QAction>(w, "editorRedo")->trigger();
        require(documentJson(w.history().document()) == documentJson(built), "Redo lost the library edit");
        // Bulk road assignment: two Links and the Connector in one revision.
        auto* canvas = w.canvas(); canvas->setSelection({a, b, connector}); QApplication::processEvents();
        auto* combo = item<QComboBox>(w, "editorBehaviourType");
        combo->setCurrentIndex(combo->findData(QString::fromStdString(def.linkBehaviourTypes[0].id)));
        const auto beforeAssign = w.history().revision();
        item<QAction>(w, "editorApplyBehaviourType")->trigger();
        const auto& n = w.history().document().network;
        require(n.links[0].behaviourTypeId && n.links[1].behaviourTypeId && n.connectors[0].behaviourTypeId, "Bulk assignment missed a road");
        require(w.history().revision() != beforeAssign, "Assignment made no revision");
        item<QAction>(w, "editorUndo")->trigger();
        require(!w.history().document().network.links[1].behaviourTypeId, "One Undo did not clear the bulk assignment");
        item<QAction>(w, "editorRedo")->trigger(); canvas->select(a); QApplication::processEvents();
        const auto effective = item<QLabel>(w, "editorEffectiveBehaviour")->text();
        require(effective.contains("heavy-vehicle: " + QString(kDefault) + "-copy") && effective.contains("class override") &&
                effective.contains("behaviour type default"), "Effective values are not distinguished");
        // A referenced behaviour is deleted only with a replacement; cancelling it keeps the entry.
        modal([&] { item<QAction>(w, "editorBehaviourLibrary")->trigger(); }, [](QDialog& d) {
            modal([&] { click(d, "editorBehaviours", "catalogDelete", std::string(kDefault) + "-copy"); }, [](QDialog& r) { r.reject(); });
            require(rows(d, "editorBehaviours") == 2, "Referenced behaviour deleted without a replacement");
            modal([&] { click(d, "editorBehaviours", "catalogDelete", std::string(kDefault) + "-copy"); }, [](QDialog& r) {
                require(item<QComboBox>(r, "editorReplacement")->currentData().toString() == kDefault, "Replacement not offered");
                confirm(r);
            });
            require(rows(d, "editorBehaviours") == 1, "Replacement delete did not remove the behaviour");
            confirm(d);
        });
        require(w.history().document().definition->linkBehaviourTypes[0].overrides[0].behaviourId == kDefault, "References not rewritten");
        item<QAction>(w, "editorUndo")->trigger();
        require(w.history().document().definition->behaviours.size() == 2, "One Undo did not restore the deleted behaviour");
        // EN/TH: every new control has text in Thai too.
        item<QComboBox>(w, "editorLanguage")->setCurrentIndex(1); QApplication::processEvents(); canvas->select(a); QApplication::processEvents();
        for (const char* key : {"editorBehaviourLibrary", "editorApplyBehaviourType"})
            require(!item<QAction>(w, key)->text().isEmpty(), "Untranslated action");
        require(!item<QComboBox>(w, "editorBehaviourType")->itemText(0).isEmpty(), "Untranslated inherit option");
        require(!item<QLabel>(w, "editorEffectiveBehaviour")->text().contains("class override"), "Effective label not retranslated");
        modal([&] { item<QAction>(w, "editorBehaviourLibrary")->trigger(); }, [](QDialog& d) {
            require(!d.windowTitle().isEmpty() && !item<QLabel>(d, "editorBehaviourError")->parentWidget()->windowTitle().isEmpty(), "Untranslated dialog");
            d.reject();
        });
        // Save and reopen keep the library and the assignment.
        const auto saved = documentJson(w.history().document());
        w.saveFile(path); w.openFile(path);
        require(documentJson(w.history().document()) == saved, "Library save/reopen failed");
        // D139: a w74 behaviour is edited in the dialog -- its 18 keys, its model, inline range checks.
        auto withW74 = w.history().document();
        DriverBehaviour w74{"w74-set"};
        w74.w74 = W74Parameters{2, 2, 1, 2, .5, 16, 4, .5, .5, 20, 1, 1, 3, .25, .5, -1, .5, .25};
        w74.curveLateralAcceleration = 2.5; w74.perception.reactionTime = .4; // shown and edited for either model (D217)
        putBehaviour(withW74, w74, ""); validateDocument(withW74);
        QFile g(path); require(g.open(QIODevice::WriteOnly), "Fixture write failed");
        g.write(QByteArray::fromStdString(documentJson(withW74).dump())); g.close(); w.openFile(path);
        const auto behaviour = [&](const char* id) -> const DriverBehaviour& {
            const auto& all = w.history().document().definition->behaviours;
            return *std::find_if(all.begin(), all.end(), [&](const auto& b) { return b.id == id; });
        };
        const auto library = [&](const std::function<void(QDialog&)>& inside) {
            modal([&] { item<QAction>(w, "editorBehaviourLibrary")->trigger(); }, [&](QDialog& d) { inside(d); confirm(d); });
        };
        // Edit one key and the name; an out-of-range value keeps the editor open with the reason.
        library([](QDialog& d) {
            modal([&] { click(d, "editorBehaviours", "catalogEdit", "w74-set"); }, [](QDialog& e) {
                require(item<QComboBox>(e, "editorBehaviourModel")->currentIndex() == 1, "w74 not shown as W74");
                requireFitsScreen(e); // the 18 W74 keys scroll in their tab
                require(item<QLineEdit>(e, "exAdd")->text() == "2", "w74 value not shown");
                item<QLineEdit>(e, "exAdd")->setText("0.5"); confirm(e);
                require(e.isVisible(), "Out-of-range w74 value accepted");
                require(item<QLabel>(e, "editorBehaviourEditError")->text().contains("exAdd"), "Range error not shown");
                require(item<QCheckBox>(e, "curveLateralAccelerationSet")->isChecked() && item<QDoubleSpinBox>(e, "curveLateralAcceleration")->value() == 2.5
                        && item<QCheckBox>(e, "reactionTimeSet")->isChecked() && item<QDoubleSpinBox>(e, "reactionTime")->value() == .4
                        && !item<QCheckBox>(e, "lateralSet")->isChecked(), "w74 either-model keys not shown (D217)");
                item<QDoubleSpinBox>(e, "curveLateralAcceleration")->setValue(2);
                item<QLineEdit>(e, "exAdd")->setText("1.25");
                item<QLineEdit>(e, "editorBehaviourName")->setText("Urban W74"); confirm(e);
            });
        });
        require(behaviour("w74-set").w74 && behaviour("w74-set").w74->exAdd == 1.25, "w74 key not edited");
        require(w.history().document().definition->behaviourNames.at("w74-set") == "Urban W74", "w74 name not edited");
        require(behaviour("w74-set").curveLateralAcceleration == 2 && behaviour("w74-set").perception.reactionTime == .4,
                "w74 either-model keys not saved (D213, D217)");
        // 81 for the attention pair the edited prototype copy carries (D608), above its red-running pair (44,
        // D238), spread (43), Stop dwell (41, D231), mandatory deceleration keys (37), commitment (36), kerb bias (35).
        require(documentJson(w.history().document())["schemaVersion"] == 81, "w74 file not schema 81");
        library([](QDialog& d) {
            modal([&] { click(d, "editorBehaviours", "catalogEdit", "w74-set"); }, [](QDialog& e) {
                item<QCheckBox>(e, "reactionTimeSet")->setChecked(false); confirm(e);
            });
        });
        require(!behaviour("w74-set").perception.reactionTime && behaviour("w74-set").curveLateralAcceleration == 2, "Unticking kept the key (D217)");
        // Prototype -> W74: the fields start empty (no code defaults); an empty one is refused.
        library([](QDialog& d) {
            modal([&] { click(d, "editorBehaviours", "catalogEdit", kDefault); }, [](QDialog& e) {
                item<QComboBox>(e, "editorBehaviourModel")->setCurrentIndex(1);
                require(item<QLineEdit>(e, "ax")->text().isEmpty(), "W74 field pre-filled by code");
                confirm(e); require(e.isVisible(), "Empty w74 field accepted");
                require(item<QLabel>(e, "editorBehaviourEditError")->text().contains("ax"), "Empty-field error not shown");
                const std::vector<std::pair<const char*, const char*>> values{{"ax", "2"}, {"bxAdd", "2"}, {"bxMult", "3"},
                    {"exAdd", "1.5"}, {"exMult", "1"}, {"cxAdd", "25"}, {"cxMult", "15"}, {"opdvAdd", "1.5"}, {"opdvMult", "0.5"},
                    {"dMax", "150"}, {"bMaxAdd", "1.5"}, {"bMaxMult", "0.5"}, {"bMaxSpeedRoot", "4"}, {"bNullAdd", "0.2"},
                    {"bNullMult", "0.2"}, {"bMinAdd", "-1"}, {"leaderAccelerationWeight", "0.5"}, {"emergencyLeaderWeight", "0.5"}};
                for (const auto& [key, value] : values) item<QLineEdit>(e, key)->setText(value);
                confirm(e);
            });
        });
        require(behaviour(kDefault).w74 && behaviour(kDefault).w74->bMinAdd == -1, "Model not switched to w74");
        require(behaviour(kDefault).followingTime == 0 && !behaviour(kDefault).discretionaryLaneChangeThreshold,
                "Prototype keys kept on a w74 behaviour");
        // W74 -> prototype: values come from the library's first prototype behaviour (data).
        library([](QDialog& d) {
            modal([&] { click(d, "editorBehaviours", "catalogEdit", kDefault); }, [](QDialog& e) {
                item<QComboBox>(e, "editorBehaviourModel")->setCurrentIndex(0); confirm(e);
            });
        });
        const auto& back = behaviour(kDefault);
        const auto& source = *std::find_if(w.history().document().definition->behaviours.begin(),
            w.history().document().definition->behaviours.end(), [](const auto& b) { return !b.w74 && b.id != kDefault; });
        require(!back.w74 && back.followingTime == source.followingTime && back.standstillDistance == source.standstillDistance,
                "Prototype values not taken from the library");
        // Cancel in the editor leaves the document as it was.
        const auto before = documentJson(w.history().document());
        library([](QDialog& d) {
            modal([&] { click(d, "editorBehaviours", "catalogEdit", "w74-set"); }, [](QDialog& e) {
                item<QLineEdit>(e, "ax")->setText("9"); e.reject();
            });
        });
        require(documentJson(w.history().document()) == before, "Cancel changed the behaviour");
        // EN/TH: the model and the W74 help are translated.
        // D640 (W99 §9): a w99 behaviour is edited in the dialog -- its ten keys, its model, inline range checks.
        {
            auto withW99 = w.history().document();
            DriverBehaviour w99{"w99-set"}; w99.w99 = W99Parameters{1.5, 1.3, 4, -12, -0.25, 0.35, 6, 0.25, 2, 1.5};
            putBehaviour(withW99, w99, ""); validateDocument(withW99);
            QFile h(path); require(h.open(QIODevice::WriteOnly), "Fixture write failed");
            h.write(QByteArray::fromStdString(documentJson(withW99).dump())); h.close(); w.openFile(path);
            require(documentJson(w.history().document())["schemaVersion"] == 85, "w99 file not schema 85");
            library([](QDialog& d) {
                modal([&] { click(d, "editorBehaviours", "catalogEdit", "w99-set"); }, [](QDialog& e) {
                    require(item<QComboBox>(e, "editorBehaviourModel")->currentIndex() == 2, "w99 not shown as W99");
                    requireFitsScreen(e);
                    require(item<QLineEdit>(e, "cc2")->text() == "4", "w99 value not shown");
                    item<QLineEdit>(e, "cc0")->setText("0"); confirm(e);
                    require(e.isVisible(), "Out-of-range w99 value accepted");
                    require(item<QLabel>(e, "editorBehaviourEditError")->text().contains("cc0"), "W99 range error not shown");
                    item<QLineEdit>(e, "cc0")->setText("1.5"); item<QLineEdit>(e, "cc6")->setText("7");
                    item<QLineEdit>(e, "editorBehaviourName")->setText("Urban W99"); confirm(e);
                });
            });
            auto edited = *w99.w99; edited.cc6 = 7;
            require(behaviour("w99-set").w99 && *behaviour("w99-set").w99 == edited && !behaviour("w99-set").w74, "w99 key not edited");
            require(w.history().document().definition->behaviourNames.at("w99-set") == "Urban W99", "w99 name not edited");
            require(documentJson(w.history().document())["schemaVersion"] == 85, "edited w99 file not schema 85");
            // W99 -> prototype: values come from the library's first prototype behaviour (data).
            library([](QDialog& d) {
                modal([&] { click(d, "editorBehaviours", "catalogEdit", "w99-set"); }, [](QDialog& e) {
                    item<QComboBox>(e, "editorBehaviourModel")->setCurrentIndex(0); confirm(e);
                });
            });
            const auto& all = w.history().document().definition->behaviours;
            const auto& first = *std::find_if(all.begin(), all.end(), [](const auto& b) { return !b.w74 && !b.w99 && b.id != "w99-set"; });
            require(!behaviour("w99-set").w99 && !behaviour("w99-set").w74 && behaviour("w99-set").followingTime == first.followingTime,
                    "W99 -> Prototype kept the w99 keys or did not take the library's values");
            // Prototype -> W99: the fields start empty (no code defaults); an empty one is refused.
            library([](QDialog& d) {
                modal([&] { click(d, "editorBehaviours", "catalogEdit", kDefault); }, [](QDialog& e) {
                    item<QComboBox>(e, "editorBehaviourModel")->setCurrentIndex(2);
                    for (const char* key : {"cc0", "cc1", "cc2", "cc3", "cc4", "cc5", "cc6", "cc7", "cc8", "cc9"})
                        require(item<QLineEdit>(e, key)->text().isEmpty(), "W99 field pre-filled by code");
                    // D648 (W99 §5a): a new W99 behaviour starts with CC1 drawn per driver, from an empty curve.
                    require(item<QComboBox>(e, "editorBehaviourCc1Mode")->currentIndex() == 1, "CC1 not Distribution by default");
                    require(item<QTableWidget>(e, "editorBehaviourCc1Curve")->rowCount() == 0, "CC1 curve pre-filled by code");
                    require(!item<QLineEdit>(e, "cc1")->isEnabled(), "cc1 editable in Distribution");
                    item<QComboBox>(e, "editorBehaviourCc1Mode")->setCurrentIndex(0); // Fixed, for the rest of this case
                    require(item<QLineEdit>(e, "cc1")->isEnabled(), "cc1 not editable in Fixed");
                    confirm(e); require(e.isVisible(), "Empty w99 field accepted");
                    require(item<QLabel>(e, "editorBehaviourEditError")->text().contains("cc0"), "Empty W99 field error not shown");
                    // F7 item 4 (D643): an out-of-range value is reported before a later empty key, at its own field.
                    item<QLineEdit>(e, "cc0")->setText("0"); confirm(e); require(e.isVisible(), "Out-of-range cc0 accepted");
                    const auto rangeText = item<QLabel>(e, "editorBehaviourEditError")->text();
                    require(rangeText.endsWith(" · cc0") && !rangeText.contains("w74") && !rangeText.contains("cc1"), "cc0's range error not shown first");
                    require(e.focusWidget() == item<QLineEdit>(e, "cc0"), "Focus left the out-of-range field");
                    item<QLineEdit>(e, "cc0")->setText("1.5"); confirm(e);
                    require(item<QLabel>(e, "editorBehaviourEditError")->text().contains("cc1"), "The next empty key not named");
                    require(e.focusWidget() == item<QLineEdit>(e, "cc1"), "Focus not on the next empty key");
                    const std::vector<std::pair<const char*, const char*>> values{{"cc0", "1.5"}, {"cc1", "0.9"}, {"cc2", "4"},
                        {"cc3", "-8"}, {"cc4", "-0.35"}, {"cc5", "0.35"}, {"cc6", "11.44"}, {"cc7", "0.25"}, {"cc8", "3.5"}, {"cc9", "1.5"}};
                    for (const auto& [key, value] : values) item<QLineEdit>(e, key)->setText(value);
                    confirm(e);
                });
            });
            require(behaviour(kDefault).w99 && behaviour(kDefault).w99->cc6 == 11.44 && !behaviour(kDefault).w74, "Model not switched to w99");
            require(behaviour(kDefault).followingTime == 0 && !behaviour(kDefault).discretionaryLaneChangeThreshold,
                    "Prototype keys kept on a w99 behaviour");
            const auto unchanged = documentJson(w.history().document());
            library([](QDialog& d) {
                modal([&] { click(d, "editorBehaviours", "catalogEdit", kDefault); }, [](QDialog& e) {
                    item<QLineEdit>(e, "cc9")->setText("2"); e.reject();
                });
            });
            require(documentJson(w.history().document()) == unchanged, "Cancel changed the w99 behaviour");
            // D648 (BA237): CC1's curve is edited here -- Distribution with its rows, refusals with the point, Fixed.
            {
                auto withCurve = w.history().document();
                DriverBehaviour curve{"w99-curve"}; curve.w99 = W99Parameters{1.5, 0, 4, -12, -0.25, 0.35, 6, 0.25, 2, 1.5};
                curve.w99->cc1Curve = {{0.6, 0}, {1.5, 1}};
                putBehaviour(withCurve, curve, ""); validateDocument(withCurve);
                QFile c(path); require(c.open(QIODevice::WriteOnly), "Fixture write failed");
                c.write(QByteArray::fromStdString(documentJson(withCurve).dump())); c.close(); w.openFile(path);
                require(documentJson(w.history().document())["schemaVersion"] == 86, "curved file not schema 86");
                const auto rows = [](QDialog& e, const std::vector<std::pair<const char*, const char*>>& points) {
                    auto* t = item<QTableWidget>(e, "editorBehaviourCc1Curve"); t->setRowCount(0);
                    for (const auto& [value, share] : points) {
                        const int r = t->rowCount(); t->insertRow(r);
                        t->setItem(r, 0, new QTableWidgetItem(value)); t->setItem(r, 1, new QTableWidgetItem(share));
                    }
                };
                library([&](QDialog& d) {
                    modal([&] { click(d, "editorBehaviours", "catalogEdit", "w99-curve"); }, [&](QDialog& e) {
                        require(e.objectName() == "editorBehaviourEditDialog", "curved behaviour not opened");
                        require(item<QComboBox>(e, "editorBehaviourCc1Mode")->currentIndex() == 1, "curve not shown as Distribution");
                        auto* t = item<QTableWidget>(e, "editorBehaviourCc1Curve");
                        require(t->rowCount() == 2 && t->item(1, 0)->text() == "1.5" && t->item(1, 1)->text() == "100", "curve rows not shown");
                        // F8 (owner, 2026-11-26): a cell's editor covers its cell exactly, not 4 px right and taller.
                        t->setCurrentCell(0, 0); t->editItem(t->item(0, 0)); QApplication::processEvents();
                        auto* cellEditor = t->viewport()->findChild<QLineEdit*>(); require(cellEditor, "No cell editor");
                        require(cellEditor->geometry() == t->visualItemRect(t->item(0, 0)), "Cell editor not on its cell");
                        t->setCurrentCell(1, 1); QApplication::processEvents();
                        rows(e, {}); confirm(e); require(e.isVisible(), "empty curve accepted");
                        require(item<QLabel>(e, "editorBehaviourEditError")->text().contains("cc1Curve"), "empty curve not named");
                        rows(e, {{"0.6", "0"}, {"1.5", "90"}}); confirm(e); require(e.isVisible(), "curve not ending at 100 % accepted");
                        require(item<QLabel>(e, "editorBehaviourEditError")->text().endsWith("cc1Curve[1].share"), "bad point not named");
                        rows(e, {{"0.6", "0"}, {"0.9", "50"}, {"1.5", "100"}}); confirm(e);
                    });
                });
                const std::vector<W99Cc1Point> saved{{0.6, 0}, {0.9, 0.5}, {1.5, 1}};
                require(behaviour("w99-curve").w99 && behaviour("w99-curve").w99->cc1Curve == saved, "curve not saved");
                require(documentJson(w.history().document())["schemaVersion"] == 86, "edited curve not schema 86");
                library([](QDialog& d) {
                    modal([&] { click(d, "editorBehaviours", "catalogEdit", "w99-curve"); }, [](QDialog& e) {
                        item<QComboBox>(e, "editorBehaviourCc1Mode")->setCurrentIndex(0);
                        item<QLineEdit>(e, "cc1")->setText("0.9"); confirm(e);
                    });
                });
                require(behaviour("w99-curve").w99->cc1 == 0.9 && behaviour("w99-curve").w99->cc1Curve.empty(), "Fixed not saved");
                // F12 (owner, 2026-11-26): the curve set aside by Fixed comes back in Distribution, this session.
                library([](QDialog& d) {
                    modal([&] { click(d, "editorBehaviours", "catalogEdit", "w99-curve"); }, [](QDialog& e) {
                        auto* t = item<QTableWidget>(e, "editorBehaviourCc1Curve");
                        require(!t->isEnabled() && t->rowCount() == 3 && t->item(2, 1)->text() == "100", "Curve not kept beside Fixed");
                        item<QComboBox>(e, "editorBehaviourCc1Mode")->setCurrentIndex(1); require(t->isEnabled(), "Curve not in use in Distribution");
                        e.reject();
                    });
                });
                // F12: an unticked key keeps its number; ticking it again brings the number back.
                const auto setback = [&](bool on, double value) {
                    library([&](QDialog& d) {
                        modal([&] { click(d, "editorBehaviours", "catalogEdit", "w99-curve"); }, [&](QDialog& e) {
                            auto* box = item<QCheckBox>(e, "lineSetbackSet"); auto* spin = item<QDoubleSpinBox>(e, "lineSetback");
                            if (!on) require(box->isChecked() == false || spin->value() == value, "Ticked value not shown");
                            box->setChecked(on); if (on && value > 0) spin->setValue(value);
                            confirm(e);
                        });
                    });
                };
                setback(true, 1); require(behaviour("w99-curve").lineSetback == 1.0, "lineSetback not set");
                setback(false, 1); require(!behaviour("w99-curve").lineSetback, "Unticked lineSetback written");
                library([](QDialog& d) {
                    modal([&] { click(d, "editorBehaviours", "catalogEdit", "w99-curve"); }, [](QDialog& e) {
                        require(!item<QCheckBox>(e, "lineSetbackSet")->isChecked() && item<QDoubleSpinBox>(e, "lineSetback")->value() == 1,
                                "Unticked lineSetback lost its number");
                        item<QCheckBox>(e, "lineSetbackSet")->setChecked(true); confirm(e);
                    });
                });
                require(behaviour("w99-curve").lineSetback == 1.0, "Ticking again did not bring 1 back");
                // D678: another project open forgets the kept numbers (ids repeat between projects).
                setback(true, 0.5); setback(false, 0.5); w.openFile(path);
                library([](QDialog& d) {
                    modal([&] { click(d, "editorBehaviours", "catalogEdit", "w99-curve"); }, [](QDialog& e) {
                        require(item<QDoubleSpinBox>(e, "lineSetback")->value() == 1, "A kept number survived opening a project");
                        e.reject();
                    });
                });
                library([](QDialog& d) { // a fixed w99 behaviour opens in Fixed
                    modal([&] { click(d, "editorBehaviours", "catalogEdit", kDefault); }, [](QDialog& e) {
                        require(item<QComboBox>(e, "editorBehaviourCc1Mode")->currentIndex() == 0, "fixed cc1 not shown as Fixed");
                        e.reject();
                    });
                });
            }
            // W99 -> prototype with the w99 behaviour first in the library: the values come from the first
            // prototype one, never from a w99 entry (whose prototype fields are unused).
            require(w.history().document().definition->behaviours.front().id == kDefault, "Default behaviour not first");
            library([](QDialog& d) {
                modal([&] { click(d, "editorBehaviours", "catalogEdit", kDefault); }, [](QDialog& e) {
                    item<QComboBox>(e, "editorBehaviourModel")->setCurrentIndex(0); confirm(e);
                });
            });
            const auto& now = w.history().document().definition->behaviours; // re-read: the edit replaced the document
            const auto& prototypeSource = *std::find_if(now.begin(), now.end(), [](const auto& b) { return !b.w74 && !b.w99 && b.id != kDefault; });
            require(!behaviour(kDefault).w99 && behaviour(kDefault).followingTime > 0
                    && behaviour(kDefault).followingTime == prototypeSource.followingTime, "Prototype values taken from a w99 entry");
        }
        { // BA289 (MOTORCYCLES §11, D748): the dialog has no lane-sharing fields yet, so an edit keeps the keys as they are.
            auto withSharing = w.history().document();
            auto sharing = behaviour(kDefault); sharing.id = "sharing-set";
            sharing.lateral.lateralMinDistanceStanding = .3; sharing.lateral.lateralMinDistanceAt50 = .6; sharing.lateral.maxLateralSpeed = 1;
            sharing.lateral.sharing.filterBelowSpeed = 5; sharing.lateral.sharing.filterStartGap = 30;
            sharing.lateral.sharing.desiredLateralPosition = LateralPosition::kerb;
            putBehaviour(withSharing, sharing, ""); validateDocument(withSharing);
            QFile s(path); require(s.open(QIODevice::WriteOnly), "Fixture write failed");
            s.write(QByteArray::fromStdString(documentJson(withSharing).dump())); s.close(); w.openFile(path);
            const auto kept = behaviour("sharing-set").lateral.sharing;
            require(kept == sharing.lateral.sharing, "Lane-sharing keys not read");
            library([](QDialog& d) {
                modal([&] { click(d, "editorBehaviours", "catalogEdit", "sharing-set"); }, [](QDialog& e) {
                    item<QDoubleSpinBox>(e, "maxLateralSpeed")->setValue(1.5); confirm(e);
                });
            });
            require(behaviour("sharing-set").lateral.maxLateralSpeed == 1.5, "Lateral edit not applied");
            require(behaviour("sharing-set").lateral.sharing == kept, "An edit dropped the lane-sharing keys");
        }
        item<QComboBox>(w, "editorLanguage")->setCurrentIndex(1); QApplication::processEvents();
        const std::string shot = argc > 2 ? argv[2] : "";
        library([&](QDialog& d) {
            modal([&] { click(d, "editorBehaviours", "catalogEdit", "w74-set"); }, [&](QDialog& e) {
                // Optional: the W74 page as the owner will see it (argv[2], a PNG path).
                if (!shot.empty()) { QApplication::processEvents(); require(e.grab().save(QString::fromStdString(shot)), "Screenshot failed"); }
                require(item<QLabel>(e, "editorBehaviourW74Help")->text().contains("W74"), "W74 help missing");
                require(item<QComboBox>(e, "editorBehaviourModel")->itemText(0) == "Prototype", "Model item missing");
                e.reject();
            });
        });
        library([](QDialog& d) { // D640: the W99 item and help, in Thai
            modal([&] { click(d, "editorBehaviours", "catalogEdit", kDefault); }, [](QDialog& e) {
                require(item<QComboBox>(e, "editorBehaviourModel")->itemText(2) == "W99 (Wiedemann 99)", "W99 item missing");
                require(item<QComboBox>(e, "editorBehaviourCc1Mode")->itemText(0) == QString::fromUtf8("ค่าคงที่"), "CC1 mode not in Thai");
                require(item<QLabel>(e, "editorBehaviourW99Help")->text().startsWith(QString::fromUtf8("ทุกคีย์ของ W99")), "W99 help not in Thai");
                e.reject();
            });
        });
        std::cout << "behaviour library UI tests passed\n";
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
