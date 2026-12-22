# Actuated signal control, slice A1 (D853) — 2026-12-22

Contract: [SIGNAL_ACTUATION](../reference/SIGNAL_ACTUATION.md). Linux, GCC, against `432b613`.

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

The cost with actuated control on, and any behaviour against observed data. Both need a drawn junction, which slice A2
brings. `check` passes, `ctest` 408/408 (Linux, Debug, with the desktop). Windows is CI's.
