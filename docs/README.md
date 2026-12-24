# Documentation map

Every file in `docs/`, grouped by what it is for. Engineering documentation is in English;
the supplied Thai specifications in `specs/` retain their documented owner edit. **Status lines live in
[`NEXT.md`](NEXT.md) and [`ROADMAP.md`](ROADMAP.md) only.** Other files describe a design, a
contract or a dated record. When one of them states a status, its own date applies.

## Read by task

Start at [AGENTS.md](../AGENTS.md), then NEXT and the relevant module README. The table
selects additional context; read related decisions and evidence only when needed.

| Task | Read before editing | Code entry points |
|---|---|---|
| Desktop automation or AI command control | [DESKTOP_AUTOMATION](reference/DESKTOP_AUTOMATION.md); NETWORK_EDITOR and EDITOR_WORKFLOW below | `src/shell/automation_server.*`, `editor_automation.cpp`, `tools/desktop_control.cpp` |
| Behavior library, class/road assignment or new following models | [DRIVING_BEHAVIOUR contract](reference/DRIVING_BEHAVIOUR.md); [W74 contract](reference/W74.md); [delivery rows](plans/DRIVING_BEHAVIOUR.md); SIMULATION and M3 contracts below | `src/core/`, `src/model/`, `src/project/` |
| Behaviour Lab, circuit routes or live retune | [BEHAVIOUR_LAB](reference/BEHAVIOUR_LAB.md); DRIVING_BEHAVIOUR and SIMULATION below | `src/lab/`, `src/core/retune.cpp`, `src/shell/behaviour_lab_*` |
| Engine, following, lane changes or safety | [SIMULATION](reference/SIMULATION.md); [M3_CONTRACT](reference/M3_CONTRACT.md); [M3_8_CONTRACT](reference/M3_8_CONTRACT.md); [LATERAL](reference/LATERAL.md) and [LANE_CHANGE_DURATION](reference/LANE_CHANGE_DURATION.md) for lateral position and lane-change duration; [MOTORCYCLES](reference/MOTORCYCLES.md) for filtering and lane sharing (its lab: [MOTORCYCLE_LAB](reference/MOTORCYCLE_LAB.md)); [SPEED_CONTROL](reference/SPEED_CONTROL.md) for curve speed; [SPEED_DECISIONS](reference/SPEED_DECISIONS.md) for speed limits; [OVERTAKING](reference/OVERTAKING.md) for keep-to-kerb and [OVERTAKING_INCENTIVE](reference/OVERTAKING_INCENTIVE.md) for the LC2013 incentive; [ROUTELESS_CHANGES](reference/ROUTELESS_CHANGES.md) for routeless vehicles' Connectors and changes; [COMMITMENT](reference/COMMITMENT.md) for give-way commitment; [MERGE_CLAMPS](reference/MERGE_CLAMPS.md) for the remaining merge and red-head clamps; [JOIN_ANTICIPATION](reference/JOIN_ANTICIPATION.md) for the off-by-default `joinAnticipation` switch and its measured options; [LINE_APPROACH](reference/LINE_APPROACH.md) for the `standingStopFloor` switch and the measured line-stop floors; [LINE_STOP](reference/LINE_STOP.md) for stopping at the line for every line and model; [MERGE_DECELERATION](reference/MERGE_DECELERATION.md) for mandatory lane-change braking; [BEHAVIOUR_PARAMETERS](reference/BEHAVIOUR_PARAMETERS.md) for what is settable; [M3_ACCEPTANCE](plans/M3_ACCEPTANCE.md) | `src/core/`, `src/model/network/`, `tests/` |
| Detectors or actuated signal control (M4.1) | [SIGNAL_ACTUATION](reference/SIGNAL_ACTUATION.md); [SIGNAL_RINGS](reference/SIGNAL_RINGS.md) for two rings; [PERMITTED_TURNS](reference/PERMITTED_TURNS.md) for turns that also wait for a gap; [AMBER](reference/AMBER.md); [JUNCTION_SIGNALS](reference/JUNCTION_SIGNALS.md) for NEMA phases; [BOOKS](reference/BOOKS.md) §3.2 | `src/core/signal_actuation*`, `src/model/demand/signal_control.*`, `src/model/network/detectors.*`, `src/project/actuation_codec.*`, `src/commands/detector_commands.*` |
| Link/Connector geometry | [CONNECTOR_FOUR_POINT_MOUTH](reference/CONNECTOR_FOUR_POINT_MOUTH.md); [NETWORK_EDITOR_CONNECTORS](reference/NETWORK_EDITOR_CONNECTORS.md); [CONNECTOR_PARITY_AUDIT](audits/CONNECTOR_PARITY_AUDIT.md) | `src/model/network/`, `src/editor/`, `src/commands/` |
| Demand, catalogs or routing | [DEMAND_IMPROVEMENT](plans/DEMAND_IMPROVEMENT.md); [DEMAND_CATALOGS](reference/DEMAND_CATALOGS.md); [DEMAND_TIME_TYPES](reference/DEMAND_TIME_TYPES.md); [POSITIONED_ROUTING](reference/POSITIONED_ROUTING.md); [SIMULATION](reference/SIMULATION.md) | `src/project/`, `src/model/demand/`, `src/model/network/routing.cpp` |
| OSM background, georeferencing or tiles | [MAP_BACKGROUND](reference/MAP_BACKGROUND.md); [OSM_BACKGROUND](plans/OSM_BACKGROUND.md); [OSM review](audits/OSM_REVIEW.md); NETWORK_EDITOR save/recovery | `src/geo/`, `src/editor/map_*`, `src/project/map_*`, `src/shell/editor_map.cpp` |
| Editor UI, gestures or Undo/Redo | [NETWORK_EDITOR](reference/NETWORK_EDITOR.md); [EDITOR_WORKFLOW](reference/EDITOR_WORKFLOW.md); [VISSIM_PARITY](audits/VISSIM_PARITY.md); [UI_REDESIGN_AUDIT](audits/UI_REDESIGN_AUDIT.md) | `src/editor/`, `src/shell/`, `src/commands/` |
| Vehicle display, colours and turning | [VEHICLE_POSE](reference/VEHICLE_POSE.md); [DEMAND_CATALOGS](reference/DEMAND_CATALOGS.md); [SIMULATION](reference/SIMULATION.md) | `src/editor/vehicle_shape.*`, `vehicle_color.hpp`, `run_vehicle_item.*`, `src/shell/vehicle_color_dialog.*`, `vehicle_pose.*`, `rear_axle_pose.*`, `lane_change_pose.*`, `data/vehicle-appearance/` |
| Zones, OD matrices or parking lots (M8) | [ZONES_AND_PARKING](reference/ZONES_AND_PARKING.md); [STREET_SEGMENTS_IMPLEMENTED §22](reference/STREET_SEGMENTS_IMPLEMENTED.md#22-street-segment-only-macro-demand-d340) for directed Street segment targets; [MULTI_LEVEL_MODELLING](plans/MULTI_LEVEL_MODELLING.md) as amended by [MULTI_LEVEL_WORKFLOW](plans/MULTI_LEVEL_WORKFLOW.md); POSITIONED_ROUTING and SIMULATION above | `src/project/`, `src/model/demand/`, `src/commands/street_segment_commands.*`, `src/shell/street_segment_zone_dialog.*`, `src/core/` (lot runtime) |
| Macro network or static assignment (S2) | [MACRO_NETWORK](reference/MACRO_NETWORK.md); [MACRO_NETWORK_IMPLEMENTED](reference/MACRO_NETWORK_IMPLEMENTED.md); [STUDY_PERIODS](reference/STUDY_PERIODS.md) for periods and PCU | `src/macro/`, `src/model/demand/macro_compile.*`, `src/project/macro_run.*`, `macro_run_definition.*`, `src/commands/macro_run_commands.*`, `src/shell/macro_panel.*`, `macro_run_dialog.*` |
| Macro trip distribution (M10.3) | [TRIP_DISTRIBUTION](reference/TRIP_DISTRIBUTION.md); TRIP_GENERATION §9; MACRO_NETWORK §3, §7; [BOOKS](reference/BOOKS.md) §3.3 | `src/macro/trip_distribution.*`, `freeFlowSkim` in `src/macro/assign.*`, `src/project/deterrence_codec.*`, `trip_distribution_run.*`, `trip_distribution_output.*`, `tools/run_simulation.cpp` (`--trip-distribution`), `src/project/cost_matrix_codec.*`, `src/shell/trip_distribution_panel.*`, `owned_list_dialog.*`, `trip_rate_dialog.*` |
| Macro mode choice (M10.4) | [MODE_CHOICE](reference/MODE_CHOICE.md); [NESTED_LOGIT](reference/NESTED_LOGIT.md); TRIP_DISTRIBUTION §9; MACRO_NETWORK §6; STUDY_PERIODS §5; [BOOKS](reference/BOOKS.md) §3.3 | `src/macro/mode_choice.*`, `src/project/zone_skim.*`, `mode_choice_codec.*`, `period_factor_codec.*`, `mode_choice_run.*`, `mode_choice_output.*`, `tools/four_step_cli.*` (`--mode-choice`), `src/commands/mode_choice_commands.*`, `src/shell/mode_choice_panel.*`, `period_factors_dialog.*`, `mode_choice_nests_dialog.*` |
| Procedure sequence (§19 c) | [PROCEDURE_SEQUENCE](reference/PROCEDURE_SEQUENCE.md); MACRO_NETWORK §19, §21; MODE_CHOICE §7 | `src/project/procedure_codec.*`, `procedure_run.*`, `procedure_output.*`, `tools/four_step_cli.*` (`--procedure`), `src/commands/procedure_commands.*`, `src/shell/procedures_dialog.*`, `procedure_panel.*` |
| Macro trip generation (M10.2) | [TRIP_GENERATION](reference/TRIP_GENERATION.md); [ZONES_AND_PARKING](reference/ZONES_AND_PARKING.md) §2.1 for zone attributes; [BOOKS](reference/BOOKS.md) §3.3 | `src/macro/trip_generation.*`, `src/project/trip_rate_codec.*`, `trip_generation_run.*`, `trip_generation_output.*`, `tools/run_simulation.cpp` (`--trip-generation`), `src/commands/trip_rate_commands.*`, `src/shell/trip_generation_panel.*`, `trip_rate_dialog.*`, `editor_zones.cpp` |
| Meso network or link-transmission loading (M11) | [MESO_NETWORK](reference/MESO_NETWORK.md); [MESO_STREET_SEGMENT_DEMAND](reference/MESO_STREET_SEGMENT_DEMAND.md) for Street segment OD; [MACRO_NETWORK](reference/MACRO_NETWORK.md) §3 for the graph it reuses; [NODES](reference/NODES.md) for membership | `src/meso/`, `src/model/demand/meso_compile.*`, `meso_street_segment_paths.*`, `src/project/meso_input.*`, `meso_street_segment_demand.*`, `meso_settings.*` |
| Study area, run-time cut or stale marking (S5); M12 consistency report | [STUDY_AREA](reference/STUDY_AREA.md); [SUBAREA_CONSISTENCY](reference/SUBAREA_CONSISTENCY.md); [STUDY_AREA_IMPLEMENTED](reference/STUDY_AREA_IMPLEMENTED.md); [NODES](reference/NODES.md) for membership; MACRO_NETWORK and MESO_NETWORK above | `src/model/network/node_membership.*`, `src/macro/assign.*`, `src/meso/loading.*`, `src/project/macro_run.*`, `src/project/meso_run.*`, `src/project/side_files.*`, `src/project/export_marking.*` |
| Study periods, modes or PCU (S1) | [STUDY_PERIODS](reference/STUDY_PERIODS.md); [DEMAND_CATALOGS](reference/DEMAND_CATALOGS.md) | `src/model/demand/`, `src/project/od_demand.*` |
| Load/save or schema changes | [NETWORK_EDITOR](reference/NETWORK_EDITOR.md) save/recovery; relevant Demand/geometry contract; [MIGRATION](reference/MIGRATION.md) | `src/project/`, `tests/project_tests.cpp` |
| Evaluation or reporting | [BATCH](reference/BATCH.md); [LOS](reference/LOS.md); [TRAVEL_TIME_SECTIONS](reference/TRAVEL_TIME_SECTIONS.md); [NODES](reference/NODES.md) for per-junction node evaluation; [DISCHARGE](reference/DISCHARGE.md); [PROBLEM](PROBLEM.md); [SIMULATION](reference/SIMULATION.md); [ROADMAP](ROADMAP.md) M5/M6; [M2_PLAN](plans/M2_PLAN.md) | `src/eval/`, `src/project/evaluation.*`, `src/runner/`, `src/report/` |
| Performance, measurement or a previously reverted idea | [ENGINEERING_NOTES](reference/ENGINEERING_NOTES.md) (do-not-retry list, baselines, recipes); D28 and D31 in the [decision record](decisions/RECORD.md); [BUILDING](BUILDING.md) machine notes | `tools/*_benchmark.cpp`, `src/core/`, `src/editor/` |
| Citing a textbook, or a benchmark or fixture from one | [BOOKS](reference/BOOKS.md); [book-copies-check](evidence/book-copies-check.md) | The owner's book repositories, attached with `add_repo` |
| Build or portability | [BUILDING](BUILDING.md); [MIGRATION](reference/MIGRATION.md); tools README | `CMakeLists.txt`, `CMakePresets.json`, `.github/workflows/` |

Resolve the document names through the indexes below. `src/report/` is a planned module
boundary; `src/runner/` holds batches (M5.2) and scenario comparison (M5.8a).

## Start here, every session

| File | What it is |
|---|---|
| [`NEXT.md`](NEXT.md) | The one live to-do. Read first. |
| [`PROBLEM.md`](PROBLEM.md) | Audience and scope. Every feature traces back to a line here. |
| [`PRINCIPLES.md`](PRINCIPLES.md) | Rules that do not get relitigated. Rules 1–4 are correctness. |
| [`ARCHITECTURE.md`](ARCHITECTURE.md) | Modules, dependencies and contracts between them. |
| [`BUILDING.md`](BUILDING.md) | Linux/Windows toolchains and dependency setup. |
| [`CMakeUserPresets.windows.example.json`](CMakeUserPresets.windows.example.json) | Local Windows preset example referenced by BUILDING. |
| [`USER_GUIDE.md`](USER_GUIDE.md) | For a user, not a contributor: the Micro sentence walked on the shipped four-leg, from opening the example to a table in a report. |
| [`ROADMAP.md`](ROADMAP.md) | Milestones M0–M14: scope, status and closing gates; links to the dated reviews. |
| [`PROGRESS.md`](PROGRESS.md) | Session history, newest first; links to the indexed decision record. |

## Folders

| Folder | What it holds |
|---|---|
| [`reference/`](reference/README.md) | Current behaviour and contracts. |
| [`plans/`](plans/README.md) | Milestone plans and acceptance/gate records. |
| [`audits/`](audits/README.md) | Dated audits and reviews. |
| [`specs/`](specs/README.md) | Supplied Thai target specifications and their original/retained byte manifests. |
| [`evidence/`](evidence/README.md) | Measurement notes behind decisions; read the note, not the raw CSV/JSON. |
| [`images/`](images/) | Screenshots used by the docs. |
| [`archive/`](archive/README.md) | Old PROGRESS logs, ROADMAP bodies, answered reviews and superseded rows, moved whole. Nothing there is current. |
| [`decisions/`](decisions/README.md) | Complete decision record with stable D-number anchors and a topic index. |

## Keeping this tidy

Who owns what is in [AGENTS § Documentation authority](../AGENTS.md#documentation-authority).

- A new maintained doc gets a row in its folder index in the same commit; `multra-check-docs .`
  (in `check`/CTest) checks links, anchors and index coverage.
- Every `.md` stays under 500 lines (`multra-check-file-sizes`); split or archive near 450.
- Status lives only in NEXT and ROADMAP; elsewhere link to it, do not copy it.
- Archive by moving whole blocks: old PROGRESS entries go to the top of the newest
  `archive/PROGRESS-LOG-*.md`; implemented ROADMAP bodies and answered reviews go to `archive/`.
  Fix relative links (`../`) and list new files in `archive/README.md`.
- A contract separates implemented behaviour, planned behaviour and acceptance evidence, and
  records the verification platform and date.
- Keep decision IDs, milestone IDs, gates and source-spec bytes intact.
