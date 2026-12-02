# NEXT — what a session does first

The single live to-do, **open items only**:
- what shipped is in [PROGRESS](PROGRESS.md), the [archive](archive/README.md) and the
  [decision record](decisions/RECORD.md);
- gates are in [ROADMAP](ROADMAP.md);
- owner items are only in [OWNER_SITTING](plans/OWNER_SITTING.md) and its [Windows sheet](plans/OWNER_SITTING_WINDOWS.md).

Rewrite this file each session ([AGENTS](../AGENTS.md#session-end)), and keep it under about 10,000 characters (D682).
Detail lives in the linked contracts; the whole file before the last cut is
[NEXT-state-2026-11-27](archive/NEXT-state-2026-11-27.md).

## Standing facts

- **Windows CI builds without precompiled headers.** After adding an include of a header that uses a type whole,
  run `python3 tools/check_no_pch.py build/desktop` (about 9 min).
- **Books:** the owner's five copies and their page rules are in [BOOKS](reference/BOOKS.md). Attach them with
  `add_repo`, and cite only what you have read.
- **`src/core/` files stay at 500 lines or fewer.** Split `types.hpp` with the first engine slice that edits
  `Vehicle` or `SimState`, and measure the rebuild before and after (see the archived NEXT).
- **M0 is closed** (D369). A change that moves `multra-cli 42` reopens it.
- **Shipped projects (D337, D492):** their purposes and builders are in [their README](../data/projects/README.md).
  A test that needs `four-leg-signalised` without its cool-down clears it with
  `changeEvaluationPeriod(d, 0, std::nullopt, 0)`.
- **Pipeline ([DEV_PIPELINE](plans/DEV_PIPELINE.md), D678–D679):**
  - run the sanitizer on the touched test groups;
  - one package per owner sitting, at most five owner items a round;
  - one pull request per topic;
  - a small fix is recorded as in AGENTS' working rules (D682).
- **PRs [#235](https://github.com/Warissakorn/multra/pull/235) (D685–D701) and
  [#236](https://github.com/Warissakorn/multra/pull/236) (D702–D706) are merged.** Package
  [#157](https://github.com/Warissakorn/multra/actions/runs/46354525274) (`d748b45`) carries both and waits for the owner's
  sitting; its four items are at the top of the [Windows sheet](plans/OWNER_SITTING_WINDOWS.md). D707 (column headers, G5)
  and D708 (wheel focus, message lines) came after #157 and go in the next package. B46 passed on #157; item 42 is to
  look at again there.

## Owner (Windows sheet, in order)

E32, item 42 (B46 passed 2026-11-30), B48, C18, I.5, G1, H1, then C12 (optional). Package #157 carries E32 and three
looks (F14 Procedures, F13 fields in tables, J1 Properties).
- F7–F12 passed on 2026-11-26 and 2026-11-27; item 50 (lane-lock options in the editor), C16 (random streams) and C17 (dynamic assignment page) on 2026-12-02.
- About thirty older looks are carved out to [OWNER_LOOKS_CARVED](plans/OWNER_LOOKS_CARVED.md).
- Chat decisions still open: B4, B21, B26, B29 (B22 is a host question only).
- A session prepares the build and records the owner's words. Linux tests close none of these (rule 3).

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
- **UI_GEOMETRY ([§5](reference/UI_GEOMETRY.md), D680–D683).** The sweep now selects before it triggers (124 dialog
  views per scale) and checks widgets set on cells; 0 findings. D702–D705 show each table's tab first, sweep four
  shipped projects and a run-time fixture: 8 actions not reached, all needing a run, a map, a study area or the
  automation server ([§5](reference/UI_GEOMETRY.md)); leave them unless the owner asks. D706 presses the panel
  buttons that open dialogs (the Macro set editors) and fixed the Procedures dialog's overlap at 1.5 and 2. The sweep's
  reach is now complete short of a run or a map; what is left is the owner's look (below).
- **The owner's Windows look (D683, D706):** fields in tables now fill their cells, square, and a narrow column widens to
  its field (decision flows, OD grid, junction template roles, controller, parking lot). The Procedures dialog (Results →
  Procedure → the procedures button) now scrolls on a short screen. Both are in package #157.
- **Group docks (D709):** the six task groups of object tables are their own docks, tabbed along the bottom; changing
  group or page resizes nothing (Linux only). The owner's look on Windows goes in the next package: drag a group out,
  float it, and Reset. Splitting each table into its own dock was advised against; ask before doing it.
- **Not chosen, ask first:** sorting by header click; cell selection in one-object lists (D490).
- **Object table:** the other tabs wait for the owner's B48 verdict on the Study periods pilot (D525).

## Engine (Micro)

- **Stopping at lines ([LINE_STOP](reference/LINE_STOP.md) §11, [LINE_SETBACK](reference/LINE_SETBACK.md) §9).**
  `lineRest` is always on, and an absent `lineSetback` is 1 m (D677). Open:
  - W99 behind a slower leader: §10's floor now applies to W99 too (D725, LINE_APPROACH §11): clamps per run 8.4 → 5.1
    (four-leg), 33.8 → 18.1 (M2.6), headways unchanged. The rest were amber holds (D726): the fixtures and `line-stop-lab` now carry
    `amberDeceleration` 3.0 (D727; new `*-discharge-behaviour-amber.json`). W99 0.25 / 1.20 per run, W74 0.33, the lab 51 → 1.
    The final millimetres behind a creeping leader are braking (D728, LINE_APPROACH §12): W99 four-leg 0.00 per run at dt 0.1,
    M2.6 0.65; the lab 0. The landing uses the engine's own cap (D729): M2.6 0.33 per run. Left on M2.6 (13 in 40 runs):
    12 joins and one beyond the maximum; and the coarser time steps (M2.6 0.42 / 1.40 per run at dt 0.25 / 0.5).
    The joins came from a give-way rule that read only its 21 m conflict connector (D730); a rule now also reads the
    segment before, up to a red (D732, [RULE_LOOKBACK §8](reference/RULE_LOOKBACK.md#8-reopened-g1r-1-one-segment-upstream-d731)):
    W99 M2.6 13 → 1 in 40 runs (the one left is not a join), W74 141 → 90. §10–§12 now apply to W74 too (D734): W74
    clamps per run at dt 0.1 four-leg 0.03, M2.6 0.23. §10 now fires whatever the leader's speed (D736): W99 at dt 0.5
    M2.6 0.82 → 0.05 per run. Known limits ([evidence](evidence/coarse-dt-clamps.md)): W74's dt 0.5 clamps are joins
    (1.02 per run on M2.6); W74's 0.23 at dt 0.1 are mostly MERGE_CLAMPS J2 late catch-ups (D737). Nothing open here
    without new data.
  - Startup lost time below HCM's 2.0 s: a missing reaction at green, not a line question. Any `reactionTime`
    value needs a citation (D178).
  - A priority rule sees only its conflict segment: a known limit (D675; G1R kept as a patch).
- **Speed:** on a tick with a bucket of more than 16 spans the leader search bisects by rear (D738): study −9.0 %,
  M2.6 +0.42 %, the 48-crossing benchmark +0.48 % (bar +0.5 %: both near it), events identical. No order is kept in `SimState`, so the
  `types.hpp` split still waits for the first slice that edits `Vehicle` or `SimState`. Measure with callgrind and hash
  events ([ENGINEERING_NOTES](reference/ENGINEERING_NOTES.md)).
- **Phase 1 of `stepSimulation`** is still one body (D495). Split it only with callgrind before and after.
- **M6:** every run re-run on `e048cf2` (D739, [evidence](evidence/m6-rerun.md)): S1-a 1,895 veh/h (pass); S2-c 3/3;
  S2-b and S2-a 3 of 4 (both miss `x` 0.85 by 0.5 point); U-c 2 of 5, U-a 0 of 5 (follow-up 6.5 s against 3.3). These are
  M6's verdicts (owner, D740); the first runs are history. Calibration still waits for independent data (R7 inD,
  Q4 (d)); S1's part of the gate is S1-a alone (D720). Independent data searched (D741,
  [evidence](evidence/m6-ngsim-sources.md)): NGSIM is open but its Peachtree file is one period with no usable signal
  time base; a published Peachtree figure is shown as S1-g (D742–D743: engine 1,876 against 1,773 veh/h, +5.8 %; lost time 0.35
  against 1.79 s); inD needs the owner's application.
- **Weaving (M3.4, [WEAVING_FIXTURE](reference/WEAVING_FIXTURE.md)):** a certain clamp behind a slower leader is braked instead (D722, corrected by D724, LINE_APPROACH §10): 3 → 1 over seeds 42–81 at ×0.6–×1.2; the one left is a steadily braking leader over several ticks. Times and capacity wait for NGSIM; the next step is the owner's. A routing
  decision on a weave is not supported.
- **Lateral and gap seeking** are closed by the owner (D444–D458). There is no shipped preset without a citation.
- **Counted study Ratchadaphisek × Lat Phrao** ([README](../studies/ratchada-latphrao/README.md)): the failing case of
  the lane-lock defect, not tuned further (D544). The owner saw `entryLanes` and `missedExitAfter` in the editor and
  passed them (item 50, 2026-12-02).

## Levels (Macro → Meso → Micro, D378)

- **M9 is closed** (D719, 2026-12-02). **M10, M11.5 and M12 are implemented and each waits for the owner:** C18 and
  item 42. The contracts are linked from the archived NEXT.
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
