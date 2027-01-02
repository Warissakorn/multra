#pragma once
#include "../project/readiness.hpp"
#include "../commands/network_commands.hpp"
#include "../commands/connector_commands.hpp"
#include "../project/diagnostics.hpp"
#include "../project/run.hpp"
#include "../project/export_marking.hpp"
#include "../eval/summary.hpp"
#include "../eval/discharge.hpp"
#include "../project/evaluation.hpp"
#include "../project/display.hpp"
#include "../runner/batch.hpp"
#include "../project/comparison_output.hpp"
#include "seed_batches.hpp"
#include "../commands/appearance_commands.hpp"
#include "../commands/demand_commands.hpp"
#include <array>
#include <QTimer>
#include <QElapsedTimer>
#include "../core/validate.hpp"
#include "../editor/canvas.hpp"
#include <QMainWindow>
#include <QJsonObject>
#include <atomic>
#include <map>
#include <memory>
#include <thread>
#include <filesystem>
#include <functional>
#include <vector>
#include <QKeySequence>
#include <QPointer>
#include "run_identity.hpp"
#include "object_tab.hpp"
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include "object_selection.hpp"

class QTreeWidget;
class QTreeWidgetItem;
class QListWidget;
class QLockFile;
class QAction;
class QComboBox;
class QVBoxLayout;
class QSpinBox;
class QDoubleSpinBox;
class QLineEdit;
class QLabel;
class QFormLayout;
class QCloseEvent;
class QTabWidget;
class QTableWidget;
class QToolBar;
namespace multra {
namespace lab { struct FocusSettings; }
class BehaviourLabWindow;
class ConnectorPanel; // D688: the Connector Properties page
class LinkPanel; // D689: the Link Properties page
class BackgroundPanel; // D691: the Background image page
class SelectionSummary; // D692: No., Name and the summary line above the pages
class AppearancePanel; // D693: the Network and appearance section
class RoadBehaviourPanel; // D695: the road behaviour type
class MacroPanel;
class ObjectDocks; // D709: the task-group docks of the object tables
class ResultsCsvSource; // D714: a Results tab that exports its own CSV
struct BatchSession; struct RunSession; struct RecoverySession; struct AutomationHost; class StudyPeriodsPanel; class ModesPanel; class OdPanel; class SpeedDecisionsPanel; class SpeedAreasPanel; class CountersPanel; class DetectorsPanel; class SignalStatusPanel; class SectionsPanel; class LinkTypesPanel; class ZonesPanel; class CrossSectionsPanel; class StreetSegmentsPanel; class NodesPanel; class ConflictsPanel; class RoutesPanel; class InputsPanel; class DecisionsPanel; class ControllersPanel; class SignalHeadEditor; class NetworkTables; struct MacroRun; class MesoPanel; struct MesoRun;
class EditorWindow : public QMainWindow {
public:
    explicit EditorWindow(const std::filesystem::path& data, const QString& language = "en", QWidget* parent = nullptr, bool deferRecovery = false);
    ~EditorWindow() override;
    void autosaveNow();
    void recoverFile(const QString&);
    QString recoveryPath() const;
    bool autosaveActive() const;
    const History& history() const { return history_; }
    EditorCanvas* canvas() const { return canvas_; }
    // D165: Simulation > Behaviour Lab; opens (or raises) the lab window. Null until first opened.
    void openBehaviourLab();
    BehaviourLabWindow* behaviourLab() const;
    void openFile(const QString& path); // Parse and validate before replacing the document.
    // Same, but reports a failure through this window's translated error surface instead of
    // throwing a bare code at a caller that has no locale to resolve it with.
    void openFileOrReport(const QString& path);
    void saveFile(const QString& path); // Atomic replacement; failures preserve dirty state.
    // JSON command boundary shared by the local automation server and UI integration tests.
    QJsonObject automationRequest(const QJsonObject& request);
    bool enableAutomation(const QString& endpoint, QString* error = nullptr);
    void disableAutomation();
    QString automationEndpoint() const;
protected:
    void closeEvent(QCloseEvent*) override;
    void resizeEvent(QResizeEvent*) override;
private:
    std::unique_ptr<AutomationHost> automationHost_; // server, endpoint, session id, quit flags (editor_automation_state.hpp, D519)
    QJsonObject automationState(bool includeSelection = true);
    void beginAutomationQuit();
    void completeAutomationQuit(bool delivered);
    void newFile();
    void buildAutomationActions();
    void refreshAutomationActions();
    History history_;
    std::filesystem::path data_;
    DisplayCatalog displayCatalog_;
    std::vector<MapProvider> mapProviders_;
    void buildMapActions();
    void buildMapTranslation();
    void refreshMapActions();
    void editMapSettings();
    bool applyMapSettings(const std::optional<MapSettings>& settings);
    QJsonObject automationMap(const QString& command,const QJsonObject& params);
    void goToMapCoordinates();
    QTreeWidget* palette_{};
    std::map<int,QTreeWidgetItem*> paletteItems_;
    QListWidget* historyList_{};
    void buildHistory();
    void rotateSelection();
    void refreshHistory();
    void restoreHistory(std::uint64_t revision);
    QComboBox *visibleLevel_{};
    void buildPalette();
    void translatePalette();
    // Applies the palette view (names or icons only) and fits the docked palette to it (B17).
    void showPaletteView();
    void showCommandPalette();
    // The Name of whatever is selected, empty when nothing is or the object carries none.
    void createLinkDialog(const std::vector<Point>&);
    void createRangeDialog(LaneReference,LaneReference,const std::vector<Point>&);
    bool deferRecovery_{};
    std::unique_ptr<RecoverySession> recoverySession_; // recovery and autosave state (editor_recovery_state.hpp, D518)
    QJsonArray recoveryEntries() const;
    QString recoveryCandidate(const QString& id) const;
    void discardRecovery(const QString& id);
    void buildRecovery();
    void startAutosave();
    void clearRecovery();
    void recoverDialog(bool startup = false);
    void buildDemandTables();
    void refreshDemand();
    void translateDemand();
    void showDemandPreview();
    void editDemandCatalog();
    // M3.3.2c (D128): driving-behaviour library dialog and Link/Connector assignment.
    void openBehaviourLibrary();
    // D165: Simulation > Behaviour Lab, and its write-back of the tuned vehicle (editor_lab.cpp).
    void buildBehaviourLab();
    QString applyLabFocus(const lab::FocusSettings&);
    QPointer<BehaviourLabWindow> lab_;
    std::string labTypeId_, labBehaviourId_; // what Apply writes to, chosen when the lab opens
    // M2.7b, editor_control.cpp: what a head shows, in words.
    QString signalLabel(const std::string& controllerId, int groupNumber, const std::string& programId) const;
    // `placed` is the canvas click: the dialog opens on that lane and station.
    void editRunSettings();
    void selectDemand(const std::string& id);
    // Pointer authoring (M1.25): the canvas draws and gestures, the window commits. Both go
    // through the same putRoute/putInput commands the dialogs use.
    void buildRouting();
    void commitDrawnRoute(const std::vector<std::string>& segmentIds,std::optional<double> position = {}, std::optional<RouteDestination> destination = {});
    void placeInputOnLink(const std::string& linkId);
    void showDemandMenu(QPoint viewportPosition);
    void syncHighlightedRoute();
    void refreshToolHint();
    QLabel* toolHint_{};
    void buildRunControls();
    void refreshRun();
    bool prepareRun(const std::function<void(const RunSnapshot&)>& check = {});
    void runUntil(const QJsonObject& params);
    void endRunUntil(const char* reason);
    void toggleRun();
    void stepRun();
    void tickRun(); void advanceRun();
    void clearRun(const char* reason = "documentChanged");
    std::unique_ptr<RunSession> runSession_; // the single run's state (editor_run_state.hpp, D517)
    QJsonObject automationRunState() const;
    void checkAutomationRunId(const QJsonObject&,bool required = false) const;
    void pauseRun();
    QWidget* resultsPage_{};
    QTabWidget* resultsTabs_{};
    QTableWidget *movementTable_{}, *queueTable_{}, *dischargeTable_{}, *clampTable_{};
    QLabel *resultsNote_{}, *dischargeNote_{}, *clampNote_{};
    void refreshDischarge();
    void refreshClamps();
    void buildResults();
    void translateResults();
    void refreshResults();
    bool runFinished() const;
    // M5.6 (BATCH §6), src/shell/editor_batch.cpp: Run N seeds; M5.8b (BATCH §7, D149),
    // editor_compare.cpp: the open project against a chosen file. D717: both jobs, their worker and
    // their results are SeedBatches (seed_batches.hpp, no Qt); the window keeps the widgets.
public:
    using BatchResult = SeedBatches::BatchResult;
    using ComparisonResult = SeedBatches::ComparisonResult;
private:
    std::unique_ptr<BatchSession> batchSession_; // the batch and comparison widgets (editor_batch_state.hpp, D514)
    std::unique_ptr<SeedBatches> batches_; // D717
    void buildBatch(QToolBar*, QVBoxLayout*);
    void translateBatch();
    void refreshBatch();
    void startBatch();
    std::optional<std::vector<std::uint32_t>> batchSeedList(); // the Seeds field, or the error shown
    void cancelBatch(); // stops a running batch or comparison and discards a finished one
    void showBatchJob(); // a job started: the Movements tab holds its table
    // The Compile step both use; shows the error and Problems and returns nothing when it fails.
    std::optional<SeedBatches::Input> compileBatchInput();
    void buildCompare(QToolBar*, QVBoxLayout*);
    void translateCompare();
    void refreshCompare();
    bool batchShown() const { return batches_->shown(); }
    // M3.2.4: the Conflict areas tab, its own panel (conflicts_panel.hpp, D523); editor_conflicts.cpp
    // builds it and keeps the run-protection note and the canvas gestures.
    ConflictsPanel* conflicts_{};
    void buildConflicts(); void translateConflicts(); void showConflicts();
    PriorityDefaults priorityDefaults() const; // data/priority-rules, as Run reads them
    bool automaticShown() const; // the automatic areas are derived only while this holds (D68)
    // M3.2.6c, src/shell/editor_counters.cpp: the Queue counters tab and the tool's commit.
    RoutesPanel* routes_{}; // its own panel (routes_panel.hpp, D696)
    InputsPanel* inputs_{}; // its own panel (inputs_panel.hpp, D697)
    DecisionsPanel* decisions_{}; // its own panel (decisions_panel.hpp, D698)
    ControllersPanel* controllers_{}; // its own panel (controllers_panel.hpp, D699)
    void buildDetectors(); // M4.1 A3 (D855)
    void showRunFrame(const SimState&); // on the canvas, and in the signal status above Properties
    DetectorsPanel* detectors_{}; // its own panel (detectors_panel.hpp)
    SignalStatusPanel* signalStatus_{}; // its own panel (signal_status_panel.hpp)
    CountersPanel* counters_{}; // its own panel (counters_panel.hpp, D521)
    // M5.4b, src/shell/editor_sections.cpp: the Travel-time sections tab and the tool's commit.
    SectionsPanel* sections_{}; // its own panel (sections_panel.hpp, D521)
    // B-6 (D223), src/shell/editor_speed_decisions.cpp: the Speed decisions tab and its dialog.
    SpeedDecisionsPanel* speedDecisions_{}; // its own panel (speed_decisions_panel.hpp, D521)
    // B-6 §7 (D225): the reduced-speed areas tab, same pattern.
    SpeedAreasPanel* speedAreas_{}; // its own panel (speed_areas_panel.hpp, D521)
    // M8.6a (D161): the Zones tab -- zones, the selected zone's connectors, and their dialogs.
    ZonesPanel* zones_{}; // its own panel (zones_panel.hpp, D521)
    // S0.1 (NODES §6): the Nodes tab, its own panel (nodes_panel.hpp, D523); built in editor_proposals.cpp.
    NodesPanel* nodes_{};
    void buildNodes(); void showNodes();
    void editCoarse(const std::string& id); // S3.6b (D311): editor_coarse.cpp
    // S4.4 (D317): Node proposals from the Macro and Meso results, editor_proposals.cpp.
    QTableWidget* nodeProposalTable_{}; QLabel* nodeProposalNote_{}; std::array<std::uint64_t, 3> nodeProposalKey_{UINT64_MAX, UINT64_MAX, UINT64_MAX};
    void buildNodeProposals(QVBoxLayout*); void refreshNodeProposals(); void translateNodeProposals();
    // S3.3b (STREET_SEGMENTS §16, D307): the StreetSegments and Cross-sections tabs and the StreetSegment tool's commit.
    StreetSegmentsPanel* streetSegments_{}; CrossSectionsPanel* crossSections_{}; // both tabs are panels (D521)
    std::vector<CrossSection> crossSectionRows() const; // D433: Default template (Properties' lane count and width)
    CrossSection defaultCrossSection() const; QString defaultTemplateLabel() const;
    void findCrossingsDialog(); // S3.5 (D309)
    void seamChecksDialog(); // S3.7 (D312): editor_seams.cpp
    double seamSpeedJump_{20}; // km/h, a display choice kept for the session (STREET_SEGMENTS §7)
    std::string selectedStreetSegment() const;
    // M8.6b (D162): the OD matrices tab, the lot dialog and the catalog's compositions for both.
    OdPanel* od_{}; // its own panel (od_panel.hpp, D521)
    void editLot(const std::string& zoneId);
    std::vector<std::pair<std::string, QString>> compositionChoices() const;
    // S1.1 (STUDY_PERIODS §8): the Study periods tab and the choices the OD dialog offers.
    StudyPeriodsPanel* periods_{}; // its own panel (study_periods_panel.hpp, D521)
    std::vector<std::pair<std::string, QString>> periodChoices() const;
    ObjectTabContext objectTabContext(); // D521: what an object tab's panel needs from this window
    ConnectorPanel* connectorPanel_{}; // D688
    LinkPanel* linkPanel_{}; // D689
    BackgroundPanel* backgroundPanel_{}; // D691
    SelectionSummary* summary_{}; // D692
    AppearancePanel* appearance_{}; // D693
    RoadBehaviourPanel* roadBehaviour_{}; // D695
    PropertiesHooks propertiesHooks(); // D689: the Properties pages' rows, labels, checks, selection
    ObjectSelection objectSelection_; // D522: the selection hub the panels listen to
    // S1.2 (STUDY_PERIODS §8, D269): the Modes tab -- installed modes read-only, owned ones edited.
    ModesPanel* modes_{}; // its own panel (modes_panel.hpp, D521)
    std::vector<std::pair<std::string, QString>> modeChoices() const;
    // S2.4 (MACRO_NETWORK §9, D277), editor_link_types.cpp: the Link types tab and the Link's type field.
    LinkTypesPanel* linkTypes_{}; // the tab is its own panel (D521); the Link's type field is LinkPanel's (D690)
    // S2.4: Run Macro on its own worker, in stages (§19 a); the result stays after an edit, marked stale.
    std::unique_ptr<MacroPanel> macro_; // its functions are its own (macro_panel.hpp, D524)
public:
    bool macroRunning() const; const MacroRun* macroResult() const; bool macroStale() const;
    bool macroTabShown() const; // Export and Copy then write the Macro CSV
    bool mesoRunning() const; const MesoRun* mesoResult() const; bool mesoStale() const;
    bool mesoTabShown() const; // Export and Copy then write the Meso CSV
private:
    // M11.4: Run Meso on its own worker over the whole run; stale after an edit (D300).
    std::unique_ptr<MesoPanel> meso_; // its functions are its own (meso_panel.hpp, D524)
    // S5.5a (STUDY_AREA §8-§9, D331), editor_side_files.cpp: the Macro and Meso side files.
    void loadSideFiles(); void writeMacroSide(); void writeMesoSide(const std::vector<std::string>& watched);
    StudyAreaSources studyAreaSources() const; const std::string& projectSha() const;
    // S5.5b (STUDY_AREA §11, D332): each result's export marking and study-area flows are kept with
    // the result, by SingleRun (D716) and SeedBatches (D717); resultsCsv() writes them.
public:
    bool macroSideStale() const; bool mesoSideStale() const; // a side file whose projectSha256 is not the document's
private:
    QTableWidget* lotTable_{}; QLabel* lotNote_{}; // Results -> Parking lots
    QTableWidget* nodeResultTable_{}; QLabel* nodeResultNote_{}; void refreshResultNodes(); // S0.6 (NODES §4): Results -> Nodes
    void refreshComparedNodes(const QString& marker); // S0.8b (NODES §4): a comparison's Node rows
    QTableWidget* signalPhaseTable_{}; QLabel* signalPhaseNote_{}; void refreshSignalPhases(); // M4.1 A4: Results -> Signal phases
    void refreshLots();
    QLineEdit* runSeed_{};
    QComboBox* runSpeed_{};
    QLabel* runInfo_{};
public:
    const SimState& runState() const;
    RunSummary runSummary() const;
    std::optional<MovementReport> runReport() const;
    // The finished run's report as the CLI's CSV, replaced atomically; throws before the end.
    // With a finished batch, the batch's CSV instead (`--seeds --csv`); with a finished
    // comparison, the comparison's (`--compare --csv`).
    void exportResults(const QString& file) const;
    // The same text as tab-separated values on the clipboard (M5.6); throws when Export would.
    void copyResults() const;
    void copyReport() const; // M5.1 R2 (NODE_REPORT §6): the batch's table per Node, formatted and as text
    std::string singleRunCsv() const;
    std::string resultsCsv() const; // what Export writes; throws EDIT_CSV_UNFINISHED without a finished run, batch or comparison
    // D714: the Results tab on show when it exports its own CSV, else null (the window exports).
    const ResultsCsvSource* resultsCsvSource() const;
    bool batchRunning() const;
    const std::optional<BatchResult>& batchResult() const { return batches_->batch(); }
    // The open project (base) against `file` (alternative) over the Seeds field. Refuses, before
    // any run and leaving the results on show, a bad list, an alternative that cannot be read or
    // compiled, and evaluation periods that differ; *Compare with...* is a file dialog and this.
    void compareWithFile(const QString& file);
    const std::optional<ComparisonResult>& comparisonResult() const { return batches_->comparison(); }
private:
    QString file_;
    std::map<QString,QJsonObject> locales_;
    std::map<std::string,QAction*> actions_;
    std::map<std::string,QWidget*> texts_;
    std::vector<std::function<void()>> validationRefresh_;
    EditorCanvas* canvas_{};
    QComboBox *language_{}, *tool_{};
    class PlacedObjectPanel* placed_{}; // D863: a signal head's or detector's Properties (placed_object_panel.hpp)
    // Page identity is registered once at construction; tab order is presentation only.
    std::map<std::string,QWidget*> resultPages_;
    // D709: one dock per task group (object_docks.hpp); a page is registered there by its key.
    std::unique_ptr<ObjectDocks> objectDocks_;
    QWidget* objectPage(const std::string& key) const;
    void translateObjectPages();
    // Brings the page forward in its group's dock and opens that dock (leaving focus mode); no
    // other panel moves or resizes (D709).
    void showObjectPage(QWidget* page);
    QTableWidget *problemTable_{};
    NetworkTables* networkTables_{}; // Links, Connectors, Signal heads and their canvas sync (network_tables.hpp, D701)
    // Diagnostics of the current revision, plus the issues of the most recent rejected edit.
    // Both are derived views; the document stays the single source of truth.
    std::vector<Diagnostic> diagnostics_, rejected_;
    std::uint64_t diagnosticRevision_{};
    QDoubleSpinBox *grid_{};
    class MessageLabel* error_{}; QLabel *coordinates_{}; QWidget* canvasHost_{}; // D429; D431: the canvas dock's body
    QString text(const std::string& key) const;
    void buildInspector();
    void showProperties(); // D863: the sections of what is selected, or of the tool in hand
    void buildSignalStatus();
    void placeSignalStatus(); // D863: opens or closes the status panel as the run and the layout have it
    void buildWorkspace();
    void resetWorkspace();
    void openTablesUsable();
    int tablesHeight_{}; // the bottom area's when it was last closed; 0: never, or reset
    void setWorkspacePreset(int preset);
    void layoutToolbars();
    void focusCanvas(bool enabled);
    QByteArray workspaceBeforeFocus_;
    bool changingWorkspace_{}, signalStatusOn_{}, statusClosed_{}, statusOpened_{}; // by hand; opened: also in Results and focus, until the layout changes
    void buildObjectTables();
    void buildDiagnostics();
    void refreshDiagnostics();
    void recheck(); // S4.2 (D313): the chosen level's readiness
    void fillDefaultsDialog(); // S4.3 (D316): editor_fill.cpp
    QComboBox *readinessLevel_{}, *readinessPeriod_{};
    std::vector<ReadinessRow> readiness_; bool readinessChecked_{};
    void retranslateTables();
    void jumpTo(int row);
    void deleteSelected();
    bool confirmed(const std::string& title, const QString& question); // D851: asked before a delete that takes others with it
    void refresh(bool modelChanged = true);
    void translate();
    // The one post-edit path: History, then the run/error/refresh follow-up. Throws on refusal;
    // execute() shows the error instead, automation returns it.
    bool commitChange(const std::string& name, const std::function<void(ProjectDocument&)>& action, bool generatedCommand = false);
    bool executeMove(const std::string& name, const std::function<void(ProjectDocument&)>& action);
    bool execute(const std::string& name, const std::function<void(ProjectDocument&)>& action, bool generatedCommand = false);
    std::shared_ptr<SignalHeadEditor> heads_; // the Signal head dialog (signal_head_editor.hpp, D700); shared: its deleter is set where it is made
    void showError(const std::exception& error);
    bool confirmDiscard();
    bool saveDialog(bool as = false);
    void measure(Point a, Point b, bool calibrate);
    QAction* action(const std::string& key, const QKeySequence& shortcut, const std::function<void()>& run);
    void label(QFormLayout* form, const std::string& key, QWidget* field);
};
}
