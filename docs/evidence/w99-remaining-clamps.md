# What W99's remaining clamps are (D726)

2026-12-02. Not validated; development evidence (rule 4). Linux, headless build at `4a538af` (D725).
A scratch probe, not committed: for every safety clamp it records the vehicle's state before the
tick, its physical leader on its own route parts (gap, speed, same route or not), and the nearest
signal head ahead and its colour.

## Finding: almost all are amber holds, from fixtures without `amberDeceleration`

`docs/evidence/w99-discharge-behaviour.json` (BA231's W99 fixture, used by
`multra-w99-discharge-sweep`) carries no `amberDeceleration`. Without the key, AMBER's bare rule
(D147) holds amber as red: a vehicle too close to stop is held at the line, and the hard cap clamps
it. The shipped behaviours (the prototype) carry 3.0, so their vehicles decide stop-or-go instead.

Seeds 42–81, dt 0.1:

| Project | W99 clamps | At an amber line (within 5 m, leader further) | Behind a vehicle within 5 cm of CC0 | Other |
|---|---|---|---|---|
| Four-leg | 203 | 195 (96 %; 1.3–16 m/s, median 9.6, braking at the maximum) | 8 | 0 |
| M2.6 | 725 | 675 (93 %) | 39 | 11 |

The same holds for the shipped `line-stop-lab` (seeds 42–51): 50 of its 51 clamps are amber holds. Its
`w99-lab` and `w74-lab` are copies of the evidence fixtures (data/projects README), and neither carries
the key. Nothing records leaving it out on purpose.

## With `amberDeceleration` 3.0 (the prototype's value), scratch copy of the fixture

| Project | dt | Clamps per run, D725 → with the key | Mean headway (s) | Startup lost time (s) |
|---|---|---|---|---|
| Four-leg | 0.1 / 0.25 / 0.5 | 5.08 / 5.08 / 5.58 → 0.25 / 0.05 / 0.25 | 1.9781 → 1.9760 (dt 0.1) | −0.4262 → −0.4017 |
| M2.6 | 0.1 / 0.25 / 0.5 | 18.12 / 18.07 / 18.25 → 1.20 / 1.20 / 1.73 | 2.4439 → 2.4377 (dt 0.1) | −1.0912 → −1.0393 |

The discharge figures move because cars that can no longer stop at amber now go: that is the amber
rule working, not a change to W99.

## What is left with the key (four-leg 10, M2.6 48, seeds 42–81 at dt 0.1)

- **Behind a vehicle that has almost stopped** (four-leg 10 of 10, M2.6 36): the leader at
  0.0001–0.008 m/s, the follower at 0.25–0.37 m/s, 7–10 mm beyond CC0. §10's floor fires but its
  0.01 m guard under-brakes, and only a *standing* leader gets §8's "final millimetres" rule (a cap hit
  within the maximum is braking, not a clamp).
- **Behind a vehicle from another route** (M2.6 12): a leader 0.14–1.2 m beyond CC0 on a different
  route, the follower often in free mode: a join that puts the leader in front at short range
  (MERGE_CLAMPS territory, not the floor).

## Questions for the owner

1. **The fixtures.** Add `amberDeceleration` 3.0 to the W99 and W74 discharge fixtures? The pinned
   files stay as evidence of their runs; new files would carry the key, and later sweeps would use them.
2. **`line-stop-lab`.** Add `amberDeceleration` 3.0 to `w74-lab`, `w74-sumo` and `w99-lab`? Its outputs
   change (50 of 51 clamps are amber holds).
3. **Then the final millimetres behind a creeping leader:** §8's rule extended to a leader below a small
   speed, measured first.

*Session's recommendation:* 1 and 2 yes (the amber decision is what every shipped prototype already
has; the clamps it removes are not about W99), then 3.

## Outcome of questions 1 and 2 (D727)

The owner took the recommendation ("เอาตามแนะนำ", 2026-12-02).
- **New fixtures:** `w99-discharge-behaviour-amber.json` and `w74-discharge-behaviour-amber.json`, the pinned
  files plus `amberDeceleration` 3.0 and an `-amber` id. The pinned files stay as the evidence of their runs.
- **`line-stop-lab`:** `w74-lab`, `w74-sumo` and `w99-lab` carry `amberDeceleration` 3.0
  (`tools/line_stop_lab_network.hpp`, regenerated; `linesetback.lab_committed_file_is_the_builder_output` checks it).

Seeds 42–81 (the lab 42–51), committed code:

| Run | dt 0.1 / 0.25 / 0.5 clamps per run | Mean headway (s), dt 0.1 | Startup lost time (s), dt 0.1 |
|---|---|---|---|
| W99, four-leg | 5.08 / 5.08 / 5.58 → 0.25 / 0.05 / 0.25 | 1.9781 → 1.9760 | −0.4262 → −0.4017 |
| W99, M2.6 | 18.12 / 18.07 / 18.25 → 1.20 / 1.20 / 1.73 | 2.4439 → 2.4377 | −1.0912 → −1.0393 |
| W74, four-leg | 10.53 / 11.70 / 13.90 → 0.33 / 0.25 / 0.82 | 3.2339 → 3.2289 | −1.5745 → −1.5331 |
| `line-stop-lab` (all W99) | 51 clamps in 10 runs → 1 | — | — |

W74's clamps, which D723's floor barely moved, were amber holds too.

## Outcome of question 3 (D728)

[LINE_APPROACH §12](../reference/LINE_APPROACH.md#12-the-final-millimetres-behind-a-creeping-vehicle-d728): the final
millimetres behind a creeping leader are braking. W99 amber sweeps at dt 0.1: four-leg 0.25 → 0.00 per run, M2.6
1.20 → 0.65; `line-stop-lab` 1 → 0. What is left at dt 0.1 on M2.6 (26 clamps over 40 seeds): 12 joins from another route and 14 behind a creeping
leader within 5 cm, not yet traced. A candidate, unverified: the cap the floor mirrors credits the follower's maximum,
the engine's credits the leader's type and subtracts a hidden length.

## The 14 creeping cases traced (D729)

Instrumented step, M2.6, seeds 42–81, dt 0.1: in all 14 the follower's move equalled the cap to six decimals.
It passed it by 1e-18 to 2e-5 m: 11 by under a micrometre (the two sums round differently; §10 credits the
leader the follower's maximum braking, the engine the leader's type's), two by 13–20 µm, behind leaders at
0.025–0.031 m/s, where the credit differs, and one (0.021 m/s, leader on another route) by 20 µm because its
stop is beyond the maximum. The landing now uses the engine's cap (LINE_APPROACH §12, D729): 26 → 13 clamps,
all 13 behind a leader on another route.
