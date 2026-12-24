# src/shell

The Qt Widgets desktop application. The network editor window is the only editing window; the
Behaviour Lab is a separate tool window. The shell owns the document, History, the Run view, files
and recovery, dialogs, the Results tabs and the optional local automation server. Text comes from
`data/locales/` (English and Thai). Contracts: [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md),
[EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md),
[DESKTOP_AUTOMATION](../../docs/reference/DESKTOP_AUTOMATION.md).

## Dependencies

Everything below it: `src/editor/`, `src/commands/`, `src/project/`, `src/model/`, `src/core/`,
`src/eval/`, `src/runner/`, `src/lab/`, `src/geo/`. It shares the `multra_shell` target with
`src/editor/` ([its dependencies](../editor/README.md#dependencies)); no other `src/` module includes the
shell. Every file the shell writes is
replaced atomically (`QSaveFile`).

## Files

`editor_window.*` declares `EditorWindow`; its members are split by concern:

| Area | Sources |
|---|---|
| Window, workspace, tables, inspector | `editor_window.cpp`, `editor_workspace.cpp`, `editor_tables.cpp`, `network_tables.*` (Links, Connectors, Signal heads, D701), `editor_inspector.cpp`, `editor_palette.cpp` (command palette), `editor_commands.cpp`, `editor_history.cpp`, `editor_modes.cpp` (the window's mode choices; the tab is `modes_panel.*`) |
| Files and recovery | `editor_files.cpp`, `editor_recovery.cpp` (state: `RecoverySession` in `editor_recovery_state.hpp`, D518), `editor_side_files.cpp`, `editor_storage.cpp` |
| Drawing | `editor_creation.cpp`, `connector_panel.*` (the Connector Properties page, D688), `link_panel.*` (the Link Properties page, D689), `background_panel.*` (the Background image page, D691), `placed_object_panel.*` (a signal head or detector, D863), `selection_summary.*` (No., Name and the summary line, D692), `appearance_panel.*` (Network and appearance, D693), `road_behaviour_panel.*` (the road behaviour type, D695), `properties_page.*` (their shared hooks and form, D689), `properties_section.*` (a folding heading, D863), `editor_rotation.cpp`, `cross_sections_panel.*` (D521), `editor_appearance.cpp`, `editor_diagnostics.cpp` |
| Control | `editor_conflicts.cpp` (the Conflict areas tab's hooks and canvas gestures; the tab is `conflicts_panel.*`), `editor_control.cpp` (Run settings), `signal_head_editor.*` (the Signal head dialog and its labels, D700), `detectors_panel.*`, `actuated_form.*` and `signal_status_panel.*` (D855), `controllers_panel.*` and `controllers_panel_dialog.cpp` (Signal controllers tab and its dialogs, D699) |
| Demand | `routes_panel.*` (Routes tab, D696), `inputs_panel.*` and `inputs_panel_dialog.cpp` (Inputs tab and the vehicle input dialog, D697), `decisions_panel.*` and `decisions_panel_dialog.cpp` (Routing decisions tab and its dialog, D698), `editor_demand.cpp`, `editor_demand_preview.cpp`, `editor_routing.cpp`, `editor_catalog.cpp`, `editor_periods.cpp` (the window's period choices; the tab is `study_periods_panel.*`),  `editor_behaviour.cpp`, `zones_panel.*` (Zones tab, D521), `editor_od.cpp` (compositions and the lot dialog; the OD tab is `od_panel.*`) |
| Street segments and Nodes | `editor_street_segments.cpp` (template rows and the Default template; the tab is `street_segments_panel.*`), `editor_crossings.cpp`, `editor_coarse.cpp`, `editor_seams.cpp`, `editor_fill.cpp`, `editor_proposals.cpp` (Node proposals, and the Nodes panel's hooks) |
| Evaluation objects | `counters_panel.*`, `sections_panel.*` (D521) |
| Runs and Results | `editor_run.cpp` (Run/Pause/Step/Reset, seed, speed; its state is `RunSession` in `editor_run_state.hpp`, D517, and the run itself `SingleRun` in `single_run.hpp`, D716), `editor_batch.cpp` (N seeds on one worker thread; its widgets are `BatchSession` in `editor_batch_state.hpp`, D514, and the jobs `SeedBatches` in `seed_batches.hpp`, D717), `editor_compare.cpp` (the open project against a chosen file), `macro_panel.cpp`, `meso_panel.cpp`, `editor_results.cpp`, `editor_results_signals.cpp` (the actuated phases, D856), `editor_results_nodes.cpp` |
| Map, lab, automation | `editor_map.cpp`, `editor_lab.cpp`, `editor_automation.cpp`, `editor_automation_lifecycle.cpp` (state: `AutomationHost` in `editor_automation_state.hpp`, D519) |

The other headers:

| File | Holds | Contract |
|---|---|---|
| `editor_window.*` | `EditorWindow` (sources above) | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `about_dialog.*` | Help → About MULTRA: version and build, the GPL licence and the third-party notices, compiled in as Qt resources (D844) | [THIRD-PARTY-NOTICES](../../THIRD-PARTY-NOTICES.md) |
| `editor_batch_state.hpp` | `BatchSession`: the batch and comparison widgets, held by `EditorWindow` (D514; the worker and results moved to `SeedBatches`, D717) | [BATCH](../../docs/reference/BATCH.md) |
| `seed_batches.hpp` | `SeedBatches`, no Qt: the batch and comparison jobs on one worker thread, the generation that drops a cancelled or replaced job's posts, both results, their export markings and CSV (D717) | [BATCH](../../docs/reference/BATCH.md) |
| `editor_run_state.hpp` | `RunSession`: the window's side of the single run (identity, playback timer and clock, credit) and the `SingleRun` it holds, held by `EditorWindow` (D517, D716) |
| `single_run.hpp` | `SingleRun`, no Qt: one seed of the compiled document, observed every tick as `runSeed` observes it; step, advance to a target, summary, report, clamp and discharge rows, marked CSV (D716) | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `editor_recovery_state.hpp` | `RecoverySession`: the recovery folder and file, its lock, the autosave timer and last autosaved revision, held by `EditorWindow` (D518) | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `editor_automation_state.hpp` | `AutomationHost`: the automation server, endpoint, document session id and quit-handshake flags, held by `EditorWindow` (D519) | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `object_tab.hpp` | `ObjectTab`: one object tab's table and the History revision its rows were built at; thirteen `EditorWindow` tabs hold one each (D520) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `object_selection.hpp` | `ObjectSelection`: the selection hub the object panels listen to; today, a cleared canvas selection (D522) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `appearance_panel.hpp` | `AppearancePanel` and `AppearancePanelHooks`: the Network and appearance section (drivingSide, level, display type, Apply); its level and display type go to a newly drawn Link, D693 | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md#workspace-and-screen-space) |
| `background_panel.hpp` | `BackgroundPanel` and `BackgroundPanelHooks`: the Background image Properties page (import, placement, Apply, Remove), D691 | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md#background-image) |
| `connector_panel.hpp` | `ConnectorPanel`: the Connector Properties page over `ObjectTabContext`, `PropertiesHooks` and a gesture-hint function; attachments, counts and stations double as the creation form, D688 | [NETWORK_EDITOR_CONNECTORS](../../docs/reference/NETWORK_EDITOR_CONNECTORS.md#code-seams) |
| `link_panel.hpp` | `LinkPanel` and `LinkPanelHooks`: the Link Properties page; its lane count and default width double as the next drawn Link's lanes, D689 | [AUTHORING_EXTENSIONS](../../docs/reference/AUTHORING_EXTENSIONS.md#properties-page) |
| `properties_page.hpp` | `PropertiesHooks` (form row, translated label, validation, canvas select, selection summary) and the Properties pages' shared form, heading and button, D689 | [AUTHORING_EXTENSIONS](../../docs/reference/AUTHORING_EXTENSIONS.md#properties-page) |
| `road_behaviour_panel.hpp` | `RoadBehaviourPanel`: the road behaviour type over every selected Link and Connector, and the effective behaviours, D695 | [DRIVING_BEHAVIOUR](../../docs/reference/DRIVING_BEHAVIOUR.md#9-implemented-editor-m332c-d128) |
| `placed_object_panel.hpp` | `PlacedObjectPanel`: a selected signal head's or detector's place and signal, with a button to its dialog, D863 | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md#workspace-and-screen-space) |
| `properties_section.hpp` | `PropertiesSection`: a Properties heading, its value and the rows that fold under it, D863 | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md#workspace-and-screen-space) |
| `selection_summary.hpp` | `SelectionSummary`: the line saying what is selected, No. and Name; a changed name is one step, D692 | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md#workspace-and-screen-space) |
| `object_docks.hpp` | `ObjectDocks`: the six task-group docks of the object tables (Network, Control, Demand, Measurement, Results, Problems), each with its own page strip; a page is added and shown by its key, and showing a page raises its dock without resizing another panel (D709); `isShown` is the dock in front, which gates work done only for what is on show (D710); `dock(group)` and `bindOpenAction` (the Objects action) keep the window from knowing their order or wiring (D713); D764: one group open after Reset, others called up stacked (`callUp`), small tabs below the table, a group split into two sides (`showBeside`, `moveBack`, `joinBeside`) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `group_title.hpp` | `GroupTitle`: a group dock's title row -- name, "+" (call up another group), float and close; dragging it moves the dock or its tab group (D764) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `object_tab_context.hpp` | `ObjectTabContext`: what an object tab's panel needs from the window (document, revision, text, actions, History steps, refresh, show), D521; its test adapter is `tests/fake_object_tab_context.hpp` (D685) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `object_tab_panel.hpp` | `ObjectTabPanel`: the base of an object tab's panel (context, table and revision, its actions by key), D521; its rows' Edit, Delete and selection (D849), and showing them when stale (D850) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `object_columns.hpp` | `ObjectColumn<T>`/`ObjectTableSpec<T>`: an object type's column metadata, and the untyped model `ObjectTable` reads (D525) | [OBJECT_TABLE](../../docs/plans/OBJECT_TABLE.md) |
| `object_table.*` | `ObjectTable`: the metadata-driven object table (headers, rows, kept selection, formats); piloted on Study periods (D525) | [OBJECT_TABLE](../../docs/plans/OBJECT_TABLE.md) |
| `street_segments_panel.*` | `StreetSegmentsPanel`: the Street segments object tab, its template combo and dialog, and the Street segment tool's preview and commit (D521) | [STREET_SEGMENTS](../../docs/reference/STREET_SEGMENTS.md) |
| `nodes_panel.*` | `NodesPanel`: the Nodes object tab, its rename dialog, actions and the Node tool's commit; window parts reached through `NodesHooks` (D523) | [NODES](../../docs/reference/NODES.md) |
| `conflicts_panel.*` | `ConflictsPanel`: the Conflict areas object tab, its dialogs (priority-rule rows and dialog in `conflicts_panel_rules.cpp`, D617), priority actions and the automatic areas; window parts reached through `ConflictsHooks` (D523) | [M3_PLAN](../../docs/plans/M3_PLAN.md) |
| `gap_reduction_fields.hpp` | The checkbox and three numbers of a place's gap reduction in the area and rule dialogs (D618) | [YIELD_IMPATIENCE](../../docs/reference/YIELD_IMPATIENCE.md) §3 |
| `cross_sections_panel.*` | `CrossSectionsPanel`: the Cross-sections object tab and its dialog (D521) | [STREET_SEGMENTS](../../docs/reference/STREET_SEGMENTS.md) |
| `zones_panel.*` | `ZonesPanel`: the Zones object tab, its connectors, dialogs and the Zone tool's commit (D521) | [ZONES_AND_PARKING](../../docs/reference/ZONES_AND_PARKING.md) |
| `link_types_panel.*` | `LinkTypesPanel`: the Link types object tab and its dialog; `linkTypeRowsOf` for the Link's type field (D521) | [MACRO_NETWORK](../../docs/reference/MACRO_NETWORK.md) |
| `routes_panel.*` | `RoutesPanel`: the Routes object tab, its route dialog and what a row tells the window (D696) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `inputs_panel.*` | `InputsPanel`: the Inputs object tab, its rows with the per-lane split, and what a row tells the window; the vehicle input dialog is `inputs_panel_dialog.cpp` (D697) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `decisions_panel.*` | `DecisionsPanel`: the Routing decisions object tab and its rows; the decision dialog is `decisions_panel_dialog.cpp` (D698) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `controllers_panel.*` | `ControllersPanel`: the Signal controllers object tab, its rows and the legacy program dialog; the controller dialog, also the head dialog's "new controller", is `controllers_panel_dialog.cpp` (D699) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `signal_head_editor.*` | `SignalHeadEditor`: the Signal head dialog and the group the last head took; `signalLabel` and `headLabel`, what a head shows in words (D700); a second phase and its giving way (D869) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `detectors_panel.*` | `DetectorsPanel`: the Detectors object tab and its dialog, with the phases to tick (D855) | [SIGNAL_ACTUATION §11](../../docs/reference/SIGNAL_ACTUATION.md) |
| `actuated_form.*` | `ActuatedForm`: the actuated half of the controller dialog (D855) | [SIGNAL_ACTUATION §11](../../docs/reference/SIGNAL_ACTUATION.md) |
| `phase_range_view.*` | `PhaseRangeView`: each phase's possible green, drawn to time (D855) | [SIGNAL_ACTUATION §11](../../docs/reference/SIGNAL_ACTUATION.md) |
| `ring_views.*` | `RingPlanView`, a two-ring plan drawn to time with its barrier; `RingPhaseGrid`, its phases during a run (D860) | [SIGNAL_RINGS §4.2](../../docs/reference/SIGNAL_RINGS.md) |
| `signal_status_panel.*` | `SignalStatusPanel`: phase, timers, calls and occupancy above Properties during a run (D855) | [SIGNAL_ACTUATION §11](../../docs/reference/SIGNAL_ACTUATION.md) |
| `clock_spans.*` | Times of day as one line of text, for the second maximum green (D870) | [SIGNAL_ACTUATION §14](../../docs/reference/SIGNAL_ACTUATION.md) |
| `lane_slots.*` | The lane or Connector-path list the head and detector dialogs share (D855) | [SIGNAL_ACTUATION §11](../../docs/reference/SIGNAL_ACTUATION.md) |
| `network_tables.*` | `NetworkTables`: the Links, Connectors and Signal heads tables and the canvas selection sync they share (D701) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `counters_panel.*` | `CountersPanel`: the Queue counters object tab, its dialog and the counter tool's commit (D521) | [M3_CONTRACT](../../docs/reference/M3_CONTRACT.md) |
| `sections_panel.*` | `SectionsPanel`: the Travel-time sections object tab, its dialog and the section tool's commit (D521) | [TRAVEL_TIME_SECTIONS](../../docs/reference/TRAVEL_TIME_SECTIONS.md) |
| `speed_decisions_panel.*` | `SpeedDecisionsPanel`: the Speed decisions object tab and its dialog (D521) | [SPEED_DECISIONS](../../docs/reference/SPEED_DECISIONS.md) |
| `speed_areas_panel.*` | `SpeedAreasPanel`: the Reduced-speed areas object tab and its dialog (D521) | [SPEED_DECISIONS](../../docs/reference/SPEED_DECISIONS.md) |
| `od_panel.*` | `OdPanel`: the OD matrices object tab and its dialog (D521) | [ZONES_AND_PARKING](../../docs/reference/ZONES_AND_PARKING.md) |
| `modes_panel.*` | `ModesPanel`: the Modes object tab and its dialog; `modeChoicesOf` for the OD dialog (D521) | [STUDY_PERIODS](../../docs/reference/STUDY_PERIODS.md) |
| `study_periods_panel.*` | `StudyPeriodsPanel`: the Study periods object tab and its dialog; `studyPeriodChoices` for the OD and gate-flow dialogs (D521) | [STUDY_PERIODS](../../docs/reference/STUDY_PERIODS.md) |
| `editor_style.*` | Toolbar icons from the editor's glyphs (`../editor/editor_glyph.*`); the editor QSS, palette roles only | [UI_REDESIGN_AUDIT](../../docs/audits/UI_REDESIGN_AUDIT.md) |
| `example_menu.*` | File → *Open example*: `loadExampleProjects` reads `data/examples.json`, `fillExampleMenu` lists it in the current language (D498) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `recent_files.*` | File → *Open recent*: the person's last eight projects in `recent-files.json` beside their other local data; `rememberRecentFile` on open and save, `fillRecentMenu` lists them (D504) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `results_levels.*` | The Results level picker: one level's tabs at a time, tabs without data left out, jumps pick their level (D497) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `results_csv_source.hpp` | `ResultsCsvSource`: a Results tab that exports its own CSV (`csv()`, `protectedExportCode()`); Export and Copy ask the tab on show, so a new one needs no `EditorWindow` edit (D714) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `editor_interaction.*` | Application-wide input behaviour installed once, covering modal dialogs | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `cell_fields.*` | `CellFields`: everything a widget on a table cell does, in one place (D779) -- a field is edited as Excel edits a cell (click selects; double click, F2 or typing edits; Alt+Down or F4 opens a list; Enter keeps, Esc restores; D770, D771, D778), another widget makes its cell current (D681), a field widens its column (D683), and the style sheet's cell-field rules | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `message_label.*` | The one-row, closable message line under the canvas | [D429](../../docs/decisions/RECORD-D400-D599.md#d429) |
| `editor_storage.*` | Atomic replacement and exact Save bytes shared with analysis snapshots; refuses an export over the active project or recovery file | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `legacy_storage.*` | The one-time move of per-user folders from the earlier application name | [D286](../../docs/decisions/RECORD-D200-D399.md#d286) |
| `form_values.*` | Precision-preserving staged values, language-switch drafts and validation before modal acceptance | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `table_layout.*` | Bounded initial columns, stable user widths and active-tab minima | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `table_grid.*` | The spreadsheet half of the table recipe: cell selection, numbered rows, Ctrl+C as Excel text, selected rows of a cell selection (D490); a cell editor on its whole cell (D676) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `table_paste.*` | Ctrl+V into a table whose cells are edited, from Excel or a table here: checked whole, then written; rows past the end by the table's Add button (D852) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `row_table.*` | What every table's selection acts on (D849): the read-only row table, showing its rows (D850), the selected rows and ids, open by double click or Enter, the Delete key, a dialog's Remove and the buttons that follow the rows | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `confirm.*` | The question before a delete that takes other objects with it; Cancel is the default (D851) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `field_memory.*` | A value behind a tick box kept while unticked, until another project opens (D676, D679); never written | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `folded_note.*` | A Results note folded to one elided line; the whole text is its tooltip, and a click, Space or Enter opens it (D490) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `workspace_layout.*` | Palette width transfer with explicit preset Properties size and deferred Qt bounds; `trackInFront`/`dockInFront`, whether a dock is on show rather than behind another tab (D712) | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `presentation.*` | Session UI density and translated menu, shared by editor and Lab | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `dialog_fit.*` | Keeps a tall dialog's buttons on screen | [EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md) |
| `junction_preview_dialog.*` | Affected Node/detail list and named refusals before explicit seam/corridor replacement | [JUNCTION_TEMPLATE_EDITOR](../../docs/reference/JUNCTION_TEMPLATE_EDITOR.md) |
| `junction_polygon_dialog.*` | Original/proposed junction polygon outlines, named refusals and explicit Fit + Fill confirmation | [JUNCTION_TEMPLATES §5](../../docs/reference/JUNCTION_TEMPLATES.md) |
| `node_analysis_dialog.*` | Staged turn/approach/settings inputs, missing/zero distinction, stored-codec validation and explicit stale-row clearing | [NODE_ANALYSIS_EDITOR](../../docs/reference/NODE_ANALYSIS_EDITOR.md) |
| `node_analysis_fill_dialog.*` | Explicit window/HV selection and sourced whole-set before/after preview, staged until the Analysis form confirms | [NODE_ANALYSIS_MODEL](../../docs/reference/NODE_ANALYSIS_MODEL.md) |
| `node_analysis_manual_dialog.*` | Explicit per-Node manual-count window preview/confirmation, shared comparison guards and no document mutation | [NODE_ANALYSIS_MODEL](../../docs/reference/NODE_ANALYSIS_MODEL.md) |
| `owned_list_dialog.*` | The shared owned-list dialog: a table, Import/Export JSON, Remove; files chosen by the caller (D474); an optional in-place edit of the selected row (D481) | [TRIP_DISTRIBUTION §6](../../docs/reference/TRIP_DISTRIBUTION.md) |
| `trip_distribution_panel.*` | Self-owned *Trip distribution* Results page: rate set, deterrence set, cost matrix and mode choices, Run on a worker with stages, pair table, stale marking, marked CSV (D474) | [TRIP_DISTRIBUTION §8](../../docs/reference/TRIP_DISTRIBUTION.md) |
| `mode_choice_nests_dialog.*` | *Nests…* from *Mode choice sets…*: a set's nests (purpose, id, φ, members) as an editable table, validated by the codec and refused in place (D481) | [NESTED_LOGIT §5](../../docs/reference/NESTED_LOGIT.md) |
| `mode_choice_panel.*` | Self-owned *Mode choice* Results page: rate set, deterrence set, cost matrix, skim mode and set choices, Run on a worker with stages, *Mode choice sets…*, *Period factors…*, *Write OD matrices*, the period/alternative/pair table, stale marking, marked CSV (D479) | [MODE_CHOICE §7](../../docs/reference/MODE_CHOICE.md) |
| `period_factors_dialog.*` | *Period factors…*: the project's per purpose and period P→A / A→P shares as an editable table, refused in place when not shares (D479) | [MODE_CHOICE §5](../../docs/reference/MODE_CHOICE.md) |
| `procedure_panel.*` | Self-owned *Procedure* Results page: a procedure choice, Run on a worker with Cancel, *Procedures…*, one row per step (status and summary), stale marking, marked CSV (D485) | [PROCEDURE_SEQUENCE §4](../../docs/reference/PROCEDURE_SEQUENCE.md) |
| `dynamic_assignment_panel.*` | Self-owned *Dynamic assignment* Results page at the Micro level: level, iteration cap, gap and seed; Run on a worker with Cancel; δ and cell tables; *Apply weights* as one History step while current; *Save route costs…*; marked CSV (D552) | [DYNAMIC_ASSIGNMENT §17](../../docs/reference/DYNAMIC_ASSIGNMENT.md) |
| `consistency_panel.*` | M12 R2 (D554): the *Consistency* Results page at the Cross-level level: seeds, Run/Cancel on a worker, the consistency report's table, CSV through Export | [SUBAREA_CONSISTENCY §13](../../docs/reference/SUBAREA_CONSISTENCY.md) |
| `procedures_dialog.*` | *Procedures…*: the procedures list and the selected one's steps (active, kind, input, options, cost matrix), refused in place (D485) | [PROCEDURE_SEQUENCE §9](../../docs/reference/PROCEDURE_SEQUENCE.md) |
| `trip_generation_panel.*` | Self-owned *Trip generation* Results page: rate-set choice, Run on a worker with stages, table, stale marking, marked CSV | [TRIP_GENERATION §8](../../docs/reference/TRIP_GENERATION.md) |
| `trip_rate_dialog.*` | *Trip-rate sets…*, *Deterrence sets…*, *Cost matrices…* (D474) and *Mode choice sets…* (D479): the project's own lists, as wrappers of `owned_list_dialog` | [TRIP_GENERATION §6.3](../../docs/reference/TRIP_GENERATION.md) |
| `node_analysis_panel.*` | Self-owned analytical Results page, snapshot provenance, CLI-identical exports and captured-batch Micro comparison | [NODE_ANALYSIS_EDITOR](../../docs/reference/NODE_ANALYSIS_EDITOR.md) |
| `junction_cross_section_dialog.*` | Staged cross-section id/override form; blank values inherit, Cancel mutates nothing | [JUNCTION_TEMPLATE_EDITOR](../../docs/reference/JUNCTION_TEMPLATE_EDITOR.md) |
| `junction_form_widgets.*` | Far-to-kerb lane rows, geometric labels and optional site-number fields | [JUNCTION_TEMPLATE_EDITOR](../../docs/reference/JUNCTION_TEMPLATE_EDITOR.md) |
| `junction_catalog_dialog.*` | Staged structural template/role editor and project catalog capture | [JUNCTION_TEMPLATE_EDITOR](../../docs/reference/JUNCTION_TEMPLATE_EDITOR.md) |
| `junction_recipe_dialog.*`, `junction_site_dialogs.cpp` | Node recipe, independent directions, per-leg overrides/pockets and NEMA timing drafts | [JUNCTION_TEMPLATE_EDITOR](../../docs/reference/JUNCTION_TEMPLATE_EDITOR.md) |
| `editor_batch_cells.*` | The cells the batch and comparison tables share | [BATCH](../../docs/reference/BATCH.md) |
| `macro_panel.*` | `MacroPanel`: the Macro run and its functions (build, start, discard, refresh): one worker over a copy of the document, stages and gap posted back; window parts through `MacroHooks` (D524) | [MACRO_NETWORK §19, §20](../../docs/reference/MACRO_NETWORK.md) |
| `meso_panel.*` | `MesoPanel`: the Meso run and its functions, as the Macro one; window parts through `MesoHooks` (D524) | [MESO_NETWORK §7, §20](../../docs/reference/MESO_NETWORK.md) |
| `macro_run_dialog.*` | Named Macro run definitions, committed as one Undo step | [MACRO_NETWORK](../../docs/reference/MACRO_NETWORK.md#named-macro-runs) |
| `run_identity.hpp` | Metadata of the GUI single run, apart from engine state | [DESKTOP_AUTOMATION](../../docs/reference/DESKTOP_AUTOMATION.md) |
| `signal_timing_view.*` | A controller's timing bars across one cycle, from the run's colour rule | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `behaviour_library_dialog.*` | The driving-behaviour library dialog, editing a staged copy | [DRIVING_BEHAVIOUR §9](../../docs/reference/DRIVING_BEHAVIOUR.md) |
| `behaviour_editor.*` | One behaviour's name, model and keys | [W74](../../docs/reference/W74.md), [DRIVING_BEHAVIOUR](../../docs/reference/DRIVING_BEHAVIOUR.md) |
| `behaviour_lab_window.*` | Simulation → Behaviour Lab: non-modal, its own `EditorCanvas` following one vehicle; Apply writes the tuned vehicle back through `execute` | [BEHAVIOUR_LAB §3](../../docs/reference/BEHAVIOUR_LAB.md) |
| `behaviour_lab_panel.*` | The lab's three-tab parameter panel over one `LabSettings` | [BEHAVIOUR_LAB §3](../../docs/reference/BEHAVIOUR_LAB.md) |
| `behaviour_lab_telemetry.*` | The followed vehicle's last 60 s as speed and gap strips | [BEHAVIOUR_LAB §3](../../docs/reference/BEHAVIOUR_LAB.md) |
| `demand_catalog_dialog.*` | Vehicle type and composition dialogs | [DEMAND_CATALOGS](../../docs/reference/DEMAND_CATALOGS.md) |
| `demand_period_editor.*` | Demand period rows, returned for the caller's History command | [DEMAND_TIME_TYPES](../../docs/reference/DEMAND_TIME_TYPES.md) |
| `demand_type_rules_dialog.*` | A routing decision's per-type matrices over its targets and periods | [DEMAND_TIME_TYPES](../../docs/reference/DEMAND_TIME_TYPES.md) |
| `od_lot_dialogs.*` | The OD matrix grid and parking-lot dialogs | [ZONES_AND_PARKING §9](../../docs/reference/ZONES_AND_PARKING.md) |
| `street_segment_zone_dialog.*` | Direct Street segment targets for Macro and Meso (Street segments without generated Links only) | [STREET_SEGMENTS_IMPLEMENTED §22](../../docs/reference/STREET_SEGMENTS_IMPLEMENTED.md#22-street-segment-only-macro-demand-d340), [MESO_STREET_SEGMENT_DEMAND](../../docs/reference/MESO_STREET_SEGMENT_DEMAND.md) |
| `gate_flow_dialog.*` | A study area's typed gate flows for one period and composition | [STUDY_AREA §5](../../docs/reference/STUDY_AREA.md) |
| `map_settings_dialog.*` | Map reference and appearance (staged) and navigation | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |
| `map_location_picker.*` | Searchable country and province shortcuts that fill the coordinate fields | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |
| `vehicle_color_dialog.*` | Per-type fixed or mixed body colours, saved as application-local preferences shared with the lab | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md#vehicle-colour-preferences-d334) |
| `utdf_export_dialog.*` | File → Export UTDF for Synchro/Vistro: report dialog (mode, NEMA opt-in) then file dialog; UTM from the map reference; atomic write. The writer is `src/project/utdf_export` | [UTDF_EXPORT](../../docs/reference/UTDF_EXPORT.md) |
| `object_export.*` | File → Export object table (CSV); the formatter is `src/project/object_csv` | [OBJECT_TABLE_CSV](../../docs/reference/OBJECT_TABLE_CSV.md) |
| `image_export.*` | File → Export network image (PNG); the canvas renders | [NETWORK_IMAGE](../../docs/reference/NETWORK_IMAGE.md) |
| `automation_server.*` | Optional local JSONL control, one object per line, dispatched on the GUI thread | [DESKTOP_AUTOMATION](../../docs/reference/DESKTOP_AUTOMATION.md) |
| `automation_endpoint.*` | The protocol bound and endpoint naming shared with the `multra-control` client | [DESKTOP_AUTOMATION](../../docs/reference/DESKTOP_AUTOMATION.md) |
| `automation_error.hpp` | `CommandError`: an automation error code with details | [DESKTOP_AUTOMATION](../../docs/reference/DESKTOP_AUTOMATION.md) |
| `automation_document.*` | Patches, observed structural discovery and dry validation through the codec and History; no claimed complete schema | [DESKTOP_AUTOMATION](../../docs/reference/DESKTOP_AUTOMATION.md) |
| `automation_geometry.*` | Previews the Connector command on a copy; enriches rejected attachment errors | [DESKTOP_AUTOMATION](../../docs/reference/DESKTOP_AUTOMATION.md) |

## Tests

The `tests/*_ui_tests.cpp` executables and the automation tests (`tests/automation_*_tests.cpp`,
`tests/editor_automation_tests.cpp`, `tests/desktop_automation_process_tests.cpp`), registered in
`src/shell/CMakeLists.txt`; Street segment/transition UI test targets are in `street_segment_tests.cmake`.
