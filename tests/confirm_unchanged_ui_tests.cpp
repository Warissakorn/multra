// D893: a dialog confirmed with nothing edited changes nothing. Every Edit action of the object tables, on up to three
// rows of each shipped example and of one with finer numbers, opened and confirmed; the document must stay as it was. argv: the data directory.
#include "ui_test_storage.hpp"
#include "../src/project/document.hpp"
#include "../src/project/link_type_codec.hpp"
#include "../src/project/street_segment_codec.hpp"
#include "../src/shell/editor_window.hpp"
#include <nlohmann/json.hpp>
#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDockWidget>
#include <QLineEdit>
#include <QPushButton>
#include <QTableView>
#include <QTableWidget>
#include <QTabWidget>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <set>
using namespace multra;
namespace {
// The table of the panel whose bar holds the action.
QTableView* tableOf(const QAction* action) {
    for (auto* bar : action->associatedObjects())
        for (auto* at = bar; at && !dynamic_cast<EditorWindow*>(at); at = at->parent())
            if (auto* table = at->findChild<QTableView*>()) return table;
    return nullptr;
}
// The urban corridor with its own library entries and numbers finer than any field shows, what no example has.
void writeFineNumbers(const std::filesystem::path& data, const std::filesystem::path& to) {
    std::ifstream in(data / "projects/urban-corridor.traffic.json");
    auto d = parseDocument(nlohmann::json::parse(in)); auto& def = *d.definition;
    const auto& link = d.network.links.front();
    def.externalLinkTypes = false; for (const auto& t : resolveLinkTypes(AuthoringDefinition{}, data)) def.linkTypes.push_back(t.type);
    def.linkTypes[0].capacityPerLane = 1800.4; def.linkTypes[0].freeSpeed = 13.9;
    def.externalCrossSections = false; for (const auto& c : resolveCrossSections(AuthoringDefinition{}, data)) def.crossSections.push_back(c.section);
    auto& section = def.crossSections[0]; section.laneWidth = 3.456; section.median = 1.234; section.speedLimit = 50.04; section.laneWidths.clear();
    def.reducedSpeedAreas.push_back({"area-fine", "", link.id, 10.1234, 20.5678, {}, 1.2345, {{"bus", 5.1234, 6.5678}, {"car", 6.1234, 7.5678}}});
    for (auto& r : d.network.rightOfWay.priorityRules) { r.gapTime = 3.4567; r.headway = 5.4321; r.visibility = 87.654; r.gapReduction = GapReduction{1.2345, 1.1234, 2.3456}; }
    d.network.rightOfWay.priorityRules[0].gapTime = 4.4567; // one area of a group with its own number
    std::ofstream(to) << documentJson(d).dump();
}
nlohmann::json saved(const EditorWindow& window) { auto copy = window.history().document(); copy.revision = 0; copy.nextId = 1; return documentJson(copy); }
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try {
        const std::filesystem::path data = argv[1];
        std::set<std::string> confirmed; int failures = 0;
        EditorWindow window(data, "en"); window.resize(1400, 900); window.show();
        QTemporaryDir folder; const auto fine = std::filesystem::path(folder.path().toStdString()) / "fine-numbers.traffic.json";
        writeFineNumbers(data, fine);
        std::vector<std::filesystem::path> files{fine};
        for (const auto& file : std::filesystem::directory_iterator(data / "projects"))
            if (file.path().string().ends_with(".traffic.json")) files.push_back(file.path());
        for (const auto& path : files) {
            window.openFile(QString::fromStdString(path.string())); QApplication::processEvents();
            const auto before = saved(window);
            for (auto* action : window.findChildren<QAction*>()) {
                const auto name = action->objectName().toStdString();
                auto* table = name.starts_with("editorEdit") ? tableOf(action) : nullptr;
                if (!table) continue;
                for (QWidget* up = table; up; up = up->parentWidget()) { // as a user opens it: the automatic conflict areas are listed only on show
                    if (auto* tabs = up->parentWidget() ? qobject_cast<QTabWidget*>(up->parentWidget()->parentWidget()) : nullptr; tabs && tabs->indexOf(up) >= 0) tabs->setCurrentWidget(up);
                    if (auto* dock = qobject_cast<QDockWidget*>(up)) { dock->show(); dock->raise(); QApplication::processEvents(); break; }
                }
                for (int row = 0; row < std::min(3, table->model()->rowCount()); ++row) {
                    table->selectRow(row); QApplication::processEvents();
                    if (!action->isEnabled()) continue;
                    bool accepted = false;
                    QTimer answer; answer.setSingleShot(true);
                    QObject::connect(&answer, &QTimer::timeout, [&] {
                        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
                        if (!dialog) return;
                        auto* box = dialog->findChild<QDialogButtonBox*>();
                        auto* ok = box ? box->button(QDialogButtonBox::Ok) : nullptr;
                        if (ok && ok->isEnabled()) { ok->click(); accepted = dialog->result() == QDialog::Accepted; }
                        if (dialog->isVisible()) dialog->reject();
                    });
                    answer.start(0); action->trigger(); answer.stop(); QApplication::processEvents();
                    if (accepted) confirmed.insert(name);
                    const auto after = saved(window);
                    if (after != before) {
                        std::cerr << path.filename().string() << " " << name << " row " << row << ": " << nlohmann::json::diff(before, after).dump().substr(0, 600) << "\n";
                        ++failures; while (window.history().dirty()) { const auto was = window.history().revision(); window.findChild<QAction*>("editorUndo")->trigger(); if (window.history().revision() == was) break; }
                    }
                }
            }
        }
        // A signal group's name longer than its cell shows its start once typed, and whole as its tooltip.
        window.openFile(QString::fromStdString((data / "projects/urban-corridor.traffic.json").string())); QApplication::processEvents();
        bool start = false; auto* edit = window.findChild<QAction*>("editorEditController"); tableOf(edit)->selectRow(0);
        QTimer::singleShot(0, [&] {
            auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
            if (!QTest::qWaitForWindowActive(dialog)) std::cerr << "The controller dialog is not active\n";
            QLineEdit* name = nullptr; // fixed time or actuated, whichever form is on show; typed as in a sheet, on the cell
            for (const char* table : {"editorSignalGroups", "editorActuatedPhases"}) {
                auto* groups = dialog->findChild<QTableWidget*>(table);
                for (int c = 0; !name && groups->isVisible() && c < groups->columnCount(); ++c)
                    if ((name = qobject_cast<QLineEdit*>(groups->cellWidget(0, c)))) { groups->setFocus(); groups->setCurrentCell(0, c); }
            }
            if (!name) { dialog->reject(); return; }
            for (const char c : std::string("North approach through & right turn lane")) QTest::keyClick(QApplication::focusWidget(), c);
            QTest::keyClick(QApplication::focusWidget(), Qt::Key_Return);
            start = name->cursorPosition() == 0 && name->toolTip() == "North approach through & right turn lane"; dialog->reject();
        });
        edit->trigger();
        if (!start) { std::cerr << "A long group name does not show its start\n"; ++failures; }
        for (const auto& name : confirmed) std::cout << name << "\n";
        if (confirmed.size() < 15) { std::cerr << "Only " << confirmed.size() << " dialogs were confirmed\n"; return 1; }
        return failures ? 1 : 0;
    } catch (const std::exception& e) { std::cerr << e.what() << "\n"; return 1; }
}
