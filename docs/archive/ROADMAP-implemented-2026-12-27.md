# ROADMAP slice histories moved out on 2026-12-27

The bodies of M0, M1.23.1, M1.23.2, M1.28, M3.2.8a.1, M3.3 to M3.9, M4.1, M4.2, M5.1 and M6 as they stood in [ROADMAP](../ROADMAP.md), whole, before each was
cut to scope, what is in, what is open and the gate. Nothing here is current.

## M0 — Vertical slice

The smallest thing that is genuinely a traffic simulator, end to end. Every layer exists in miniature, so wrong assumptions surface while they are still cheap.

**Scope:** two crossing one-way roads (four Links in `crossing.json`) · one connector each way · one fixed-time signal (two heads, one program each) · one vehicle input per road · Wiedemann-style car-following · a native 2D view showing vehicles as dots · a headless run that prints average delay.

**Done when:** `multra-desktop` shows vehicles accelerating, queueing at red, and discharging at green in a way a traffic engineer recognises as plausible — and CTest proves the same seed produces the same run on a fixed engine/toolchain.

**Where that observation is made (M1.24):** open `data/scenarios/crossing.json` in the editor and use Run/Pause/Step/Reset there. Until M1.24 this said the same thing about a separate M0 window; that window is gone, the observation is not. The editor reads a bare M0 scenario, steps the unchanged core, and its run status shows the mean trip delay and the safety-clamp count the retired window showed. `scenario-run-ui` pins this path to the `multra-cli 42` baseline — 45 completed trips exactly, mean delay 31.75870154816726 to within 1e-7 (D159 seeding; 31 and 29.249359418430977 before) — so an engineer judging plausibility in the editor is judging the same run the CLI prints. **Closed 2026-10-27 by owner ruling (D369):** the owner answered "ผ่าน แบบ A" after the measured run and a SUMO comparison ([evidence](../evidence/m0-plausibility.md)). Caveat kept on the record: a bare M0 scenario holds amber as red, so 1–3 safety clamps per run fall on amber at the line. The unvalidated marker stays (D13).

**Explicitly not in M0:** lane changing, editing anything, saving anything, LOS, multiple seeds, priority control. The slice is about the *shape*, not the feature set.

**M0.1, native C++ migration (D15).** **Implemented 2026-09-11** (Linux; Windows desktop suites in `native.yml` since `e57b1b5`). C++20 core/model/CLI, CMake/CTest, Qt Widgets desktop, strict JSON loading, four TS baseline fixtures. It does not close the owner's M0 plausibility gate, M1 or M7. Body in [archive](ROADMAP-implemented-2026-10-15.md#m01--native-c-migration-d15).

#### M1.23.1 — Authored object table CSV

**Implemented** (D365): File menu/palette exports Links, Connectors, inputs, routes and decisions
from the current document, with exact numeric values, Unicode, nested JSON cells and atomic
replacement. Contract/rows OC1–OC6: [OBJECT_TABLE_CSV](../reference/OBJECT_TABLE_CSV.md).
Automated/platform evidence is recorded in PROGRESS; Windows and owner acceptance remain
separate. M1.23 stays open for its other interchange/document/rendering work and full gate.

#### M1.23.2 — Authored network PNG

**Implemented** (D367): full visible network/current-area PNG, bounded pixel dimensions,
optional image/cached map backgrounds with attribution, and atomic destination writes.
Contract/rows PI1–PI5: [NETWORK_IMAGE](../reference/NETWORK_IMAGE.md). Linux/Windows evidence and
owner acceptance stay separate; the full M1.23 gate remains open.

### M1.28 — OSM map background (owner request 2026-10-12)

**Scope:** viewport-only raster XYZ background on the existing editor camera, fixed WGS84
UTM reference, schema-29 persistence, asynchronous Qt Network loading, bounded caches,
adaptive reprojection, English/Thai settings/navigation and desktop packaging. The
2026-10-23 extension adds stable panning, wider bounded overview zoom and offline
country/province selection, with manual coordinates still available.
Contract and rows: [MAP_BACKGROUND](../reference/MAP_BACKGROUND.md); plan:
[OSM_BACKGROUND](../plans/OSM_BACKGROUND.md). No automatic road import or offline archive.
**Gate remains open:** MAP1–MAP9 automated/platform evidence and MAP10 owner alignment
and responsiveness on a real study. This does not close M1.23 interchange or any engine gate.

### M3.2.8a.1 — Remaining moving merge and source-clearance clamps

**Open (D105/D108, 2026-10-04).** Stopping at the line for every line type and model is contracted, measured and implemented
([LINE_STOP](../reference/LINE_STOP.md), D651; L3F as `clampRules.lineRest`, D652; a front at the line has not passed it in the observers, D653; W99 stops at CC0 behind a standing obstacle, D654; W74/W99 queues stop by the same law, LINE_QUEUE, D655–D656; the prototype's queues rest, PROTOTYPE_QUEUE, D657–D658, D662; the stop laws under a reaction delay, REACTION_STOP, D659–D661; a softer stop profile, STOP_PROFILE, D663 contract, D664 trace, D665 B3P, D666 NGSIM approach, D667 closed). The moving-leader standstill cap ([W74 clamp trace](../evidence/w74-clamps.md)) is booked here by D201 (sitting B5).
Implemented: source first-step clearance (D108), the give-way stop (D240) and `clampRules` (D251, D258), leaving M2.6 at 5 clamps (pull-out 1, late catch-up 4) and the lane lab at 1; `joinAnticipation` ships off (D255); source clearance remains ([history D105–D258](ROADMAP-implemented-2026-10-27.md#m328a1-clamp-history-d105d258)).

**Scope:** define how a minor approaching a merge anticipates the shared leader's standstill buffer before its span appears, and how a source insertion fits its first acceleration step into a small positive clearance. Keep the 1 m derived setback (D50), buffer and maximum deceleration until an explicit new contract says otherwise; do not suppress events or relax collision checks to remove counts.

**Gate:** contract and failure-first regression cases before code; trace every remaining cause; no body/swept crossing overlap or unreported excessive braking; accounting and same-build replay; before/after movement comparison over at least 40 seeds. No clamp-free claim or M3/M6 closure follows from D105 alone.

---

### M3.4 — Lane-change behaviour refinements

**Open; carved out of M3.2.8c by D143 (R7).** Visibility at conflict areas, a between-lanes state
(a change is instantaneous in the engine), `laneChangeDistance` where changes are measured late
(D87/D89; slice 1, a fixed 200 m, D806, [contract](../reference/LANE_CHANGE_DISTANCE.md)), D95's booked route (i), the only way discretionary changes reopen, after M3.5's look-past (D201; an LC2013 incentive, [contract](../reference/OVERTAKING_INCENTIVE.md), D815–D819: implemented and off, A53 failing on signal approaches, D820), and
Vissim's cooperative lane change. Extended by the [driving-behaviour review](../audits/DRIVING_BEHAVIOUR_REVIEW.md)
(D177, §3 F–G): lane-change duration with between-lanes occupancy (on M3.7.0; [LATERAL](../reference/LATERAL.md) §5, §7), minimum
lane-change headway and safety-distance reduction, politeness, zipper merging and a blocking
timeout, and overtaking with the driving side (keep-left/right bias, return after passing, lane
preference by type; needs `drivingSide` compiled into core). Keep-left is the default bias on
left-hand-traffic networks, held in a behaviour key (D178). **Lane-change duration contract written**
([LANE_CHANGE_DURATION](../reference/LANE_CHANGE_DURATION.md), D204, rows BA48–BA53). **Slice 1 implemented** (D206,
[evidence](../evidence/lane-change-duration.md)); its switched-on cost is back inside LATERAL §11's budget (+3.0–3.5 % Ir against `5847cb9`, D209,
[evidence](../evidence/lateral-perf.md)). A swapping pair of stubs now resolves by the rear one yielding (D207,
[evidence](../evidence/lane-swap.md)); a mid-change body waits at the line (D208) and follows the lanes it covers
(D210, [evidence](../evidence/straddler-leaders.md), BA55); **keep-to-kerb contract written** ([OVERTAKING](../reference/OVERTAKING.md),
D213, BA64–BA71) and **slice 1 implemented** (D215, [evidence](../evidence/kerb-bias.md); A53 still fails, no D95 value ships); Vissim's cooperative lane change stays open. **Weaving fixture** (D449, [WEAVING_FIXTURE](../reference/WEAVING_FIXTURE.md),
[evidence](../evidence/weaving-lab.md), BA179–BA183): the weave end locked for good; D450–D454 ([evidence](../evidence/weaving-lock.md), BA184–BA193) fix the lock mechanisms; with gap seeking, the lab is lock-free through ×0.8, off and on. **Gap seeking slice 1** (D455, [evidence](../evidence/gap-seeking-follower.md), BA194–BA195): a follower opens a gap anywhere in the span. One seed of 10 locks at ×1.0 off and on; slice 2 (the changer's own speed) is deferred. **Dead end as a second obstacle** (D456, [evidence](../evidence/dead-end-second-obstacle.md), BA196–BA197): no seed locks at any factor, off or on; clamps 0 through ×1.0. **Lateral lab** (D457, [LATERAL_LAB](../reference/LATERAL_LAB.md), BA198–BA203): four scenes switched on, for watching lateral behaviour in the editor. **Gap seeking slice 2** (D458, [GAP_SEEKING](../reference/GAP_SEEKING.md), BA204–BA205): switched on, a refused changer falls back behind its blocker; lab on at ×1.0 serves every vehicle. **Two-entry weaves** (D459, BA179 revised, BA206–BA208): joined chains on a downstream Link; scene 4 of the lab. **Gate:** contract and failure-first rows per item in the
lane-change lab (D98), then acceptance fixtures; prototype baselines change only by a recorded decision.

### M3.5 — Perception, reaction and attention

**Open; carved by D177** ([review](../audits/DRIVING_BEHAVIOUR_REVIEW.md) §3 A–C, K). M3.5.0 has a
perception contract: one bounded observation per vehicle and tick (look-ahead and
look-back distances, observed vehicles ahead and behind), a reaction-time action FIFO
kept in `SimState` (D179), consumed by every following model. Then: mirror checks with a second
follower and a time-to-collision rear test, temporary lack of attention, driver classes as
correlated hashed traits, visibility at conflict areas (from M3.4). **Gate:** contract and
failure-first rows; with every key unset, runs are byte-identical (BA18); no fidelity claim before M6.
**M3.5.0 contract written** ([PERCEPTION](../reference/PERCEPTION.md), D179, rows BA30–BA38);
implementation follows its §9 order. **Slice 1 (codec, schema 32) delivered** (D181,
[evidence](../evidence/perception-codec.md)); **slice 2 (look-ahead, multi-anticipation) delivered** (D182,
[evidence](../evidence/perception-motion.md)); **slice 3 (look-back, rear TTC, perceived lane-change
tests) delivered** (D183, [evidence](../evidence/perception-lane.md)); **slice 4 (reaction-time action
FIFO) delivered** (D184, [evidence](../evidence/perception-delay.md)); **slice 5 (BA38 discharge record)
recorded** (D185, [evidence](../evidence/perception-discharge.md)). Attention, driver classes and later
M3.5 scope remain open; this closes no owner gate.

### M3.6 — Speed control: turning, curves and speed areas

**Open; carved by D177** (review §3 D–E). **Curve speed contract written** ([SPEED_CONTROL](../reference/SPEED_CONTROL.md),
D211, rows BA56–BA63); **slice 1 implemented** (D212, [evidence](../evidence/curve-speed.md)); no value ships (D178). Reduced-speed areas by type, desired-speed decisions,
turning speed from Connector curvature, speed-dependent acceleration and grades. It delivers
M2.1's "desired speed versus Link limits" item rather than duplicating it. **Gate:** contract and
failure-first rows (curve speed bound, unset byte-identical); turning speeds measured in M6.

### M3.7 — Lateral behaviour: two-dimensional occupancy

**Open; carved by D177** (review §3 H, §4). M3.7.0 is a docs-only contract: lateral offset and
width in core, spans with lateral extent, rectangle tests for leaders, "alongside" and conflicts,
and a per-tick performance budget. Then desired lateral position, speed-dependent lateral
distance, overtaking inside a wide lane, position by turning direction and swept-body clearance.
**Gate:** contract and failure-first rows; a lane-based scenario keeps every vehicle centred and
replays byte-identically; no overlap in 2D at any tick. **M3.7.0 contract written**
([LATERAL](../reference/LATERAL.md), D180, rows BA39–BA46). **Slice 1 (compile and codec) done**
(D187, [evidence](../evidence/lateral-codec.md), BA45); **slice 2 (spans and predicates) done** (D188,
[evidence](../evidence/lateral-spans.md), BA40–BA42); **slice 3a (motion, admission and crossing) done**
(D189, [evidence](../evidence/lateral-motion.md), BA43, BA44; targets set only by tests); **slice 3b (zone
occupancy by span) done** (D202, [evidence](../evidence/lateral-zones.md), BA47); **slice 4 (display) done** (D203,
[evidence](../evidence/lateral-display.md), BA46). The M3.7.0 contract's slices are all in; the gate stays
open until a product writer of lateral targets (M3.4) runs and M3.7's later items are built.

### M3.8 — Motorcycles and lane sharing

**Open; core scope since D177** (answers R3/D143; review §3 I). After M3.7: a motorcycle type,
lane sharing, filtering through standing queues, forming at the stop line, smaller accepted
gaps, and PCU values handed to M10. Values start from cited published standards, flagged
uncertain; the owner's later research and M6 replace them through data (D178). **Gate:** contract and failure-first rows,
then M6 measurements of motorcycle discharge and PCU before any result is reported as more than
not-yet-validated. **M3.8.0 contract written** ([MOTORCYCLES](../reference/MOTORCYCLES.md), D745, rows BA288–BA296): filtering
and lane sharing through one lateral-target rule past a slow leader, behaviour keys `filterBelowSpeed` and `filterStartGap`,
and a desired position in the lane, `desiredLateralPosition` (D746, rows to BA299), no value shipped; started before M3.7.1 on the owner's word ("เริ่ม M3.8"). Slice 1, the keys and codec at schema 89, is in (D748); slice 2, §4 in the tick, is in (D749, amended by D752); slice 3, the [motorcycle lab](../reference/MOTORCYCLE_LAB.md) and the dialog's fields, is in (D751), with the owner's look (item 58) open. Choices in OWNER_SITTING item 57. Advanced stop
lines, smaller accepted gaps and the PCU hand-off are later contracts.

### M3.9 — Intersection behaviour extensions

**Open; carved by D177** (review §3 J). Seeded per-driver critical gaps and follow-up times
(values from M6, R7), turn on red for marked movements, U-turn slots and median openings,
anticipating a turning leader, and an amber probability model as an option beside D147 (M4.2
is not reopened). Its place, eighth in the order, is accepted (D178). **Gate:** contract and failure-first rows per item; legacy random stream untouched.

---

### M3.3 — Driving behaviour library and models

**Status:** M3.3.0 contracts (D120); M3.3.1 discharge observer, type selection and passage
tracking (D121–D125, [DISCHARGE](../reference/DISCHARGE.md)); M3.3.2 library, class/road assignment,
prototype selection and dialog (D126–D128; owner visual review open); M3.3.3a W74 contract and
implementation, runnable in schema 25 and **not validated** (D129, D135–D139, [W74](../reference/W74.md)).
A cited, uncalibrated preset (SUMO's defaults, not auto-loaded) is recorded (D176,
[evidence](../evidence/w74-preset.md)). **M3.3.3b:** the W99 contract is written ([W99](../reference/W99.md), D637; rows BA224–BA232
pending except BA224, BA225, BA227 (pure function, D638) and BA228 (codec, schema 85, D639); the dialog edits it (D640); BA229 (trait `zW`, D641); BA226, BA230, BA232 (composed, D642), so Run accepts it); it consumes M3.5's observation through `follow`, as the review's order (D177) asked. BA231's timestep record (D649); the creep's hold before the hard cap (BA238, D650). **Next:** a stop-at-the-line contract for every line and model (the arrival clamps). Evidence:
[delivery rows](../plans/DRIVING_BEHAVIOUR.md), [interface](../reference/DRIVING_BEHAVIOUR.md). M0/M6
gates, D102's off state and legacy baselines are unchanged.

### M3.3.4 — Behaviour Lab (D165)

**Status:** implemented 2026-10-14, Linux only ([contract](../reference/BEHAVIOUR_LAB.md), rows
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

---

### M4.1 — Detectors and controller integration

**Open.** **Slices A1–A4 implemented (D853–D856, [SIGNAL_ACTUATION](../reference/SIGNAL_ACTUATION.md), ACT1–ACT44):** detectors and single-ring actuated control in the engine, as project objects (schema 91), in the editor and in the outputs; two rings: engine, project file, editor and example in (B1.1–B1.4, D858–D861, [SIGNAL_RINGS](../reference/SIGNAL_RINGS.md)); a detector's delay (D868); protected-permitted turns (D869, [PERMITTED_TURNS](../reference/PERMITTED_TURNS.md)); a second maximum by time of day (D870); the timing-sheet exercise remains. Scope: detectors/DCP authoring and events, signal groups/controllers beyond M2.7b's fixed-time ones (D48), actuated/adaptive logic, phase validation and external-control interfaces. External integrations need explicit protocols and deterministic recorded inputs; no wall-clock dependency in core. **Gate:** passage/occupancy/aggregation fixtures, controller state-transition tests, dangling- reference cleanup and the M4 real timing-sheet exercise.

---

### M4.2 — Amber stop-or-go

**Implemented 2026-10-09 (D147, [AMBER](../reference/AMBER.md), [gate evidence](../evidence/m4.2-amber.md)); native CI per PR.**
Analytic rows AM1–AM8 cover both outcomes, the 40-seed before/after is recorded, and same-build
replay is byte-identical; the owner closes the milestone. Carved out by D143 (R2): D36 ran amber
as red, which biased every signalised delay an M5 table reports. Contract first: a stop-or-go decision at amber onset (can
the vehicle stop at a stated deceleration before the stop line?), intergreen handling, and
failure-first rows. It moves prototype trajectories, so frozen baselines and BA18 change only by a
recorded decision. **Gate:** analytic amber fixtures, both outcomes; before/after over at least 40
seeds (D88); same-build replay. The cited `w74` preset stays out of the auto-loaded catalog and
gets no `amberDeceleration` until this milestone is revisited (D201, sitting B13).

---

### M5.1 — Additional network objects and evaluated outputs

**Open.** Evaluation nodes/stop lines, movement measurements/overlays and reports. **Node contract written** with S0 of M8–M12 ([NODES](../reference/NODES.md), D259); owner choices answered (D260); **S0.1 implemented** (D261: object at schema 48, Node tool and tab, rows N1–N5); §3 amended (D262); **S0.2 implemented** (D263: membership, rows N6–N11); **S0.3 implemented** (D264: per-turn, leg and Node delay, leg queue and letters in single-run and batch outputs, rows N12–N17); **S0.5 implemented** (D265: Suggest nodes, row N18). **S0.6 implemented** (D278: Results → Nodes, rows N19–N21). **S0.7 implemented** (D288: the Nodes tab lights the Node and its legs, row N22). **S0.8a implemented** (D289: Node rows in the scenario comparison, rows CMP8–CMP10). **S0.8b implemented** (D290: Results → Nodes for a comparison, row N21). S0 is complete but S0.4, which moved to S3 (D272). Transit stops, crosswalks and multimodal behaviour moved to *Later* by D143 (R8); parking is M8 since D145. **Gate:** event-accounting and known analytical scenarios, reference cleanup and multi-run output checks. Keep completed-trip delay distinct from HCM control delay/LOS.

---

## M6 — Calibration and validation · **GATE**

**Done when:** the engine reproduces published benchmark results — capacity and delay for a signalized approach, gap-acceptance capacity for an unsignalized minor movement — within a stated tolerance, and the tolerance is published in the docs and shown in the app.

**M6.0 — benchmark option sheet** (D143, R2): docs only, at least two published options per benchmark kind, no engine numbers and no tolerance, so the choice stays pre-registered. **Delivered 2026-10-10:** [m6-benchmark-options](../evidence/m6-benchmark-options.md), kinds S1 (saturation flow and capacity), S2 (delay) and U (minor-movement capacity and gap acceptance). **Chosen 2026-11-11 (D505), sources only:** Q4 (d); S1-a with S1-d second; S2-b below saturation and S2-a across it, S2-c first; U-a after U-c, U-e booked for R7. The tolerance is set before any comparable run: **set 2026-11-12 (D516, B47 (a)):** S1 ±5 %, S2 ±15 %, U ±15 % of the reference, on the mean over seeds 42–81 ([§6](../evidence/m6-benchmark-options.md)). Calibrated gap acceptance (moved from M3.2 by R7) is validated here. **First comparable run, kind S1 (D535, 2026-11-12):** [m6-s1-first-run](../evidence/m6-s1-first-run.md). S1-a passes (1,944 against 1,900 veh/h, ±5 %), and S1's part of the gate is S1-a alone ([D720](../decisions/RECORD-D600-D799.md#d720)); S1-f misses (−6.7 % against 2,083); S1-d passes 3 of 8 banded ranks. S2-c passes at all three `x` (D538, [m6-s2c-first-run](../evidence/m6-s2c-first-run.md)); S2-b passes 1 of 4 and S2-a 0 of 4 levels against HCM `d1 + d2` (D539, [m6-s2ab-first-run](../evidence/m6-s2ab-first-run.md)); U misses at all five levels (D542, [m6-u-first-run](../evidence/m6-u-first-run.md); follow-up split D543). **No calibration on M6** (D544, [options](../evidence/m6-calibration-options.md)): the misses stand as known deviations of the uncalibrated engine; a pre-registered sweep measures the levers (D545). The gate stays open. **Re-run on the current engine (D739, 2026-12-02, [m6-rerun](../evidence/m6-rerun.md)):** S1-a 1,895 veh/h (pass); S2-c 3 of 3; S2-b and S2-a 3 of 4; U-c 2 of 5, U-a 0 of 5; nothing tuned. **These are M6's verdicts** (owner, D740); the first runs above are history. S1-g, shown (D742–D743): [AbdelRahim11]'s NGSIM Peachtree 1,773 veh/h against the engine's 1,876 (+5.8 %). The gate stays open on U and S2 at `x` 0.85.

**This is a hard gate.** Numbers from an unvalidated engine must never reach a regulator. Until M6 passes, every results screen carries a permanent "not yet validated" marker.

---
