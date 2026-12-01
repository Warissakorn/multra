#include "conflicts_panel.hpp"
#include "editor_interaction.hpp"
#include "editor_window.hpp"
#include "object_docks.hpp"
#include "../commands/right_of_way_commands.hpp"
#include "../commands/priority_marker_commands.hpp"
#include <QAction>
#include <QComboBox>
#include <QTabWidget>
#include <QVBoxLayout>

// M3.2.4, D523: the window's side of the Conflict areas tab (conflicts_panel.hpp): its hooks, the
// Conflict area tool's gestures, the run-protection note and the priority defaults Run reads.
namespace multra {
PriorityDefaults EditorWindow::priorityDefaults() const {
    const auto& def = history_.document().definition;
    return resolveCatalogs(def ? *def : AuthoringDefinition{}, data_).priorityDefaults;
}
void EditorWindow::buildConflicts() {
    conflicts_ = new ConflictsPanel(objectDocks_->host("editorConflictTable"), objectTabContext(), {
        [this] { return priorityDefaults(); }, [this] { return automaticShown(); },
        [this] { const auto* c = canvas_->selectedConnector(); return c ? c->id : std::string{}; },
        [this](const std::vector<AutomaticConflict>& areas) { canvas_->setAutomaticConflicts(areas); },
        [this](const std::string& id) { canvas_->setHighlightedConflict(id); },
        [this] { showObjectPage(conflicts_); }});
    objectDocks_->add(conflicts_, "editorConflictTable");
    canvas_->addAction(conflicts_->cycleAction());
    // The Run UI says what the solver protects: authored areas only (M3_PLAN §2).
    runProtection_ = new ReflowLabel(canvasHost_); runProtection_->setObjectName("editorRunProtection");
    runProtection_->setWordWrap(true); setReflowPolicy(runProtection_,QSizePolicy::Ignored);
    qobject_cast<QVBoxLayout*>(canvasHost_->layout())->insertWidget(1, runProtection_); // D431: under the run status
    runProtection_->hide();
    // The Conflict area tool's gestures (M3.2.4b) submit the same commands as the tab.
    canvas_->hooks.conflictPicked = [this](const std::string& id) { conflicts_->select(id); };
    canvas_->hooks.conflictCycled = [this](const std::string& id) { conflicts_->cyclePriority(id); };
    canvas_->hooks.conflictAuthored = [this](const std::string& key) { conflicts_->authorConflict(key); };
    objectDocks_->onPageChanged([this](QWidget* page) { if (page == conflicts_) conflicts_->refresh(); });
    canvas_->hooks.waitingLineMoved = [this](const std::string& id, double station) {
        execute("editorMoveWaitingLine", [&](auto& d) { moveWaitingLine(d, id, station); }); };
    // M3.2.12 slice 3: the Stop line tool (STOP_LINES §5), the same commands the tab would submit.
    canvas_->hooks.stopLinePlaced = [this](const ControlPoint& at) {
        std::string created;
        if (execute("editorPlaceStopLine", [&](auto& d) { created = placeStopLine(d, at); })) {
            canvas_->selectStopLine(created); conflicts_->select(created);
        }
    };
    canvas_->hooks.stopLinePicked = [this](const std::string& id) { conflicts_->select(id); };
    canvas_->hooks.stopLineRemoved = [this](const std::string& id) {
        execute("editorRemoveStopLine", [&](auto& d) { removeStopLine(d, id); }); };
    // PRIORITY_RULES slice 2 (D616): a picked line's markers, one Undo step each.
    canvas_->hooks.priorityMarkerAdded = [this](const std::string& line, const ControlPoint& at) {
        execute("editorAddPriorityMarker", [&](auto& d) { addPriorityMarker(d, line, at); }); };
    canvas_->hooks.priorityMarkerMoved = [this](const std::string& rule, std::size_t k, double station) {
        execute("editorMovePriorityMarker", [&](auto& d) { movePriorityMarker(d, rule, k, station); }); };
    canvas_->hooks.priorityMarkerRemoved = [this](const std::string& rule, std::size_t k) {
        execute("editorRemovePriorityMarker", [&](auto& d) { removePriorityMarker(d, rule, k); }); };
}
void EditorWindow::translateConflicts() {
    conflicts_->translate();
    if (runProtection_) runProtection_->setText(text("editorRunProtection"));
}
void EditorWindow::showConflicts() { showObjectPage(conflicts_); conflicts_->refresh(); }
bool EditorWindow::automaticShown() const {
    return tool_->currentIndex() == static_cast<int>(EditorCanvas::Tool::conflict) || objectDocks_->isShown(conflicts_); // D68: only while the user can see the table (D709)
}
}
