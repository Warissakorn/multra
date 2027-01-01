# Actuated signal control, slices A1 to A4 and B1.4 (D853–D861) — 2026-12-22

Contract: [SIGNAL_ACTUATION](../reference/SIGNAL_ACTUATION.md). Linux, GCC. Slice A1 is measured against
`432b613`; slice A2 is at the end.

## Rows

- **Forced first.** On a stub that never advances a controller, 13 of ACT1–ACT15 fail. ACT1 (nothing may change) and
  ACT13 (replay) pass there, as they must.
- **A fault found by ACT8.** With a recall from time 0, the first maximum green ran one tick long: the conflicting call
  was first seen at the end of tick 1. `startActuated` now sees it at 0.
- **A row corrected.** ACT11 first placed its vehicles so that the gap fell inside the minimum green, where no headway
  matters. They now start 40 m short of the line, and only the passage time decides.
- **Independent check (ACT11).** HCM 7 Eq. 31-10, read from the page image (PDF p. 2924): MAH = PT + (Lds + Lv)/Sa.
  With PT 2 s, a 10 m zone, a 4.5 m car and 10 m/s it is 3.45 s. A 3.25 s headway holds the green; 3.65 s does not.
  This checks arithmetic, not behaviour.
- **Mutations.** Four, each caught: the rear taken at the end of the tick (ACT11, ACT12); the maximum counted from the
  start of green (ACT4); no call kept at max-out (ACT4); no passage timer at the start of green (ACT6). The last two
  survived the first version of the rows, which gained a case each.

## Unchanged without actuated control

- `multra-cli 42`: the same bytes (M0 stays closed, D369).
- 13 shipped projects at seeds 42 and 43 with `--stop-lines --segment-times --lane-changes`: the same bytes as the base,
  Release builds of both. `macro-four-step` has no Micro input and refuses on both. These are summaries, not a per-tick
  state hash (D724).
- **Cost:** `stepSimulation` on `four-leg-signalised` at seed 42, callgrind: 1,909.2 M → 1,913.8 M instructions, +0.24 %.
  One branch per head per tick finds whether a program or a phase colours it.

## Not measured

The cost with actuated control on, and any behaviour against observed data. `check` passes, `ctest` 408/408 (Linux, Debug, with the desktop). Windows is CI's.

## Slice A2: the project objects (D854)

- **Rows.** ACT16–ACT29 pass (`actuatedproject`; ACT28's dialog in ctest `demand-panel`, ACT29 in
  the junction groups). They were written after the
  code, not failing first, so six mutations test them, each caught: a split measured by subtraction at a bend (ACT23);
  a split that checks only the zone's start (ACT23); only the first part of a cut zone named (ACT20); no pruning of
  deleted detectors (ACT21, ACT25); a refusal without looking at heads (ACT26); the key let through in an old file
  (ACT17).
- **An older fault, found by ACT25 and fixed.** Running a study area dropped every signal head that stands on a
  Connector: the cut kept a head by its Link, and such a head has none. Every head a junction template places stands
  there, so those junctions ran **without signals** in a study-area run. A row on the fixed-time
  `signalised-node-analysis` project failed before the fix. Results of earlier study-area runs over a template-built
  signalised Node need a rerun.
- **From a file.** `four-leg-signalised` with its controller made actuated (minimum 5 s, maximum 30 s, passage 3 s,
  all-red 2 s, a 10 m zone ahead of every line) runs in `multra-cli` at seed 42: all 494 trips complete. Its mean
  delay is 34.6 s against 47.1 s fixed-time. One seed and invented timing: it shows that the path works, not a benefit.
  The same file marked schema 90 is refused at `network.detectors`.
- **Unchanged projects.** `multra-cli 42` and the 13 shipped projects that have Micro input, at seed 42 with `--stop-lines
  --segment-times --lane-changes`, give the same bytes as slice A1 (Debug against a Release base). Summaries, not a
  per-tick hash.
- `check` passes, `ctest` 409/409 (Linux, Debug, with the desktop). Windows is CI's.

## Slice A3: the editor (D855)

- **Rows.** ACT30–ACT34 pass in `actuatedproject` and ACT35–ACT39 in `detector-ui`. They were written after the code.
  Six mutations test the editor rows, each caught in the end: unfinished phases saved; a passage time guessed as 0; the
  user's own ticks lost on a lane change; the maximum timer counted from the start of green; a dragged zone that jumps
  to the pointer; every lane placed at one station. The last **survived** at first, because the test's lanes were
  equally long; ACT35 gained a Link with a bend and now catches it.
- **Occupancy.** ACT34 compares the shown occupancy with positions worked out from the vehicles at each of 3,000 ticks,
  with one zone cut in two.
- **Looked at.** Linux pictures of the tool, both dialogs and a run, in Thai and English, on `four-leg-signalised` with
  its controller made actuated. They changed three things: the dialog grows when it switches to phases, the table's
  headers were shortened so that all ten columns fit, and a phase in amber is named so on the canvas.
- **Not checked:** Windows, a screen other than 1440 × 900 at 100 %, and the owner's own use of it.
- The engine is unchanged: `occupiedDetectors` reads a state with the function the step already used.
- `ctest` 410/410 (Linux, Debug, with the desktop). Windows is CI's.

## Slice A4: the outputs (D856)

- **Rows.** ACT40–ACT44 pass, written with the code. ACT40–ACT42 are worked by hand from the contract's rules. ACT43
  counts the same greens a second way, from the colour events at the heads.
- **Mutations.** Five, each caught in the end: a green cut to the evaluation period; skips counted to the wrong phase; a
  running green left out of the share; a max-out that sticks to later greens; shortest and longest swapped in the batch.
  The last **survived** at first; ACT43 now checks both over the seeds.
- **Unchanged projects.** `multra-cli 42`, and the 14 shipped projects at seed 42, give the same JSON (without the build
  commit) and CSV as D855. One of them, `macro-four-step`, has no Micro run and is refused by both.
- **One look.** `four-leg-signalised` made actuated with invented times (minimum 5 s, passage 2 s), seeds 42–45: West has
  a mean green of 15.3 ± 1.7 s, 14.5 greens a run and no max-out. It shows the output, not a finding about the junction.
  The Results tab at seed 42 agrees with the command line.
- **Not checked:** Windows, and the figures against a real controller's log.

## Slice B1.1: two rings in the engine (D858) — 2026-12-23

Contract: [SIGNAL_RINGS](../reference/SIGNAL_RINGS.md). Measured against `fbe7c43d`'s code (the docs commits after it change none).

- **Forced first.** With a two-ring controller that never advances, all 11 tests of `signalrings` fail.
- **Rows.** RNG1–RNG11 pass. The hand times of RNG2, RNG3, RNG5, RNG6 and RNG8 were also given by a Python prototype
  written before the engine. RNG10 compares eight phases at maximum recall with eight fixed programs at each of
  3,000 ticks. RNG11 runs 200 random plans of 600 s: no two phases lit that a ring or the barrier keeps apart, no call
  left waiting past its bound.
- **Mutations.** Nine; seven caught at once. Choosing the entry after the clearance and relabelling a committed end
  survived; RNG9 and RNG3 each gained a case and now catch them.
- **One ring unchanged.** ACT1–ACT15 and ACT40–ACT42 pass unedited. `multra-cli 42`, 13 shipped projects and
  `four-leg-signalised` made actuated, at seed 42 with `--stop-lines --segment-times --lane-changes`, give the same bytes
  (`macro-four-step` refuses on both). Eight whole checkpoints of that actuated project, over 400 s, are byte-identical.
- `ctest` 411/411 (Linux, Debug, with the desktop). Windows is CI's.
- **Not measured:** cost, and any behaviour against observed data. No project can use two rings yet.

## Slice B1.2: two rings in the project file (D859) — 2026-12-23

- **Rows.** RNG12 passes, and RNG14 (figures of two rings worked by hand), brought forward from B1.4: a file can now
  reach the outputs, and they printed 0 skips for every phase of two rings. Both were written after the code;
  eight mutations test them, each caught. ctest `schema-labels` compares the labelled cases at every schema.
- **From a file.** `four-leg-signalised` made an eight-phase plan (lanes 1–2 of an approach its through phase, lane 3 its
  right-turn phase; minimum 5 s, maximum 30 and 15 s, passage 2 s, all-red 2 s, an 11.5 m zone at each line) runs in
  `multra-cli` at seed 42: 494 trips complete, no safety clamp, every phase served, every green a gap-out. Mean delay
  20.7 s against 47.1 s fixed-time. One seed and invented timing: it shows that the path works, not a benefit. The same
  file marked schema 91 is refused at `definition.signalControllers[0].rings`.
- **Unchanged.** `multra-cli 42`, 13 shipped projects and the one-ring actuated project of slice B1.1 give the same bytes
  as before two rings.
- `ctest` 411/411 (Linux, Debug, with the desktop). Windows is CI's.

## Slice B1.3: two rings in the editor (D860) — 2026-12-23

- **Rows.** RNG13: ctest `ring-ui` (the controller dialog over the fake context, the drawn plan's waits worked by hand,
  then a run and Problems in the real window) and `signalrings` (crossing, merging, behind the head, across the barrier).
  ACT36's column numbers moved by the new columns; its checks are unchanged.
- **On the four-leg example with eight phases** (slice B1.2's file, invented timing): no pair is told to cross. Swapping
  East's and West's through phases tells 1 + 6 and 2 + 5, each turn against the through it opposes.
- **Drawn and read** offscreen in both languages: the dialog at 720 and 1180 px, one ring turned into two, and the run at
  1440 px. Three faults seen there and mended: phase names of one approach covered each other on the canvas (now a
  stack, asserted), headers of thirteen columns crushed the phase's name, and a cell cut its detector count.
- Tests were written after the code; ten mutations test them, each caught.
- `ctest` 412/412 (Linux, Debug, with the desktop). The simulation is untouched: no file under `src/core` or `src/project`
  changed. Windows, with its fonts and screen scaling, is CI's and the owner's.

## Slice B1.4: the eight-phase example (D861) — 2026-12-23

- **Row.** RNG15 passes: the file is its builder's, seeds 42–44 serve all eight phases with no safety clamp, and `ring-ui`
  makes the same phases from the fixed plan in one dialog with four heads left to change.
- **Found by that walk:** a phase renumbered from 1 to 6 kept dual entry off, so a through phase with no vehicle would have
  stayed red beside the opposing one. The proposal now follows the number unless the tick was changed by hand.
- **Against the fixed four-leg,** same roads and demand, seeds 42–51, `--compare` (difference, 95 % CI):

| Movement | Fixed, s | Eight phases, s | Difference, s |
|---|---|---|---|
| West through | 47.7 | 18.9 | −28.8 ± 2.0 |
| East through | 45.7 | 18.8 | −26.9 ± 1.6 |
| South through | 48.4 | 21.1 | −27.3 ± 2.2 |
| North through | 50.7 | 20.9 | −29.8 ± 3.1 |
| West right | 41.7 | 30.6 | −11.1 ± 4.7 |
| East right | 38.8 | 30.1 | −8.7 ± 4.7 |
| South right | 50.4 | 32.1 | −18.3 ± 6.9 |
| North right | 50.8 | 34.5 | −16.2 ± 6.1 |

  Every seed finishes its trips. **This is not a finding about actuated control:** the fixed plan is a split phasing of 120 s
  chosen before MULTRA had conflict areas, not an optimised one; both sets of times are invented; and nothing is
  validated (rule 4).
- `ctest` 412/412 (Linux, Debug, with the desktop).
