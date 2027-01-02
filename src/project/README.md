# src/project

Persistence and runs, without Qt: the `ProjectDocument` codec (reads schemas 1 to `kLatestSchema`), catalogs from
`data/`, compilation for each level, and every run's output formats. The document persists
authoring data and the optional background; no compiled runtime network is saved, and an empty
draft network is valid. Schema inventory: [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md).

## Dependencies

Reads `src/model/`, `src/core/`, `src/eval/`, `src/runner/`, `src/analysis/`, `src/macro/`,
`src/meso/` and nlohmann/json. Never `src/commands/`, `src/editor/`, `src/shell/` or Qt
(`multra-check-architecture`): commands depend on this module, never the reverse. The shell owns
atomic file replacement. A new file feature is written only when used, so a document without it
keeps its schema and bytes.

## Document and codec

| File | Holds | Contract |
|---|---|---|
| `latest_schema.hpp` | `kLatestSchema`, the newest schema the reader accepts; its own header so a schema step rebuilds only its readers | [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md) |
| `document.*` | `ProjectDocument` (authoring network, definition, optional background) and `parseDocument`/`documentJson`; implemented with `parse.cpp`, `definition.cpp`, `signal_migration.cpp` (legacy programs as colour runs) and route migration to Link and Connector ids. `allocateId` and `documentIds` share one traversal; no id index survives an edit | [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md) |
| `document_schema.*` | `documentSchemaVersion`: the writer version chosen from features alone, the rule `documentJson` uses; input versions are not retained | [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md) |
| `document_envelope.*` | Envelope and background field metadata, read and validation stages, the envelope-only partial draft-2020-12 schema | [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md) |
| `network_schema.*` | `projectDocumentSchema`: the composed partial schema for schemas 1 to the latest, printed by `multra-project-schema` | [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md) |
| `network_fields.*` | Versioned known-key and type metadata shared by the row codecs (`network_link_codec.cpp`, `network_connector_codec.cpp`, `network_signal_head_codec.cpp`, `signal_control_codec.cpp`, `right_of_way_codec.cpp`, `measurement_codec.cpp`, `demand_codec.cpp`, `routing_codec.cpp`, `parseComposition` in `parse.cpp` and `parseMode` in `mode_codec.cpp`, `parseVehicleType` in `parse.cpp`); the Macro sets' and procedures' rows are in `macro_set_fields.cpp` (D636); rules below | [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md) |
| `json.*` | Section accessors that fail with a named, translatable code; `parseNetwork`; `output.cpp` writes the run's state and event JSON | [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md) |
| `observed_schema.*` | Bounded structural JSON hints for desktop automation (50,000 values, depth 32); no required fields, ranges or version rules | [DESKTOP_AUTOMATION](../../docs/reference/DESKTOP_AUTOMATION.md) |
| `junction_template_codec.*` | Strict structural loader, installed/owned catalog resolution in filename order, field paths and schema-61/63 guards | [JUNCTION_TEMPLATES §3–§4](../../docs/reference/JUNCTION_TEMPLATES.md) |
| `junction_recipe_codec.*` | Partial Node recipe and independent compass-direction codec, without site defaults; its corner radius, schema 96 (D879) | [JUNCTION_TEMPLATES §4](../../docs/reference/JUNCTION_TEMPLATES.md) |
| `node_codec.*` | `network.nodes` and each Node's `analysis` (an approach `speedLimit` only below 60, D390) | [NODES §2](../../docs/reference/NODES.md), [NODE_ANALYSIS §4](../../docs/reference/NODE_ANALYSIS.md) |
| `actuation_codec.*` | `network.detectors`, a controller's `actuated` and a group's `actuation`, schema 91 (D854); two rings, schema 92 (D859); a detector's `delay`, schema 93 (D868); the guard of a head's `turnOnRed` (schema 97, D905) and `permittedGroup`, schema 94 (D869); a second maximum green, schema 95 (D870) | [SIGNAL_ACTUATION §10.1](../../docs/reference/SIGNAL_ACTUATION.md), [SIGNAL_RINGS §4.1](../../docs/reference/SIGNAL_RINGS.md) |
| `street_segment_codec.*` | `network.streetSegments`, a Link's `streetSegmentId`, owned `definition.crossSections` | [STREET_SEGMENTS §3, §4](../../docs/reference/STREET_SEGMENTS.md) |
| `zone_codec.*` | The zone layer: zones, zone connectors (with direct Street segment targets), OD matrices, parking lots, and their structural checks | [ZONES_AND_PARKING](../../docs/reference/ZONES_AND_PARKING.md) |
| `study_area_codec.*` | `studyArea` at the root | [STUDY_AREA §3, §5](../../docs/reference/STUDY_AREA.md) |
| `study_period_codec.*` | `studyPeriods`, `definition.clockStart`, a matrix's `periodId` | [STUDY_PERIODS §3-§5](../../docs/reference/STUDY_PERIODS.md) |
| `mode_codec.*` | Owned `definition.modes`, a matrix's `modeId`, a vehicle type's `pcu` | [STUDY_PERIODS §5-§7](../../docs/reference/STUDY_PERIODS.md) |
| `link_type_codec.*` | A Link's `linkType`, owned `definition.linkTypes`, installed `data/link-types/` and `data/vdf/` | [MACRO_NETWORK §4, §5](../../docs/reference/MACRO_NETWORK.md) |
| `link_speed_codec.*` | A Link's posted `speedLimit` and its schema-60 gates; moves a 58–59 approach row's speed to its Link | [JUNCTION_TEMPLATES §9](../../docs/reference/JUNCTION_TEMPLATES.md) |
| `macro_settings.*` | `definition.macroSettings` | [MACRO_NETWORK §7](../../docs/reference/MACRO_NETWORK.md) |
| `macro_run_definition.*` | Saved named Macro run definitions, apart from the latest result | [MACRO_NETWORK §21](../../docs/reference/MACRO_NETWORK.md) |
| `meso_settings.*` | `definition.mesoSettings` and a link type's `jamDensity` | [MESO_NETWORK §8](../../docs/reference/MESO_NETWORK.md) |
| `evaluation_period.*` | The evaluation period and cool-down; `newProjectDocument` | [BATCH](../../docs/reference/BATCH.md) |
| `behaviour_lane_sharing.*` | The lane-sharing keys' JSON seam: read, write, schema 89 and its floor | [MOTORCYCLES §6, §11](../../docs/reference/MOTORCYCLES.md) |
| `behaviour_library.*` | The project-owned behaviour library: names and model tags, vehicle classes, link behaviour types, assignment | [DRIVING_BEHAVIOUR §7](../../docs/reference/DRIVING_BEHAVIOUR.md) |
| `priority_rule_classes.*` | A priority rule's vehicle classes: unknown class ids refused, and the compiled marker rules' type filters | [PRIORITY_RULES](../../docs/reference/PRIORITY_RULES.md) |
| `clamp_rules.*` | `definition.clampRules`, three booleans true when absent | [MERGE_CLAMPS §3](../../docs/reference/MERGE_CLAMPS.md) |
| `random_streams_codec.*` | `definition.randomStreams` (schema 74, written only as `perInput`) and the name run, batch and comparison output state | [INPUT_STREAMS §3, §5](../../docs/reference/INPUT_STREAMS.md) |
| `lane_preference.*` | A vehicle type's `kerbLanes` | [LANE_PREFERENCE](../../docs/reference/LANE_PREFERENCE.md) |
| `speed_curve.*` | A vehicle type's desired-speed range and cumulative curve | [SPEED_DISTRIBUTION](../../docs/reference/SPEED_DISTRIBUTION.md) |
| `speed_decisions.*` | Desired-speed decisions in the file and compiled per lane | [SPEED_DECISIONS](../../docs/reference/SPEED_DECISIONS.md) |
| `speed_areas.*` | Reduced-speed areas in the file and compiled per lane section | [SPEED_DECISIONS §7](../../docs/reference/SPEED_DECISIONS.md) |
| `route_destination.*` | Editor-only destination markers; compilation ignores them | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `map_settings.*` | The optional background reference and settings, without Qt or PROJ (`map_codec.cpp`) | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |
| `counted_volumes.*` | Inputs whose volume is their entry decision's turning counts | [DEMAND_CATALOGS](../../docs/reference/DEMAND_CATALOGS.md) |
| `demand_time_types.*` | Time-dependent composition and type routing rules; the compiler emits ordinary Poisson streams | [DEMAND_TIME_TYPES](../../docs/reference/DEMAND_TIME_TYPES.md) |

## Catalogs, compilation and checks

| File | Holds | Contract |
|---|---|---|
| `load.*` | `loadScenario`, `findDataDirectory`, `parseSeedList`; load errors carry the file and a translatable code | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `run.*` | `resolveCatalogs` and compilation for a run: compositions expanded to one input per type | [DEMAND_CATALOGS](../../docs/reference/DEMAND_CATALOGS.md) |
| `demand_catalog.*` | Resolving authored catalog ownership; the type a new input starts from | [DEMAND_CATALOGS](../../docs/reference/DEMAND_CATALOGS.md) |
| `demand_paths.*` | Glue between authored demand and the routeless walk: placed decisions; `RoutelessDemand`, one module that checks (`issues`) and expands (`expand`) the routeless demand of one document, sharing every walk (D684) | [POSITIONED_ROUTING](../../docs/reference/POSITIONED_ROUTING.md) |
| `demand_preview.*` | Expected counts from the same compiled snapshot as Run, without arrivals | [DEMAND_CATALOGS](../../docs/reference/DEMAND_CATALOGS.md) |
| `station_routing.*` | Physical stations to route distances; clips awareness-dependent lateral spans | [POSITIONED_ROUTING](../../docs/reference/POSITIONED_ROUTING.md) |
| `od_demand.*` | `withOdDemand`: OD matrices added as ordinary routes and inputs before compilation; their Run-tier checks | [ZONES_AND_PARKING §3](../../docs/reference/ZONES_AND_PARKING.md) |
| `meso_street_segment_demand.*` | Meso's compiled-graph OD paths for a matrix with a direct Street segment target; other matrices keep Micro's paths | [MESO_STREET_SEGMENT_DEMAND](../../docs/reference/MESO_STREET_SEGMENT_DEMAND.md) |
| `parking_compile.*` | Each authored ParkingLot as the engine's lot, after `compileScenario` | [ZONES_AND_PARKING §4](../../docs/reference/ZONES_AND_PARKING.md) |
| `display.*` | `loadDisplayCatalog` | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md) |
| `diagnostics.*` | Draft issues, then runtime issues, as rows; never throws | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `readiness.*` | What would stop or weaken a run, per level, from the functions the runs call | [READINESS §3](../../docs/reference/READINESS.md) |
| `node_proposals.*` | The Nodes a Macro or Meso run points at; listed, never refined | [READINESS §5, §12](../../docs/reference/READINESS.md) |
| `input_manifest.*` | SHA-256 of the exact parsed bytes (`input_sha256.cpp`, no external dependency) for discharge studies | [DISCHARGE](../../docs/reference/DISCHARGE.md) |

## Runs and outputs

| File | Holds | Contract |
|---|---|---|
| `evaluation.*` | The queue-counter definition and `evaluationSpec`; `discharge_json.cpp` writes discharge JSON | [BATCH](../../docs/reference/BATCH.md), [DISCHARGE](../../docs/reference/DISCHARGE.md) |
| `csv_format.*` | Cell formats every results CSV shares | [BATCH](../../docs/reference/BATCH.md) |
| `node_analysis_report.*` | Captured-input analytical report shared by CLI/editor, exact manifest bytes and stale/generated export marking | [NODE_ANALYSIS_EDITOR](../../docs/reference/NODE_ANALYSIS_EDITOR.md) |
| `node_model_demand.*` | Expected scheduled demand through drawn Node turns from the same compiled Micro inputs, explicit period/HV types and captured-input manifest | [NODE_ANALYSIS_MODEL](../../docs/reference/NODE_ANALYSIS_MODEL.md) |
| `node_analysis_fill.*` | Stages a sourced whole-set Node analysis replacement with explicit T/PHF, retaining site adjustments | [NODE_ANALYSIS_MODEL](../../docs/reference/NODE_ANALYSIS_MODEL.md) |
| `node_analysis_source_codec.*` | Closed schema-64 model-demand provenance, feature selection and typed validation | [NODE_ANALYSIS_MODEL](../../docs/reference/NODE_ANALYSIS_MODEL.md) |
| `node_analysis_comparison.*` | Snapshot/window-checked analytical/Micro values, per-Node manual confirmations, captured id matching and source-labelled CSV | [NODE_ANALYSIS_MODEL](../../docs/reference/NODE_ANALYSIS_MODEL.md) |
| `build_metadata.*` | Shared engine/build/compiler JSON stamping, preserving CLI output | [NODE_ANALYSIS_EDITOR](../../docs/reference/NODE_ANALYSIS_EDITOR.md) |
| `batch_output.*` | Batch JSON and CSV | [BATCH](../../docs/reference/BATCH.md) |
| `comparison_output.*` | Scenario comparison JSON and CSV | [BATCH §7](../../docs/reference/BATCH.md) |
| `parallel_seeds.*` | `runSeedsParallel`: the runner's seeds on worker threads; the runner stays thread-free | [BATCH](../../docs/reference/BATCH.md) |
| `los_output.*` | The LOS pack loader and LOS cells | [LOS](../../docs/reference/LOS.md) |
| `signal_output.*` | The phases of actuated controllers in the run and batch JSON and CSV (D856) | [SIGNAL_ACTUATION §12](../../docs/reference/SIGNAL_ACTUATION.md) |
| `node_report.*` | A batch's table per Node for a study report, as HTML and as text; the CLI's `--report` and the editor's *Copy report table* | [NODE_REPORT §6](../../docs/reference/NODE_REPORT.md) |
| `node_output.*` | Each Node's turns, legs and conflicts as evaluation specs, and their rows | [NODES §4](../../docs/reference/NODES.md) |
| `macro_input.*` | What a Macro run reads from a document | [MACRO_NETWORK §3-§6](../../docs/reference/MACRO_NETWORK.md) |
| `macro_run.*` | One Macro run of a named period, shared by the CLI and the editor; `runNamedMacro` runs a saved definition without changing the document | [MACRO_NETWORK §7, §9](../../docs/reference/MACRO_NETWORK.md) |
| `trip_rate_codec.*` | A trip-rate set's JSON shape and refusals, and the `data/trip-rates/` catalog (none ships) | [TRIP_GENERATION §6.1](../../docs/reference/TRIP_GENERATION.md) |
| `cost_matrix_codec.*` | A project cost matrix (minutes, n×n over zone ids, null for no override; closed keys shared with the composed schema, D571) and the owned list `costMatrices` at schema 67 (D474) | [TRIP_DISTRIBUTION §5-§6](../../docs/reference/TRIP_DISTRIBUTION.md) |
| `deterrence_codec.*` | A deterrence set's JSON shape (exponential, minutes, β, an optional intrazonal share and an optional `constraint` per purpose; closed keys shared with the composed schema, D571), the `data/deterrence/` catalog (none ships) and the owned list `deterrenceSets` at schema 67 (D474); `constraint` `"origin"` from 68, `"destination"` from 72 (D482) | [TRIP_DISTRIBUTION §6](../../docs/reference/TRIP_DISTRIBUTION.md) |
| `trip_distribution_run.*` | One distribution run: generation, the deterrence set, the zone skim (connector-share-weighted free-flow minutes) and the gravity model per purpose, with document paths on refusal; modelled attractions and productions (column and row sums) | [TRIP_DISTRIBUTION §5, §7](../../docs/reference/TRIP_DISTRIBUTION.md) |
| `trip_distribution_output.*` | Its JSON (factors, passes, error, mean cost, bands; constraint and modelled attractions for an origin purpose) and CSV (pairs plus a totals row), both marked | [TRIP_DISTRIBUTION §8](../../docs/reference/TRIP_DISTRIBUTION.md) |
| `zone_skim.*` | Zone-to-zone free-flow minutes over the compiled Macro graph (connector-share-weighted, no diagonal), shared by distribution and mode choice, and an owned cost matrix laid over them (D474, D478) | [TRIP_DISTRIBUTION §5](../../docs/reference/TRIP_DISTRIBUTION.md), [MODE_CHOICE §4](../../docs/reference/MODE_CHOICE.md) |
| `mode_choice_codec.*` | A mode-choice set's JSON shape (per purpose, alternatives with a constant, a cost coefficient ≤ 0, a mode and/or an owned cost matrix, an optional occupancy; one constant 0) closed keys shared with the composed schema (D573), the `data/mode-choice/` catalog (none ships) and the owned list `modeChoiceSets` at schema 70 (D479); per-purpose `nests` of the nested logit, φ in (0, 1], at schema 71 (D481) | [MODE_CHOICE §6](../../docs/reference/MODE_CHOICE.md) |
| `period_factor_codec.*` | The project's `periodFactors` at schema 69: per purpose and study period, the P→A and A→P shares; closed keys shared with the composed schema through exactFields (D572); unknown periods and repeated pairs refused | [MODE_CHOICE §5-§6](../../docs/reference/MODE_CHOICE.md) |
| `mode_choice_run.*` | One mode-choice run: distribution, the set, a skim per mode, the logit split per purpose, then per study period the directional OD, vehicles by occupancy and each mode's vehicle matrix, with document paths on refusal; `generatedOdMatrices` (moved from commands, D484) | [MODE_CHOICE §3-§7](../../docs/reference/MODE_CHOICE.md) |
| `dynamic_assignment_run.*` | M9 over a project (D549): the cells of unplaced routing decisions, their weights, and their costs measured from one Micro run (departure to arrival, censored counted, empty choices free-flow-filled) |
| `dynamic_assignment_loop.*` | M9 (D549): `runDynamicAssignment`, the MSA loop over real Micro runs returning the last run's route costs |
| `meso_assignment.*` | M11.5 (D550): Meso route costs from FIFO cumulative curves (`cohortTimeIntegral`, `cohortMeanTime`, `measureMesoDecisionCosts`) for M9's loop |
| `route_costs.*` | M9 (D549): the `MultraRouteCosts` file, its codec and `applyRouteCosts` with STALE/INVALID refusals |
| `dynamic_assignment.*` | M9 dynamic assignment ([DYNAMIC_ASSIGNMENT](../../docs/reference/DYNAMIC_ASSIGNMENT.md), D549): the pure MSA loop over decision cells behind a cost provider, all-or-nothing shares, the δ indicator; `keepGoing(n)` cancels (D552) |
| `mode_choice_output.*` | Its JSON (per purpose and period, persons, vehicles and costs) and CSV (period, alternative and pair rows plus totals), both marked with the unit conditional | [MODE_CHOICE §7](../../docs/reference/MODE_CHOICE.md) |
| `procedure_codec.*` | The project's named procedures (root `procedures`, schema 73): steps `tripGeneration`, `tripDistribution`, `modeChoice`, `assignment`, with `active` (D484) | [PROCEDURE_SEQUENCE §2](../../docs/reference/PROCEDURE_SEQUENCE.md) |
| `procedure_run.*` | One procedure run: each active step runs its unit on the nearest earlier input; an assignment on an in-memory copy carrying the nearest mode choice's generated matrices; a refusal stops the rest; Cancel (D484) | [PROCEDURE_SEQUENCE §3](../../docs/reference/PROCEDURE_SEQUENCE.md) |
| `procedure_output.*` | Its JSON: the marker, each step's status, issues and its unit's own JSON (D484) | [PROCEDURE_SEQUENCE §4](../../docs/reference/PROCEDURE_SEQUENCE.md) |
| `trip_generation_run.*` | One trip-generation run of a named rate set over the zones, by stage; resolves attributes and paths for `src/macro/trip_generation` | [TRIP_GENERATION §7](../../docs/reference/TRIP_GENERATION.md) |
| `trip_generation_output.*` | The run's JSON and CSV, marked not validated | [TRIP_GENERATION §8](../../docs/reference/TRIP_GENERATION.md) |
| `macro_output.*` | A Macro run's fields and one row per arc | [MACRO_NETWORK §9](../../docs/reference/MACRO_NETWORK.md) |
| `meso_input.*` | What a Meso run reads: resolved link types, settings, `mesoDemand` | [MESO_NETWORK §3, §8](../../docs/reference/MESO_NETWORK.md) |
| `meso_run.*` | `runMeso` over the whole Micro run | [MESO_NETWORK §7](../../docs/reference/MESO_NETWORK.md) |
| `meso_output.*` | A Meso run's outputs by slice, in PCU | [MESO_NETWORK §7](../../docs/reference/MESO_NETWORK.md) |
| `study_area_run.*` | The document a Micro run over a study area compiles; never saved | [STUDY_AREA §4, §5](../../docs/reference/STUDY_AREA.md) |
| `study_area_macro.*` | Gate flows cut from Macro's assignment | [STUDY_AREA §6](../../docs/reference/STUDY_AREA.md) |
| `study_area_meso.*` | Gate flows cut from Meso's loading, with composition and single-type classes per slice | [STUDY_AREA §7](../../docs/reference/STUDY_AREA.md) |
| `subarea_consistency.*` | M12 R1 (D553): `runMesoArea` (Meso on the study area's run-time copy), `consistencyReport` with Macro, Meso and Micro veh/h per gate and kept Link, Δ/%/GEH, JSON and CSV | [SUBAREA_CONSISTENCY](../../docs/reference/SUBAREA_CONSISTENCY.md) |
| `side_files.*` | The `<project>.macro.json` and `<project>.meso.json` side files | [STUDY_AREA §8, §9](../../docs/reference/STUDY_AREA.md) |
| `export_marking.*` | Program-drawn objects a study-area run rests on, and the marking every export carries | [STUDY_AREA §8, §10, §11](../../docs/reference/STUDY_AREA.md) |
| `node_analysis_run.*` | M13: HCM on every Node that carries `analysis`; `node_analysis_output.cpp` writes the JSON and CSV | [NODE_ANALYSIS](../../docs/reference/NODE_ANALYSIS.md) |
| `node_analysis_actuated.*` | M13 A8.2: a Node under one actuated controller. Refusals, detection per lane group, the average plan as synthesized programs for `analyseNode`, and k | [NODE_ANALYSIS_A8](../../docs/reference/NODE_ANALYSIS_A8.md) |
| `node_analysis_permitted.*` | M13 A3: one permitted or protected-permitted far-turn lane group (`analysePermitted`), the shared lane's Eq. 31-59 share for lane flows, and a protected lane group's queue service time g_s | [NODE_ANALYSIS_A3](../../docs/reference/NODE_ANALYSIS_A3.md) |
| `utdf_export.*` | UTDF 8 for Synchro/Vistro (U1, U2a): Network, Nodes, Links, Lanes with phases and volumes, Timeplans, Phases; geometric or mirrored; NEMA refusals or unsignalised opt-in; report notes; CRLF, no BOM, never mutates | [UTDF_EXPORT](../../docs/reference/UTDF_EXPORT.md) |
| `utdf_signals.*` | U2a: a written Node's controller checked by nemaCheck, its turn groups, and the [Timeplans]/[Phases] records (D439 neutrals, all-red from the ring gap) | [UTDF_EXPORT](../../docs/reference/UTDF_EXPORT.md) |
| `utdf_legs.*` | U1's leg walk: written Nodes and refusals, upstream/downstream to a Node or an external end, external-end numbers | [UTDF_EXPORT](../../docs/reference/UTDF_EXPORT.md) |
| `object_csv.*` | Five authored object tables as CSV (UTF-8 BOM, CRLF, full precision, nested JSON cells); no compilation | [OBJECT_TABLE_CSV](../../docs/reference/OBJECT_TABLE_CSV.md) |

## Codec rules

`network_fields` owns versioned known-key/type metadata for Network, Link, Lane, Connector, SignalHead, signal controller/group/program/phase rows, geometry points and attachment references. `network_link_codec` reads Links in the original order, leaving linkType/
streetSegmentId to their existing document stages. `projectDocumentSchema` (`network_schema.hpp`)
composes envelope/background with these structural rules for schemas 1 to `kLatestSchema`; shared `$defs`
and conditional version groups keep it compact. Model invariants and nested features remain
codec-owned, and `projectEnvelopeSchema` retains its original envelope-only API.

`network_connector_codec` reads Connectors and the LaneReference shared with native signal
heads, preserving versioned fraction/station keys and diagnostics. Whole-network attachment
migration stays in `parse.cpp`. The composed structural schema includes Connector/reference
fields; other control/demand rows and geometric/physical feasibility remain codec-owned.

`network_signal_head_codec` reads SignalHead rows through the same field metadata, including
nullable optional text and the conditional controller/group read. A non-null controllerId
activates groupNumber even when empty; inactive group values remain ignored. The composed
schema includes this condition and shared LaneReferences. ID resolution and legacy program migration remain in their original codec stages.

`signal_control_codec` reads controllers/groups and legacy programs/phases through shared
metadata. Controller/group fields are always closed; legacy program/phase fields stay open.
The composed schema includes nullable definition presence and signal arrays. Document-stage
generated-flag guards, cyclic timing validation and pre-13 migration keep their original order.

`right_of_way_codec` reads schema-14 waiting lines, conflict areas and priority rules, plus
schema-15 Stop/Yield controls, through shared field metadata. The composed schema covers
these rows and their control points/paths. Nullable collections, legacy non-object handling,
version gates, generated-flag diagnostics and queue-counter path decoding are preserved.
Geometry, owner/line/area resolution, priority cycles and run-readiness remain model checks.


`measurement_codec` reads schema-16 queue counters/measurement lines and schema-23 travel-time
sections, with optional controlType from 24. Shared field metadata preserves nullable sources,
ControlPoint/ControlPathRef reads and diagnostic order. The composed partial schema includes
these rows; exactly-one-source rules, references, section bounds and LOS meaning remain model
and evaluation concerns. Empty/non-object measurement lines still decode to empty sources.


`demand_codec` reads base Routes and VehicleInputs/volume intervals through shared field
metadata; definition duration/timeStep use the same accessor. These rows retain open extra
keys and contains-based optional reads (explicit null fails). Interval-derived totals stay
at the original decode stage. The counted-volume version guard remains in parseDocument;
route migration and counted synchronization still follow complete definition decoding.


`routing_codec` reads RoutingDecision rows, route shares, time intervals and type-rule flow
matrices through shared metadata. Decision/share/type rows remain strict at every file version;
period rows stay open. Nullable optionals, contains-based typeRules and distinct matrix errors
retain their read order. The document-only pre-20 position guard stays before parsing; counted
volume synchronization follows the complete definition. Schema validation leaves matrix sizes,
weights, time windows and destination reachability to existing model validators.

`parseComposition` (owned and installed compositions) reads composition, type-share and interval
rows through the same metadata (D558, [PROJECT_SCHEMA_DEMAND](../../docs/reference/PROJECT_SCHEMA_DEMAND.md)). All three rows
are closed at every file version; `name` and `intervals` are contains-based; shares, ids and
intervals stay with the catalog validators. `parseMode` takes its exact key list from the same
metadata and keeps its bare `EDIT_CATALOG_READ` (D559); `modeVersion` (49) is its document guard.
`parseVehicleType` reads its scalars and axles through the metadata (D560); the type row's from-21
key check in `parseBehaviourLibrary` uses the same table, and the curve/kerbLanes/pcu guards share
`speedCurveVersion`, `kerbLanesVersion` and `modeVersion` with the schema. `parseSpeedRange`
(`speed_curve.cpp`) reads the bounds through the same metadata, and from 21 `desiredSpeed` and its
curve points are checked against it too (D562). The behaviour rows (D563) are generated from
core's W74, perception and lateral key lists; `behaviourKey` is `parseBehaviourLibrary`'s closure. Vehicle classes and link behaviour types
(D565) check their keys against the same tables. `zone_codec.cpp`'s `exactKeys` reads the zone-layer
rows (D566), whose either-or keys use the field attribute `unless`; the study-period and study-area codecs
use the same check, `networkCodec::exactFields` (D567), as does `map_codec.cpp` (D568); the Macro settings and run readers ask `knownKey` (D569); the trip-rate, deterrence, cost-matrix and mode-choice readers ask `onlyKnownKeys` at the latest schema (D574).

## Tests

`tests/project_tests.cpp`, the `*_schema_tests.cpp` and `*_codec_tests.cpp` files, `tests/batch_tests.cpp`,
`tests/macro_*_tests.cpp`, `tests/meso_*_tests.cpp`, `tests/study_area_*_tests.cpp`,
`tests/node_analysis_*tests.cpp`; the `project-schema-cli` and `cli-*` ctests run `multra-cli`.
