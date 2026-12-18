# Weaving lab clamps: a follower brakes into a slow-moving leader (D721)

2026-12-02. Not validated; development evidence (rule 4). Linux, headless build, `main` at `a0335c3`.
Asked for by the owner's answer D720 (weaving's next step: the seed-48 clamp, failure-first).

## Seed 48 no longer clamps

`multra-weaving-sweep . --seeds 42-51 --factors 1.0`: 0 clamps, lateral off and on. The draw has
changed since D459 (later engine decisions), so seed 48's case is gone, not fixed.

## The same kind of clamp is still there

`multra-weaving-sweep . --seeds 42-81 --factors 0.6,0.8,1.0,1.2`: 3 clamps in 320 runs.

| Factor, lateral | Seed | t (s) | Vehicle, route | Speed before | Leader, speed | Gap to the leader's rear before the tick |
|---|---|---|---|---|---|---|
| ×1.0, off | 52 | 434.5 | 1809, `route-12/lane-2` (Weave 150 m) | 1.08 m/s | 1723, 0.36 m/s | 2.05 m |
| ×0.8, on | 76 | 598.1 | 1915, `route-47/lane-1` | 1.22 m/s | 1851, 0.41 m/s | about 2.05 m |
| ×1.2, on | 58 | 685.5 | 2516, `route-30/lane-1` | 4.97 m/s | 2251, 3.18 m/s | about 2.1 m |

Gaps from `occupiedSpans` (seed 52) or from positions and the 4.5 m body (the other two).

## Cause (seed 52, traced tick by tick)

1. At t = 434.4 s, 1723 (`route-13`, creeping at 0.37 m/s) changes from lane 4 into lane 3, 2.13 m
   ahead of 1809 (1.26 m/s), measured rear to front.
2. The rear check (`safeAt`, `src/core/lanes.cpp`) asks the follower's own law for one tick: it
   answers −1.82 m/s², within the trailing key, and the tick's 0.117 m fits the 0.13 m beyond
   `standstillDistance` (2 m). The change is accepted.
3. One tick later 1809 is 0.05 m beyond the standstill gap and closing at 0.72 m/s. No braking
   the type allows stops it there, so the hard cap clamps it (−10.8 m/s²).

The underlying gap is in the prototype law (`src/core/following.cpp`). In `braking` mode it is the
linear `−closing/T + (gap − desiredGap)/T²`. It knows nothing of the hard cap at the standstill gap.
The floor that does (LINE_APPROACH §7, D258/D583) acts only behind a **standing** leader. Behind a
leader creeping at 0.1–3 m/s nothing makes the stop feasible. The other two clamps show the same
picture: mode `braking`, a slow leader, about 2.05 m to its rear, then a one-tick stop.
The lane change in step 1 is how seed 52 got there. Seed 76's follower made no lane change in its
run; seed 58's last ticks were not traced further.

## Prior measurement

LINE_APPROACH's **F2** (D256) is a floor behind a leader that is *braking*
(`−v² / (2·(gap − s0 + sL))`). It was measured and not adopted: unscoped it changed the CLI pin and
added two M2.6 clamps, and F2c reshaped ordinary braking in about 1,900 law evaluations per M2.6 run.
None of the three leaders here is braking hard, so F2 as written would not catch them all.

## Options (for the owner, before code)

- **(a) A floor behind a slow leader near the standstill gap.** Only in `braking` mode, only when
  the linear law cannot stop before `standstillDistance` at the type's maximum: then
  `−closing² / (2·max(0.01, gap − s0))`, capped at `maxDeceleration`. Narrower than F2c (it binds
  only where a clamp is otherwise certain). Changes bytes wherever it binds; the CLI pin
  (`multra-cli 42`, M0) must be checked.
- **(b) A rear check that looks past one tick.** Accept a change only if the follower can still stop
  behind the changer at its maximum deceleration after this tick. It prevents seed 52's cut-in; whether
  it touches seeds 76 and 58 is not known (76's follower made no change).
- **(c) Both.**
- **(d) Leave it.** 3 clamps in 320 runs, all past ×0.8, are recorded as a known limit.

*Session's recommendation:* **(a)**, scoped as above, measured first against the M0 pin, the M2.6
clamp count and the four product projects, before any default changes.

## Outcome (D722)

The owner chose (a) ("เอาตามแนะนำ", 2026-12-02). The rule, rows BA278–BA279 and the measurements are
in [LINE_APPROACH §10](../reference/LINE_APPROACH.md#10-behind-a-slow-moving-vehicle-d722). The
floor credits the leader as the hard cap does (it may stop at the maximum), not at its present
speed: a first draft that held the leader at its speed still clamped BA278's case, because the cap
treats a leader creeping at 0.37 m/s as nearly standing. Over the same 320 runs: 3 clamps → 0.

## Review (D724)

D722's trigger treated the leader as stopping dead. On M2.6 it braked 5 vehicles at up to 8 m/s² for 19
ticks behind leaders at 3–13 m/s with no clamp to prevent; M2.6's summaries did not show it, a per-tick state
hash did. The "3 → 0" above came from that early braking. Corrected to mirror the cap one tick at a time
(LINE_APPROACH §10): weaving clamps 3 → 1, served and delay identical; every shipped project byte-identical.
The one left, seed 58 at ×1.2 on, is a steadily braking leader over several ticks.
