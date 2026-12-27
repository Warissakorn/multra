# Documentation map

What to open for a task, and what each folder holds. Who owns which fact is in
[AGENTS § Documentation authority](../AGENTS.md#documentation-authority).

## Read by task

Open the row for your change: the **bold contract first**, then only what its case needs. Each group in the
[contract index](reference/README.md) says in one line when to open each of its files. Then read the README of the module you
touch; it maps every header to its contract.

| Task | Contracts | Code |
|---|---|---|
| Engine: the tick, car-following, speed | **[SIMULATION](reference/SIMULATION.md)**; [Engine](reference/README.md#engine-and-car-following); [M3_ACCEPTANCE](plans/M3_ACCEPTANCE.md) for rows | `src/core/` |
| Stopping at lines and behind vehicles; safety clamps | **[LINE_STOP](reference/LINE_STOP.md)**; [Lines and clamps](reference/README.md#stopping-at-lines-and-the-remaining-clamps); [what is left](evidence/coarse-dt-clamps.md) | `src/core/simulation.cpp`, `following.*` |
| Lane changes, overtaking, lateral position, motorcycles | **[M3_8_CONTRACT](reference/M3_8_CONTRACT.md)**; [Lane changes](reference/README.md#lane-changes-overtaking-and-lateral-position) | `src/core/lanes.*`, `src/model/network/lane_family.cpp` |
| Conflict areas, priority rules, Stop and Yield | **[M3_CONTRACT](reference/M3_CONTRACT.md)**; [Right-of-way](reference/README.md#right-of-way) | `src/core/conflicts.*`, `src/model/network/right_of_way.*` |
| Behaviour library, assignment, Behaviour Lab | **[DRIVING_BEHAVIOUR](reference/DRIVING_BEHAVIOUR.md)**; [BEHAVIOUR_PARAMETERS](reference/BEHAVIOUR_PARAMETERS.md); [BEHAVIOUR_LAB](reference/BEHAVIOUR_LAB.md); [rows](plans/DRIVING_BEHAVIOUR.md) | `src/project/behaviour_library.*`, `src/lab/`, `src/shell/behaviour_*` |
| Signals, detectors, actuated control | **[SIGNAL_ACTUATION](reference/SIGNAL_ACTUATION.md)**; [Signals](reference/README.md#signals); [BOOKS](reference/BOOKS.md) §3.2 | `src/core/signal_actuation*`, `src/model/demand/signal_control.*`, `src/model/network/detectors.*`, `src/project/actuation_codec.*` |
| Link and Connector geometry | **[CONNECTOR_FOUR_POINT_MOUTH](reference/CONNECTOR_FOUR_POINT_MOUTH.md)**; [NETWORK_EDITOR_CONNECTORS](reference/NETWORK_EDITOR_CONNECTORS.md); [CONNECTOR_PARITY_AUDIT](audits/CONNECTOR_PARITY_AUDIT.md) | `src/model/network/`, `src/editor/`, `src/commands/` |
| Editor: tools, gestures, dialogs, Undo | **[NETWORK_EDITOR](reference/NETWORK_EDITOR.md)**; [EDITOR_WORKFLOW](reference/EDITOR_WORKFLOW.md); [UI_GEOMETRY](reference/UI_GEOMETRY.md) for a dialog; [VISSIM_PARITY](audits/VISSIM_PARITY.md) for a gesture | `src/editor/`, `src/shell/`, `src/commands/` |
| Drawing vehicles; the map background | **[VEHICLE_POSE](reference/VEHICLE_POSE.md)**; **[MAP_BACKGROUND](reference/MAP_BACKGROUND.md)** | `src/editor/run_vehicle_item.*`, `vehicle_pose.*`; `src/geo/`, `src/editor/map_*` |
| Desktop automation by JSON commands | **[DESKTOP_AUTOMATION](reference/DESKTOP_AUTOMATION.md)** | `src/shell/automation_server.*`, `editor_automation.cpp`, `tools/desktop_control.cpp` |
| Nodes, Street segments, junction templates, UTDF | **[NODES](reference/NODES.md)**; [Junctions](reference/README.md#nodes-street-segments-and-junction-templates) | `src/model/network/node_membership.*`, `src/commands/`, `src/project/utdf_export.*` |
| HCM 7 Node analysis | **[NODE_ANALYSIS](reference/NODE_ANALYSIS.md)**; [its slices](reference/README.md#node-analysis-hcm-7); [BOOKS](reference/BOOKS.md) §2 | `src/analysis/`, `src/model/demand/node_analysis_compile.*`, `src/project/node_analysis_*` |
| Demand, routes, zones, OD, parking | **[DEMAND_CATALOGS](reference/DEMAND_CATALOGS.md)**; [Demand](reference/README.md#demand-routing-and-parking); [plan](plans/DEMAND_IMPROVEMENT.md) | `src/model/demand/`, `src/model/network/routing.cpp`, `src/project/od_demand.*`, `src/core/parking.*` |
| Macro: assignment and the four steps | **[MACRO_NETWORK](reference/MACRO_NETWORK.md)**; [Levels](reference/README.md#levels-macro-meso-and-the-study-area); [BOOKS](reference/BOOKS.md) §3.3 | `src/macro/`, `src/project/macro_run.*`, `trip_*`, `mode_choice_*`, `procedure_*`, `tools/four_step_cli.*` |
| Meso loading and assignment | **[MESO_NETWORK](reference/MESO_NETWORK.md)**; [MESO_ASSIGNMENT](reference/MESO_ASSIGNMENT.md) | `src/meso/`, `src/model/demand/meso_compile.*`, `src/project/meso_*` |
| Study area and the cross-level report | **[STUDY_AREA](reference/STUDY_AREA.md)**; [SUBAREA_CONSISTENCY](reference/SUBAREA_CONSISTENCY.md) | `src/project/side_files.*`, `export_marking.*`, `macro_run.*`, `meso_run.*` |
| Results, batches, LOS, reports | **[BATCH](reference/BATCH.md)**; [Results](reference/README.md#results-and-measurement); [M5_PLAN](plans/M5_PLAN.md) | `src/eval/`, `src/runner/`, `src/project/*_output.*` |
| Validation (M6) | **[M6 in ROADMAP](ROADMAP.md)**; [M6 runs](reference/README.md#validation-runs-m6) | `tools/m6_*` |
| Loading, saving, a schema step | **[PROJECT_SCHEMA](reference/PROJECT_SCHEMA.md)**; NETWORK_EDITOR's save and recovery; the feature's own contract | `src/project/`, `tests/project_tests.cpp` |
| Speed, memory, a large network | **[ENGINEERING_NOTES](reference/ENGINEERING_NOTES.md)**; [NETWORK_CAPACITY](reference/NETWORK_CAPACITY.md); D28, D31 | `tools/*_benchmark.cpp` |
| Build, packages, platforms | **[BUILDING](BUILDING.md)**; [tools](../tools/README.md); [MIGRATION](reference/MIGRATION.md) for the frozen baselines | `CMakePresets.json`, `cmake/`, `.github/workflows/` |
| A check or a question for the owner | **[OWNER_SITTING](plans/OWNER_SITTING.md)**; the skill in `.claude/skills/owner-check-triage` | — |
| A shipped example project | **[data/projects](../data/projects/README.md)** | `tools/*_fixture.cpp`, `tools/urban_corridor.cpp` |

## Files here

| File | What it is |
|---|---|
| [NEXT](NEXT.md) | The one live to-do; read every session |
| [ROADMAP](ROADMAP.md) | Milestones M0–M14: scope, state and gates |
| [PROBLEM](PROBLEM.md) | Who this is for and what is in scope; every feature traces to a line here |
| [PRINCIPLES](PRINCIPLES.md) | The rules that are not relitigated, with their reasons |
| [ARCHITECTURE](ARCHITECTURE.md) | Modules, what each may include, and the interfaces between them |
| [PROGRESS](PROGRESS.md) | What recent sessions did, newest first |
| [BUILDING](BUILDING.md) | Linux and Windows toolchains ([preset example](CMakeUserPresets.windows.example.json)) |
| [USER_GUIDE](USER_GUIDE.md) | For a user: a first study on the shipped four-leg, start to table |

## Folders

| Folder | What it holds | Is it current? |
|---|---|---|
| [reference/](reference/README.md) | Contracts: behaviour, numbers, file formats | Yes: kept true to the code |
| [plans/](plans/README.md) | Owner sheets, the pipeline, milestone plans | The owner sheets and the pipeline; the rest by its date |
| [decisions/](decisions/README.md) | Why, by D-number | Each row by its date; a later row wins |
| [evidence/](evidence/README.md) | Measurements behind decisions; read the note, not the raw data | By date |
| [audits/](audits/README.md) | Dated reviews | By date |
| [specs/](specs/README.md) | The owner's Thai target specifications, bytes kept | Targets, not what is built |
| [archive/](archive/README.md) | Old logs, plans and answered sheets, whole | No |
| [images/](images/) | Screenshots the docs use | — |

## Keeping this tidy

`multra-check-docs .` (in `check`) checks links, anchors, index coverage, module maps, cited decisions and schemas, and the sizes of
NEXT and PROGRESS; `multra-check-file-sizes .` the size of code files (500 lines) and docs (800). What they cannot check:

- State a fact in its one home and link to it from everywhere else; status only in NEXT and ROADMAP.
- An index line says **when to open** the file, not what the file says.
- A contract opens with what is implemented. A plan that is done says so in its first lines, and moves to `archive/` when nothing
  links to it as a rule.
- Archive whole blocks: fix relative links, and list the file in [archive/README](archive/README.md).
- Decision ids, milestone ids, gates, the owner's words and the specification bytes stay as they are.
