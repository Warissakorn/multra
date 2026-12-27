# Reference and contracts

Current behaviour, numerical contracts and file semantics. Plans and dated
acceptance records live in [plans](../plans/README.md); milestone status lives in
[ROADMAP](../ROADMAP.md). Read the applicable contract and decision, not every file.

| Document | Scope |
|---|---|
| [NETWORK_IMAGE.md](NETWORK_IMAGE.md) | Authored network PNG: bounds, resolution, background/cache attribution and atomic export |
| [OBJECT_TABLE_CSV.md](OBJECT_TABLE_CSV.md) | Authored object table CSV export: five tables, exact fields/units, Unicode/nested cells and atomic desktop writes |
| [DESKTOP_AUTOMATION.md](DESKTOP_AUTOMATION.md) | Local JSON commands for AI control of the visible desktop, live enable/disable and reconnect (D344), guarded New and intentional Quit (D345), deferred recovery (D346), map commands/tile readiness (D347), Connector proposals/attachment diagnostics (D348), single-run identity/explicit export (D349), codec-backed discovery/dry validation and run-until (D350), Windows PowerShell workflow, document guards and atomic edits |
| [ZONES_AND_PARKING.md](ZONES_AND_PARKING.md) | Zones, zone connectors, OD matrices and parking lots: schema 31, OD → Micro expansion, lot runtime, outputs, editor and rows (M8) |
| [MAP_BACKGROUND.md](MAP_BACKGROUND.md) | Schema 29, UTM reference, OSM tiles, caches, paint and acceptance rows |
| [BATCH.md](BATCH.md) | Multi-seed batches: runs, aggregate, 95 % CI, overloaded seeds and output (M5.2); scenario comparison `--compare` (M5.8, §7) |
| [LOS.md](LOS.md) | Level of service from section delay: the HCM pack as data, control types, approach/intersection rows (M5.5) |
| [TRAVEL_TIME_SECTIONS.md](TRAVEL_TIME_SECTIONS.md) | Travel-time sections: lines, crossings, section delay, output and acceptance rows (M5.4) |
| [PRIORITY_LINES.md](PRIORITY_LINES.md) | Counter at a conflict area's waiting line: minor crossings, major entries, follow-up headways (D528) |
| [FCTL_REFERENCE.md](FCTL_REFERENCE.md) | Fixed-cycle traffic-light queue reference for M6 S2-c: van Leeuwaarden's procedure, `multra-fctl-reference` (D529) |
| [M6_S1_RUN.md](M6_S1_RUN.md) | M6's first comparable run, kind S1: the one-lane project, `multra-m6-s1-run`, reductions and bands (D535) |
| [M6_SWEEP.md](M6_SWEEP.md) | M6's pre-registered sensitivity sweep, phase 1: `--candidate B\|C` on the S1, S2 and U tools (D545); decides nothing |
| [M6_U_RUN.md](M6_U_RUN.md) | M6 U: minor-movement capacity, `multra-m6-u-run`: U-c at the engine's own `t_c`/`t_f` and U-a against HCM 7 Eq. 20-18 (D542); the Stop follow-up split (D543) |
| [M6_S2_RUN.md](M6_S2_RUN.md) | M6 S2: the delay runs, `multra-m6-s2-run`: S2-c against FCTL (D538), S2-b and S2-a against HCM 7 `d1 + d2` (D539) |
| [DISCHARGE.md](DISCHARGE.md) | Lane/cycle discharge and startup diagnostics, quantization and unavailable results |
| [DRIVING_BEHAVIOUR.md](DRIVING_BEHAVIOUR.md) | Class/road behaviour assignment: library storage, runtime selection and editor (M3.3.2a–c) and the target capability map |
| [BEHAVIOUR_LAB.md](BEHAVIOUR_LAB.md) | Behaviour Lab: circuit routes, live retune, vehicle placement, the lab ring and window, rows BL1–BL12 (M3.3.4) |
| [LATERAL.md](LATERAL.md) | Two-dimensional occupancy: lateral frame, cross-sections, spans on every overlapped lane, lateral admission, zones and display (M3.7.0 contract, D180; slices 1–4 implemented, D187–D189, D202, D203) |
| [MOTORCYCLES.md](MOTORCYCLES.md) | Motorcycles: lane sharing and filtering, a lateral target past a slow leader, the return, a desired position in the lane, keys `filterBelowSpeed`/`filterStartGap`/`desiredLateralPosition`, rows BA288–BA299 (M3.8.0 contract, D745–D746; docs only, no value) |
| [LATERAL_LAB.md](LATERAL_LAB.md) | The lateral lab: four scenes with the lateral switch on, carrying the keys as lab placeholders; rows BA198–BA203 (D457) |
| [MOTORCYCLE_LAB.md](MOTORCYCLE_LAB.md) | The motorcycle lab: three scenes (signal queue, wide lane, kerb riding), the one shipped project carrying a lane-sharing key, as lab placeholders; rows BA300–BA303, its stated clamp limit and cost (D751) |
| [BEHAVIOUR_PARAMETERS.md](BEHAVIOUR_PARAMETERS.md) | Every value that shapes driving behaviour: settable now, should become settable, kept fixed (D213, D214), and each setting's scope, project-wide or local (D216) |
| [COMMITMENT.md](COMMITMENT.md) | Commitment deceleration at give-way lines: `commitmentDeceleration`, the lower of it and the type maximum, rows BA72–BA78 (B-2 contract, D218; implemented, D219) |
| [MERGE_DECELERATION.md](MERGE_DECELERATION.md) | Accepted deceleration for mandatory lane changes: own and trailing keys, rows BA79–BA85 (B-3 contract, D220; implemented, D221) |
| [SPEED_DECISIONS.md](SPEED_DECISIONS.md) | Desired-speed decisions (per-type ranges at a Link station, quantile kept, delay against the speed in force) and reduced-speed areas (temporary per-type speed over a Link stretch, by lane); rows BA86–BA108 (B-6, D222, D224; implemented, D223, D225) |
| [SPEED_DISTRIBUTION.md](SPEED_DISTRIBUTION.md) | Desired-speed distribution curve on a vehicle type: piecewise-linear cumulative points, the same draw, the share as quantile, schema 40, rows BA110–BA116 (B-5 contract, D228; implemented, D229) |
| [LANE_PREFERENCE.md](LANE_PREFERENCE.md) | Lane preference by vehicle type: `kerbLanes` on the type, entry only on the kerb-most N lanes, absent = today, schema 42, rows BA124–BA130 (B-7 contract, D233; implemented, D234) |
| [INPUT_STREAMS.md](INPUT_STREAMS.md) | Random streams per input (proposed contract, D496): today's single shared stream and its consumers, the `randomStreams` switch, keyed streams, rows IS1–IS9 and the owner's four choices; no code yet |
| [JOIN_ANTICIPATION.md](JOIN_ANTICIPATION.md) | Anticipation across a join (M3.2.8a.1b): prototypes measured (D253); A4 implemented as the off-by-default `clampRules.joinAnticipation`, schema 46, rows BA168–BA172 (D254, D255) |
| [LINE_STOP.md](LINE_STOP.md) | Stopping at the line for every line type and model: options measured (D651); L3F chosen and implemented as `clampRules.lineRest`, schema 87, dead ends excluded, M0 untouched, rows BA239–BA245 (D652) |
| [LINE_QUEUE.md](LINE_QUEUE.md) | Stopping behind a standing vehicle with the line's stop law: options measured (D655); Q2 recommended for W74/W99; the owner chooses |
| [PROTOTYPE_QUEUE.md](PROTOTYPE_QUEUE.md) | The prototype's crawl behind a standing car: options measured (D657); P17 (the stop law plus a start rule at `speedThreshold`) implemented (D662) |
| [STOP_PROFILE.md](STOP_PROFILE.md) | B, a softer stop profile for the line law: IDM-shaped options measured against today's and SUMO (D663); the delay traced to standing-car approaches (D664); B3P implemented for the prototype at lines (D665); the approach to a car at rest measured on NGSIM (D666); closed with today's law toward vehicles (D667) |
| [LINE_SETBACK.md](LINE_SETBACK.md) | A set-back at holding lines: the contract for a behaviour key with default 0, its home and scope measured (D669); sources in D668; an exact-line defect on the node-analysis project found |
| [RULE_LOOKBACK.md](RULE_LOOKBACK.md) | How far upstream a priority rule looks for major vehicles: Vissim's definition, G1/G1R measured (D674); D672's E2 |
| [REACTION_STOP.md](REACTION_STOP.md) | The stop laws (LINE_STOP, LINE_QUEUE) under PERCEPTION's `reactionTime`: options measured (D659); R9 implemented (D661): the laws undelayed, a hold at `s0`, a start that fits the delay |
| [LINE_APPROACH.md](LINE_APPROACH.md) | Stopping cleanly at a line and behind a hard stop (M3.2.8a.1c): floors measured (D256); F1a implemented as `clampRules.standingStopFloor`, on by default, schema 47, rows BA173–BA178 (D257, D258) |
| [NODES.md](NODES.md) | Nodes (S0, M5.1): a polygon over a junction, derived legs, turns and control, Micro per-turn delay, queue and letters; owner choices answered (D260); S0.1 object, codec, tool and tab (D261) S0.2 membership (D262, D263) S0.3 evaluation (D264) and S0.5 Suggest nodes (D265) implemented; S0.6 Node rows in Results (D278) |
| [NODE_ANALYSIS.md](NODE_ANALYSIS.md) | Analytical junction capacity (M13, D370): HCM 7 Chapter 19 lane-group saturation flow, capacity, control delay and LOS on a Node; A1 and A2 implemented, later slices outlined (§12) |
| [NODE_ANALYSIS_EDITOR.md](NODE_ANALYSIS_EDITOR.md) | J7/A9 first half: input form, source snapshot/CLI byte parity, stale results, localized refusals and CSV; JT12 contract |
| [NODE_ANALYSIS_MODEL.md](NODE_ANALYSIS_MODEL.md) | A9 second half: expected-demand Fill, schema-64 provenance, model/manual-window Micro comparison and passing NA24–NA30; B40/B41 answered (D419–D422) |
| [NODE_ANALYSIS_A8.md](NODE_ANALYSIS_A8.md) | M13 A8 (D871 contract; A8.1 formulas, D872; A8.2 and A8.3 the Node run, D873, D874; A8.4 the panel, D875): actuated control, average phase durations by HCM 7 Ch. 31 §2 |
| [NODE_ANALYSIS_A3.md](NODE_ANALYSIS_A3.md) | M13 A3 (D376 contract, D377 as implemented §7): permitted and protected-permitted far turns by HCM 7 Ch. 31 §3's QAP procedure |
| [JUNCTION_TEMPLATES.md](JUNCTION_TEMPLATES.md) | M14 (D386, D387, contract): junction templates on Nodes from crossing Street segments (lane rows by role, pockets, control, NEMA presets), site values on the Node, transitions between cross-sections, derived approach layout, the Street segment → Segment rename slice, posted speed and the analysis panel; owner choices answered (D388) |
| [JUNCTION_TEMPLATE_EDITOR.md](JUNCTION_TEMPLATE_EDITOR.md) | M14 J6: B35/D410 editor, explicit seam repair, draft site preservation and corridor-aware cross-section rebuild contract/acceptance |
| [JUNCTION_CORNERS.md](JUNCTION_CORNERS.md) | A kerb corner radius for a junction template: the site value (schema 96), how it moves the stop lines back, its limits, rows JC1–JC7 (D879) |
| [NETWORK_CAPACITY.md](NETWORK_CAPACITY.md) | How long opening, editing, drawing and a run take from 8 to 128 junctions, and what still grows with the network (D881, D882) |
| [JUNCTION_SIGNALS.md](JUNCTION_SIGNALS.md) | M14 J4/J4T: required site timing, numbered rings/barriers, protected three-stage T, compass phase subsets and template T measuring cuts (D404/D405/D416) |
| [UTDF_EXPORT.md](UTDF_EXPORT.md) | M14 (D386, contract): UTDF export for Synchro 12 and Vistro 2026: sections, units, Node numbers, signals and left-hand traffic, the U0 probe; owner choices answered (D388) |
| [MACRO_NETWORK.md](MACRO_NETWORK.md) | Macro network and static assignment (S2, M10.1): the drawn network as a Macro graph, link types and VDF data, one study period's demand in PCU, Frank–Wolfe UE; contract written (D271), owner choices answered (D272); S2.1 link types and the Macro graph implemented (D273); S2.2 assignment implemented (D274); S2.3 run settings, outputs and CLI implemented (D275); run procedure studied (D276); S2.4 editor surface implemented (D277) |
| [MESO_NETWORK.md](MESO_NETWORK.md) | Meso network and link-transmission loading (M11): the Meso graph from the Macro graph and Nodes, jam density per link type, LTM links (Yperman), the Tampère node model, signals as averaged green, spill-back, outputs by time slice, `--meso` and the editor surface; the contract with its owner choices (D291, D292, amended D297–D300) |
| [MESO_NETWORK_IMPLEMENTED.md](MESO_NETWORK_IMPLEMENTED.md) | What M11.2–M11.4b built (MESO_NETWORK §14–§21): files, functions, rows ME1–ME28 and the mutations each caught |
| [MESO_STREET_SEGMENT_DEMAND.md](MESO_STREET_SEGMENT_DEMAND.md) | Schema-57 Street segment targets in Meso: minimum free-flow-time OD paths, connector shares, PCU/windows, refusal rules, editor/CLI and rows MR1–MR6 |
| [TRIP_GENERATION.md](TRIP_GENERATION.md) | Trip generation (M10.2): trip-rate sets as data, cross-classification and zonal regression per purpose side, attractions balanced to productions, outputs and CLI; contract written (D468); owner choices answered and G0 read against Ortúzar Ch. 4 (D469); G1 implemented (D470); G2 implemented (D471) |
| [TRIP_DISTRIBUTION.md](TRIP_DISTRIBUTION.md) | Trip distribution (M10.3): doubly-constrained gravity with exponential deterrence and Furness, free-flow skim, deterrence sets as data, outputs and CLI; D0 read Ortúzar Ch. 5 and contract written with nine owner choices (D472); answered 1a–9a and D1 implemented (D473); D2 implemented (D474) |
| [MODE_CHOICE.md](MODE_CHOICE.md) | Mode choice and OD conversion (M10.4): MNL split per purpose, per-mode skims or owned matrices, P-A to OD by period shares, occupancy, writing `odMatrices`; M0 read Ortúzar §5.4.4 and Ch. 6–7 and contract written with eight owner choices (D477) |
| [NESTED_LOGIT.md](NESTED_LOGIT.md) | Two-level nested logit in mode-choice sets (M10.4 N): Eq. 7.19/7.23 with β = 1, φ per nest in (0, 1], nests at schema 71, the *Nests* dialog; contract with three owner choices (D480), N1 implemented (D481) |
| [DYNAMIC_ASSIGNMENT.md](DYNAMIC_ASSIGNMENT.md) | M9 dynamic assignment (Micro): the between-run MSA loop over routing decisions, costs from decision to arrival, δ stopping rule, the `MultraRouteCosts` file and `--route-costs`; Ortúzar Examples 10.6 and 11.1 (D549) |
| [DYNAMIC_ASSIGNMENT_IMPLEMENTED.md](DYNAMIC_ASSIGNMENT_IMPLEMENTED.md) | M9: the as-implemented sections of DYNAMIC_ASSIGNMENT (A1–A4: code, observed figures, test fixes), by section number (D549–D552) |
| [MESO_ASSIGNMENT.md](MESO_ASSIGNMENT.md) | M11.5: Meso dynamic assignment by M9's loop; route costs from FIFO cumulative curves, the two-route bottleneck fixture and its deterministic-queueing equilibrium, `--dynamic-assignment --meso` (D550) |
| [MODE_CHOICE_LOGSUM.md](MODE_CHOICE_LOGSUM.md) | Logsum composite cost into distribution (G/D/MS/A): a mode-choice purpose's `distributionCost: "logsum"` makes its distribution use Ortúzar Eq. 6.10, with β ≤ λ (Eq. 6.11) enforced (D548) |
| [PROCEDURE_FEEDBACK.md](PROCEDURE_FEEDBACK.md) | Procedure feedback (PROCEDURE_SEQUENCE §5): congested link times back into a procedure's distribution and mode choice, CW or MSA averaging of the OD-mode matrices, TMF stopping rule; Ortúzar §11.3, Example 11.3 fixture (D547) |
| [PROCEDURE_SEQUENCE.md](PROCEDURE_SEQUENCE.md) | Procedure sequence (MACRO_NETWORK §19 c): named, stored lists of generation, distribution, mode-choice and assignment steps chained in memory (schema 73); contract with four owner choices (D483), slices P1–P2 |
| [MACRO_NETWORK_IMPLEMENTED.md](MACRO_NETWORK_IMPLEMENTED.md) | What S2.1–S2.4 built (MACRO_NETWORK §16–§18, §20): files, functions, rows and the mutations each sweep caught |
| [BOOKS.md](BOOKS.md) | The owner's five textbook copies (Sheffi, HCM 7, Ortúzar & Willumsen, the Planning Handbook, Yperman): attaching, citing, conversion caveats and the chapters that serve each milestone |
| [STUDY_PERIODS.md](STUDY_PERIODS.md) | StudyPeriod (S1): study-clock periods for OD matrices, the run's `clockStart`, the Mode catalog and vehicle-type PCU; contract written (D266), owner choices answered (D267); S1.1 study periods implemented (D268); S1.2 modes and PCU implemented (D269, D270) |
| [STREET_SEGMENTS.md](STREET_SEGMENTS.md) | Street segments (S3): the Street segment and its generated Links, cross-section templates, Nodes from crossings, S0.4's coarse Node values, seam checks and HCM-cited link types; contract written (D303), owner choices answered (D304); S3.2–S3.7 implemented, S3 complete (D304, D305, D307–D312), described in STREET_SEGMENTS_IMPLEMENTED |
| [STREET_SEGMENTS_IMPLEMENTED.md](STREET_SEGMENTS_IMPLEMENTED.md) | S3.2–S3.7 and Street segment-only Macro demand (STREET_SEGMENTS §14–§22): files, functions, lifecycle and rows RD1–RD34 |
| [READINESS.md](READINESS.md) | Readiness, *Fill defaults* and Node proposals (S4): the Problems tab by level with seam checks, cited fills, proposals from results; contract written and answered (D313); S4.2–S4.4 implemented (D314, D316, D317); S4 complete |
| [SUBAREA_CONSISTENCY.md](SUBAREA_CONSISTENCY.md) | M12 subarea workflow: Meso on the study area's cut and the cross-level consistency report (Macro, Meso, Micro veh/h per gate and kept Link with Δ, %, GEH; no pass/fail); contract written and answered (D553) |
| [STUDY_AREA.md](STUDY_AREA.md) | Study area, run-time cut and stale marking (S5): the study area as a set of Nodes, Micro on its kept set with gates, typed, Macro and Meso gate flows, side files with SHA-256 staleness, export marking; contract written and answered (D326); S5 implemented (D327–D332), described in STUDY_AREA_IMPLEMENTED |
| [STUDY_AREA_IMPLEMENTED.md](STUDY_AREA_IMPLEMENTED.md) | What S5.2a–S5.5b built (STUDY_AREA §16–§21): files, functions, owner answers and rows SA1–SA16 |
| [MERGE_CLAMPS.md](MERGE_CLAMPS.md) | M2.6's 41 remaining clamps by cause (merge creep, pull-out, late catch-up, red-head creep) and the measured options; B+M+Q chosen as three project switches, `clampRules`, on by default (D250); implemented (D251): M2.6 41 → 17; rows BA158–BA167 |
| [GIVE_WAY_STOP.md](GIVE_WAY_STOP.md) | A feasible stop at a give-way line: on a tick that clamps today, a stop within the type's maximum brakes at `v²/(2·gap)` instead; rows BA146–BA151 (M3.2.8a.1 slice, D239; implemented, D240) |
| [RED_RUNNING.md](RED_RUNNING.md) | Red-light running share: `redRunningShare` and `redRunningTime` on the driver behaviour, runners pass red only in its first seconds while moving, a counted `red-running` event, absent = today, schema 44, rows BA138–BA145 (B-9 contract, D237; implemented, D238; M2.6 clamps traced, D241) |
| [DRIVER_FACTOR.md](DRIVER_FACTOR.md) | Driver-factor spread: `driverFactorSpread` on the driver behaviour, the standard deviation of the factor drawn when a vehicle is made, absent = 0.15, schema 43, rows BA131–BA137 (B-4 contract, D235; implemented, D236) |
| [GAP_SEEKING.md](GAP_SEEKING.md) | Gap seeking: a follower opens a gap anywhere in the span (D455); switched on, a refused changer falls back behind its blocker (D458); rows BA194–BA195, BA204–BA205 |
| [STOP_DWELL.md](STOP_DWELL.md) | Stop dwell time: `stopDwellTime` on the driver behaviour, rest in whole ticks of at least that time, absent = today, schema 41, rows BA117–BA123 (B-8 contract, D230; implemented, D231) |
| [OVERTAKING.md](OVERTAKING.md) | Keep to the kerb lane: `kerbLaneBias`, return/pass/undertake gains, rows BA64–BA71 (M3.4 contract, D213; slice 1 implemented, D215) |
| [LANE_CHANGE_DISTANCE.md](LANE_CHANGE_DISTANCE.md) | Lane-change distance: mandatory changes start 200 m before a stub's dead end (Vissim standard), rows BA306–BA309 (M3.4 G6 contract, D806) |
| [ROUTELESS_CHANGES.md](ROUTELESS_CHANGES.md) | Routeless vehicles after Vissim: the first Connector reached, ties equal (D822); lane changes by choice between routeless paths, `RouteTie` draws, rows RC1–RC4 (D823) |
| [OVERTAKING_INCENTIVE.md](OVERTAKING_INCENTIVE.md) | Route (i): an overtaking incentive after SUMO LC2013 (desires that build over time, keep-to-kerb, remain time), keys `speedGainEagerness`…`speedGainRemainTime`, schema 90, rows BA321–BA330 (M3.4, D815–D819) |
| [ROUTE_JOINED_LANES.md](ROUTE_JOINED_LANES.md) | Routes whose lanes join part way along: decisions follow them, changes on successive Links, a Link passed twice, rows BA312–BA320 (M3.2.8b, D809–D810, D812, D814) |
| [SPEED_CONTROL.md](SPEED_CONTROL.md) | Curve speed on Connectors: the behaviour key, the radius, the anticipated bound, rows BA56–BA63 (M3.6 contract, D211; slice 1 implemented, D212) |
| [LANE_CHANGE_DURATION.md](LANE_CHANGE_DURATION.md) | Lane changes as lateral moves: start rule before conflict areas, crossing, end, display, rows BA48–BA53 (M3.4 contract, D204; slice 1 implemented, D206) |
| [WEAVING_FIXTURE.md](WEAVING_FIXTURE.md) | The weaving lab: three Type A weaves as a synthetic fixture, demand and lateral variants, measures, rows BA179–BA183; mechanism evidence, not validation (M3.4, D449) |
| [PERCEPTION.md](PERCEPTION.md) | Look-ahead, observed vehicles, look-back, rear time-to-collision and reaction time (M3.5.0 contract, D179; not implemented) |
| [W74.md](W74.md) | W74 car-following equations, parameters, traits, state and model switch (runs since D138; not validated) |
| [W99.md](W99.md) | W99 (CC0–CC9) car-following equations, parameters, trait, state and model switch; hand-checked cases (contract only, D637; no code) |
| [POSITIONED_ROUTING.md](POSITIONED_ROUTING.md) | Positioned Route recognition and schema 20 |
| [SIMULATION.md](SIMULATION.md) | Simulation core and network model |
| [ENGINEERING_NOTES.md](ENGINEERING_NOTES.md) | Dated measurements, recipes, labs, test notes and the do-not-retry list (moved from NEXT 2026-10-15) |
| [SIGNAL_ACTUATION.md](SIGNAL_ACTUATION.md) | Detectors and actuated signal control, one ring: the HCM terms, the rules, the project objects at schema 91 and what each edit does to them, the editor and its run view, the outputs per phase, a detector's delay (schema 93), a second maximum by time of day (schema 95), rows ACT1–ACT55 (M4.1, D853–D856, D868, D870) |
| [SIGNAL_RINGS.md](SIGNAL_RINGS.md) | Two rings with a barrier (M4.1 B1): crossing, dual entry and simultaneous gap-out from the HCM, MULTRA's own rules, rows RNG1–RNG15 and the owner's choices. The engine, the project file (schema 92), the editor and an example are in |
| [PERMITTED_TURNS.md](PERMITTED_TURNS.md) | Protected-permitted turns: a signal head with a second phase (schema 94), giving way at its conflict areas, the areas made from the dialog, rows PMT1–PMT10 (D869) |
| [AMBER.md](AMBER.md) | Amber stop-or-go: the continuous check, `amberDeceleration`, M0 legacy and acceptance rows (M4.2) |
| [VEHICLE_POSE.md](VEHICLE_POSE.md) | Vehicle pose — rear axle reference and continuous lane changes |
| [PROJECT_SCHEMA.md](PROJECT_SCHEMA.md) | Project schema inventory and partial formal envelope/background/Network/Link/Lane/Connector/reference/SignalHead and signal/right-of-way control measurement and base Route/VehicleInput/RoutingDecision coverage, with version rules |
| [PROJECT_SCHEMA_DEMAND.md](PROJECT_SCHEMA_DEMAND.md) | Definition demand rows of the composed schema: Routes/VehicleInputs/intervals (D363), RoutingDecisions (D364), compositions (D558), modes (D559), vehicle types (D560), behaviours (D561/D563/D564), vehicle classes and link behaviour types (D565) |
| [PROJECT_SCHEMA_FEATURES.md](PROJECT_SCHEMA_FEATURES.md) | Feature rows of the composed schema: zones (D566), studies/clockStart/study area (D567), map (D568), Macro settings/runs (D569), trip-rate sets (D570), deterrence sets/cost matrices (D571), period factors (D572), mode-choice sets/nests/logsum (D573, MCS1–MCS3), procedures (D636, PRS1–PRS3) |
| [NETWORK_EDITOR.md](NETWORK_EDITOR.md) | Native network editor |
| [NETWORK_EDITOR_CONNECTORS.md](NETWORK_EDITOR_CONNECTORS.md) | Native network editor — Connectors |
| [CONNECTOR_FOUR_POINT_MOUTH.md](CONNECTOR_FOUR_POINT_MOUTH.md) | Centred Connector axis and four-point mouths |
| [EDITOR_WORKFLOW.md](EDITOR_WORKFLOW.md) | History, keyboard editing and rotation |
| [AUTHORING_EXTENSIONS.md](AUTHORING_EXTENSIONS.md) | Link geometry actions, positional-reference safety and shared markings |
| [MIGRATION.md](MIGRATION.md) | Native entry points, frozen migration baselines and replay compatibility |
| [DEMAND_TIME_TYPES.md](DEMAND_TIME_TYPES.md) | Time and type Demand — slice 6 |
| [DEMAND_CATALOGS.md](DEMAND_CATALOGS.md) | Project Demand catalogs — slice 5 |
| [M3_CONTRACT.md](M3_CONTRACT.md) | M3 right-of-way contract |
| [M3_8_CONTRACT.md](M3_8_CONTRACT.md) | M3.2.8 behaviour contract |
| [LANE_LOCKS.md](LANE_LOCKS.md) | Draft (D578), not implemented: lane locks at dead ends, the evidence from the ratchada-latphrao study, options A–D, rows LL1–LL8 and the owner's questions (B50) |
| [MERGE_MOUTH.md](MERGE_MOUTH.md) | M3.2.4e (D593): a taken-over merge covers the measured mouth overlap and waits 1 m short of it; rows MM1–MM7 |
| [STOP_LINES.md](STOP_LINES.md) | Draft (D591), not implemented: derived waiting positions for conflict areas, a Stop line tool, schema migration and rows SL1–SL8 (M3.2.12) |
| [VISIBILITY.md](VISIBILITY.md) | How far a yielding driver judges the gap at a conflict area: schema 80, 100 m default, rows VS1–VS8, measured unchanged at 100 m (D607) |
| [START_UP.md](START_UP.md) | Moving off at green as Vissim: a vehicle type's acceleration curve and a behaviour's temporary lack of attention, schema 81, rows SU1–SU9, measured on saturated M0 (D608) |
| [DIFFUSION.md](DIFFUSION.md) | Removing a vehicle stuck waiting for a lane change, as Vissim's waiting time before diffusion: a behaviour's `diffusionTime`, schema 82, rows DF1–DF8 (D613) |
| [YIELD_IMPATIENCE.md](YIELD_IMPATIENCE.md) | A waiting driver accepts less: Aimsun's gap reduction (a behaviour's yield time, a rule's or marker's final gap and timing) and SUMO's impatience at conflict areas, schema 84, rows YI1–YI9 (D618) |
| [PRIORITY_RULES.md](PRIORITY_RULES.md) | Draft (D604), not implemented: Vissim-style priority rules, a stop line with conflict markers and no conflict area, rows PR1–PR10; waits on the owner's choices §8 |
| [UI_GEOMETRY.md](UI_GEOMETRY.md) | Dialog geometry checked on Linux (cell editors, clipping, overlap, text fit): U1 in every dialog test, U2 a sweep of every action's dialogs at 1/1.5/2× in Thai and English (D678, D680) |

Return to [the task reading map](../README.md#read-by-task).
