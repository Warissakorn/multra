# ROADMAP — MULTRA

Not a schedule: a **sequence**, so that any session can see where it sits and what closes the milestone it is in. Scopes and
gates here are authoritative; the live queue is [NEXT](NEXT.md).

1. A milestone closes **only** when its done-condition is met and its gate has passed. Merged code is not a passed gate.
2. If a milestone must ship incomplete, the missing part is **carved out into a new numbered milestone in this file, immediately**.

| Milestone | State |
|---|---|
| [M0](#m0--vertical-slice) vertical slice | Closed (D369) |
| [M1](#m1--network-editor) network editor | Usability accepted (D49); M1.22, M1.23 and the M1.26, M1.28–M1.30 gates open |
| M2 demand, run, first numbers | Closed (D53, D143); M2.1, M2.7, M2.8 go on |
| M3 right-of-way and driving | M3.2 closed (D625); M3.2.8a.1, M3.2.10, M3.2.13 and M3.3–M3.9 open |
| [M4](#m4--signal-control) signal control | **Current.** Code in; the timing-sheet gate is the owner's |
| [M5](#m5--evaluation-and-reporting) evaluation and reporting | Slices in; M5.1, M5.7 and the gate open |
| M6 calibration and validation | **Gate** open on U and S2 |
| [M7](#m7--desktop-packaging) desktop packaging | Not started beyond CI packages |
| [M8–M12](#m8m12--multi-level-modelling-micro-meso-macro-d145) levels | M9, M10, M12 closed; M8's gate and M11's benchmark open |
| M13 junction capacity · M14 junction templates | Open; owner looks |

## M0 — Vertical slice

**Closed 2026-10-27 by owner ruling (D369, "ผ่าน แบบ A", [evidence](evidence/m0-plausibility.md)).** The smallest thing that is
genuinely a traffic simulator, end to end: two crossing one-way roads, a Connector each way, one fixed-time signal, one vehicle
input per road, Wiedemann-style car-following, a 2D view and a headless run. M0.1, the native C++ migration (D15), is in
([archive](archive/ROADMAP-implemented-2026-10-15.md#m01--native-c-migration-d15)).

**Done when:** `multra-desktop` shows vehicles accelerating, queueing at red, and discharging at green in a way a traffic engineer
recognises as plausible, and CTest proves the same seed produces the same run on a fixed engine/toolchain.

**What reopens it:** a change that moves `multra-cli 42`. `scenario-run-ui` pins `data/scenarios/crossing.json` in the editor to
that baseline: 45 completed trips, mean delay 31.75870154816726 to within 1e-7 (D159 seeding). A bare M0 scenario holds amber as
red, so 1–3 safety clamps per run fall on amber at the line. The unvalidated marker stays (D13).

## M1 — Network editor

The Vissim modelling surface, natively: links are first class, connectors are real objects, junctions are not something the user places.

**Status:** implemented except **M1.22 and M1.23 (open)**, M1.26's gate (open), M1.28's gate (open) and the M1.29 and M1.30 owner looks (open); M1.17 reverted (replaced by M1.18/M1.19, then D80's four-point mouth,
[CONNECTOR_FOUR_POINT_MOUTH](reference/CONNECTOR_FOUR_POINT_MOUTH.md)). **M1 usability accepted by owner ruling on 2026-09-25 (D49)**, after one timed attempt that did not include turn pockets or
an aerial image ([M1_ACCEPTANCE](plans/M1_ACCEPTANCE.md)). M0 plausibility accepted by owner ruling (D369). Carve-outs are filed at their number (M1.3.1, M1.5.1, M1.11.1, M1.12.1–M1.12.3).

**Done when:** an engineer draws a four-leg intersection with turn pockets from scratch, over an aerial image, in under 10 minutes, without reading documentation — and reopening the file gives back exactly what they drew.

**Includes, because D7 makes it non-optional:** left-hand / right-hand traffic as a project setting that actually drives connector and conflict geometry.

### M1.1–M1.21.1, M1.24–M1.27 — Implemented slices

All implemented or closed; status rows: [2026-11-10](archive/ROADMAP-implemented-2026-11-10.md#m1-implemented-slices). Full bodies: [archive](archive/ROADMAP-implemented-2026-10-15.md) (this pass), [ROADMAP-M1-implemented](archive/ROADMAP-M1-implemented.md)
and [ROADMAP-M1.11-M3.1-implemented](archive/ROADMAP-M1.11-M3.1-implemented.md).

### M1.22 — Remaining authoring and interaction requirements

**Open, narrowed by D143 (R8) to what is unbuilt** (checked in code 2026-10-09): Link spline/arc construction and curve parameters; extending and merging Links; reversing a Link that carries references (`reverseLink` refuses one today); shoulders/median/sidewalk display; per-Link driving side (the Network has one); snap priorities and angle constraints; layer locks; a multi-property inspector beyond bulk behaviour assignment (D128); object context menus beyond the demand menu; shortcut customisation and an accessibility pass. Built and no longer listed: History, nudging, rotation, Connector tapers, route-safe reversal, the fixed shortcut set and the Ctrl+K palette. **Gate:** command/reference roundtrips plus both-side gesture tests and keyboard-only owner exercise. Settle the conflicts in SPEC_AUDIT before changing geometry or gestures.

M1.22.1–M1.22.2 (History dock, nudging, rotation) are implemented and do not close M1.22.

### M1.23 — Interchange, document workflow and measured rendering

**Open; CSV object tables and PNG implemented in M1.23.1–M1.23.2.** Native-to-GeoJSON/CSV/PNG exports — "CSV" means the object tables (Links, Connectors, inputs, routes, decisions), as defined by D143 (R8); results CSV is M5's and exists (D104, D141); GeoJSON/OSM/Shapefile import and CRS mapping; recent files/tabs, spatial indexing/culling/LOD and optional renderer acceleration. Competitor-format imports and 3D require an explicit scope revision before implementation; the UTDF export for Synchro and Vistro is that revision, carried by M14 (D386). **Gate:** known-coordinate import/export fixtures, multi-document recovery isolation and a reproducible real-network benchmark. Do not claim 10k/100k-object performance in advance.

- **M1.23.1, authored object table CSV: in** (D365, [OBJECT_TABLE_CSV](reference/OBJECT_TABLE_CSV.md), OC1–OC6).
- **M1.23.2, authored network PNG: in** (D367, [NETWORK_IMAGE](reference/NETWORK_IMAGE.md), PI1–PI5).

Windows evidence and owner acceptance stay separate; M1.23 stays open for its other work and full gate.

### M1.26–M1.27 — Carriageway demand, per-lane shares, optimization · **M1.27 closed; M1.26 implemented, gate open**

M1.26: a route names Links and Connectors, compiled per lane (M1.26.1 `laneShares`, D32). M1.27:
build/redraw/engine optimization. **Gate still open for M1.26** (D143 R5): keyboard-only
equivalents of the route and vehicle-input gestures.

### M1.28 — OSM map background (owner request 2026-10-12)

**Implemented; gate open.** A raster XYZ background on the editor camera with a fixed WGS84 UTM reference (schema 29), bounded
caches and offline country/province selection. Contract: [MAP_BACKGROUND](reference/MAP_BACKGROUND.md); plan:
[OSM_BACKGROUND](plans/OSM_BACKGROUND.md). No automatic road import or offline archive. **Gate:** MAP1–MAP9 automated/platform
evidence and MAP10, owner alignment and responsiveness on a real study.

### M1.29, M1.30 — Owner looks carved out of the sitting (D201, D602)

**Open, owner.** Listed in [the Windows sheet](plans/OWNER_SITTING_WINDOWS.md#older-looks); each closes on the owner's yes on Windows.

## M2 — Demand, run, first numbers · **CLOSED** (gate passed, D53; closed by D143)

Vehicle inputs per interval, compositions, turning proportions; Run gives delay and queue per movement.
**Done when** the M1 intersection with counted volumes produces a delay table — met. **Gate:** the
owner's pre-registered real study (D8, D38, D51–D53; C1 only, C2/C4 withdrawn), passed as *not
disproven* on 2026-09-25 ([M2_GATE](plans/M2_GATE.md)). M2.1, M2.7 and M2.8 continue as open
sub-milestones and do not reopen M2. Slice status rows: [2026-11-10](archive/ROADMAP-implemented-2026-11-10.md#m2-slices). Gate text and slice bodies: [archive](archive/ROADMAP-implemented-2026-10-15.md).

### M2.1 — Link/lane/Connector behavior and demand extensions

**Open.** Vehicle-owned desired speed versus Link limits, distributions, inheritance, road classes,
lane types/restrictions, partial/dynamic routing decisions. Persistence must not imply runtime
support. A desired-speed distribution curve on the vehicle type is implemented (B-5, D229,
[SPEED_DISTRIBUTION](reference/SPEED_DISTRIBUTION.md)); it is not validated. **Gate:** validated distributions and references, deterministic sampling, old seed
fixtures unchanged with defaults, observable runtime effects for every exposed parameter.

#### M2.1.3 — Recognition at an authored station · **In progress** (D119)

Schema 20 and the [station contract](reference/POSITIONED_ROUTING.md): passage-time selection,
discrete recognition boundaries, legacy opt-in. Automated platform checks and the owner's look are
separate gates. Multiple points on one Link and partial/dynamic routing are outside this slice.

### M2.7 — Signal heads by pointer; fixed-time Signal Controllers · **Open** (owner request, made before M2.6)
M2.7a (head = stop line, placed at the pointer's station, D47; by Ctrl+right-click since D84) and M2.7b (controllers, signal groups, schema 13, D48) implemented 2026-09-25, before the gate. The owner's use in M2.6 was to close it; `plans/M2_GATE.md` does not record whether that use met the done-condition. Detail and done-condition: [`plans/M2_PLAN.md`](plans/M2_PLAN.md) §4.

### M2.8 — Demand correctness and authoring improvements · **In progress**

Owner requested Demand-only improvement on 2026-10-05.
[DEMAND_IMPROVEMENT.md](plans/DEMAND_IMPROVEMENT.md) specifies validation, lossless and
explicit interval editing, and compiled preview (slices 1–4, PR #106). Slice 5 adds
[schema-18 project catalogs and editing](reference/DEMAND_CATALOGS.md); slice 6 adds
[schema-19 time/type rules](reference/DEMAND_TIME_TYPES.md). D142 (2026-10-09, schema 26) lets an
input take its volume from its entry decision's turning counts (owner's answer to O10's count-sheet
item; [§7](plans/DEMAND_IMPROVEMENT.md)). Existing M2 gate remains
observed; this extension needs its own automated and owner UI checks. Reporting,
LOS, warm-up and multiple-seed summaries belong to M5.

## M3 — Right-of-way: conflict areas and priority rules

**The right-of-way model an engineer controls.**

- Conflict areas as **editable input**: at each conflict point, choose which movement yields, or make it undetermined.
- Priority rules with real **gap time and headway in seconds and metres**.
- Stop and yield control.
- Signal heads placed **anywhere on a link**, not only at a stop line.

**Done when:** an unsignalized T-junction with a minor-road left turn produces plausible, tunable minor-road delay that responds correctly to changing the gap time.

**Preparation (2026-09-24):** [M3_PLAN.md](plans/M3_PLAN.md), [M3_CONTRACT.md](reference/M3_CONTRACT.md) and [M3_ACCEPTANCE.md](plans/M3_ACCEPTANCE.md) specify the ordered work and evidence. Written before M2.6; the M2 gate passed on 2026-09-25 (D53) and runtime work began with M3.2.2a (D54). Interior signal positions already worked in the model/runtime; M3.2.6a (D64, A21) audited the authoring/interaction path rather than adding a second signal-position mechanism.

### M3.1 — Merge priority by gap time and headway

**Implemented, and it does not close M3** — derived merge priority by gap time and headway (`PriorityRule`). M3's done-condition is not met by this milestone. Body in [`archive/ROADMAP-M1.11-M3.1-implemented.md`](archive/ROADMAP-M1.11-M3.1-implemented.md).

### M3.2 — Lane changing and crossing-conflict control

**Closed by the owner's ruling, 2026-11-23 (D625, "ตกลง").** Met: the M3 owner exercise M3.2.7d (D612); controlled merges and crossings (A01–A61); diverges (A62–A70, D622–D624, owner item 54); the congestion/no-overlap regression and deterministic replay (A25, A64, A66, A70). Carved and still open, each on its own gate: M3.2.10 and M3.2.13 (owner looks), M3.2.8a.1 (clamps), M3.4 (lane-change refinements), calibrated gap acceptance in M6. The not-yet-validated marker stays. Explicit priority rules/conflict areas, lane-change distances/emergency stopping and cooperation. By D143 (R7), calibrated gap acceptance moved to M6 and the M3.2.8c remainder to M3.4; M3.2 closed on the M3.2.7d owner exercise and its gate rows. The diverge rows are written (A62–A70, D622, D623): A64 failed (bodies overlapping inside a split) and passes since D623, which enforces red-red branching; the owner's Windows look passed (item 54, "สมจริง", 2026-11-23). Specify signal/right-of-way interaction without disabling collision constraints; account explicitly for any removed blocked vehicle. **Gate:** controlled merges, diverges and crossing conflicts, congestion/no-overlap regression, deterministic replay and the M3 owner exercise; scientific claims remain gated by M6.

#### M3.2.1–M3.2.9 — Ordered implementation slices

Contracts: [M3_PLAN](plans/M3_PLAN.md), [M3_CONTRACT](reference/M3_CONTRACT.md),
[M3_8_CONTRACT](reference/M3_8_CONTRACT.md), rows in [M3_ACCEPTANCE](plans/M3_ACCEPTANCE.md).
The full slice table (scope, evidence files, platforms) is in [archive](archive/ROADMAP-implemented-2026-10-15.md#m321-m329--ordered-implementation-slices).
M3.2.7 alone did not close M3.2 (D625 did); the not-yet-validated marker remains.

| Slice | Status |
|---|---|
| M3.2.1 contracts · M3.2.2a–c (D54–D56) · M3.2.3a–c (D57–D59) · M3.2.5a/b Stop/Yield (D62, D63) · M3.2.6a–c signal positions and queue counters (D64, D65) | Implemented 2026-09-25 |
| M3.2.4a–c conflict-area editor and automatic areas (D60, D61, D68, D72, D84, D86) · M3.2.4d/f measured overlaps and mouth continuation (D115, D117, D118) | Implemented; owner look carved to M3.2.10 (3) and M3.2.13 (3) |
| M3.2.4e merge admission over the full mouth overlap ([MERGE_MOUTH](reference/MERGE_MOUTH.md), D593), then M3.2.12 derived stop positions and a Stop line tool ([STOP_LINES](reference/STOP_LINES.md), D591) | M3.2.4e **implemented** (MM1–MM7); M3.2.12 **implemented** (D594–D595, SL1–SL8); Linux only; the owner's look on Windows carved to M3.2.13 (4) |
| M3.2.7a–c T-junction evidence (D66, D67) | Implemented |
| M3.2.7d owner exercise (§3, Windows) | **Passed on attempt 2 (owner, 2026-11-21, D612)**; attempt 1 (2026-11-18) failed at step 1: merge waiting lines inside the joined lane (M3.2.4e), [A2](archive/OWNER_SITTING-2026-12-27.md) |
| M3.2.8a commitment (D69) · M3.2.8b mandatory lane change (D71) · M3.2.8c routing-decision changes (D93) and cooperative braking (D90) | Implemented |
| M3.2.8c discretionary changes (D95) and hold (D101) | Implemented and **off** (D102); remainder moved to M3.4 |
| M3.2.9a–h lane correspondence and Connector ends (D73–D80, D106, D107) | Implemented; the D80 look carved to M3.2.10 (4) |
| M3.2.11 lane locks at dead ends (D578): a wait into a standing queue holds the lane to the run's end (study ratchada-latphrao: 82 waiting, longest 3,411 s) | **Done (D582)**; owner chose A then B (B50); LL1 fixed a dead end past the point of no return (D579); A: `entryLanes`, schema 77 (D580); B: `missedExitAfter`, schema 78 (D581); [LANE_LOCKS](reference/LANE_LOCKS.md) |

### M3.2.10, M3.2.13 — Owner looks carved out of the sitting (D201, D602)

**Open, owner.** Listed in [the Windows sheet](plans/OWNER_SITTING_WINDOWS.md#older-looks); M3.2 closed without them (D625).

### M3.2.8a.1 — Remaining moving merge and source-clearance clamps

**Open (D105, D108).** [history](archive/ROADMAP-implemented-2026-12-27.md), [D105–D258](archive/ROADMAP-implemented-2026-10-27.md#m328a1-clamp-history-d105d258).

- **In:** source first-step clearance (D108); the give-way stop (D240); `clampRules` (D251, D258); one stop law at lines and
  behind standing vehicles for every model ([LINE_STOP](reference/LINE_STOP.md), [LINE_QUEUE](reference/LINE_QUEUE.md),
  [PROTOTYPE_QUEUE](reference/PROTOTYPE_QUEUE.md), [REACTION_STOP](reference/REACTION_STOP.md),
  [STOP_PROFILE](reference/STOP_PROFILE.md); D651–D667), always on since D677; late clamps traced (D725–D737).
- **Off:** `joinAnticipation` (D255).
- **Open:** source clearance, and the clamps listed in [coarse-dt-clamps](evidence/coarse-dt-clamps.md).

**Scope:** how a minor approaching a merge anticipates the shared leader's standstill buffer before its span appears, and how a
source insertion fits its first acceleration step into a small positive clearance. The 1 m derived setback (D50), the buffer and
the maximum deceleration change only by an explicit new contract; counts fall by better motion, with every event still reported.

**Gate:** contract and failure-first regression cases before code; every remaining cause traced; no body/swept crossing overlap or
unreported excessive braking; accounting and same-build replay; before/after movement comparison over at least 40 seeds.

### M3.4 — Lane-change behaviour refinements

**Open; carved out of M3.2.8c by D143 (R7), extended by D177** ([review](audits/DRIVING_BEHAVIOUR_REVIEW.md) §3 F–G). [history](archive/ROADMAP-implemented-2026-12-27.md).

| Item | Contract | State |
|---|---|---|
| Lane-change duration, a between-lanes state | [LANE_CHANGE_DURATION](reference/LANE_CHANGE_DURATION.md) (D204, BA48–BA53) | Slice 1 in (D206); swapping pairs, lines and straddlers (D207–D210) |
| Keep to the kerb lane | [OVERTAKING](reference/OVERTAKING.md) (D213, BA64–BA71) | Slice 1 in (D215) |
| Lane-change distance | [LANE_CHANGE_DISTANCE](reference/LANE_CHANGE_DISTANCE.md) | Slice 1 in: a fixed 200 m (D806) |
| Overtaking by choice, route (i) after LC2013 | [OVERTAKING_INCENTIVE](reference/OVERTAKING_INCENTIVE.md) (D815–D817) | In, and on in the shipped default behaviour (D841); 5 % cap on signal approaches (D839) |
| Vehicles without a route | [ROUTELESS_CHANGES](reference/ROUTELESS_CHANGES.md) (D796) | In (D822–D830); closed (D832) |
| Weaving and gap seeking | [WEAVING_FIXTURE](reference/WEAVING_FIXTURE.md), [GAP_SEEKING](reference/GAP_SEEKING.md), [LATERAL_LAB](reference/LATERAL_LAB.md) | In (D449–D459, D722–D724); times and capacity wait for data |
| Vissim's cooperative lane change; minimum headway and safety-distance reduction; politeness; zipper merging; blocking timeout | — | Open |

Keep-left is the default bias on left-hand-traffic networks, held in a behaviour key (D178). **Gate:** contract and failure-first
rows per item in the lane-change lab (D98), then acceptance fixtures; prototype baselines change only by a recorded decision.

### M3.5 — Perception, reaction and attention

**Open; carved by D177** ([review](audits/DRIVING_BEHAVIOUR_REVIEW.md) §3 A–C, K). [history](archive/ROADMAP-implemented-2026-12-27.md).

- **In:** M3.5.0, [PERCEPTION](reference/PERCEPTION.md) (D179, BA30–BA38): one bounded observation per vehicle and tick,
  look-ahead with multi-anticipation, look-back with a rear time-to-collision test, and the reaction-time FIFO (D181–D185);
  visibility at conflict areas ([VISIBILITY](reference/VISIBILITY.md), D607); lack of attention at green
  ([START_UP](reference/START_UP.md), D608).
- **Open:** driver classes as correlated hashed traits; the rest of the mirror checks and attention.

**Gate:** contract and failure-first rows; with every key unset, runs are byte-identical (BA18); no fidelity claim before M6.

### M3.6 — Speed control: turning, curves and speed areas

**Open; carved by D177** (review §3 D–E). **Curve speed contract written** ([SPEED_CONTROL](reference/SPEED_CONTROL.md),
D211, rows BA56–BA63); **slice 1 implemented** (D212, [evidence](evidence/curve-speed.md)); no value ships (D178). Reduced-speed areas by type, desired-speed decisions,
turning speed from Connector curvature, speed-dependent acceleration and grades. It delivers
M2.1's "desired speed versus Link limits" item rather than duplicating it. **Gate:** contract and
failure-first rows (curve speed bound, unset byte-identical); turning speeds measured in M6.

### M3.7 — Lateral behaviour: two-dimensional occupancy

**Open; carved by D177** (review §3 H, §4). [history](archive/ROADMAP-implemented-2026-12-27.md).

- **In:** M3.7.0, [LATERAL](reference/LATERAL.md) (D180, BA39–BA47): lateral offset and width in core, spans with lateral extent,
  rectangle tests, motion, admission, crossing, zone occupancy and display (D187–D189, D202, D203).
- **Open:** a desired lateral position for every vehicle (M3.7.1; riders have theirs in M3.8), speed-dependent lateral distance,
  overtaking inside a wide lane, position by turning direction and swept-body clearance.

**Gate:** contract and failure-first rows; a lane-based scenario keeps every vehicle centred and replays byte-identically; no
overlap in 2D at any tick; a product writer of lateral targets runs.

### M3.8 — Motorcycles and lane sharing

**Open; core scope since D177** (answers R3/D143; review §3 I). [history](archive/ROADMAP-implemented-2026-12-27.md).

- **In:** [MOTORCYCLES](reference/MOTORCYCLES.md) (D745, BA288–BA299): filtering and lane sharing by one lateral-target rule past
  a slow leader, and a desired position in the lane; the keys at schema 89 (D748), the tick (D749, D752), the
  [lab](reference/MOTORCYCLE_LAB.md) and the dialog's fields (D751; the owner's look passed, D763); a cited rider preset, not
  auto-loaded (D757–D761).
- **Open:** advanced stop lines, smaller accepted gaps, and PCU values handed to M10.

Values start from cited published standards, flagged uncertain; the owner's later research and M6 replace them through data (D178).
**Gate:** contract and failure-first rows, then M6 measurements of motorcycle discharge and PCU before any result is reported as
more than not-yet-validated.

### M3.9 — Intersection behaviour extensions

**Open; carved by D177** (review §3 J). Seeded per-driver critical gaps and follow-up times
(values from M6, R7), turn on red for marked movements, U-turn slots and median openings,
anticipating a turning leader, and an amber probability model as an option beside D147 (M4.2
is not reopened). Its place, eighth in the order, is accepted (D178). **Gate:** contract and failure-first rows per item; legacy random stream untouched.

### M3.3 — Driving behaviour library and models

**Open: calibration and the owner's visual review.** [history](archive/ROADMAP-implemented-2026-12-27.md); [delivery rows](plans/DRIVING_BEHAVIOUR.md),
[interface](reference/DRIVING_BEHAVIOUR.md).

| Slice | State |
|---|---|
| M3.3.0 contracts | D120 |
| M3.3.1 discharge observer, type selection, passage tracking | In (D121–D125, [DISCHARGE](reference/DISCHARGE.md)) |
| M3.3.2 library, class/road assignment, prototype selection, dialog | In (D126–D128); owner visual review open |
| M3.3.3a W74 | In, schema 25 (D129, D135–D139, [W74](reference/W74.md)); a cited preset, not auto-loaded (D176) |
| M3.3.3b W99 | In, schemas 85–86 (D637–D650, [W99](reference/W99.md)) |

Neither model is validated. M0/M6 gates and legacy baselines are unchanged.

### M3.3.4 — Behaviour Lab (D165)

**Status:** implemented 2026-10-14, Linux only ([contract](reference/BEHAVIOUR_LAB.md), rows
BL1–BL12): Simulation → *Behaviour Lab…* follows one vehicle round a stadium ring it laps
indefinitely (core circuit routes), with live retune of the prototype focus/traffic parameters and
a restart on road or vehicle-count changes. D166 adds the default Urban circuit (straights, curves,
signalised crossings and left turns, cross-traffic loops) and a heading-up camera. **Gate:** the owner's look (tune a behaviour, watch it
take effect without a reset, Apply to the project and Undo) and native CI on Windows. A
development bed: it closes no M0/M3/M6 gate and validates nothing. Later slices: W74 and the
lane-change fields in the panel; lane changes on a circuit need a wrap rule of their own first.

## M4 — Signal control

Controllers, signal groups, programs, fixed-time and actuated, detectors, ring-barrier.

**Done when:** an eight-phase two-ring, two-barrier plan is built from a real timing sheet in under 8 minutes with zero validation errors, and runs.

### M4.1 — Detectors and controller integration

**Open: the owner's timing-sheet exercise remains** ([L2](plans/OWNER_SITTING_WINDOWS.md#l--detectors-and-actuated-signals-m41-d853d861)). [history](archive/ROADMAP-implemented-2026-12-27.md).

- **In:** detectors and single-ring actuated control in the engine, the project, the editor and the outputs (A1–A4, D853–D856,
  [SIGNAL_ACTUATION](reference/SIGNAL_ACTUATION.md)); two rings (B1.1–B1.4, D858–D861, [SIGNAL_RINGS](reference/SIGNAL_RINGS.md));
  a detector's delay (D868); protected-permitted turns (D869, [PERMITTED_TURNS](reference/PERMITTED_TURNS.md)); a second maximum
  by time of day (D870).
- **Open:** adaptive logic and external-control interfaces, which need explicit protocols and deterministic recorded inputs, with
  no wall-clock dependency in core.

**Gate:** passage/occupancy/aggregation fixtures, controller state-transition tests, dangling-reference cleanup and the M4 real
timing-sheet exercise.

### M4.2 — Amber stop-or-go

**Implemented 2026-10-09 (D147, [AMBER](reference/AMBER.md), [gate evidence](evidence/m4.2-amber.md)); the owner closes it.**
Carved out by D143 (R2): D36 ran amber as red, which biased every signalised delay an M5 table reports. **Gate:** analytic amber
fixtures, both outcomes (AM1–AM8, in); before/after over at least 40 seeds (D88, in); same-build replay (in). The cited `w74`
preset stays out of the auto-loaded catalog and gets no `amberDeceleration` until this milestone is revisited (D201, B13).

## M5 — Evaluation and reporting

The reason the whole project exists (`PROBLEM.md` §4). Slices in [M5_PLAN](plans/M5_PLAN.md)
(D130). **Implemented:** M5.2 batches and 95 % CI (D131), M5.3–M5.6 (D132–D134, D141), M5.8
scenario comparison (CLI D148, editor D149), M5.9 cool-down (D146). **Open:** M5.1, M5.7 owner
rehearsal, and the M5 gate.

- Movement-level delay, LOS, queue length, travel time.
- Multi-seed batch runs with means and confidence intervals.
- Scenario comparison: base, with-project and mitigated on one seed list (M5.8, D143 R1).
- Report tables that go into an impact study without passing through a spreadsheet.
- LOS thresholds as swappable per-jurisdiction data, never compiled in.

**Done when:** one intersection, ten seeds, one command → a movement-level LOS table with confidence intervals, ready to paste into a report.

### M5.1 — Additional network objects and evaluated outputs

**Open.** Evaluation nodes/stop lines, movement measurements/overlays and reports. [history](archive/ROADMAP-implemented-2026-12-27.md).

- **In:** Nodes as evaluation objects, S0 of M8–M12 ([NODES](reference/NODES.md), D259–D265, D278, D288–D290): membership, per-turn,
  leg and Node delay, queues and letters in run, batch and comparison outputs, Suggest nodes, Results → Nodes. S0.4 moved to S3 (D272).
- **Moved out:** transit stops, crosswalks and multimodal behaviour to *Later* (D143, R8); parking to M8 (D145).

**Gate:** event-accounting and known analytical scenarios, reference cleanup and multi-run output checks. Completed-trip delay stays
distinct from HCM control delay/LOS.

## M6 — Calibration and validation · **GATE**

**Done when:** the engine reproduces published benchmark results — capacity and delay for a signalized approach, gap-acceptance capacity for an unsignalized minor movement — within a stated tolerance, and the tolerance is published in the docs and shown in the app.

**This is a hard gate.** Numbers from an unvalidated engine must never reach a regulator. Until M6 passes, every results screen carries a permanent "not yet validated" marker.

**Open on U, and on S2 at `x` 0.85.** Benchmarks were chosen before any engine figure ([options](evidence/m6-benchmark-options.md), D143 R2, D505)
and the tolerance set before any run (D516): the mean over seeds 42–81 within S1 ±5 %, S2 ±15 %, U ±15 % of the reference.
M6's verdicts are the runs on the current engine ([m6-rerun](evidence/m6-rerun.md), D739, D740); the first runs are [history](archive/ROADMAP-implemented-2026-12-27.md).

| Kind | Result |
|---|---|
| S1-a saturation flow, S1's whole gate (D720) | **Pass:** 1,895 veh/h |
| S2-c delay against the FCTL queue | **Pass:** 3 of 3 |
| S2-b, S2-a delay against HCM `d1 + d2` | 3 of 4 each; both miss at `x` 0.85 |
| U-c, U-a minor-movement capacity | 2 of 5; 0 of 5 |
| S1-g NGSIM Peachtree, shown only (D742, D743) | 1,876 against 1,773 veh/h (+5.8 %) |

The misses stand as known deviations of the uncalibrated engine: no calibration on M6's own data (D544); a pre-registered sweep
measured the levers (D545). Calibration waits for independent data (R7, Q4 (d)). Calibrated gap acceptance (moved from M3.2 by R7) is validated here.

## M7 — Desktop packaging

Offline install, native file dialogs, no server required.

**Done when:** a non-technical user installs from a single file on Windows and macOS, opens a project by double-clicking it, and works with no network connection.

> The Qt desktop now exists from M0.1 (D15), with an automated controls smoke test.
> M7 still owns installers, clean-machine deployment, platform integration and file
> associations on Windows/macOS. A developer executable does not close M7.

## M8–M12 — Multi-level modelling: Micro, Meso, Macro (D145)

**Booked by the owner on 2026-10-09.** Design, decisions and slices: [MULTI_LEVEL_MODELLING](plans/MULTI_LEVEL_MODELLING.md).
One authoring network and one demand compile to three views; each engine imports nothing; every
result of every level carries the not-yet-validated marker until that level's M6 benchmark
passes (Micro's may close before M10 and M11, D505). Each slice begins with its contract and acceptance rows.
**Equal weight (D378):** open level work follows the study chain ([PROBLEM](PROBLEM.md) §3); hybrid meso–micro is not booked (B26).
**Amended 2026-10-15 ([D175](decisions/RECORD-D001-D199.md#d175), [workflow](plans/MULTI_LEVEL_WORKFLOW.md)):**
stages S0 Node (merging M5.1's evaluation nodes) and S1 StudyPeriod + PCU come before M10.1;
Street segments with cross-section templates replace centreline-only Links; M12's stored cut becomes a
run-time cut over a study area. M9–M11 keep their engine scopes and gates; no gate moves.
**Stages S1, S3, S4, S4.5 and S5 are complete** (D266–D270, D303–D317, D323–D332, D338); no milestone gate changes. Status lines: [2026-11-10](archive/ROADMAP-implemented-2026-11-10.md#m8m12-stages), slice bodies: [archive](archive/ROADMAP-implemented-2026-10-27.md#m8m12-s3-s4-s45-and-s5-slices).

### M8 — Zones, OD matrices and parking lots

**Code complete; gate open.** Contract [ZONES_AND_PARKING](reference/ZONES_AND_PARKING.md) (D153);
M8.2 codec/commands (D154), M8.3 OD → routes (D155), M8.4a/b lot runtime and authored lots
(D156, D157), M8.5 lot report (D160), M8.6a/b zone tools, OD table and lot UI (D161, D162); owner
answers D158. The gate waits on a development-access study run by the owner and the owner's look
(sitting C8, C9). **Street segment demand follow-ups D340–D342 implemented** (RD30–RD34, MR1–MR7; Micro requires generated Link targets; [archive](archive/ROADMAP-implemented-2026-10-27.md#m8-road-demand-follow-ups-d340d342)). No milestone gate changes.
**Done when:** a development-access study runs from a zone OD matrix through a capacity-limited
lot; a full lot produces a gate queue and never deletes a vehicle; older files load
byte-identical; editor tools and the OD table ship in the milestone.

### M9 — Dynamic assignment (Micro)

**Closed by the owner's ruling, 2026-12-02 ([D719](decisions/RECORD-D600-D799.md#d719), "ปิด M9").** A1–A3 ([DYNAMIC_ASSIGNMENT](reference/DYNAMIC_ASSIGNMENT.md), D549) and A2b (placed and positioned decisions, D551) implemented; gate rows re-run 5/5; the Results page look passed (C17). The not-yet-validated marker stays. Iterative between-run path-cost loop (MSA) over the existing routing decisions;
costs in a separate file with provenance; convergence reported. En-route rerouting is excluded.
**Done when:** an analytic two-route fixture converges to its equilibrium split within the stated
tolerance; same inputs give the same bytes; non-convergence is flagged.

### M10 — Macro four-step model

**Closed by the owner's ruling, 2026-12-10 ([D787](decisions/RECORD-D600-D799.md#d787), "ตามแนะนำ").** MA15 reproduces Sheffi's Table 5.4 on the printed Figure 5.1 (D786); the hand fixtures and data-owned parameter sets pass; the looks passed (item 42). The not-yet-validated marker stays. Macro network compile with link types and volume-delay functions as data; static user-equilibrium assignment; trip generation, gravity distribution with Furness balancing, multinomial-logit mode choice; skims, select-link, Results and Export. Owner's B7 answers (D158, D272): BPR 0.15/4 default with a local override, doubly-constrained gravity with HBW/HBO/NHB, modes car/motorcycle/bus/truck, 0.01 % relative gap. **Done when:** assignment reproduces a published test network's equilibrium within a stated relative gap; each step passes a hand-computed fixture; parameters swap with no code edit. Slice history: [archive](archive/ROADMAP-implemented-2026-11-10.md#m10).

| Slice | Contract | Implemented | Open |
|---|---|---|---|
| M10.1 network and assignment | [MACRO_NETWORK](reference/MACRO_NETWORK.md) (D271, D272) | Link types and graph (D273); multi-class Frank–Wolfe (D274); run settings, outputs, `--macro` (D275); Run Macro, links table, link-type editor (D277); MA15 on Sheffi's Table 5.4 (D294); named run definitions, schema 56 (D339) | Closed (D787) |
| M10.2 trip generation | [TRIP_GENERATION](reference/TRIP_GENERATION.md) (D468, D469) | G1 engine, run, outputs, `--trip-generation` (D470); G2 owned rate sets at schema 66, zone attributes, the page (D471) | The owner's Windows look passed on #169, 2026-12-09 (item 42) |
| M10.3 trip distribution | [TRIP_DISTRIBUTION](reference/TRIP_DISTRIBUTION.md) (D472) | D1 engine, skim, outputs, `--trip-distribution` (D473); D2 owned deterrence sets and cost matrices, schema 67 (D474); singly constrained purposes (D475, D476); D4 destination-constrained, schema 72 (D482) | — |
| Procedure sequence | [PROCEDURE_SEQUENCE](reference/PROCEDURE_SEQUENCE.md) (D483) | P1, schema 73, `--procedure` (D484); P2 dialog and Procedure page (D485); feedback F1–F2, schema 75 ([PROCEDURE_FEEDBACK](reference/PROCEDURE_FEEDBACK.md), D547) | The owner's Windows look passed on #169, 2026-12-09 (item 42) |
| M10.4 mode choice | D477, [NESTED_LOGIT](reference/NESTED_LOGIT.md) (D480) | E1 (D478); E2 owned sets, the page, Write OD matrices (D479); N1 nested logit, schema 71 (D481); logsum composite into distribution, schema 76 ([MODE_CHOICE_LOGSUM](reference/MODE_CHOICE_LOGSUM.md), D548) | The owner's Windows look passed on #169, 2026-12-09 (item 42) |

### M11 — Meso engine

**Open; the gate waits on a Meso benchmark (rule 4).** Link-transmission model (owner, D158), signals and priority as capacity, spill-back, M9's assignment loop reused. **Done when:** analytic queue and shockwave fixtures pass; spill-back blocks the upstream link at storage capacity; same seed gives the same bytes. Slice history: [archive](archive/ROADMAP-implemented-2026-11-10.md#m11).

| Slice | Implemented | Open |
|---|---|---|
| M11.1 contract · M11.2 graph | [MESO_NETWORK](reference/MESO_NETWORK.md) (D291), owner choices 1a–7a (D292); the Meso graph, `jamDensity`, `mesoSettings`, schema 52 (D293; ME1–ME2) | — |
| M11.3a–b demand | Routes, static decisions and OD routes as Meso paths (D295; ME12–ME16); routeless inputs and placed decisions through Micro's expansion (D296; ME17–ME19) | — |
| M11.3 node and link models | Tampère et al. 2011 node model (D297; ME20–ME23); Yperman 2007 link model, `loadMeso`, spill-back (D298); signals as averaged green (D299; ME7, ME26, ME27) | Conflicts inside a Node deferred (`MESO_PRIORITY_IGNORED`) |
| M11.4 run and outputs | `runMeso`, outputs by slice in PCU, `--meso`, Run Meso, the Meso links tab (D300; ME10, ME11); a turn's free-flow lag (D301; ME28) | — |
| M11.5 assignment | [MESO_ASSIGNMENT](reference/MESO_ASSIGNMENT.md) (D550); S1: M9's loop on Meso, `--dynamic-assignment --meso` (MA1–MA8); placed decisions (D551, MA9) | — |
| M11.6 benchmark | Option sheet (D302, [meso-benchmark-options](evidence/meso-benchmark-options.md)); B23 answered: Boyles et al. 2025, Daganzo secondary (D315) | Waiting on the copy |

### M12 — Multi-resolution subarea workflow

**Closed by the owner's ruling, 2026-12-10 ([D785](decisions/RECORD-D600-D799.md#d785), "ปิด M12").** R1 CLI report and R2 Cross-level page ([SUBAREA_CONSISTENCY](reference/SUBAREA_CONSISTENCY.md), D553, D554, D784); gate rows re-run 6/6; the look passed (C18 on #170). The not-yet-validated marker stays. S5's cut run in M11 and Micro with a cross-level
consistency report. **Done when:** one cut runs at both finer levels with recorded provenance and a reported volume comparison.

### M13 — Analytical junction capacity (HCM 7, D370)

**Open.** A deterministic, flow-based method on the Node that serves Micro, Meso and Macro and is not a fourth level (D378). Contract [NODE_ANALYSIS](reference/NODE_ANALYSIS.md), owner choices answered (D371). **Done when:** A1's rows NA1–NA8 pass, with every other level's bytes unchanged and the marker and method label on every result. Slice history: [archive](archive/ROADMAP-implemented-2026-11-10.md#m13).

| Slice | Implemented | Open |
|---|---|---|
| A1 | HCM 7 Ch. 19, pretimed protected exclusive lane groups, schema 58, `--node-analysis` (D372; NA1–NA8) | — |
| A2 | Shared lane groups, critical v/c, back of queue (D373, D374; NA9–NA14) | — |
| A3 | Permitted and protected-permitted turns ([NODE_ANALYSIS_A3](reference/NODE_ANALYSIS_A3.md), D375–D377; NA15–NA20) | Permitted l+sl, lr and one-lane layouts; permitted queues |
| A9, editor half (J7) | Input form, current-snapshot analysis, Results and CSV (D418; JT12), approved at `fe827c8` | — |
| A9, Fill from model and Micro comparison | [NODE_ANALYSIS_MODEL](reference/NODE_ANALYSIS_MODEL.md), schema 64 provenance (D419–D422; NA24–NA30) | Awaits owner review |
| A4–A8 | Outlined (NODE_ANALYSIS §12) | Stop control, timing proposals, roundabouts, actuated control ([A8](reference/NODE_ANALYSIS_A8.md), in: D872–D875); A4 unselected |

### M14 — Junction templates and UTDF export (D386, D387)

**Open; the junction slices are complete, UTDF waits on the owner.** The owner's HCM-first workflow (D387: no builder tool): Street segments crossing make Nodes; a junction template generates pockets, lane-assigned Connectors, right-of-way and NEMA-numbered signals; transition templates join different cross-sections; a UTDF export for Synchro 12 and Vistro 2026 (imports stay out). Contracts [JUNCTION_TEMPLATES](reference/JUNCTION_TEMPLATES.md), [UTDF_EXPORT](reference/UTDF_EXPORT.md) (D387, D388). **Done when:** rows JT1–JT20 and UT0–UT9 pass, and the owner's UT10 round trip imports the fixture into both programs with geometry, lanes, volumes and timing matching the sheet. Slice history: [archive](archive/ROADMAP-implemented-2026-11-10.md#m14).

| Slice | Implemented | Open |
|---|---|---|
| SR · J1 · J2 | Road renamed Street segment (D389); posted speed on the Link, schema 60 (D390); kerb and far pockets with measured taper and storage (D391, D392; JT3–JT4) | — |
| J3a · J3b | Template catalog, Node recipes, schema 61 (D393–D396; JT5); two-way-stop Fill with safe replacement and refusals (D398–D402; JT6–JT8, JT13–JT15), approved at a52476b | All-way-stop generation deferred until A5 or U1 needs it (B31, D399) |
| J4 · J4T | Two-ring timing, head groups, NEMA checks (D404; JT9), approved at 5ab3ea3; protected T and P2 subset, measured T cuts, polygon fitting (D405, D416, D417; JT18–JT20) | — |
| J5 | Upstream transitions, schema 63, the Transition selector (D406–D408; JT10), approved at d5e2bbe | — |
| J6 · J6a | Catalog and Node forms, crossing choice, corridor cross-section rebuild (D409–D414; JT11, JT16); exact endpoint station conversion (D415; JT17), approved at e1eaad8 | — |
| J7 | Analysis inputs, snapshots, HCM Results, CLI-identical exports (D418; JT12), approved at `fe827c8` | — |
| U0 · U1 · U2 | U0's probe answered in part ([UTDF_PROBE](plans/UTDF_PROBE.md)); U1 geometry, U2 timing, volumes and the desktop export (D442, D443, [UTDF_EXPORT](reference/UTDF_EXPORT.md) §7) | The owner's UT10 import into Vistro (I.5); the median patch waits on Vistro's link numbering |

**Owner looks carved out (D602):** E24–E31, in [the Windows sheet](plans/OWNER_SITTING_WINDOWS.md#older-looks).

## Later, with their own milestones — not to be started inline

Recorded so nobody starts them opportunistically:

- Pedestrians (a 2D walking model, not lanes), public transport, transit stops, crosswalks (D143, D381)
- Site circulation and stall-level parking: parallel/bay stalls, reversing in core (D381; M8 stays abstract)
- Side friction: bus/songthaew stops blocking a lane, on-street parking manoeuvres, incidents
  and temporary lane closures (D177, review §3 L), with the transit work above
- Activity-based demand and transit assignment beyond M10's four-step model
- Scenario management beyond M5.8's comparison (a scenario manager, variant trees)
- 3D presentation
- Collaboration

## Reviews

Dated reviews record evidence and proposals, never approvals; both are answered and archived:
[2026-10-09](archive/ROADMAP-review-2026-10-09.md) (R1–R8, answered by D143) and
[2026-10-03](archive/ROADMAP-review-2026-10-03.md) (O1–O10, sessions S0–S5).
