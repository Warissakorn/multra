// UI_GEOMETRY U2 (D680): every dialog the editor's actions open, and the Add/Edit dialogs those open in turn
// (two levels), and the dialogs panel buttons open (D706), checked by ui_geometry_support.hpp, W1 and M1 (D708), in English and Thai, as opened and with every box ticked. argv: data dir, project files;
// the sweep's own fixture (ui_sweep_fixture.hpp, D705) is swept after them.
// A file dialog is closed unchecked (Qt's own). MULTRA_UI_SWEEP_PNG=<dir> also saves each dialog as a PNG.
#include "ui_test_storage.hpp"
#include "ui_geometry_support.hpp"
#include "ui_sweep_fixture.hpp"
#include "../src/shell/editor_window.hpp"
#include <QDockWidget>
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDir>
#include <QFile>
#include <QFileDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QAbstractSpinBox>
#include <QLabel>
#include <QSet>
#include <QTabWidget>
#include <QTableView>
#include <QTemporaryDir>
#include <QTest>
#include <QTimer>
#include <atomic>
#include <chrono>
#include <cstdlib>
#include <functional>
#include <iostream>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
using namespace multra;
namespace {
// D694: a run that stops making progress names where it stopped. One full check once timed out here (300 s
// against about 14 s) and could not be reproduced; the watchdog turns the next such hang into a failure that
// says which action and which dialog it was in, instead of a silent ctest timeout.
struct Watchdog {
    std::mutex mutex; std::string where{"start-up"}; std::atomic<unsigned> beats{0}; std::atomic<bool> done{false};
    std::thread thread;
    void at(std::string place) { { std::lock_guard<std::mutex> lock(mutex); where = std::move(place); } ++beats; }
    void start(int seconds) {
        thread = std::thread([this, seconds] {
            unsigned last = beats; auto since = std::chrono::steady_clock::now();
            while (!done) {
                std::this_thread::sleep_for(std::chrono::milliseconds(200));
                if (beats != last) { last = beats; since = std::chrono::steady_clock::now(); continue; }
                if (std::chrono::steady_clock::now() - since < std::chrono::seconds(seconds)) continue;
                std::lock_guard<std::mutex> lock(mutex);
                std::cerr << "FAIL: the sweep made no progress for " << seconds << " s at " << where << std::endl;
                std::_Exit(2);
            }
        });
    }
    ~Watchdog() { done = true; if (thread.joinable()) thread.join(); }
};
Watchdog watchdog;
// Actions that run, save, close, open another project (an example) or switch the whole window are not dialogs to check; tools and toggles neither.
bool skipped(const QAction* a) {
    const QString n = a->objectName();
    static const QSet<QString> names{"editorNew", "editorOpen", "editorSave", "editorSaveAs", "editorRun", "editorStep",
        "editorStepSpace", "editorReset", "editorFaster", "editorSlower", "editorRecover", "editorEmbedCatalogs",
        "editorRemoveImage", "editorImportImage", "editorApplyImage", "editorBehaviourLab", "editorRunSeeds",
        "editorCompareSeeds", "editorRunMeso", "editorRunMacro", "editorSuggestNodes", "editorAnalyseNodes",
        "editorFindCrossings", "editorRecheck", "editorFit", "editorSnap", "editorUndo", "editorRedo"};
    return n.isEmpty() || n.startsWith("_q_") || n.startsWith("editorTool") || n.startsWith("editorExample") || n.startsWith("editorDelete") ||
           n.startsWith("editorCancel") || n.contains("Palette") || names.contains(n) || !n.startsWith("editor") || a->isCheckable();
}
// Buttons inside a dialog that open another dialog: their names say Add or Edit.
bool opener(const QPushButton* b) {
    const QString n = b->objectName();
    return b->isVisible() && b->isEnabled() && (n.contains("Edit") || n.contains("Add")) && !n.contains("Delete") && !n.contains("Remove");
}
struct Sweep {
    int dialogs = 0, actions = 0;
    QSet<QString> reached; // every action triggered under any tag
    QSet<QString> buttons, pressed; // D706: the panel buttons that open a dialog, and those pressed under any tag
    std::vector<std::string> findings;
    QString png, tag;
    QSet<QString> seen;
    void inspect(QDialog& d, int depth) {
        if (qobject_cast<QFileDialog*>(&d)) { d.reject(); return; }
        const QString key = d.objectName() + "|" + d.windowTitle();
        watchdog.at(tag.toStdString() + " dialog " + d.objectName().toStdString() + " at depth " + std::to_string(depth));
        if (!seen.contains(key)) {
            seen.insert(key); ++dialogs;
            for (const auto& f : uiGeometry::findings(d)) findings.push_back((tag + " " + d.objectName()).toStdString() + " " + f);
            // Again with every box ticked: the fields and tables a box gates are laid out and checked too.
            bool ticked = false;
            for (auto* box : d.findChildren<QCheckBox*>())
                if (box->isVisible() && box->isEnabled() && !box->isChecked()) { box->setChecked(true); ticked = true; }
            if (ticked) for (const auto& f : uiGeometry::findings(d)) findings.push_back((tag + " " + d.objectName() + " ticked").toStdString() + " " + f);
            if (!png.isEmpty()) d.grab().save(png + "/" + tag + "-" + (d.objectName().isEmpty() ? QString::number(dialogs) : d.objectName()) + ".png");
            // D782 L1: in Thai no button keeps Qt's own English label (the sweep found Period factors showing OK and Cancel).
            if (tag.endsWith("-th"))
                for (auto* b : d.findChildren<QPushButton*>())
                    if (b->isVisibleTo(&d) && QStringList{"OK", "&OK", "Cancel", "&Cancel"}.contains(b->text()))
                        findings.push_back((tag + " " + d.objectName() + " L1 " + b->text() + ": Qt's English label").toStdString());
            // D708 W1: the wheel never focuses a field (Qt's default for a combo or spin box is Qt::WheelFocus).
            for (auto* field : d.findChildren<QWidget*>())
                if ((qobject_cast<QComboBox*>(field) || qobject_cast<QAbstractSpinBox*>(field)) && field->isVisibleTo(&d) && field->focusPolicy() == Qt::WheelFocus)
                    findings.push_back((tag + " " + d.objectName() + " W1 " + field->objectName() + ": takes focus from the wheel").toStdString());
            // D708 M1: a refusal shown in an empty message line (the owner's, item 42) moves no button and overlaps nothing.
            for (auto* message : d.findChildren<QLabel*>()) {
                const QString n = message->objectName();
                if (!(n.endsWith("Error") || n.endsWith("Issues")) || !message->text().isEmpty() || !message->isVisibleTo(&d)) continue;
                std::vector<std::pair<QPushButton*, QPoint>> before;
                for (auto* b : d.findChildren<QPushButton*>()) if (b->isVisibleTo(&d)) before.emplace_back(b, b->mapTo(&d, QPoint()));
                message->setText("A procedure or one of its steps is invalid. (procedures[1].steps)"); QApplication::processEvents();
                for (const auto& [b, at] : before)
                    if (b->mapTo(&d, QPoint()) != at)
                        findings.push_back((tag + " " + d.objectName() + " M1 " + n + " moves " + (b->objectName().isEmpty() ? b->text() : b->objectName())).toStdString());
                for (const auto& f : uiGeometry::findings(d, false)) findings.push_back((tag + " " + d.objectName() + " M1 " + n + " ").toStdString() + f);
                message->clear(); QApplication::processEvents();
            }
        }
        if (depth < 2 && !qobject_cast<QMessageBox*>(&d))
            for (auto* b : d.findChildren<QPushButton*>())
                if (opener(b)) open([b] { b->click(); }, depth + 1);
        d.reject();
    }
    // Runs `act`; whatever modal it opens is inspected, then closed. Says whether one opened.
    bool open(const std::function<void()>& act, int depth) {
        QWidget* before = QApplication::activeModalWidget();
        auto opened = std::make_shared<bool>(false);
        QTimer::singleShot(0, [this, before, depth, opened] {
            auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if (d && d != before) { *opened = true; inspect(*d, depth); }
        });
        act(); QApplication::processEvents();
        return *opened;
    }
};
// Presses one control: whatever modal it opens is inspected, and an edit it makes is undone, so every later
// choice sees the project as opened.
void press(EditorWindow& w, Sweep& sweep, const QString& name, const std::function<void()>& act, const std::function<bool()>& enabled) {
    const auto revision = w.history().revision();
    // D702: an Edit that opened nothing but changed the project made the object it edits: Edit on an automatic
    // conflict area authors it and selects it. Triggered once more, as a second Enter, it opens that dialog.
    const bool edit = name.startsWith("editorEdit");
    if (!sweep.open(act, 0) && edit && w.history().revision() != revision && enabled())
        sweep.open(act, 0);
    for (int k = 0; k < 20 && w.history().revision() != revision && w.history().canUndo(); ++k) {
        w.findChild<QAction*>("editorUndo")->trigger(); QApplication::processEvents();
    }
    if (w.history().revision() != revision) throw std::runtime_error("Could not undo " + name.toStdString());
}
// Triggers every enabled action not triggered yet under this tag. An action that edits instead of opening a dialog
// (Reverse, Opposite, Number nodes and the like) is undone, so every selection below sees the project as opened.
void sweepActions(EditorWindow& w, Sweep& sweep, QSet<QString>& triggered) {
    for (auto* a : w.findChildren<QAction*>()) {
        if (!a->isEnabled() || skipped(a) || triggered.contains(a->objectName())) continue;
        triggered.insert(a->objectName());
        // D694: the watchdog's place; MULTRA_UI_SWEEP_TRACE also prints it, so a log ends at the action it stopped in.
        watchdog.at(sweep.tag.toStdString() + ' ' + a->objectName().toStdString());
        if (qEnvironmentVariableIsSet("MULTRA_UI_SWEEP_TRACE")) std::cerr << "sweep: " << sweep.tag.toStdString() << ' ' << a->objectName().toStdString() << std::endl;
        press(w, sweep, a->objectName(), [a] { a->trigger(); }, [a] { return a->isEnabled(); });
    }
}
// A user clicks a table's tab before its row. Some tables fill only while shown: the Conflict areas tab
// computes its automatic areas only then (automaticShown), so a hidden table can be empty.
void reveal(QWidget* widget) {
    for (QWidget* child = widget; child && child->parentWidget(); child = child->parentWidget())
        if (auto* tabs = qobject_cast<QTabWidget*>(child->parentWidget()->parentWidget()); tabs && tabs->indexOf(child) >= 0)
            tabs->setCurrentWidget(child);
    for (QWidget* up = widget; up; up = up->parentWidget()) // D782: a closed task group's dock (D764) opens first
        if (auto* dock = qobject_cast<QDockWidget*>(up)) { dock->show(); dock->raise(); break; }
    QApplication::processEvents();
}
// The tab page that holds a widget, or the widget's window when it is on no tab.
QWidget* page(QWidget* widget) {
    for (QWidget* child = widget; child && child->parentWidget(); child = child->parentWidget())
        if (auto* tabs = qobject_cast<QTabWidget*>(child->parentWidget()->parentWidget()); tabs && tabs->indexOf(child) >= 0) return child;
    return widget->window();
}
// D683 (UI_GEOMETRY §5): about 40 actions need a selected object. After the actions enabled with nothing
// selected, the sweep selects on the canvas the first Link, the first Connector and the first two Links, then in
// each table of the window, its tab shown (D702), its first row and, where several rows may be selected, its first
// two; after each selection it triggers whatever has become enabled.
void sweepSelections(EditorWindow& w, Sweep& sweep) {
    QSet<QString> triggered;
    const auto clear = [&] {
        w.canvas()->select("");
        for (auto* t : w.findChildren<QTableView*>()) if (t->window() == &w && t->selectionModel()) t->clearSelection();
        QApplication::processEvents();
    };
    sweepActions(w, sweep, triggered);
    // D706: a panel button that opens a dialog rather than an action: the Macro set editors (`…Open`) and the
    // manual analysis window, on Results tabs. Run, Cancel, Apply, Save and Write buttons compute or write.
    for (auto* b : w.findChildren<QPushButton*>()) {
        const QString n = b->objectName();
        if (b->window() != &w || !(n.endsWith("Open") || n == "editorAnalysisManualWindow")) continue;
        sweep.buttons.insert(n); reveal(b);
        if (!b->isEnabled() || !b->isVisible()) continue;
        watchdog.at(sweep.tag.toStdString() + ' ' + n.toStdString());
        sweep.pressed.insert(n);
        press(w, sweep, n, [b] { b->click(); }, [b] { return b->isEnabled(); });
    }
    const auto& network = w.history().document().network;
    std::vector<std::vector<std::string>> picks;
    if (!network.links.empty()) picks.push_back({network.links.front().id});
    if (!network.connectors.empty()) picks.push_back({network.connectors.front().id});
    if (network.links.size() > 1) picks.push_back({network.links[0].id, network.links[1].id});
    for (const auto& ids : picks) {
        clear(); w.canvas()->setSelection(ids); QApplication::processEvents();
        sweepActions(w, sweep, triggered);
    }
    for (auto* t : w.findChildren<QTableView*>()) {
        if (t->window() != &w || !t->model() || !t->selectionModel()) continue;
        reveal(t);
        if (t->model()->rowCount() == 0) continue;
        const bool several = t->selectionMode() == QAbstractItemView::ExtendedSelection || t->selectionMode() == QAbstractItemView::MultiSelection;
        for (int rows = 1; rows <= (several && t->model()->rowCount() > 1 ? 2 : 1); ++rows) {
            clear();
            const QItemSelection chosen(t->model()->index(0, 0), t->model()->index(rows - 1, t->model()->columnCount() - 1));
            t->setCurrentIndex(t->model()->index(0, 0));
            t->selectionModel()->select(chosen, QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
            QApplication::processEvents();
            sweepActions(w, sweep, triggered);
            if (rows > 1) continue;
            // D704: with this row kept, what a second choice enables. A table that lists the chosen row's parts
            // fills only now (a zone's connectors), and some actions need a row and a canvas Link together (a
            // zone's origin and destination connectors).
            for (auto* other : page(t)->findChildren<QTableView*>()) {
                if (other == t || !other->model() || !other->selectionModel() || other->model()->rowCount() == 0) continue;
                other->setCurrentIndex(other->model()->index(0, 0));
                other->selectionModel()->select(other->model()->index(0, 0), QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
                QApplication::processEvents();
                sweepActions(w, sweep, triggered);
            }
            if (!network.links.empty()) {
                w.canvas()->setSelection({network.links.front().id}); QApplication::processEvents();
                sweepActions(w, sweep, triggered);
            }
        }
    }
    clear();
    sweep.actions += triggered.size(); sweep.reached.unite(triggered);
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    useTestStorage();
    try {
        if (argc < 3) throw std::runtime_error("Expected a data directory and project files");
        QTemporaryDir temp; if (!temp.isValid()) throw std::runtime_error("No temporary directory");
        watchdog.start(120);
        Sweep sweep; sweep.png = qEnvironmentVariable("MULTRA_UI_SWEEP_PNG");
        if (!sweep.png.isEmpty()) QDir().mkpath(sweep.png);
        EditorWindow w{std::filesystem::path(argv[1])}; w.show(); QTest::qWait(30);
        auto* language = w.findChild<QComboBox*>("editorLanguage");
        if (!language) throw std::runtime_error("No language box");
        // D705: the shipped projects given, then the sweep's own fixture for what none of them holds.
        QStringList files;
        for (int file = 2; file < argc; ++file) files << QString::fromLocal8Bit(argv[file]);
        const QString fixture = temp.filePath("ui-sweep-fixture.traffic.json");
        uiSweep::writeFixture(std::filesystem::path(argv[1]), fixture.toStdString());
        files << fixture;
        for (int file = 0; file < files.size(); ++file) {
            const QString copy = temp.filePath(QString("sweep-%1.traffic.json").arg(file));
            QFile::remove(copy);
            if (!QFile::copy(files[file], copy)) throw std::runtime_error("Copy the project");
            for (int lang = 0; lang < 2; ++lang) {
                w.openFile(copy); language->setCurrentIndex(lang); QApplication::processEvents();
                sweep.tag = QString("%1-%2").arg(QFileInfo(files[file]).baseName(), lang ? "th" : "en");
                sweep.seen.clear();
                sweepSelections(w, sweep);
            }
        }
        std::cout << "UI dialog sweep: " << sweep.actions << " actions, " << sweep.dialogs << " dialogs, " << sweep.findings.size() << " findings\n";
        QStringList unreached; // still disabled under every selection the sweep makes
        for (auto* a : w.findChildren<QAction*>()) if (!skipped(a) && !sweep.reached.contains(a->objectName())) unreached << a->objectName();
        unreached.sort(); unreached.removeDuplicates();
        std::cout << "Not reached (" << unreached.size() << "): " << unreached.join(' ').toStdString() << '\n';
        QStringList idle(sweep.buttons.begin(), sweep.buttons.end()); // D706: panel buttons never enabled and shown
        for (const auto& n : sweep.pressed) idle.removeAll(n);
        idle.sort();
        std::cout << "Panel buttons: " << sweep.pressed.size() << " of " << sweep.buttons.size() << " pressed; not reached: " << idle.join(' ').toStdString() << '\n';
        for (const auto& f : sweep.findings) std::cout << f << '\n';
        if (sweep.dialogs < 10) throw std::runtime_error("Fewer than ten dialogs reached");
        if (idle.size() > 1) throw std::runtime_error("Panel buttons not pressed: " + idle.join(' ').toStdString()); // D782
        if (!sweep.findings.empty() && !qEnvironmentVariableIsSet("MULTRA_UI_GEOMETRY_REPORT")) throw std::runtime_error(sweep.findings.front());
        return 0;
    } catch (const std::exception& e) { std::cerr << "FAIL: " << e.what() << '\n'; return 1; }
}
