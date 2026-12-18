#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "../src/commands/behaviour_commands.hpp"
#include "../src/commands/catalog_commands.hpp"
#include "../src/project/demand_catalog.hpp"
#include "../src/core/lane_sharing.hpp"
#include <nlohmann/json.hpp>
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QTableWidget>
#include <QTemporaryDir>
#include <QTimer>
#include <iostream>
using namespace multra;
// M3.8 slice 3 (D751): BA303 -- the behaviour dialog's lane-sharing fields (docs/reference/MOTORCYCLE_LAB.md §3),
// and BA289's dialog case (D748), moved here from behaviour_library_ui_tests.cpp.
namespace {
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
void confirm(QDialog& d) { item<QDialogButtonBox>(d, "")->button(QDialogButtonBox::Ok)->click(); }
void edit(QDialog& d, const std::string& id) {
    auto& table = *item<QTableWidget>(d, "editorBehaviours");
    for (int r = 0; r < table.rowCount(); ++r) if (table.item(r, 0)->text().toStdString() == id) table.selectRow(r);
    item<QPushButton>(d, "editorBehaviourscatalogEdit")->click();
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try {
        require(argc > 1, "Expected data directory"); QTemporaryDir temp; require(temp.isValid(), "Missing temp directory");
        ProjectDocument d; const auto a = addLink(d, {{0, 0}, {200, 0}}, 1, 3.5);
        const auto route = putRoute(d, {"route", {a}}); changeRunSettings(d, 60, .1);
        putInput(d, {"in", route, "car", 600, 0, 60});
        auto catalog = resolveDemandCatalog(*d.definition, argv[1]);
        auto sharing = catalog.behaviours.front(); sharing.id = "sharing-set";
        sharing.lateral.lateralMinDistanceStanding = .3; sharing.lateral.lateralMinDistanceAt50 = .6; sharing.lateral.maxLateralSpeed = 1;
        sharing.lateral.sharing.filterBelowSpeed = 5; sharing.lateral.sharing.filterStartGap = 30;
        sharing.lateral.sharing.desiredLateralPosition = LateralPosition::kerb;
        catalog.behaviours.push_back(sharing); putDemandCatalog(d, std::move(catalog)); validateDocument(d);
        const auto path = temp.filePath("sharing.traffic.json"); QFile f(path); require(f.open(QIODevice::WriteOnly), "Fixture write failed");
        f.write(QByteArray::fromStdString(documentJson(d).dump())); f.close();
        EditorWindow w(argv[1]); w.openFile(path); w.show(); QApplication::processEvents();
        const auto behaviour = [&](const char* id) -> const DriverBehaviour& {
            const auto& all = w.history().document().definition->behaviours;
            return *std::find_if(all.begin(), all.end(), [&](const auto& b) { return b.id == id; });
        };
        const auto library = [&](const std::function<void(QDialog&)>& inside) {
            modal([&] { item<QAction>(w, "editorBehaviourLibrary")->trigger(); }, [&](QDialog& l) { inside(l); confirm(l); });
        };
        const auto kept = behaviour("sharing-set").lateral.sharing;
        require(kept == sharing.lateral.sharing, "Lane-sharing keys not read");
        // BA289 (D748): an edit of another field keeps the §6 keys as they are.
        library([](QDialog& l) {
            modal([&] { edit(l, "sharing-set"); }, [](QDialog& e) { item<QDoubleSpinBox>(e, "maxLateralSpeed")->setValue(1.5); confirm(e); });
        });
        require(behaviour("sharing-set").lateral.maxLateralSpeed == 1.5, "Lateral edit not applied");
        require(behaviour("sharing-set").lateral.sharing == kept, "An edit dropped the lane-sharing keys");
        // BA303: the three keys are shown with the lateral group, and an edit round-trips.
        library([](QDialog& l) {
            modal([&] { edit(l, "sharing-set"); }, [](QDialog& e) {
                require(item<QCheckBox>(e, "filterBelowSpeedSet")->isChecked() && item<QDoubleSpinBox>(e, "filterBelowSpeed")->value() == 5,
                        "filterBelowSpeed not shown");
                require(item<QCheckBox>(e, "filterStartGapSet")->isChecked() && item<QDoubleSpinBox>(e, "filterStartGap")->value() == 30,
                        "filterStartGap not shown");
                auto* position = item<QComboBox>(e, "desiredLateralPosition");
                require(position->count() == 5 && position->itemText(0) == "not set" && position->itemText(1) == "kerb" &&
                        position->itemText(4) == "any", "Position items wrong");
                require(position->currentText() == "kerb", "desiredLateralPosition not shown");
                item<QDoubleSpinBox>(e, "filterStartGap")->setValue(40); position->setCurrentIndex(position->findText("centre"));
                confirm(e);
            });
        });
        auto edited = kept; edited.filterStartGap = 40; edited.desiredLateralPosition = LateralPosition::centre;
        require(behaviour("sharing-set").lateral.sharing == edited, "The lane-sharing edit did not round-trip");
        // Unset clears the position; one filtering key alone keeps the dialog open with the validator's issue.
        library([](QDialog& l) {
            modal([&] { edit(l, "sharing-set"); }, [](QDialog& e) {
                item<QComboBox>(e, "desiredLateralPosition")->setCurrentIndex(0);
                item<QCheckBox>(e, "filterStartGapSet")->setChecked(false);
                confirm(e);
                require(e.isVisible(), "One filtering key alone was accepted");
                require(item<QLabel>(e, "editorBehaviourEditError")->text().contains("filterStartGap"), "The issue's key is not shown");
                item<QCheckBox>(e, "filterBelowSpeedSet")->setChecked(false);
                confirm(e);
            });
        });
        require(!hasLaneSharing(behaviour("sharing-set").lateral.sharing), "Unticking and unsetting did not clear the keys");
        // The "not set" label in Thai.
        item<QComboBox>(w, "editorLanguage")->setCurrentIndex(1); QApplication::processEvents();
        library([](QDialog& l) {
            modal([&] { edit(l, "sharing-set"); }, [](QDialog& e) {
                require(item<QComboBox>(e, "desiredLateralPosition")->itemText(0) == QString::fromUtf8("ไม่กำหนด"), "Not set not in Thai");
                e.reject();
            });
        });
        std::cout << "lane-sharing UI tests passed\n";
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
