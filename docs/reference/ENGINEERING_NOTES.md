# Engineering notes — measurements, recipes and reverted ideas

Moved out of [NEXT](../NEXT.md) on 2026-10-15 so the session path stays short. These are dated
working notes for engine, evaluation and performance work: read the section your task touches.
What to do next stays in NEXT; decisions and their reasoning stay in the
[decision record](../decisions/RECORD.md). Every number here carries its date and build; re-run
before repeating it (AGENTS working rules).

## Open engineering notes from 2026-10-05/06 (non-owner parts)

What was built is history: [ROADMAP](../ROADMAP.md) M2.8/M3.2.4/M3.3, PROGRESS and the
[decision record](../decisions/RECORD.md). No owner, merge or validation gate below is closed.

- **Driving behaviour** (D120, [plan](../plans/DRIVING_BEHAVIOUR.md), [contract](../reference/DRIVING_BEHAVIOUR.md)).
  Do not treat inverse selected-type headway as selected-type throughput (D122). W74 runs since
  D138 and is **not validated**; the [clamp trace](../evidence/w74-clamps.md) found no W74 defect.
  The cited, uncalibrated preset is `data/driver-behaviour/presets/w74-sumo-defaults.json`
  (D176, [evidence](../evidence/w74-preset.md): ≈3.44 s discharge, 3.2–4.7 clamps per run, most
  at amber held as red). The [completeness review](../audits/DRIVING_BEHAVIOUR_REVIEW.md) (D177) orders what follows:
  perception and 2D-occupancy contracts first, W99 seventh. Keep prototype runs byte-identical (BA18).
- **Merge admission** (M3.2.4e): its own admission contract and failure-first clearance tests
  before runtime reservations widen to the physical mouth.
- **Demand** ([DEMAND_IMPROVEMENT](../plans/DEMAND_IMPROVEMENT.md)): further distributions,
  exact-count or dynamic routing need their own contract. M2.1, M2.7 and M2.8 stay open
  sub-milestones of the closed M2 (R5).


## Session work without the owner — details

Pick one per session, as the user asks. Rows and contract come first for engine work.

- **Vehicle turning after phase 3:** rear-axle display, optional axle data and continuous
  lane-change guidance are implemented ([contract](../reference/VEHICLE_POSE.md)). Next engine work
  needs separate acceptance rows for swept-body conflict clearance and between-lanes
  occupancy. Audit where `occupiedSpans`/conflict reservations use scalar length;
  reproduce a rigid heavy vehicle whose displayed swept body exceeds that envelope
  before changing admission.
  Steering feasibility and articulated trailer joints are separate slices. Keep the
  traffic front-bumper distance contract distinct from displayed axle coordinates;
  owner appearance review does not validate swept paths or traffic behaviour.

- **M3.2.8a.1 — moving merge anticipation.** D108 completes the source first-step
  slice (M3.2.8a.1a): queue entry waits until ordinary following/integration fits the
  current leader clearance. On D107 geometry, 120 stress runs remove 3 source clamps;
  21 moving minor clamps remain. Read [source evidence](../evidence/source-first-step.md),
  the original [diagnosis](../evidence/m3.2.8a-clamps.md) and ROADMAP first. Trace the current
  moving cases, then write anticipation/failure-first rows before changing motion.
  Preserve the buffer, D50 setback, maximum deceleration and genuine emergency reporting.
  Post-entry lane changes can introduce a new leader; the source guard does not cover that.
  Do not claim clamp-free or close M0/M3 owner observations.
  D232 traced the zone-line cases: [give-way line clamps](../evidence/give-way-line-clamps.md).
- **Per-lane shares (D32; one weight per entry-Link lane since D71).** No canvas gesture sets one.
  The input table row shows set weights since 2026-10-03 (`laneSplit`).
- **Keyboard-only equivalents** of the route and vehicle-input gestures (M1.25/M1.26).
- **M3.4 — lane-change behaviour refinements** (the M3.2.8c remainder, carved out by R7):
  - Discretionary changes (D95, rows A47–A55; hold D101, rows A56–A58; both off): visibility at
    areas and a between-lanes state are unwritten. A change
    is instantaneous in the engine; the Run view uses a continuous rear-rolling spatial guide (phase 3).
  - `laneChangeDistance`, only on a network where changes are measured late (D87; D89 found
    left-turners change at the first tick allowed).
  - Vissim's cooperative lane change (a vehicle moving out of the way) is not modelled.
  - Free walk with no decision stays lane-fixed, and positioned recognition now follows M2.1.3
    ([contract](../reference/POSITIONED_ROUTING.md)).
- **Conflict areas, later, not booked:** a branching (diverge) kind, red-red status, front/rear
  gap and visibility.
- **Split targetStanding (measurement only).** Is the target lane standing at its own red, or in
  a queue spilling back? Add it to `--wait-causes` only when a behaviour row needs it.
- **Lateral cost (D209, [evidence](../evidence/lateral-perf.md)).** Switched on, the lab's cost was
  `occupiedSpans`' lateral copies and `moveLaterally` rebuilding every body each tick. Build bodies
  only near movers; skip the neighbour loop inside a precomputed clear band; keep `lateralCounts`
  inline. Next, if lateral keys ship on a large network: `followerFilter`'s `frontPart` per vehicle.
- **Engine cost after D90.** Linux/GCC 15.2 callgrind (2026-10-01): lane-change work ≈3%; the
  9.1% state copy is gone (D91).
  - Before any new baseline replaces 4.35G, run a **same-compiler** callgrind at `b472e05`,
    `f9964f1` and HEAD. The 4.01G was GCC 15.2 against D70's 13.3, so not comparable.
  - 2026-10-08, MSVC Release on P-cores, M2.6 CLI run (wall median 634 → 568 ms): `observe`'s
    per-line walk and queue matching (155 → 97 ms) and publish's vehicle copy (98 → 88 ms) are
    done. Split now: compile ≈116, step ≈316, observe ≈97 ms.
  - **Compile** (D163, 2026-10-14, Linux GCC 13.3 RelWithDebInfo, study template):
    `compileDocument` 45.9 → 30.2 M Ir, 6.1–6.7 → 4.0–4.1 ms; `routelessIssues` and Run's
    `expandRouteless` share one `RoutelessWalks` (walks 76 → 52 per compile) and each compile or
    validation builds `runtimeSections` once (7 → 2). **Owner check:** the MSVC Release
    compile figure (≈116 ms before) on the M2.6 CLI run. Still open: `validateDocument`'s own
    expansion is the third walk set (≈24 walks, sharing it with Run means proving its
    `withRoutingDecisions` input equals Run's), then phase 1 (≈110 ms). The
    `MovedEvent::segmentId` string copy would need an event-interface decision.
  - 2026-10-13, Linux GCC 13.3 callgrind, one M2.6 run (3.88 G Ir): step 80 %, observe 18 %,
    compile ≈2 % (D140 shrank it). **Do not retry** reusing the source-candidate refs/spans as
    the main snapshot without a new measurement: only 5,242 of 36,000 ticks qualify (no arrival
    inserted, no route decision), worth ≈1–1.5 %. Batches gain far more from D152 (seeds in parallel).
    **Done for the exact case (D584, 2026-11-18)** after a new measurement: on an oversaturated
    network (Ratchada study, 3,666 pending) insertion builds the snapshot on 35,981 of 36,000 ticks.
    Release headless, seed 42: study 35,057 → 32,756 M Ir (−6.6 %), wall 2.76 (2.74–2.80) →
    2.55 (2.47–2.64) s; M2.6 3,907 → 3,845 M Ir (−1.6 %), wall in noise. Left on the study:
    `publishMoves` 23 % (two `Vehicle` moves per vehicle-tick ≈2.7 %, under the 5 % bar),
    `MovedEvent::segmentId` copies ≈3.7 % (event-interface decision), `observe` 8 %. Insertion still
    builds the whole fleet's spans to test one entry gap: a local leader search at the source is the
    structural lever there.
  - 2026-10-14 (D164), same build, M2.6 run 3,833.9 → 3,364.2 M Ir (−12.3 %; wall ≈0.41 s, noisy):
    signal events reuse `headColors`, queue lines walk only crossing routes (`observe` 713 → 404 M),
    `generateArrivals` checks due time first. Owner check: MSVC Release wall on P-cores. Left,
    measured: `closestVehicle` 8 %, `occupiedSpans` 9 %, the `MovedEvent::segmentId` copy 2 %
    (event-interface decision), `Vehicle` moves 2 %.
- **Node evaluation cost (D279, 2026-10-20, GCC 13.3 RelWithDebInfo callgrind, seed 42):** four-leg
  with a Node 1,303.6 → 1,128.8 M Ir, T-junction with a Node 256.2 → 233.2 M; `SectionAccumulator::observe`
  325.8 → 150.9 M. Left there: `advance`'s crossing tests (≈83 M) and the event maps.
- **Linux replay of D91–D94:** CI (`native.yml`) is the evidence.
- **M3.2 closure rows:** a diverge acceptance-fixture row (R7; the D98 lab is a development bed,
  not evidence), then `plans/M3_ACCEPTANCE.md` §4, the rows a session can fill ([2026-10-03 review §7, S5](../archive/ROADMAP-review-2026-10-03.md#7-proposed-sequence--owner-free-sessions-after-o1)).
- The entry-acceleration bias in movement delay needs travel-time sections (M5), not a correction
  factor.


## Working notes

- **`check` builds every executable (2026-11-21).** `cmake/check_builds_all.cmake` makes `check`
  depend on every executable target, collected after all subdirectories. Before, a test binary not
  named with `add_dependencies(check …)` (`behaviour-lab-ui`, `cli-consistency`'s fixture) ran stale
  against rebuilt shared libraries and crashed once `DriverBehaviour` grew.
- **Road-scale edits (D384, 2026-10-28, Linux, Release, median of three).** Fixture: a k×k grid of
  Roads 200 m apart, two owned templates (2+2 ranked 2, 1+1 ranked 1), every crossing confirmed
  as a junction at 2 m. F3 on every Road (k=15, 480 Roads): 96.3 s → 80 ms. One edit renaming a
  Road (k=30, 1,860 Roads, 900 Nodes): 1.24 s → 121 ms; within it `nodeIssues` 744 → 1.4 ms and
  `settleNodes` 466 → 118 ms. Documents, issues and settled results compared byte for byte at each
  step. The probe was a scratch test, not committed; what remains is `settleNodes` (Nodes × Roads
  box tests and their legs), the first thing to measure if editing at this scale is slow again.
- **Stale precompiled headers (2026-10-22, Linux, Ninja + GCC).** After `AuthoringDefinition` gained
  a member (D293), an incremental build left `multra_shell`'s objects and its `cmake_pch.hxx.gch`
  from the day before. Every Qt UI test then segfaulted in `drawZones`, with a document pointer
  read at the old layout. Deleting the `cmake_pch.hxx.gch` directories, then `cmake --preset
  desktop` and a rebuild, fixed it; the crashed runs also left recovery locks in `~/.qttest`
  (`EDIT_RECOVERY_LOCK` in `m1-workflow`). After a model struct changes, if UI tests crash, do this
  before suspecting the code. The build rule was not investigated, and CI's clean builds are not
  affected.
- **Seeds.** Use at least 40 seeds (42–81) for any before/after comparison of one movement (D88).
  A right-turn movement's per-seed change has an SD of about 7 s.
- **The `b472e05` "before" recipe:**
  1. Make a scratch worktree and copy in the diagnostic's two files.
  2. Add its source to `multra_eval`.
  3. Patch `runProject`, uncommitted, to observe it behind an environment variable.
  4. `cmp` the default output first.
- **Lane-change lab (D98):** `data/projects/lane-change-lab.traffic.json`, built from
  `tools/lane_change_network.hpp`, tested by `lanelab`. Any lane-change work iterates there first.
  - Scenes: Overtaking, Three lanes, Lane drop, Diverge.
  - Lane drop is the D96 case. It has no discretionary span, and the downstream second lane stays
    empty, so D95 does not close D96's run-side gap.
- **Test wall time (2026-10-16, Linux 4 cores, desktop Debug):** `ctest` 253 s serial, 67–68 s
  at `-j4`, 58–60 s at `-j8`; `check` (now parallel) 294 → 74 s. CI check steps before: desktop
  5m54, sanitizer 8m12, headless 3m57 (run 554).
  Parallel on CI (run 555): desktop 1m23, headless 1m55, release 0m28, Windows ctest 0m40, but
  sanitizer 9m39 (ctest 465 → 524 s, each test 3–5× slower). Locally the sanitizer suite scaled
  952 / 475 / 254 s at 1 / 2 / 4 jobs (peak 4.5 GB). A serial rerun (run 556) took 13m18, so the
  sanitizer step's CI time is runner noise, not parallelism; all presets run in parallel.
- **Editor hit-testing (2026-10-16, Release, offscreen):** `multra-editor-benchmark 200 20`
  `hitObjects` 8.28 → 1.22 ms, wireframe 14.24 → 4.61 ms (median of 3). What is left in
  wireframe is building every centre stroke before the bounds check. `select` was ≈22 ms at 200
  intersections (`notifySelection`); on 2026-11-07 (Release -O3, median of 3) it is 3.3 ms, redraw 3.2 ms,
  `hitObjects` 1.0 ms, so nothing is booked.
- **Tests:** add every new model test group to `MULTRA_TEST_GROUPS`, or `all-model-tests`
  fails (D70). The longest test is `m26study_merge` (≈6 s, Linux). `scenario-run-ui` paints
  every 100th Step (2.8 s CPU on a P-core).
- **What M3 shows:** M3.1 supplied merge arbitration only, a deterministic gap-time/headway
  threshold, not a calibrated critical-gap model. Derived stop lines sit 1 m short of the join
  (D50). M3's done-condition (minor-road delay responds to gap time) rests on development
  evidence only; no gate result is inferred.
- **Macro benchmark cost, MA15 (D294, 2026-10-22, Linux GCC 13.3, -O2):** Sheffi's Figure 5.1
  (3 links, q = 10) at `kMacroDefaults` converges in 13 iterations (gap 6.4 × 10⁻⁵). Wall time
  79–87 µs per run (mean of 2,000 runs, 3 repeats). callgrind for one run: 0.47 M Ir inclusive in
  `assignMacro`, 2.46 M for the whole process. The harness was a scratch `main` linking
  `src/macro/assign.cpp` and `graph.cpp` (not kept). Three links set no budget for a city network;
  measure again on the first real one.


## Do not retry without a new measurement

- **A kinematic floor on prototype braking behind a standing leader (D227, 2026-10-17, `a6f5af6`):**
  in braking mode with `leader.speed == 0`, take at least `v²/(2 · gap)`. Over four-leg seeds 42–81
  the shipped JSON stayed byte-identical. With 30 km/h cars it removed the two red-onset clamps
  (seeds 47, 68) but added a creep clamp in seed 56 (0.002 m/s at the line). It changes the
  prototype's braking law, so it would need its own rows and the owner's choice. D256 measured it
  again on the shipped M3.2.8a.1 clamps ([LINE_APPROACH](LINE_APPROACH.md)): scoped to
  `amberDeceleration`, M2.6 17 → 5 with the TS rows kept. Adopted, on by default, by D257/D258.

- **Removing the M3.2.8b courtesy (D71):** without cooperation M2.6 was 61.6 s with a 404 s wait.
- **`comfortableDeceleration` for commitment (D69):** it clamped the major road.
- **The Run view "slowing down" over a run (2026-10-02):** this is the vehicle count warming up,
  not a leak. Per manual Step, cost rises 1.9 → ~3.8 ms over 12,000 steps of M2.6, and after
  Reset it restarts low and climbs the same way.
  - Scene items stay ≈270; the BSP index and the pending queue are ruled out. ≈67% is Qt widget
    painting (callgrind, Linux).
  - Windows (D99): painting was 93% of a Step. The grid cache and the hidden-Results skip halved
    12,000 Steps (107 → 57 s).
  - Left per Step: canvas ≈1.4 ms, window flush ≈1.1 ms, run label relayout ≈0.8 ms. Measure
    with `multra-run-view-benchmark`, not by hand.
- **Static run layer (D281, 2026-10-20, Linux RelWithDebInfo offscreen, 1600×1000):**
  `multra-run-view-benchmark data/projects/m2.6-study-template.traffic.json 6000 2000`, median of 3:
  24,609 → 17,642 ms (events 20,640 → 13,742 ms). Before, `QGraphicsPathItem::paint` was 32 % of a
  Step and `QLayout::activate` 20 %. The cache's premultiplied pixmap rounds antialiased edges up to
  24 levels apart on ≈40 px (run-presentation compares within 32). Heading-up follow redraws the
  cache every frame (no gain there). Owner check: Windows paint (OWNER_SITTING E22). On Windows
  (Qt 6.5.3, CI) a half-transparent background photo's antialiased border lands a fraction of a pixel
  apart from the live paint: ≤60 levels on ≈1.2k px; its interior matches.
- **Run status outside the central layout (D282, 2026-10-20, same benchmark):** 17,642 → 15,750 ms
  per 6,000 Steps (median of 3; ranges 17,120–17,919 and 15,598–16,252). Same picture; the
  window relays out only when the status's wrapped line count changes.
- **Run vehicle items reused (D283, 2026-10-20):** callgrind, 1,500 Steps of the run-view benchmark:
  15,517 → 14,716 M Ir (−5.2 %), `drawRunItems` 2,372 → 1,554 M. Wall 15,750 → 15,355 ms per 6,000
  Steps, inside the clock's spread, so callgrind decides. Left: signal bars and their casings are
  still rebuilt each frame (`removeItem` 530 M).
- **Docs check parses each target once (2026-10-21, Linux GCC 13.3):** `multra-check-docs .`
  re-parsed a document's anchors for every anchored link (`RECORD.md` 332 times) with regexes
  built per call. Now cached per document, regexes static: callgrind 24,976 → 865 M Ir; wall
  (median of 3) Release 2,278 → 86 ms, Debug ≈20,400 → 714 ms; ctest `documentation` 21.1 → 0.6 s.
- **Setting the Run/Pause icon only when it changes:** layout stayed 2,439 → 2,438 ms per 3,000
  Steps, because the word-wrapped `editorRunInfo` label relayouts the window every Step anyway.
  Reverted. The lever was that label's layout; D282 moved it into a host with no layout.
  Superseded by D487 (2026-11-07): once the D463 Properties summary stopped asking for a relayout on
  every LayoutRequest, setting the action only on a change was part of a 32.9 → 19.2 s run (6,000
  Steps, median of 3). Alone it is still within noise; alone the summary gate is −14 %.
- **One `refreshRun()` per Step instead of two:** 2,169 → 2,342 ms per 1,000 Steps, inside the
  spread. Reverted. Qt paints once per event-loop pass.
- **`redraw()` copying only the primary Link:** −1.2% of `redraw()`, inside the clock's spread.
  What is left in a frame is M1.23's culling and LOD.
- **Publishing inline when a scenario has no zone (M3.2.3a):** 52.05M against 51.29M instructions
  for the three-phase loop. Reverted.
- **Node detail from one conflict list (D343, 2026-10-26, Linux GCC 13.3, Release):** a scratch
  harness of k unconnected four-arm coarse Nodes (`putRoad`/`applyTemplate`/`putNode`/`setNodeCoarse`,
  then `generateNodeDetail` per Node), median of 3: k = 4 730 → 85 ms, k = 16 15,667 → 3,133 ms.
  What is left still grows with the network: `automaticConflicts` is network-wide and recomputes
  `connectorSurface` per pair (55,872 calls at k = 4, 65 % before D343). The per-pair probe: rebuild
  the list before each authoring call and compare the entry with `==` (equal on all 973 pairs).
- **Call-local Connector surfaces (D351, 2026-10-26, Linux GCC 14.2, Release -O3):** same
  unconnected four-arm recipe, compiler paused during timings, median of 3: k = 4 74.49 →
  60.96 ms; k = 16 3,058.83 → 2,728.20 ms. This is about 18 % / 11 % less wall time, still above
  the 1.5 s target. Both complete generated JSON documents are byte-identical to the baseline
  (SHA-256: k = 4 `c7231ed584fa55c7ab8fe7f9146d9db54043d88f9f819ea00505f4588f5d6e42`,
  k = 16 `9d49beba88abaf41ccc51f6e93a0ba0c5fa513cf69113fc5243cbae68f03bd27`).
  `tools/node_detail_benchmark.cpp` retains the drawing recipe; run
  `multra-node-detail-benchmark 16 output.json` for three timings and a document to compare.
  Baseline/after linked the same Commands/Project libraries with only the Model library replaced.
  Earlier timings taken while compiling were discarded. No Windows or Qt UI evidence.
- **Candidate ID checks (D352, 2026-10-26, Linux GCC 14.2, Release -O3):** the retained
  `multra-node-detail-benchmark`, no concurrent compiler: k = 4 48.39 → 45.43 ms (median of 3),
  k = 16 2,516.11 → 2,312.06 ms (median of 6, two batches of three with before/after order
  reversed). The two 16-Node batch medians were 2,474.01 → 2,308.22 ms and 2,558.21 → 2,315.89 ms.
  The pooled reduction is about 8 %; the 1.5 s target is still open. Both full output documents
  are byte-identical, with the same k = 4/16 SHA-256 values recorded above for D351.
  Allocation now scans for each candidate without building a full `std::set`; worst-case bulk
  allocation still scans quadratically. No persistent index or invalidation policy was added.
- **Resolve merge sides once (D353, 2026-10-26, Linux GCC 14.2, Release -O3):** a scratch
  SIGPROF/backtrace sampler at a requested 2 ms CPU interval (1,663 before samples) put 75.9 %
  of stacks under `mergeGroups` and 74.4 % under `resolveControlPath`. Whole benchmark sampling
  includes setup; percentages are approximate inclusive samples, not instruction counts.
  `mergeGroups` resolved each authored pair once per group. Reordering that pure work to once
  per call preserves ordered incoming groups and explicit-control flags, with no retained cache.
  Uninstrumented, no compiler running, `multra-node-detail-benchmark`: k = 4
  41.86 → 26.94 ms, k = 16 2,193.07 → 608.73 ms (medians of three). Both full JSON files retain
  D351's hashes above. The local 1.5 s target is met; milestone/Windows/UI gates remain unchanged.
  An after sample (470 stacks) puts `locateChecked` at 6.4 % nearest-model-frame samples versus
  63.4 % before. Future work needs a new profile; network-wide conflict scope is unchanged.
- **Moving the located segment id into `MovedEvent` (2026-11-07, Release -O3 -g1):** one string copy
  fewer per vehicle-tick, output identical. callgrind `multra-engine-benchmark 48 900`: 14,870 →
  14,578 M Ir (−2.0 %), below the 5 % worth a change; reverted. At 48 crossings allocation and string
  construction are ≈14 % of Ir, spread over the step's vectors (spans, refs, events), so one copy is
  not the lever; the per-tick containers would be.
- **Optimisation pass of 2026-11-19 (D597–, GCC 13.3, Release `-g1`, seed 42):** baseline study
  32,935 M Ir, M2.6 3,841 M, `48 900` 14,578 M. On the corridor the per-part scans dominated: the
  Segment-entry scan in `publishMoves` 15.5 % (D597: −28.9 %) and `frontPart` 5.9 % (D598: −5.6 %, short routes +0.5 %). Not taken, measured:
  the two `Vehicle` moves per vehicle-tick are 5.9 % inclusive on the study, so one move fewer is
  ≈2.9 %, under the bar; insertion's own snapshot is now the step's (D584), so a local leader
  search at the source would move that cost rather than remove it.
- **Leader search by rear, measured and reverted (2026-11-19):** `closestVehicle` is 15.7 % of the
  study's Ir (queues of tens of vehicles per segment, each scanned by every follower). Tried: a second
  per-bucket order by rear (ties by position), `lower_bound` past spans that cannot reach the front,
  stop at the first that passes; long buckets only, out of line. Event hashes identical. Study
  32,889 → 30,394 M Ir (−7.6 %), but M2.6 +2.4 % and the 48-crossing benchmark +5.0 % with a
  threshold of 8, and −6.2 % / +2.3 % / +4.9 % at 24: the fixed cost per tick (the extra pass in
  `bucketSpans`, the size branch in the inline scan) outweighs the saving where queues are short.
  A version that keeps the order across ticks (vehicles rarely overtake in a lane) is the lever left.
  - **Kept-order attempt, measured and reverted (2026-11-23, D627; GCC 13.3, Release `-g1`, seed 42):**
    baseline study 34,553.6 M Ir, M2.6 4,031.1 M, `48 900` 10,226.8 M. Each bucket held by (rear, span
    index), filled back to front so the fleet's id order (older vehicles further along) carries last
    tick's order, repaired by insertion; the scan stops at the first span that passes. Event hashes
    (every event of every shipped project that runs and the study, seeds 42 and 43) identical in all
    variants. Study / M2.6 / benchmark: a full insertion pass −8.2 % / +0.3 % / +1.8 %; the same with the
    last key in registers −8.9 % / −0.2 % / +0.9 %; a per-segment last-rear array marking buckets to
    repair −8.8 % / +0.2 % / +1.1 % (the benchmark has more segments than spans per tick); the fill
    comparing with the bucket's previous item and repairing only marked buckets −8.8 % / −0.1 % / +0.6 %;
    on top of D626 −8.8 % / −0.2 % / **+0.8 %**. The bar (benchmark at most +0.5 %) is missed: the fill's
    check is ≈49 M Ir and register allocation around the inlined scan ≈+50 M, against a ≈60 M saving
    where queues are one or two long. A per-bucket order stored in `SimState` was not built: it needs
    the `types.hpp` split and an id-to-span map per tick, and would still pay the per-item check after
    every move. Also seen: insertion rebuilt every bucket after
    each inserted arrival (`insertion.cpp`), so `bucketSpans` ran about twice per tick; D635 drops the rebuild after the tick's last arrival.
- **Leader search bisects long routes (D626, 2026-11-23):** `closestVehicle` walked every route part
  behind the vehicle (`part.start + part.length < distance`: 583 M Ir, 5.7 % of `48 900`). Routes of more
  than 8 parts now `partition_point` to the first part not wholly behind, as `frontPart` (D598); short
  ones keep the scan. Benchmark 10,226.8 → 9,623.7 M Ir (−5.9 %), study +0.15 %, M2.6 +0.25 %; event
  hashes identical.
- **Insertion rebuilds buckets only for a later candidate (D635, 2026-11-23, GCC 13.3, Release `-g1`, seed 42):**
  after an arrival `insertArrivals` rebuilt every bucket, but after the tick's last arrival nothing read them:
  `stepSimulation` resolves the snapshot again whenever the fleet grew. Benchmark `48 900` 9,623.9 → 9,546.0 M Ir
  (−0.81 %); `stepSimulation` inclusive on the study 31,837.0 → 31,821.7 M (−0.05 %) and M2.6 3,532.6 → 3,529.5 M
  (−0.09 %), measured under a scratch harness that also hashes every event, so its totals are not comparable with the
  entries above. Event hashes (every shipped project that runs and the study, seeds 42 and 43) identical.
  Left: an arrival tick still resolves refs, spans and buckets twice (insertion's over the survivors, then the
  step's over the merged fleet); reusing insertion's would need the snapshot permuted into id order.
- **Leader search by rear on a queued tick (D738, 2026-12-02, GCC 13.3, Release, seed 42, whole-run Ir):** after the
  step's buckets are built, `orderByRear` returns at once unless some bucket holds more than 16 spans. Then it
  fills a second item order per bucket, back to front (the fleet's id order puts older vehicles further along) and
  repaired by insertion on (rear, span index), with each bucket's largest front − rear. Phase 1 of `stepSimulation` then calls the
  out-of-line `closestByRear` instead of the inline `closestVehicle` (other callers keep the scan; both give the same leader): `lower_bound` past rears that cannot reach the vehicle's front (largest extent plus
  1e-6 m spare), stop at the first rear beyond the nearest gap, a rounded tie to the lower span index. Study / M2.6 / `48 900`: baseline 44,394.0 / 4,439.1 / 10,517.2 M Ir;
  **shipped: −8.95 % / +0.42 % / +0.48 %**. Variants: the dispatch inside the inline `closestVehicle` (every caller)
  −9.24 % / −0.30 % / +0.43 % as first built, −9.17 % / −0.20 % / +0.54 % once its prototype's environment read was
  removed (code layout alone: the benchmark's `stepSimulation` +38 M); threshold 4 −9.22 % / +4.38 % / +6.15 %; the
  longest bucket counted inside `bucketSpans` (insertion calls it per arrival) +0.85 % and +0.86 % on the benchmark,
  branch-free over the segments +0.83 %, through the spans +0.55 %; threshold 4 −9.22 % / +4.38 % / +6.15 %; the benchmark never takes the sorted path; its
  cost is the per-tick pass over the segments (≈25 M) and code layout. Equivalent variants swing ±0.3 %, so M2.6 and
  the benchmark both sit near the bar. Event hashes (every
  shipped project that runs and the study, seeds 42 and 43) identical at threshold 16 and with the sorted path forced
  on every tick. Not tried: keeping the order in `SimState` across ticks (the `types.hpp` split).
- **Sharing the published bodies for the sideways step (D753, 2026-12-03, Release, the motorcycle lab, seed 42):**
  `stepSimulation` 1,467.1 M Ir; one build for §4 and `moveLaterally` 1,465.2 M (−0.13 %) with a flat store, +8.6 %
  with a vector per vehicle. Not kept: each pass still scans every vehicle to choose its bodies. Event hashes identical.
- **Not booked:** `compileDocument` (paid once per Run) and the `push_back` work left in
  `occupiedSpans`. The per-tick fleet sort is already a merge.
- **Measure the engine with callgrind, not the clock,** when resolving a few percent: wall time
  swung ±7%.
  - Baseline (2026-09-26, Release, after D70): the M2.6 one-hour run is 4.35G instructions,
    median 0.45 s wall.
  - Split: `stepSimulation` 66%, `observe` 26%, `compileDocument` 4%.
