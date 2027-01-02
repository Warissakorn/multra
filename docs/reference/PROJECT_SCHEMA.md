# Project schema inventory

This is the codec ownership and version map for an editor-project schema (D355), with
generated partial envelope/background (D356), Network/Link/Lane (D357),
Connector/attachment-reference (D358), SignalHead (D359), signal control (D360),
right-of-way (D361), measurement (D362), base demand (D363), routing-decision (D364) and owned-composition (D558) owned-mode (D559) and owned-vehicle-type (D560) behaviour (D563, D564) and vehicle-class/link-behaviour-type (D565) root zone-layer (D566) study-period/study-area (D567) map (D568) Macro settings/run (D569), owned trip-rate-set (D570), owned deterrence-set/cost-matrix (D571), period-factor (D572), owned mode-choice-set (D573) and procedure contracts (D636;
definition demand rows are in [PROJECT_SCHEMA_DEMAND](PROJECT_SCHEMA_DEMAND.md), optional feature
rows in [PROJECT_SCHEMA_FEATURES](PROJECT_SCHEMA_FEATURES.md)). It describes
implemented readers/writers, rather than inferring a contract from one document. It is
**not a complete JSON Schema**, a new validator, or a change to file
semantics. `parseDocument` and `validateDocument` remain authoritative. Desktop
`document.schema` still returns non-authoritative observed shapes; `document.validate`
uses those existing codecs and validators.

## Envelope and presence rules

The reader accepts editor schemas 1 to the latest (`kLatestSchema` in `document.hpp`). A missing
`schemaVersion` selects the separate legacy scenario path, including pre-5 attachments
and legacy signal/amber behavior. A formal editor schema must not accidentally accept
that path as a canonical project.

| Root field | Reader requirement / writer presence | Codec owner |
|---|---|---|
| `format` | Required for projects, exactly `TrafficSim`; emitted always | `document_envelope.cpp` |
| `schemaVersion` | Required integer 1–83 for projects; writer chooses from features | `document_envelope.cpp`, `document_schema.hpp` |
| `nextId` | Required unsigned JSON integer; >0 and below uint64 maximum | `document_envelope.cpp` |
| `revision` | Required unsigned JSON integer; below uint64 maximum | `document_envelope.cpp` |
| `network` | Required non-null object; empty draft network is valid | `parse.cpp`, network validators |
| `definition` | Absent/null means no authored demand; writer emits null when absent | `definition.cpp`, feature codecs below |
| `background` | Required object, including an empty image; writer always emits it | `document_envelope.cpp` |
| `map` | Optional from 29; null is invalid; omitted without settings | `map_codec.cpp` |
| `zones`, `zoneConnectors`, `odMatrices`, `parkingLots` | Optional from 31; present arrays must be nonempty; null invalid | `zone_codec.cpp` |
| `studyPeriods` | Optional from 49; present array must be nonempty; null invalid | `study_period_codec.cpp` |
| `periodFactors` | Optional from 69; present array must be nonempty; exact `{purposeId, periodId, productionToAttraction, attractionToProduction}`, shares in [0, 1] summing to ≤ 1 (`PERIOD_FACTOR_INVALID`); the period must exist (`UNKNOWN_PERIOD`), the pair unique (`DUPLICATE_ID`); purpose ids checked by a run | `period_factor_codec.cpp` |
| `modeChoiceSets` | Optional from 70; present array must be nonempty; rows as MODE_CHOICE §6 (citation optional), ids unique; a purpose's `nests` (NESTED_LOGIT §3) from 71 | `mode_choice_codec.cpp` |
| `procedures` | Optional from 73; present array must be nonempty; rows as PROCEDURE_SEQUENCE §2, ids unique | `procedure_codec.cpp` |
| `studyArea` | Optional from 55; present object needs nonempty nodes; null invalid | `study_area_codec.cpp` |
| `macroRuns` | Optional from 56; present array must be nonempty; null invalid | `macro_run_definition.cpp` |
| `tripRateSets` | Optional from 66; present array must be nonempty; rows as TRIP_GENERATION §6.1, ids unique | `trip_rate_codec.cpp` |
| `deterrenceSets` | Optional from 67; present array must be nonempty; rows as TRIP_DISTRIBUTION §6 (citation optional; a purpose's `constraint` from 68, its value `"destination"` from 72), ids unique | `deterrence_codec.cpp` |
| `costMatrices` | Optional from 67; present array must be nonempty; `{id, name, source?, unit: "min", zoneIds, rows}` n×n, cells ≥ 0 or null, ids unique; zone ids checked by a run, not the reader | `cost_matrix_codec.cpp` |

`background` requires `pngBase64` (string), numeric `x`, `y`, `metresPerPixel`,
`rotation`, `opacity`. Validation requires finite numbers, positive metresPerPixel,
opacity in [0,1], and at most 32 MiB of encoded bytes. The codec does not decode PNG
content. Desktop patch protection is a separate rule: format/revision/image bytes
cannot change, and schemaVersion must remain present.

Do not apply a blanket `additionalProperties:false` or a blanket null-as-absent rule.
The envelope/background readers do not reject all unknown keys; network known-field
checks apply from schema 7, while map and zone shapes use exact keys. Definition
feature/catalog readers have their own rules. JSON Schema integers also cannot express
the distinction between a native signed integer and an unsigned parser value; preserve
codec checks for the native representation and exact uint64 bounds. Qt JSON transport
has its own exact-integer limits, separate from the stored format.

## Feature-selected save version

`documentSchemaVersion(document)` is the writer's single feature-selection function. It performs
no serialization or validation and does not retain an input file version. The highest applicable
rule wins; absence of every newer feature selects 17. Opening an empty valid schema-57 project
therefore still saves schema 17. A high version feature needs no unrelated lower-version feature.

The following rows map the writer's feature families to their codec owners. A family
row is not an exhaustive list of its nested keys or semantic constraints.

| Save floor | Feature trigger | Codec owner / field family |
|---|---|---|
| 17 | Default; includes earlier implemented authoring features | `document.cpp`, `parse.cpp`, `definition.cpp` |
| 18 | Owned compositions or embedded vehicle names | `definition.cpp`, `demand_catalog.cpp` |
| 19 | Time/type demand rules | `demand_time_types.cpp` |
| 20 | Routing decision position | `station_routing.cpp` |
| 21 | Behaviour library or road behaviour assignment | `behaviour_library.cpp`, `parse.cpp` |
| 22 | Evaluation period | `evaluation_period.cpp` |
| 23 | Travel-time sections | `parse.cpp` |
| 24 | Section control type | `parse.cpp` |
| 25 | Owned W74 behaviour | `behaviour_library.cpp`, `parse.cpp` |
| 26 | Count-derived input volumes | `counted_volumes.cpp` |
| 27 | Positive evaluation cool-down | `evaluation_period.cpp` |
| 28 | Owned amberDeceleration | `behaviour_library.cpp` |
| 29 | Map settings | `map_codec.cpp` |
| 30 | Route destination markers | `route_destination.cpp` |
| 31 | Zone layer | `zone_codec.cpp` |
| 32 | Owned perception parameters | `behaviour_library.cpp`, `parse.cpp` |
| 33 | Owned lateral parameters | `behaviour_library.cpp`, `parse.cpp` |
| 34 | Owned curve lateral acceleration | `behaviour_library.cpp` |
| 35 | Owned kerb bias parameters | `behaviour_library.cpp` |
| 36 | Owned commitment deceleration | `behaviour_library.cpp` |
| 37 | Owned mandatory-change parameters | `behaviour_library.cpp` |
| 38 | Desired-speed decisions | `speed_decisions.cpp` |
| 39 | Reduced-speed areas | `speed_areas.cpp` |
| 40 | Owned vehicle speed curve | `speed_curve.cpp` |
| 41 | Owned stop dwell time | `behaviour_library.cpp` |
| 42 | Owned vehicle kerbLanes | `lane_preference.cpp` |
| 43 | Owned driver-factor spread | `behaviour_library.cpp` |
| 44 | Owned red-running parameters | `behaviour_library.cpp` |
| 45 | Nondefault clamp rules | `clamp_rules.cpp` |
| 46 | joinAnticipation enabled | `clamp_rules.cpp` |
| 47 | standingStopFloor disabled | `clamp_rules.cpp` |
| 48 | Nodes | `node_codec.cpp` |
| 49 | Study periods, nonzero clockStart, period-based OD, modes or PCU | `study_period_codec.cpp`, `mode_codec.cpp` |
| 50 | Link type assignment or owned link types | `link_type_codec.cpp` |
| 51 | Macro settings | `macro_settings.cpp` |
| 52 | Meso settings or owned jam density | `meso_settings.cpp`, `link_type_codec.cpp` |
| 53 | Street segments (`roads`), `roadId`, owned cross-sections, overpasses or capacity-basis/rank fields | `street_segment_codec.cpp`, `link_type_codec.cpp` |
| 54 | Generated flags | `node_codec.cpp`, `parse.cpp`, `definition.cpp` |
| 55 | Study area with selected Nodes | `study_area_codec.cpp` |
| 56 | Named Macro run definitions | `macro_run_definition.cpp` |
| 57 | Street segment-target zone connectors | `zone_codec.cpp` |
| 58 | Node analysis inputs (M13 A1, D371; an approach's `speedLimit`, km/h, A2, D374, read only below 60) | `node_codec.cpp` |
| 59 | Road renamed Street segment (D389): `network.streetSegments`, a Link's `streetSegmentId`, a zone connector's `streetSegmentId`/`streetSegmentDirection`; below 59 the same fields are `roads`, `roadId`, `roadDirection`, and each version refuses the other's | `street_segment_codec.cpp`, `zone_codec.cpp`, `network_fields.*` |
| 60 | Posted speed (J1, D390): a Link's `speedLimit` and an owned cross-section's `speedLimit`, km/h; a 58–59 approach row's `speedLimit` moves to the Link it names, and from 60 the row refuses it | `link_speed_codec.cpp`, `network_fields.*`, `node_codec.cpp` |
| 61 | Junction catalog ownership, Node recipe and independent compass overrides (J3a, D393–D395) | `junction_template_codec.cpp`, `junction_recipe_codec.cpp`, `node_codec.cpp` |
| 62 | Link `generated`, written only when true (J3b checkpoint, D398); older files still read, presence before 62 is refused at `network.links[i].generated` | `network_link_codec.cpp`, `network_fields.*`, `document.cpp` |
| 63 | Owned transition template structure: `kind: transition`, `legs: 2`, and `directions.forward.align` / `directions.backward.align` (J5, D406); presence before 63 is refused at `directions` or `kind` | `junction_template_codec.cpp`, `document.cpp` |
| 66 | Project-owned trip-rate sets `tripRateSets` (TRIP_GENERATION §6.3, D471); only selected when present; older versions refuse the field (`EDIT_UNSUPPORTED_FIELD`) | `trip_rate_codec.cpp` |
| 67 | Project-owned `deterrenceSets` and `costMatrices` (TRIP_DISTRIBUTION §5–§6, D474); selected when either is present; older versions refuse each field (`EDIT_UNSUPPORTED_FIELD`) | `deterrence_codec.cpp`, `cost_matrix_codec.cpp` |
| 68 | `deterrenceSets[i].purposes[k].constraint` (`"double"` or `"origin"`, TRIP_DISTRIBUTION §15, D476); selected when any owned purpose carries it; older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`) | `deterrence_codec.cpp`, `document.cpp` |
| 69 | Root `periodFactors` (MODE_CHOICE §5–§6, D478): per purpose and study period, the P→A and A→P shares; selected when present; older versions refuse it (`EDIT_UNSUPPORTED_FIELD`) | `period_factor_codec.cpp` |
| 70 | Root `modeChoiceSets` and `odMatrices[i].generatedBy` (`"mode-choice"`) (MODE_CHOICE §7, D479); selected when either is present; older versions refuse each at its path | `mode_choice_codec.cpp`, `zone_codec.cpp` |
| 71 | `modeChoiceSets[i].purposes[k].nests` (two-level nested logit, φ in (0, 1], NESTED_LOGIT §3, D481); selected when any owned purpose carries nests; older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`) | `mode_choice_codec.cpp`, `document.cpp` |
| 72 | `deterrenceSets[i].purposes[k].constraint` value `"destination"` (TRIP_DISTRIBUTION §16, D482); selected when any owned purpose uses it; older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`) | `deterrence_codec.cpp`, `document.cpp` |
| 73 | Root `procedures` (PROCEDURE_SEQUENCE §2, D484): named step lists; selected when present; older versions refuse it (`EDIT_UNSUPPORTED_FIELD`) | `procedure_codec.cpp` |
| 74 | `definition.randomStreams` (INPUT_STREAMS §3, D510): `"perInput"` written, `"shared"` read and never written (absent is `shared`); selected when `perInput`, which a new project is; other values `INVALID_RANDOM_STREAMS`; older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`) | `random_streams_codec.cpp`, `document.cpp` |
| 75 | A procedure's `feedback` (PROCEDURE_FEEDBACK §2, D547): `method`, `weight` (constant weight only), `maxIterations`, `tolerance`; selected when any procedure has it; older versions refuse it at `procedures[i].feedback` (`EDIT_UNSUPPORTED_FIELD`) | `procedure_codec.cpp`, `document.cpp` |
| 76 | A mode-choice purpose's `distributionCost: "logsum"` (MODE_CHOICE_LOGSUM §2, D548) in an owned set; older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`) | `mode_choice_codec.cpp`, `document.cpp` |
| 77 | A routing decision's `entryLanes: "serving"` (LANE_LOCKS option A, D580): on the entry Link of a routeless input each destination's share goes to the lanes with a full chain to it, stubs only where none has one. Absent spreads over every lane (M3.2.8b). Refused with `position`, without `linkId` or with another value (`ROUTING_DECISION_ENTRY_LANES`); older versions refuse it (`UNSUPPORTED_FIELD`) | `routing_codec.cpp`, `definition.cpp`, `document.cpp`, `routeless.cpp` |
| 78 | An owned behaviour's `missedExitAfter`, seconds in (0, 3600] (LANE_LOCKS option B, D581): a vehicle that has waited that long at its stub's dead end takes the full route sharing its lane (`MissedExitEvent`; results gain `diverted`). Absent: never. Older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`); a value outside the range is `INVALID_BEHAVIOUR_PARAMETER` | `network_fields.cpp`, `behaviour_library.cpp`, `document.cpp`, `missed_exit.cpp` |
| 79 | A conflict side's `waitingLineId` may be empty: the side waits at its derived line, `rightOfWay.frontStopDistance` short of its entry (STOP_LINES, D594). `frontStopDistance` is metres in (0, 10], default 1, written only when not 1. Older versions refuse the key (`EDIT_UNSUPPORTED_FIELD`) and an empty line (`UNKNOWN_WAITING_LINE`) at their paths; out of range is `INVALID_FRONT_STOP_DISTANCE` | `network_fields.cpp`, `right_of_way_codec.cpp`, `document.cpp`, `right_of_way.cpp` |
| 80 | A priority rule's `visibility`, metres in (1, 1000] short of its waiting line (VISIBILITY, D607); absent: 100. Written only when not 100; older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`) | `right_of_way_codec.cpp`, `document.cpp` |
| 81 | A vehicle type's `accelerationCurve` (`{speed, acceleration}` points from speed 0, rising, each in (0, 10] and none above `maxAcceleration`; `INVALID_ACCELERATION_CURVE`) and a behaviour's `inattentionDuration` (0, 10] s with `inattentionProbability` [0, 1], both or neither (START_UP, D608). Older versions refuse them at their paths (`EDIT_UNSUPPORTED_FIELD`) | `network_fields.cpp`, `behaviour_library.cpp`, `start_up.cpp` |
| 82 | An owned behaviour's `diffusionTime`, seconds in (0, 3600] (DIFFUSION, D613): a vehicle that has waited that long at its stub's dead end leaves the run (`DiffusedEvent`; results gain `removed`). Absent: never. Older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`); out of range is `INVALID_BEHAVIOUR_PARAMETER` | `network_fields.cpp`, `behaviour_library.cpp`, `document.cpp`, `diffusion.cpp` |
| 83 | `rightOfWay.priorityRules[i]`'s marker form (PRIORITY_RULES, D606, D614): `waitingLineId`, `vehicleClassIds?` and `markers` `[{point, gapTime, headway, maxSpeed? (km/h), vehicleClassIds?}]`, exclusive with `conflictAreaId`/`gapTime`/`headway` (`INVALID_PRIORITY_RULE`); selected when any rule uses it. Older versions refuse the keys at their path (`EDIT_UNSUPPORTED_FIELD`); unknown classes are `UNKNOWN_VEHICLE_CLASS`, a marker on the line's own path `PRIORITY_MARKER_ON_OWN_PATH`. A `stopControls[i]` on a marker rule's line may have empty `conflictAreaIds` (D615); elsewhere empty stays `INVALID_STOP_CONTROL` | `network_fields.cpp`, `right_of_way_codec.cpp`, `document.cpp`, `priority_markers.cpp`, `priority_rule_classes.cpp` |
| 84 | A priority rule's (area form) or marker's `finalGapTime`, `gapReductionStart`, `gapReductionEnd`, all three or none; an owned behaviour's `yieldTime`, `yieldTimeDeviation`, `yieldTimeMinimum`, `yieldTimeMaximum`, `impatience`, `timeToImpatience` (YIELD_IMPATIENCE, D618). Absent: unchanged. Older versions refuse them (`EDIT_UNSUPPORTED_FIELD` or unknown key); out of range is `INVALID_PRIORITY_RULE` or `INVALID_BEHAVIOUR_PARAMETER` | `network_fields.cpp`, `right_of_way_codec.cpp`, `behaviour_library.cpp`, `document.cpp`, `yield_time.cpp` |
| 85 | An owned behaviour's `model: "w99"` and its ten keys `cc0`–`cc9` (W99 §5, §9, D639); selected when an owned behaviour is `w99`; older versions refuse the model at `behaviours[i].model` (`UNSUPPORTED_BEHAVIOUR_MODEL`); a cc key on a prototype or W74 behaviour is `EDIT_UNSUPPORTED_FIELD` at every version; Run refused a used `w99` behaviour until composition lifted it (D639, D642) | `parse.cpp`, `behaviour_library.cpp`, `document.cpp`, `validate.cpp` |
| 86 | A `w99` behaviour's `cc1Curve`, `[{value, share}]`, in place of `cc1` (W99 §5a, D645, D646); exactly one of the two (`INVALID_BEHAVIOUR_PARAMETER` at `.cc1`); selected only when an owned w99 behaviour uses it; older versions refuse the key (`EDIT_UNSUPPORTED_FIELD` at `behaviours[i].cc1Curve`); Run refuses a curved behaviour until its draw is composed (BA236) | `parse.cpp`, `definition.cpp`, `behaviour_library.cpp`, `document.cpp`, `validate.cpp`, `network_fields.cpp` |
| 87 | `definition.clampRules.lineRest`, written only as `false` (LINE_STOP §5, D652): with it on (the default), a W74 or W99 behaviour or a prototype carrying `amberDeceleration` stops its front at a holding line. Older versions refuse it (`EDIT_UNSUPPORTED_FIELD`); not a boolean is `INVALID_CLAMP_RULE` | `clamp_rules.cpp`, `document.cpp`, `line_stop.cpp` Since D677 it is no longer written; a `false` read from a file is ignored and the editor warns (`EDIT_LINE_REST_IGNORED`). |
| 88 | An owned behaviour's `lineSetback`, metres in [0, 10] (LINE_SETBACK, D670): under `lineRest` the line law rests that far short of a signal head's line; other lines, caps and decisions keep the line. Absent: 0 until D677, 1 m since (`kDefaultLineSetback`, LINE_SETBACK §9). Older versions refuse it at its path (`EDIT_UNSUPPORTED_FIELD`); out of range is `INVALID_BEHAVIOUR_PARAMETER` | `network_fields.cpp`, `behaviour_library.cpp`, `document.cpp`, `line_stop.cpp` |
| 89 | An owned behaviour's lane-sharing keys (MOTORCYCLES §6, D748): `filterBelowSpeed` m/s in (0, 13.8889] and `filterStartGap` m ≥ 0, both or neither, and `desiredLateralPosition` one of `kerb`, `centre`, `offside`, `any`. Each needs the three lateral keys. Read and kept only; the run does not use them yet. Older versions refuse each at its path, even null (`EDIT_UNSUPPORTED_FIELD`); out of range, a wrong type or an unknown name is `INVALID_BEHAVIOUR_PARAMETER` | `lane_sharing.cpp`, `behaviour_lane_sharing.cpp`, `network_fields.cpp`, `document.cpp` |
| 97 | A signal head's `turnOnRed`, seconds from 0 to 60 ([TURN_ON_RED](TURN_ON_RED.md), D905); selected only when not 0; refused before 97, even null (`EDIT_UNSUPPORTED_FIELD`) | `network_signal_head_codec.cpp`, `actuation_codec.cpp` |
| 96 | A Node's `junction.cornerRadius`, metres above 0 ([JUNCTION_CORNERS](JUNCTION_CORNERS.md), D879); selected only when set; refused before 96, even null (`EDIT_UNSUPPORTED_FIELD`). 91–95 are signal keys: [PROJECT_SCHEMA_FEATURES](PROJECT_SCHEMA_FEATURES.md) | `junction_recipe_codec.cpp`, `node_codec.cpp` |
| 65 | Node `number`: optional positive integer, the UTDF intersection id (UTDF_EXPORT §5, D442); only selected when a Node has one; older versions refuse it (`EDIT_NODE_INVALID`); validation refuses repeats (`NODE_NUMBER_DUPLICATE`) | `node_codec.cpp`, `nodes.cpp` |
| 64 | Node `analysis.modelSource`: captured Micro-demand snapshot/window/HV provenance; only selected when present; older versions refuse at that field | `node_analysis_source_codec.cpp`, `node_codec.cpp` |

Schemas 1–16 are read compatibility, not possible save floors. In particular, 1–4 use fraction attachments
converted to metre stations on read, pre-8 routes migrate from lanes/paths to owning objects, and pre-13 editor
signal programs migrate to controllers. Below 7, network unknown-field handling remains legacy/additive. Other
early defaults and nested keys must be inventoried from the relevant readers before claiming complete coverage.

## Nested coverage that a formal schema must preserve

J2 (D391) adds no field or schema step: a pocket and taper use ordinary Link/Connector geometry,
lane counts, `laneBlend`, `laneChangeSide` and `generated`, with their existing feature floors.
`approachLayout` is derived only. J3b adds the same generated/refine flag to cut and pocket Links
at 62; false is omitted, invalid values use `EDIT_GENERATED_INVALID` at the flag.
A fill Command preserves program ownership during re-generation; an ordinary edit clears it.
J3a uses schema 61 for the fields below (D393–D395):

- `definition.junctionTemplates`: absent resolves installed files; a present array owns the whole
  catalog, even empty. Every entry is strictly validated; malformed entries name their field
  under `JUNCTION_TEMPLATE_INVALID`. Duplicate ids name the later entry's `.id`.
- `network.nodes[i].junction`: required nonblank `templateId`, optional `major` (Street segment
  ids), `legs` keyed by Street segment id, and `signal`. Each leg optionally holds `storage` and
  `taper` arrays (finite positive metres or null for an unentered pocket) and a `lanes` role-row
  override. Signal fields are optional until entered: finite positive `cycle` and `green`,
  nonnegative `yellow` and `allRed`, unique integer phase `number` 1–8. No site defaults. Coarse
  and junction may coexist before detail (D393 review); choosing/detaching a recipe keeps coarse,
  and detail refine clears it. Invalid recipe shapes/signs name `EDIT_NODE_INVALID` paths.
- `network.nodes[i].approachDirections`: map of in-leg Link ids to `N`/`E`/`S`/`W`, independent
  of a recipe. Keys must name existing Links. Empty is omitted; a bad shape/value is `EDIT_NODE_INVALID` at its path. Splits
  carry the key downstream, deletion removes it; recipe Street segment keys follow their end.
- Any of these fields present below 61, even null, is `EDIT_UNSUPPORTED_FIELD` at that field.
  Only their use raises the save floor; older feature-free file bytes are unchanged. Applicability
  and missing-site checks are J3b; signal consistency is J4. These nested fields remain codec-owned
  and are not added to the composed partial JSON Schema's coverage claim.

- Network: Link/Lane/Connector/reference/geometry keys and version-specific defaults in
  `parse.cpp`; Node/generated keys in `node_codec.cpp`; Street segments/overpasses/cross-sections
  in `street_segment_codec.cpp`. Geometry point and polygon representations differ by object.
- Controls: right-of-way paths/sides, waiting lines, conflict areas, rules, Stop/Yield,
  queue counters and travel-time sections in `parse.cpp`; signal controller/group/program
  shapes in `model/demand/signal_control.cpp` and `definition.cpp`.
- Demand: routes, inputs, intervals, routing decisions and counts in `definition.cpp`
  and `demand_*.cpp`; optional owned catalogs distinguish absence (installed catalog)
  from a present empty override. Owned behaviours need explicit model tags from 21;
  prototype and W74 parameter sets are distinct.
- Zones: exact row shapes; an OD matrix takes periodId **or** startTime/endTime, and
  modeId **or** compositionId. A zone connector takes linkId **or** streetSegmentId/streetSegmentDirection (roadId/roadDirection below 59);
  Street segment targets require 57. See [ZONES_AND_PARKING](ZONES_AND_PARKING.md) and
  [STUDY_PERIODS](STUDY_PERIODS.md).
- Settings: exact map/reference keys and UTM agreement, Macro/Meso settings and numeric
  bounds, named Macro definitions and their settings, study-area nodes/flow source/gate
  flows. References, ID uniqueness, simple polygons and run-readiness remain codec/model
  checks even if structural JSON Schema validation succeeds.

A generated schema needs codec-owned field metadata for requiredness, null handling,
unknown-key policy, version gates and tagged alternatives. The inventory above does not
supply that metadata for every nested field. Network, Link, Lane and Link geometry field metadata are implemented as described below.
Connector and attachment-reference metadata are described below. Other control/demand
field metadata remain separate follow-ups; their semantic validation stays in the codec.

## Generated envelope/background schema (D356)

`projectEnvelopeSchema()` in `document_envelope.hpp` generates a draft-2020-12 schema
from the field metadata used by the native project envelope reader and typed validation.
The CLI prints the composed document schema (including the network extension below)
without a document, Qt, external catalogs or a running editor:

```sh
./build/headless/bin/multra-project-schema > project.schema.json
```

The tool is installed beside `multra-cli`; it accepts only `--help` or no arguments.
It prints JSON directly, preserving the exact integer maximum `18446744073709551614`.
Use an exact-integer JSON parser for those bounds; a binary64-only parser rounds them.
No generated schema file is maintained as another source of truth.

The envelope-only C++ API retains `x-multra-coverage: envelope-background` and
`x-multra-complete:false`; the composed CLI coverage is described below.
The schema covers required root envelope fields, counter limits, the root shape of network
and optional definition, and background fields/ranges. Root/background unknown keys stay
open, as in the codec. Nested network/demand fields, optional features and their version
rules, ID references and run readiness remain unchecked by this partial schema. A valid
schema result alone never establishes that the document can be loaded or run.

Two constraints need the codec even within the covered fields:

- `x-multra-nativeType` records integer-token/unsigned-integer-token requirements. JSON
  Schema treats `17.0` as an integer, whereas the native reader rejects its floating token.
- `pngBase64.maxLength` supplies a necessary character-count bound; the stricter
  `x-multra-maxUtf8Bytes` bound is checked by the codec. A non-ASCII string can fit the
  character count and exceed the byte limit. This validates encoded size, not PNG contents.

Standard validators may ignore these annotations. The native read/validation stages still
check finite doubles and preserve existing error codes and legacy scenario handling.
Desktop `document.schema` continues to return observed shapes; its Qt JSON transport is
not used to carry these exact uint64 schema bounds. `document.validate` remains the way to
check complete documents/patches against the codec in the live desktop workflow.

## Network, Link and Lane extension (D357)

`projectDocumentSchema()` in `network_schema.hpp` composes the stable envelope-only API
with Network, Link, Lane and Link geometry-point metadata from `network_fields`.
`multra-project-schema` now prints this composed schema with no new arguments. Coverage
now also includes the Connector/reference extension below; complete remains false and
desktop observed schema discovery is unchanged.

The generated schema chooses rules from the document's root `schemaVersion` (1 to `kLatestSchema`).
Identical structures share `$defs`, and identical network profiles share conditional version
groups. Reference names are implementation details; consumers follow `$ref`. The same
metadata drives native known-key checks and Link/Lane field reads. Link decoding has its
own file; the later Connector/reference extraction below preserves model geometry algorithms.

Covered structure:

- Network requires id, drivingSide (left/right), links, connectors and signalHeads. Links
  have typed items; Connector items use the extension below, while signal-head items use the extension below.
  Other known Network properties are allowed at their existing versions, with their contents
  unchecked. Street segments/overpasses retain the document's pre-53 refusal even on legacy versions.
- Links require id, geometry and lanes. Geometry uses object points with required numeric x/y;
  lanes have required string id and numeric width. Optional level, displayType, laneOffset,
  name, boundaryMarkings and versioned behaviourType/linkType/streetSegmentId (roadId below 59)/speedLimit (from 60) get their read shapes.
- Level is an integer token within [-1000,1000]; `x-multra-nativeType` records the native-token
  restriction. Marking names come from the existing model formatter. Model defaults supply
  schema default annotations, which do not fill or mutate input documents.
- name may be absent or null; either leaves the model's empty name. Other optional Link
  scalar/array fields reject null when read. Before 7 unknown keys remain additive on
  Network/Link/Lane/points; from 7 their known-key lists are closed.
- behaviourType is read from 21; earlier legacy unknown-field behavior remains. linkType
  is known by the standalone network reader from 21 but rejected by document prechecks
  before 50 and read in the existing later stage. roadId/streetSegmentId stay gated at 53 and 59, speedLimit at 60. Those stage
  boundaries and diagnostic paths are preserved, rather than normalized by the refactor.

This is structural coverage. Nonblank/unique IDs, positive lane widths, lane counts,
geometry validity, marking-count relationships and behaviour/type/Street segment reference resolution
still require model/document validation. The schema can accept a structurally valid empty
geometry or zero width that the codec refuses. Unmapped Node/control/Street segment/demand objects
can likewise pass the partial schema and fail the codec; schema success never establishes
full authoring validity, run readiness or scientific validation.

## Connector and attachment-reference extension (D358)

D358 added Connector/reference coverage; D359 below extends the current composed coverage with SignalHead rows. Complete remains false.
They add versioned Connector rows, their geometry points and from/to LaneReferences.
The reference decoder is also shared by native signal-head reads; their row schema is
added by D359 below. The envelope-only API, CLI arguments and desktop observed
schema response keep their existing contracts.

Connector metadata supplies required id/from/to/geometry, optional lane counts, level,
displayType, name, laneBlend, laneWidths, laneMarkings, laneChangeSide, behaviourType and
generated. The separate Connector reader preserves original decode order and error codes. Geometry-point decoding is shared with Links, without changing geometry calculations.

Version/presence rules:

- References require string linkId/laneId. Before 5 the optional position is fraction of
  lane arclength; from 5 it is station in metres along the Link reference polyline. The
  wrong position key is forbidden even when null or legacy unknown fields are additive.
  Correct position keys reject null. Both keys absent preserve source-end/target-start
  attachment semantics. Legacy conversion/clamping and endpoint normalization still occur
  at the original whole-network migration stage, after Connector and signal-head decoding.
- Counts default to the model's one lane per end; level, displayType and name use their
  model defaults. Native integer tokens and parser bounds [-1000,1000] apply to counts and
  level. Feasible lane counts/ranges are stricter model checks, not inferred schema limits.
- Optional laneBlend/widths/markings are arrays; absent widths/markings stay empty, meaning
  derive from the Links. Element shapes are numeric or the existing marking-name enum.
  Their lengths, physical ranges and geometric relationships remain codec/model checks.
- name may be null and then stays empty. laneChangeSide is known/read from 17, accepts
  left/right or null (null/absence means the existing kerb-side rule). behaviourType is
  known/read from 21 and requires a string when present.
- generated is known from 54 and, when present, must be boolean true; false is represented
  by omission. Before 7 unknown keys remain additive/ignored, including later side/behaviour/
  generated keys. From 7 the version's Connector/reference/point known-key lists are closed.

The schema does not resolve lane IDs, enforce attachment bounds, check endpoint distances,
validate a drivable shape, choose lane ranges or prove traffic/Vissim fidelity. In particular,
no [0,1] limit is inferred for legacy fraction values: existing native migration remains
responsible for their interpretation. Standard integer-valued floats can pass JSON Schema
and fail native integer-token checks, as with the previously covered envelope/Link fields.

## SignalHead extension (D359)

The composed schema/CLI coverage is
`envelope-background-network-link-lane-connector-reference-signal-head`; complete remains
false. SignalHead rows require id, lane (the shared versioned LaneReference), numeric position
and string programId. programId is required even when a controller is supplied; its empty
string is permitted structurally. name and connectorId may be absent/null and then stay empty.
Their schema default annotations do not fill input documents. Unknown-key and generated flag
rules follow the same pre-7 additive/from-54 true-only policy as the other covered objects.

Controller/group reads are conditional, with shared metadata supplying both native decoding
and generated JSON Schema if/then rules:

- Absent/null controllerId leaves controller/group at their model defaults; groupNumber is
  ignored regardless of its type, nullness or presence.
- A non-null controllerId must be a string and requires groupNumber, including when the string
  is empty. No default is inserted for either field. An integer-valued number in native int
  range is required for the group; `1.0` is accepted, unlike integer-token-only level/count
  fields. Non-numbers, fractional/nonfinite values and out-of-range conversion retain the
  original errors. The schema describes mathematical integers and native int bounds.
- These keys were known/read without an explicit schema-13 gate in the existing reader;
  the schema preserves that compatibility instead of inventing a new refusal.

The separate SignalHead reader preserves field/error ordering. Whole-network attachment
migration and pre-13 project signal-program migration still happen in their original stages.
The schema covers pre-migration input structure, not the resulting controller/program data.
Controllers/groups/program references, the semantic program-versus-controller choice, valid
head positions and geometric attachment constraints still require the model/document codec.
Other control/demand row schemas remain separate follow-ups.

## Signal control extension (D360)

The composed CLI coverage is now
`envelope-background-network-link-lane-connector-reference-signal-head-signal-control`;
complete remains false. An absent/null definition remains valid. A present definition object
requires signalPrograms; signalControllers is optional, but explicit null is invalid for either
array. Other definition fields remain open and require their existing codecs.

- Controller rows require text id, numeric cycle/offset and a groups array. Group rows require
  number, greenStart, greenEnd and amber. Both accept optional nullable text name. Their keys
  are closed at every input version, including schemas before 7 and before 13: the existing
  standalone reader never had a schema-13 read gate.
- A group number accepts mathematically integral numbers, including 1.0, in native int range.
  Zero/negative values and duplicate groups remain semantic validation concerns. Empty group
  arrays, cyclic timing, time-step alignment and head-to-group resolution also require the
  existing validators; this structural schema adds no timing or reference claims.
- Controller generated is forbidden before schema 54, even if null; from 54 it must be true.
  The standalone controller reader still accepts generated:true independently of file version;
  parseDocument retains the earlier pre-54 guard and its diagnostic path.
- Legacy programs require text id, numeric offset and a phases array. Each phase requires
  numeric duration and color exactly red/amber/green. Program/phase keys remain open at every
  version. Positive durations and valid cycles remain outside this structural contract.

Shared metadata supplies native type/key reads and schema rules. Controller groups retain
integer conversion and diagnostic order, with generated validation after groups. The program
reader retains duration-before-color diagnostics. Pre-13 project migration stays after definition
and network decoding; bare M0 scenarios retain their programs. The envelope-only schema API,
writer version selection and desktop observed-shape response remain unchanged.

## Right-of-way extension (D361)

The composed CLI coverage adds `-right-of-way` to the D360 coverage identifier; complete
remains false. Network rightOfWay is known/read from schema 14; Stop/Yield rows from 15.
Before schema 7 the whole unknown property is ignored, while schemas 7–13 reject it even
when null. In schema 14 a stopControls property is unknown even when null.

- All four collections (waitingLines, conflictAreas, priorityRules, stopControls) are optional;
  absent/null collections decode as empty. Active non-null collections require arrays. The
  legacy rightOfWay reader itself ignores non-object containers, yielding empty controls;
  schema generation preserves that behavior instead of inventing an object-only rule.
- Waiting lines require id and point; a point requires path and numeric station. Conflict
  areas require id, kind (crossing/merge), first, second and priority
  (firstYields/secondYields/undetermined). Each side requires path, numeric entryStation and
  exitStation, and text waitingLineId. Branching remains a derived display kind.
- Priority rules require id, conflictAreaId and numeric gapTime/headway. Stop controls require
  id, waitingLineId, mode (stop/yield) and a text array conflictAreaIds. These four row types
  accept optional nullable text name. From schema 54 generated may only be true; earlier
  active readers reject the key. Nested objects reject unsupported keys.
- A ControlPathRef reads five optional nullable strings (linkId, laneId, connectorId,
  fromLaneId, toLaneId); the codec checks their meaning later. Its legacy decoder also maps
  non-objects to empty references. Required path fields reject null before that decoder;
  schema rules retain this distinction. Queue counters reuse this same native path reader.

Native reads and generated schemas share the field metadata. Point-before-id errors for
waiting lines and generated-value validation after each row retain their original order.
There is no new geometry or runtime algorithm. Owner/path/line/area resolution, station and
extent validity, positive gap/headway, priority cycles and run-readiness remain existing
model checks. Queue-counter and travel-time-section row schemas remain follow-up work.

## Measurement extension (D362)

The composed CLI coverage adds `-measurements` to the D361 identifier; complete remains
false. Queue counters are known/read from schema 16; travel-time sections from 23; a section's
controlType from 24. Before schema 7 unknown network properties remain ignored; later files
predating these keys reject them even when null. Active network arrays may be absent/null.

- Queue-counter rows require text id and a lines array; optional name accepts text/null.
  Measurement lines read optional nullable referenceId and point. A non-null point requires
  path and numeric station, using the existing shared ControlPoint/ControlPathRef metadata.
  Unsupported keys fail. Non-object measurement lines retain the legacy empty-source decode;
  exactly one usable source, valid references and valid positions remain model checks.
- Travel-time sections require text id and start/end line objects, each with text linkId and
  numeric station. Optional name accepts text/null. From 24, optional controlType accepts
  signalised/unsignalised/null; schema 23 rejects the key even if null. No generated flag is
  accepted on counters, measurement lines, section rows or section lines.
- Measurement-line referenceId is read before point. Section id/name and start/end decode
  before controlType. Native diagnostics and paths remain in that order. The parser delegates
  these readers at the same stages after right-of-way decoding and attachment migration.

Requiredness, null policy, type and known-key rules use shared metadata. Schema definitions
reuse the same control point/path entries for waiting lines and queue counters. No measurement
algorithm, LOS threshold, delay definition, writer version rule or serialized output changes.
Negative/out-of-bounds stations, reversed sections, empty or ambiguous measurement sources,
reference resolution and runtime readiness remain the existing model/evaluation validators.

## Demand and root-feature extensions (D363–D573)

[PROJECT_SCHEMA_DEMAND](PROJECT_SCHEMA_DEMAND.md) documents Routes, VehicleInputs and intervals
(D363), RoutingDecisions (D364), owned compositions with their type-share and interval rows
(D558), owned modes (D559), owned vehicle types (D560), behaviours (D561, D563, D564) and vehicle
classes and link behaviour types (D565). [PROJECT_SCHEMA_FEATURES](PROJECT_SCHEMA_FEATURES.md)
documents the root zone layer (D566), study periods and the study area (D567), the map (D568),
Macro settings and runs (D569), owned trip-rate sets (D570), deterrence sets and cost matrices
(D571), period factors (D572), mode-choice sets with nests and logsum (D573) and procedures with
their steps and feedback (D636). Every slice's
labelled cases are checked against the emitted schema by ctest `schema-labels` (D574).

J7/D418 edits the existing schema-58 `Node.analysis` fields only. Snapshot provenance and
analytical Results are session state, not new project fields or a schema step.
A9 adds only `analysis.modelSource` at 64: closed `kind: micro-demand`, source `revision`,
`projectSha256`, run-second `start`/`end`, explicit `heavyVehicleTypes` (empty means none),
`files[{logicalPath,sha256}]`, and optional nonempty `fallbacks`. Hashes are lowercase SHA-256;
paths/type ids are unique and nonempty, times finite with 0 ≤ start < end. This is historical
provenance, with no live binding or copied geometry/timing. Demand-row/T/PHF Commands clear an
unchanged old claim; Undo restores it. Site-only adjustments retain it. Old files do not migrate.
B41/D422 manual-count windows and row source labels are comparison session state only;
confirmation changes no project bytes, History or schema (65 remains unused).

J4 (D404) and J4T (D416) add no stored field or schema step. Signals use existing controllers,
groups, heads and generated flags; T uses P2 + legs=3. Site timing stays on schema-61 recipes.
Barrier waiting, required phase numbers and NEMA layout/check results are derived, never saved.
B38/D417 reuses the existing Node polygon/generated fields; explicit Fit is a transient Command,
not a stored option or schema step. Older false flags remain false, without a migration.

J5 stores no duplicate Node kind or applied layout. A transition using installed catalog data
keeps its existing recipe/taper fields at 61 (generated Links at 62); only new owned catalog
structure selects 63. Old junction templates still write their earlier shapes and floors.
The J5 review (D407) enlarges only a still-generated transition Node's existing polygon during
Fill, preserving its generated flag; it adds no stored field or schema step.
J6 (D410/D411) reuses existing recipes/catalogs, generated fields and cross-section overrides.
Affected-object previews, corridor sets and inferred pocket-prefix associations are never stored.
J6's catalog form captures the resolved whole catalog: including installed transitions selects
63; junction-only owned data and Node recipes keep 61. Draft/empty/null/zero shapes are unchanged.
B36 (D412) changes only when the existing Node.generated is cleared, never introduces a flag reset.
