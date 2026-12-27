# NEXT as it stood on 2026-12-27, whole

Archived when NEXT was cut to open items. Nothing here is current.

# NEXT — what a session does first

The single live to-do, **open items only**:
- what shipped is in [PROGRESS](../PROGRESS.md), the [archive](README.md) and the
  [decision record](../decisions/RECORD.md);
- gates are in [ROADMAP](../ROADMAP.md);
- owner items are only in [OWNER_SITTING](../plans/OWNER_SITTING.md) and its [Windows sheet](../plans/OWNER_SITTING_WINDOWS.md).

Rewrite this file each session ([AGENTS](../../AGENTS.md#session-end)), and keep it under about 10,000 characters (D682).
Detail lives in the linked contracts; the whole file before the last cut is
[NEXT-state-2026-11-27](NEXT-state-2026-11-27.md).

## Standing facts

- **Windows CI builds without precompiled headers.** After adding an include of a header that uses a type whole,
  run `python3 tools/check_no_pch.py build/desktop` (about 9 min).
- **Books:** the owner's five copies and their page rules are in [BOOKS](../reference/BOOKS.md). Attach them with
  `add_repo`, and cite only what you have read.
- **`src/core/` files stay at 500 lines or fewer.** The run's state is `state_types.hpp` since D853; `types.hpp`
  still includes it, so every core user rebuilds on either.
- **M0 is closed** (D369). A change that moves `multra-cli 42` reopens it.
- **Shipped projects (D337, D492):** their purposes and builders are in [their README](../../data/projects/README.md).
  A test that needs `four-leg-signalised` without its cool-down clears it with
  `changeEvaluationPeriod(d, 0, std::nullopt, 0)`.
- **Pipeline ([DEV_PIPELINE](../plans/DEV_PIPELINE.md), D678–D679):**
  - run the sanitizer on the touched test groups;
  - one package per owner sitting, at most five owner items a round;
  - one pull request per topic;
  - a small fix is recorded as in AGENTS' working rules (D682).
- **PRs [#235](https://github.com/Warissakorn/multra/pull/235) (D685–D701) and
  [#236](https://github.com/Warissakorn/multra/pull/236) (D702–D706) are merged.** The current package is
  [#185](https://github.com/Warissakorn/multra/actions/runs/49750314671) (`7c01ef2`), route (i) and D822–D823,
  for section K item 11 (passing on a long Link).
  See the [Windows sheet](../plans/OWNER_SITTING_WINDOWS.md).

- **Milestone D796 closed (D832, owner on #188):** routeless vehicles circle a loop. Vissim's rule, first Connector reached (D821), in for the free walk (D822); changes by choice between routeless paths (D823); core runs lap routes and choices that land elsewhere (D824), signals and speed decisions (D825), priority rules (D826), conflict zones (D827) and lane changes (D828) on every lap; the compile builds lap routes for routeless inputs that loop (D829), with lane changes by choice inside them (D830). Package [#187](https://github.com/Warissakorn/multra/actions/runs/49970508163) (`3b69bd1`), both jobs passed: K item 12 passed on laps and lane changes; a conflict area at the ring merge was refused, fixed by D831, package [#188](https://github.com/Warissakorn/multra/actions/runs/49999022481) (`c14846e`), both jobs passed. The owner passed the merge area on #188: "ผ่าน รถวนรอบ และราวครึ่งหนึ่งออกทุกครั้งที่ผ่านทางออก และรถที่อยู่ในวงรอ". Next milestone: the owner's choice; K item 11 on #188: passing and staying on the kerb lane passed; on realism the owner asks to review lane-change speed and angle; sources gathered (D833); a drawn lane change now lasts 6.28 s (D834), realistic on [#189](https://github.com/Warissakorn/multra/actions/runs/50034748638) (D835); keys off; no cited rule fixes BA328 (D836); the owner set a 5 % cap on signal approaches from observed NGSIM rates (D838–D839); a change now sees a car still on a feeding Connector (D840), so BA328 passes; the owner: "เปิดที่ default", and the shipped default behaviour now carries the keys (D841), package [#190](https://github.com/Warissakorn/multra/actions/runs/50226149028) (`88c3f76`), both jobs passed; owner on #190: "เหมือนที่เห็นใน #189" (D842). Licences in every install and under Help → About MULTRA (D844); README driving-behaviour GIFs (D845); Package [#191](https://github.com/Warissakorn/multra/actions/runs/50254435026) (`4cdb89b`), both jobs passed. Next milestone: the owner's choice.
- **Owner (D806–D820):** K items 8 and 10 passed on #181. Route (i) built after LC2013, off in shipped data (D815–D817); A53 passes on the lab only. Keys off; A53's cap kept everywhere (D820). K item 11 on #185.

## Owner (Windows sheet, in order)

D882 (faster runs and edits) is not in a package yet. On package #200 (#199 could not Run the urban corridor on Windows and panned slowly; D881): L2 (sheet found, D867), I.5, B48, F15, M1. Then G1, H1, C12 (optional). I.5 gates M13/M14. C18 passed on #170 (2026-12-10), item 42 on #169
(2026-12-09). J1, F13 and F14 closed by the owner on 2026-12-22.
- F7–F12 passed on 2026-11-26 and 2026-11-27; item 50 (lane-lock options in the editor), C16 (random streams) and C17 (dynamic assignment page) on 2026-12-02.
- About thirty older looks are carved out to [OWNER_LOOKS_CARVED](../plans/OWNER_LOOKS_CARVED.md).
- Chat decisions still open: B4, B21, B26, B29 (B22 is a host question only).
- A session prepares the build and records the owner's words. Linux tests close none of these (rule 3).

## Urban corridor example (D876)

- Shipped (D876–D878): `data/projects/urban-corridor.traffic.json`, eight junctions, in *Open example*; in package #200.
  Its corners have a 6 m kerb radius since D879 ([JUNCTION_CORNERS](../reference/JUNCTION_CORNERS.md), schema 96).

- How large a network the program carries, and what still grows with it: [NETWORK_CAPACITY](../reference/NETWORK_CAPACITY.md) (D881, D882).

## Signals (M4.1, the current milestone)

- **Slices A1–A4 are in (D853–D856, [SIGNAL_ACTUATION](../reference/SIGNAL_ACTUATION.md)):** single-ring actuated control
  in the engine, the project (schema 91), the editor and the outputs per phase.
- **Slices B1.1–B1.4 are in (D858–D861, [SIGNAL_RINGS](../reference/SIGNAL_RINGS.md)):** two rings with a barrier in the
  engine, the project file (schema 92), the editor and an example.
  **Next: the M4 gate** ([L2](../plans/OWNER_SITTING_WINDOWS.md#l--detectors-and-actuated-signals-m41-d853d861)).
- **Owner on #193:** two layout faults (D862), Properties as folding headings and the review's eight findings (D863) are
  fixed after it ([the review](../evidence/ui-review-2026-12-23.md)); so are a code review's seven and a crash (D864).
- **Owner on #194:** the signal status moved in a run, UI density and text off its middle: fixed after it (D865).
  A second review's two in the controller dialog, too: heads through both forms, OK off a low screen (D866).
  Both passed on #195, 2026-12-23: "ผ่านทั้ง 4 ข้อ".
- Windows package #200 (built 2026-12-26, passed) holds D857–D881. The owner passed L1 on #192, 2026-12-23
  ([the Windows sheet](../plans/OWNER_SITTING_WINDOWS.md)).
- Meso and UTDF refuse an actuated controller (§10.5).
  Node analysis takes one now ([NODE_ANALYSIS_A8](../reference/NODE_ANALYSIS_A8.md), complete, D872–D875; in package #200).
- The M4 gate's timing sheet is [found](../evidence/l2-timing-sheet.md) (D867); the owner builds and times it. B4 still needs a study's own.
- The sheet showed three things with no setting; all are in now. Detector delay ([SIGNAL_ACTUATION §13](../reference/SIGNAL_ACTUATION.md), schema 93, D868) and
  protected-permitted turns ([PERMITTED_TURNS](../reference/PERMITTED_TURNS.md), schema 94, D869) are in package #196; a second maximum by time of day (§14, schema 95, D870) is in #197.

## Editor and tests

- **Thinning `EditorWindow` (D685–D701).** `ObjectTabContext` has a test adapter (`tests/fake_object_tab_context.hpp`).
  The Connector, Link and Background Properties pages are panels over the shared `PropertiesHooks`
  (`properties_page.hpp`). `object-tab-panel` (three tabs) and `properties-panel` (three pages) test them with no
  window. The summary block is `SelectionSummary` (D692). The appearance section is
  `AppearancePanel` (D693) and the road behaviour type `RoadBehaviourPanel` (D695). Every Properties section is now a
  panel. The four demand tabs are panels with their dialogs (D696–D699), tested in `demand-panel`. The head dialog is
  `SignalHeadEditor` (D700). The Links, Connectors and Signal heads tables are
  `NetworkTables` (D701). Its no-echo rule is held twice (`syncing_` and the signal blockers); dropping one is a
  separate, small decision. Every tab of authored objects is now a panel; the Objects dock itself, Problems and
  Results stay on the window. The single run is `SingleRun` (D716) and the batch and comparison jobs `SeedBatches`
  (D717), both without Qt and tested without a window (`single-run`, `seed-batches`). Their tables and notes stay on
  the window (`editor_batch.cpp`, `editor_compare.cpp`, `editor_results*.cpp`).
  Open (D694): one sweep timeout after D693 did not recur in about 30 runs. If the sweep's watchdog ever reports
  "no progress … at <place>", start there. "at start-up" points at the startup recovery prompt (`recoverDialog(true)`)
  offering a sibling scale's draft. The owner should look at Properties on Windows in the next
  package.
- **UI_GEOMETRY ([§5](../reference/UI_GEOMETRY.md), D680–D683).** The sweep now selects before it triggers (124 dialog
  views per scale) and checks widgets set on cells; 0 findings. D702–D705 show each table's tab first, sweep four
  shipped projects and a run-time fixture: 8 actions not reached, all needing a run, a map, a study area or the
  automation server ([§5](../reference/UI_GEOMETRY.md)); leave them unless the owner asks. D706 presses the panel
  buttons that open dialogs (the Macro set editors) and fixed the Procedures dialog's overlap at 1.5 and 2. The sweep's
  reach is now complete short of a run or a map; what is left is the owner's look (below).
- **The owner's Windows look (D683, D706):** fields in tables now fill their cells, square, and a narrow column widens to
  its field (decision flows, OD grid, junction template roles, controller, parking lot). The Procedures dialog (Results →
  Procedure → the procedures button) now scrolls on a short screen. Both are in package #159. Closed 2026-12-22 (F13, F14).
- **Owner on #159 (D762–D766):** Excel-style table fields (D765) and the panels of D764 (D766) are in package
  #160; #161 adds D767 (one pole per stop line). #162 adds D768–D770 (Properties flicker, tabs, Excel cell editing).
- **Not chosen, ask first:** sorting by header click; cell selection in one-object lists (D490).
- **Object table:** the other tabs wait for the owner's B48 verdict on the Study periods pilot (D525).

## Engine (Micro)

- **Stopping at lines ([LINE_STOP](../reference/LINE_STOP.md) §11, [LINE_SETBACK](../reference/LINE_SETBACK.md) §9).**
  `lineRest` is always on, and an absent `lineSetback` is 1 m (D677). Open:
  - The clamps behind slower or creeping leaders, amber holds and joins are braked or traced (D725–D737,
    [LINE_APPROACH](../reference/LINE_APPROACH.md) §10–§12, [RULE_LOOKBACK §8](../reference/RULE_LOOKBACK.md#8-reopened-g1r-1-one-segment-upstream-d731)).
    What is left per run is in [the evidence](../evidence/coarse-dt-clamps.md): W74's dt 0.5 joins (1.02 on M2.6) and
    MERGE_CLAMPS J2 late catch-ups (0.23 at dt 0.1, D737). Nothing open here without new data.
  - Startup lost time below HCM's 2.0 s: a missing reaction at green, not a line question (S1-g by rear
    0.72–0.95 s against 1.79, D744). Any `reactionTime` value needs a citation (D178).
  - A priority rule sees only its conflict segment: a known limit (D675; G1R kept as a patch).
- **M3.8 motorcycles ([MOTORCYCLES](../reference/MOTORCYCLES.md), D745):** slices 1–3 are in (D748 keys; D749 §4 in
  the tick, amended by D752; D751 [the lab](../reference/MOTORCYCLE_LAB.md) and the dialog fields). Waiting on the owner:
  - **Owner asked (D763):** a car past a roadside rider: only where widths clear; lane parking, M3.7.1 not built.
  - **Clamps** in scenes 1–2 come from LATERAL §6's speed-widened band (MOTORCYCLE_LAB §4); a passing-speed rule
    would be its own contract, the owner's call.
  - **Cost:** +55.9 % (D750); shared bodies −0.13 % not kept (D753); a real cut picks bodies by segment, ask first.
  - **Values (slice 4):** the cited rider preset `presets/rider-lateral-cited.json` (0.36 / 0.60 m, 0.6 m/s; D757),
    not loaded. `reactionTime` 0.79 s (D759), filtering keys 30 km/h and 14 m (D760–D761). Open: lane position, W74 keys.
- **Speed:** the leader search bisects by rear on a bucket of more than 16 spans (D738); M2.6 and the benchmark sit near
  the +0.5 % bar. Measure with callgrind and hash events ([ENGINEERING_NOTES](../reference/ENGINEERING_NOTES.md)).
- **Phase 1 of `stepSimulation`** is still one body (D495). Split it only with callgrind before and after.
- **M6:** every run re-run on `e048cf2` (D739, [evidence](../evidence/m6-rerun.md)): S1-a 1,895 veh/h (pass); S2-c 3/3;
  S2-b and S2-a 3 of 4 (both miss `x` 0.85 by 0.5 point); U-c 2 of 5, U-a 0 of 5 (follow-up 6.5 s against 3.3). These are
  M6's verdicts (owner, D740); the first runs are history. Calibration still waits for independent data (R7 inD,
  Q4 (d)); S1's part of the gate is S1-a alone (D720). Independent data searched (D741,
  [evidence](../evidence/m6-ngsim-sources.md)): NGSIM is open but its Peachtree file is one period with no usable signal
  time base; a published Peachtree figure is shown as S1-g (D742–D743: engine 1,876 against 1,773 veh/h, +5.8 %; lost time 0.35
  against 1.79 s); inD needs the owner's application.
- **Weaving (M3.4, [WEAVING_FIXTURE](../reference/WEAVING_FIXTURE.md)):** a certain clamp behind a slower leader is braked instead (D722, corrected by D724, LINE_APPROACH §10): 3 → 1 over seeds 42–81 at ×0.6–×1.2; the one left is a steadily braking leader over several ticks. Times and capacity wait for NGSIM; the next step is the owner's. A routing
  decision on a weave is not supported.
- **Lateral and gap seeking** are closed by the owner (D444–D458). There is no shipped preset without a citation.
- **Counted study Ratchadaphisek × Lat Phrao** ([README](../../studies/ratchada-latphrao/README.md)): the failing case of
  the lane-lock defect, not tuned further (D544). The owner saw `entryLanes` and `missedExitAfter` in the editor and
  passed them (item 50, 2026-12-02).

## Levels (Macro → Meso → Micro, D378)

- **M9, M10 and M12 are closed** (D719, D787, D785); each keeps the not-yet-validated marker.
  M11.5 is in, placed decisions too (D550–D551). The contracts are linked from the archived NEXT.
- **Meso (M11):** the gate needs the benchmark, which waits on the owner's copy of Boyles et al. 2025 (D315).
  Priority at a Node waits on Brilon and Wu (2001).
- **Macro:** B21 (Sheffi Fig. 5.1). Whether the Furness target and cap become a setting is still open from D1.
- **M13/M14:** the owner looks at A9, the canvas slices and UT10 (I.5) on Windows. Slice D of the canvas starts
  only on the owner's go. The Vistro median patch waits until Vistro's link numbering is confirmed.
- **Project schema (D558–D636):** every root feature is mapped up to `procedures`. The next slice is the owner's
  pick. A single "nonempty array of Object" kind is proposed but not booked (D574).

## Process

- **Owner, on GitHub:** require `Native C++` before merging to main.
- Milestone status statements are not checked against code, and the user guide has no Thai edition (D502).
