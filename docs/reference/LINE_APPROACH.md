# Stopping cleanly at a line and behind a hard stop (M3.2.8a.1c)

Written 2026-10-19 (D256), as options measured for the owner's choice. The owner chose F1a the same
day, on by default (D257, §7); it is implemented by D258. The owner asked for this contract with measured prototypes before any code (D254). It covers the
clamps that D249, D252 and D253 traced to the prototype following law braking too softly. The
measurements are in the [evidence](../evidence/line-approach.md). No clamp-free claim follows from
it, and no gate is closed. Rule 4 applies: nothing here is validated.

## 1. The problem

The reduced prototype law (SIMULATION; `followingAcceleration`) brakes by a gap-based rule. Near a
standing obstacle, a line or a standing vehicle, that rule softens as the gap shrinks. A vehicle can
then reach the obstacle still moving, and the hard cap clamps it. The traced cases are:
- **Pull-out (J1, 9 of M2.6's 17 after D251).** A minor crawls onto its give-way line still moving,
  counts as `committed`, and pulls out in front of a major vehicle (MERGE_CLAMPS §1, D249's J).
- **Merge creep (M, 3) and one other.** The same softness at a held line or a standing leader.
- **The lane lab's one clamp (D252).** A follower brakes at only 4.4–4.8 m/s² (maximum 8) behind a
  leader stopping hard at its stub lane's dead end.
- **D227's red-onset clamp.** A slow car held at red overshot its line by 1.6 cm at 0.33 m/s.
- **D241's follower class.** Followers of red runners; D246/D247 removed the shipped cases, so a
  5 % red-running copy of M2.6 now has the same 17 clamps as M2.6 (measured, §3).

The late catch-up class (J2, 4) is a major vehicle catching a minor that is still accelerating
from rest. Neither floor below reaches it.

## 2. Options measured

Each option was a temporary patch of `src/core/following.cpp` (and, for J, of
`src/core/simulation.cpp`), built and reverted. All act on the prototype law only; the W74 law is
unchanged.

### F1: a kinematic floor behind a standing obstacle (D227's)

In the law's `braking` mode, with a leader standing (`speed == 0`, a line or a stopped vehicle) and
the vehicle moving, the acceleration is at most `−v² / (2 · gap)`. That is the deceleration that
stops it exactly at the obstacle. The law's final clamp to the type's `maxDeceleration` still
applies, so a stop beyond the maximum still clamps.

- **Unscoped, it changes bare M0 scenarios.** One of the five TypeScript reference rows fails
  (seed 2³²−1). Those rows must never be regenerated (AGENTS).
- **F1a, scoped:** the same floor only for a behaviour that carries `amberDeceleration`, the scope
  MERGE_CLAMPS §2 Q uses. The reference rows pass 5/5 and the CLI pin keeps its bytes. Every shipped
  project's behaviours carry the key, so F1 and F1a give identical shipped outputs.

### F2: a floor behind a leader braking hard

In any following mode but `free`, behind a moving leader that is braking (`acceleration < −0.1`),
the acceleration is at most `−v² / (2 · (gap − s0 + sL))`, where `sL = vL² / (2 · −aL)` is where the
leader would stop at its current braking. This is aimed at the lane lab's follower.

- **F2 unscoped** changes the pin and adds 2 M2.6 clamps.
- **F2c** applies the floor only when it asks for more than the type's
  `comfortableDeceleration`. **F2ca** is F2c scoped by `amberDeceleration`, like F1a.
- **It is broad.** F2c binds in about 1,900 law evaluations per M2.6 run, mostly just past the
  comfortable rate, so it reshapes ordinary braking everywhere, the four-leg included.

### J: a vehicle held at its line on the previous tick is not committed

D249's J, measured again on D251's defaults. A minor that has crept onto its line cannot stop in
about 0 m, so it clamps itself instead.

## 3. Measured (seeds 42–81, from D251's defaults)

| | Four-leg clamps / delay | Lane lab clamps | M2.6 clamps / delay | T-junction delay | Pin, TS rows | Rows (954) |
|---|---|---|---|---|---|---|
| D251 / D255 (today) | 0 / 46.001 | 1 | 17 / 46.010 | 7.069 | same, 5/5 | pass |
| **F1a** | **0 / 46.001, identical** | 1, identical | **5** / 46.026 | 7.099 | same, 5/5 | 1 forcing fails (BA164) |
| F1 (unscoped) | identical | identical | 5 / 46.026 | 7.099 | same, **4/5** | BA164, BA165 |
| F2ca | 0 / 45.986 | **0** | 17 / 46.031 | 7.069 | same, 5/5 | — |
| **F1a + F2ca** | 0 / 45.986 | **0** | **5** / 46.048 | 7.097 | same, 5/5 | 1 forcing fails (BA164) |
| F1 + F2 (unscoped) | 0 / 45.993 | 0 | 5 / 46.071 | 7.125 | **differs, 1/5** | 7 fail |
| J | identical | identical | **27** / 46.010 | 7.069 | same | — |

- **F1a's 12 removals** are J1 9 → 1, M 3 → 0 and the 1 other → 0, with no new clamp. The 5 left are
  J1 1 and J2 4. No overlap in any variant.
- **Delays.** F1a moves M2.6 by +0.016 s and the T-junction by +0.03 s (its minor westbound
  movement 25.13 → 25.49 s, ±2.96), all within the half-widths. Major movements move by ≤ 0.01 s.
  23 of 40 seeds change on M2.6 and on the T-junction; none on the four-leg or the lane lab.
- **How hard F1a brakes.** It binds in about 5 law evaluations per M2.6 or T-junction run, at a median of
  5.9–6.2 m/s² against the law's 3.9–4.1, never past the car's maximum of 8.
- **With `joinAnticipation` on** (D255), F1 gives M2.6 16 → 4 and T-junction 7.545 → 7.606 s.
- **BA164's forcing.** That row forces today's red-head creep clamp with `redLineStop` off. Under F1a
  the floor stops that creeper itself, so the forcing must also switch F1a off.

## 4. Recommendation (the session's, for the owner)

**Adopt F1a as a fifth `clampRules` switch, `standingStopFloor`, on by default.**
- It removes 12 of M2.6's 17 remaining clamps and adds none.
- It keeps the four-leg and lane lab byte-identical, the pin, the reference rows, and every row but
  one forcing.
- It moves delays by less than their half-widths.
- It is the law change D227 measured and booked for this moment, on a real case set this time.

**Do not adopt F2 in any form now.** It removes only the lane lab's clamp, and it reshapes ordinary
braking on every project (about 1,900 binding evaluations per M2.6 run). The lane lab's clamp stays traced and open (D252).

**Do not adopt J.** It turns the pull-outs into self-clamps (17 → 27).

**On or off by default is the owner's call.** On follows D250 for clamp relief, and it moves the
T-junction exercise by 0.03 s. Off keeps every shipped number.

## 5. Rows (BA173–BA178; implemented, D258)

Each row first asserts that its forcing worked (AGENTS).

| Row | Case | Asserts |
|---|---|---|
| BA173 | A car with `amberDeceleration` in braking mode toward a standing obstacle that the law under-brakes (D227's slow car 0.33 m/s at its line; a creeper at a give-way line) | It stops at the obstacle with no clamp; the deceleration is `v²/(2·gap)` |
| BA174 | The same without `amberDeceleration` | Unchanged; the M0 demo, `multra-cli 42` and the TS reference rows keep their bytes |
| BA175 | A moving leader, or a mode other than `braking` | Unchanged |
| BA176 | A stop beyond the type's `maxDeceleration` | Capped at the maximum, so it still clamps (or goes as committed at a line) |
| BA177 | The switch off, alone and with all others off | Today's bytes on the four shipped projects; BA164's forcing switches it off |
| BA178 | Codec and editor | The key at a new schema, round trip, an older schema refused, a non-boolean refused at its path, the Run settings checkbox as one Undo step |

## 6. What stays out

- The late catch-up class (J2) and the lane lab's clamp.
- The W74 law, which has its own braking (W74 §6).
- Calibration of either floor.
- Comfort measures for the harder stops F1a makes.

## 7. The owner's choice and its settings (D257)

The owner took the recommendation on 2026-10-19: F1a, as a project switch that is **on by default**.

- **The key.** `clampRules.standingStopFloor`, a boolean beside MERGE_CLAMPS §3's three and
  JOIN_ANTICIPATION §5's `joinAnticipation`.
- **Absent means on.** The file writes the key only when it is `false`, and that file is
  **schema 47**. A schema 46 or older file carrying it is refused with `EDIT_UNSUPPORTED_FIELD` at
  `definition.clampRules.standingStopFloor`. A non-boolean is refused with `INVALID_CLAMP_RULE`.
- **Scope.** Only a behaviour carrying `amberDeceleration` gets the floor. Bare M0 scenario files
  take no key, so their behaviours without the key keep their bytes, and so do the TypeScript
  reference rows and the CLI pin.
- **Editor.** Run settings gains a fifth checkbox, labelled `standingStopFloor` and ticked by
  default. Confirming the dialog is one Undo step with the other run settings.
- **Engine (D258).**
  - `ClampRules::standingStopFloor`, default `true`.
  - `DriverBehaviour::stopFloor` is runtime-only and never in a file. `createSimulation` (and retune,
    through the same canonical copy) sets it to the switch and `amberDeceleration` together.
  - `followingAcceleration` reads it, so every evaluation of the law gets the floor, hypothetical
    ones included, exactly as D256 measured.
- **Measured (D258).**
  - The four shipped projects reproduce D256's F1a outputs byte for byte on seeds 42–81.
  - Switched off, they are byte-identical to D255.
  - The pin is unchanged, and the reference rows pass 5/5.
  - Ir is +0.13 % (four-leg), +0.18 % (lane lab) and +0.13 % (M2.6).

## 8. Behind a standing vehicle (D583)

**The defect.** §7's floor stops a vehicle at `leader->gap`. For a line that is the hard cap. Behind
a vehicle the hard cap is `standstillDistance` short of its rear, so the floor aimed 2 m too far
and almost never bound. Found in the counted study (ratchada-latphrao, seed 42): motorcycle 3915,
driver factor 0.41, braked at −3.5 down to −1.9 m/s² behind motorcycle 3913, standing at a merge,
and met the cap at 0.67 m/s. The clamp stopped it in one tick (6.7 m/s², maximum 8).

**The rule (owner, 2026-11-18, "แก้ตามที่เสนอเลย").** Same scope as §7 (`stopFloor`: the switch and
`amberDeceleration`; prototype law only):
- **Floor.** In the braking mode, behind the physical vehicle leader when it stands and is the
  nearest obstacle, the acceleration is at most `−v² / (2 · max(0.01, gap − standstillDistance))`,
  capped at the type's maximum (`standingVehicleFloor`).
- **The final millimetres.** When the move still passes the cap and that cap is the standing
  vehicle's, a stop within the type's maximum (`stopAtLine`) is braking, not a clamp, as at a
  give-way line (GIVE_WAY_STOP §2). Beyond the maximum it still clamps.

**Measured.** Study, seed 42: clamps 1 → 0, completed 6,627 unchanged. Every shipped project, seeds
42–51, and `multra-cli 42`: identical except the build commit.

| Row | Case | Asserts |
|---|---|---|
| BA209 | A car 0.08 m short of the standstill gap behind a standing car at 1 m/s | Switch off: it clamps (forcing). On: no clamp, the deceleration is `v²/(2·0.08)`; without `amberDeceleration` the tick is unchanged |
| BA210 | 5 mm short at 0.17 m/s, where the 0.01 m guard under-brakes | Off: it clamps (forcing). On: it stops in braking mode with no clamp; at 1.5 m/s (beyond the maximum) it still clamps |


## 9. Resting at a conflict zone's waiting line (D596)

**The defect (OWNER_SITTING A2, 2026-11-19).** The owner saw a held minor vehicle creep toward its
line and then move off abruptly. A zone's line reached the law as a standing leader, so the law aimed
at `standstillDistance` (2 m) plus `(add + mult · driverFactor) · √v` short of it. The speed term
shrinks only as the vehicle slows, so it crawled for up to about 20 s and settled 2–3 m short; a
release then started it from there, and a re-block a moment later braked it again.

**The rule (owner, 2026-11-19, "ทำเรื่องรถคืบแล้วกระตุกที่เส้นต่อได้เลย").** The line is where the
front stops (STOP_LINES §2), so behind a conflict zone's hold the prototype law's desired gap is 0:
no standstill distance and no speed term. The hard cap at the line finishes the stop within the
type's maximum (GIVE_WAY_STOP §2), so it does not clamp. Scope: zone holds only (authored areas, their
default lines and stop lines, minor at the line and major at the entry). Signal heads, vehicles and a
derived merge rule's line are unchanged, so the four-leg and M2.6 keep their bytes; the W74 law is
unchanged.

**Measured (T-junction, seeds 42–51; the first vehicle of its queue at its first zone line; probes
outside the repo patched the law behind an environment switch, then were reverted).**

| Option | Crawl under 1 m/s within 15 m (s per seed) | Rest gap median / max (m) | Go-then-brake > 2 m/s² within 5 s | Clamps | Minor delay, crossing / near (s) |
|---|---|---|---|---|---|
| Today | 194.7 | 2.65 / 5.15 | 15 | 0 | 26.12 / 16.73 |
| K: the kinematic floor `−v²/2·room` in every mode | 196.4 | 2.67 / 5.22 | 17 | 0 | 26.74 / 17.08 |
| G: rest gap 0.5 m, speed term kept | 184.8 | 1.23 / 3.72 | 7 | 0 | 23.72 / 13.48 |
| S: no speed term, rest gap 0.5 m | 43.3 | 0.42 / 0.50 | 5 | 0 | 20.98 / 10.73 |
| S, rest gap 1.0 m | 42.8 | 0.92 / 1.00 | 6 | 0 | 22.40 / 11.19 |
| **S, rest gap 0 (chosen)** | **13.8** | **0.00 / 0.00** | **0** | **0** | **19.15 / 9.93** |
| S + K, rest gap 0.5 m | 33.9 | 0.50 / 0.50 | 23 | 0 | 21.85 / 10.89 |

- The speed term is the crawl; the standstill distance is the 2 m. The kinematic floor makes a
  vehicle arrive faster and brake harder after a release, so it is not taken.
- M2.6 and the four-leg: same clamp counts (1 and 0 in 10 seeds) in every option scoped to zones.
- The minor delays fall by about 7 s on the crossing turn and 7 s on the near turn: the vehicle no
  longer loses its gap to the crawl. Not validated (rule 4).
- The shipped build reproduces the chosen row exactly (same probe after the patch was removed).

**Two engine details the rule needed.** A stop that ends exactly at the line left a rounding residue
of speed (7·10⁻¹⁴ m/s), which (a) `committed` read as unable to stop, admitting the vehicle into a
blocked area, and (b) the cap then clamped. So, at a zone's hold only: a vehicle at its line below
`kStoppedSpeed` is not committed (`zoneHold`), and a stop ending at the line, or a residue under
10⁻⁶ m/s against it, comes to rest there without a clamp (`stepSimulation`).

**Rows this moved, each on purpose.** BA146 now pins the even stop to the line (90.0) instead of
89.988; BA121 puts its waiting vehicle at the line (90, not 87) and both variants now stand the whole
wait; BA119 allows the arrival tick (rest up to 2 s + one tick); PL8's `t_f` tolerance is 1.2 s, since
the saturated Stop's follow-up fell from 12.7 to 6.6 s and the fit gained a third point (PRIORITY_LINES).

| Row | Case | Asserts |
|---|---|---|
| LA1 | Seeds 42–46, first vehicle of its queue, at rest before its zone line | Front within 0.05 m of the line (forcing: more than 50 rests; with the flag off this row fails) |
| LA2 | The same vehicles | No vehicle spends 3 s under 1 m/s within 15 m of its line |
| LA3 | Released from rest | None brakes harder than 2 m/s² within 5 s while still short of its line |
| LA4 | The same runs | No safety clamp |

`zonelinerest` holds LA1–LA4 and a unit row: standing 1 m short, a zone's line lets the vehicle move
up; a vehicle or another line does not.

## 10. Behind a slow-moving vehicle (D722)

**The defect ([evidence](../evidence/weaving-moving-leader-clamps.md), D721).** §8's floor acts only
behind a vehicle that stands. Behind one creeping at 0.1–3 m/s, the braking mode's linear law can
leave the follower a few centimetres beyond `standstillDistance` while it still closes; no braking
the type allows then stops it, and the hard cap clamps it. Weaving lab, seeds 42–81 at ×0.6–×1.2:
3 clamps in 320 runs, all of this kind.

**The rule (owner, 2026-12-02, "เอาตามแนะนำ"; trigger corrected by D724).** Same scope as §7 and §8
(`stopFloor`: the switch and `amberDeceleration`; prototype law, braking mode, the physical vehicle leader
when it is the nearest obstacle), behind a moving leader (slower than the follower until D736; see below):
- **The cap it mirrors.** MERGE_CLAMPS §2 B credits the leader one tick of maximum braking:
  `c = vL·dt − ½·b·dt²` when `vL ≥ b·dt`, else `vL² / (2·b)`; here `b` is the follower's type's
  `maxDeceleration`. This tick's cap is `now = gap − s0 + c`.
- **When.** Only where a clamp is certain: the law's own move `d` passes `now`; or, after the law's own
  tick (end speed `v'` > 0, the leader at its speed), not even the maximum fits inside the next tick's
  cap, `next = now − d + vL·dt`.
- **Floor.** Then the acceleration is at most `−v² / (2 · max(0.01, P))`, with
  `P = gap − s0 + vL² / (2·b)` the leader's worst-case stop point, capped at the maximum. A case already
  beyond the maximum still clamps.

**Any leader speed (D736, owner "เอาตามแนะนำ", [evidence](../evidence/coarse-dt-clamps.md)).** The rule first applied
only behind a leader slower than the follower. At dt 0.5 a queue restarting puts a slower follower past the cap
within one tick of its acceleration, since the cap credits the leader only a tick of maximum braking, so the
condition is dropped; the trigger alone decides. Against D734 (amber sweeps, seeds 42–81, clamps per run at
dt 0.1 / 0.25 / 0.5): W99 M2.6 0.03 / 0.25 / 0.82 → 0.03 / 0.12 / 0.05, four-leg 0.00 / 0.05 / 0.20 → 0.00 / 0.00 /
0.03; W74 identical; headways and startup lost time unchanged. Every shipped project, the pin and the weaving sweep
byte-identical but Ratchada–Lat Phrao (the prototype law): delay 649.508 (±16.224) → 649.543 s. Row BA287:
W99 at dt 0.5, 0.29 m/s 0.03 m beyond CC0 behind 0.32 m/s (and two more) clamps today and not after; BA279's
cases behind a faster leader with no certain clamp stay unchanged. W74's dt 0.5 clamps are joins from another
route (MERGE_CLAMPS ground): a known limit of a coarse step.

**D722's first trigger, corrected (D724).** D722 fired whenever the follower could not stop before `P`
after the law's tick. That treats the leader as stopping dead, which the cap does not: on M2.6 it braked
5 vehicles at up to 8 m/s² for 19 ticks behind leaders at 3–13 m/s, where no clamp followed (M2.6's
summaries stayed identical only because they do not read those moments). The review (D724) found it with
a per-tick state hash, and BA280 pins it.

**Measured (Linux, headless, D724 against `a0335c3`).**
- `multra-cli 42` and every shipped project, seeds 42–51, `--seeds --csv` and the summary:
  byte-identical. Seeds 42–51 of M2.6, the four-leg, the weaving lab and the study: the floor binds in
  no tick.
- Ratchada × Lat Phrao, seeds 42–51: safety clamps 2 → 1.
- Weaving sweep, seeds 42–81 at ×0.6–×1.2, off and on: clamps 3 → 1; served and delay identical.
  The one left (×1.2 on, seed 58) is behind a leader braking steadily from 3.9 to 2.9 m/s: the
  follower runs out of room over several ticks, which a one-tick look cannot see. Left as a known limit.
- `ctest` 261/261.

| Row | Case | Asserts |
|---|---|---|
| BA278 | The weaving lab's case one tick before its clamp: 1.26 m/s, 0.13 m beyond the standstill gap, behind a car at 0.37 m/s | Switch off: it clamps within 20 ticks (forcing). On: no clamp within 20 ticks, no deceleration past the maximum; without `amberDeceleration` the tick is unchanged |
| BA279 | Room enough for the law's braking (1 m), and a leader as fast or faster | Unchanged ticks; 3.4 m/s closing in 0.02 m still clamps |
| BA280 | M2.6's case: 14.3 m/s, 2.51 m beyond the standstill gap, behind 13.0 m/s (and 14.5 behind 13.7 at 1.53 m) | No clamp within 20 ticks, and the tick is unchanged (fails under D722's first trigger) |
| BA281 | The weaving case two ticks on: 0.575 m/s, 0.042 m beyond, behind 0.36 m/s; the law's move passes this tick's cap | Off: it clamps (forcing). On: no clamp, now or within 20 ticks |

`stopfloor` holds all four. BA175 is unchanged: its grid reads the law, which this rule does not touch.

## 11. W99 behind a slower vehicle (D725)

**Why ([evidence](../evidence/w99-moving-leader-floor.md), D723).** Most of W99's remaining clamps lie
behind a leader still creeping. The note left open by D656 said a cap there needs the leader's
braking, which `Leader` does not carry; §10 credits the leader as the cap does instead, so it needs
no more.

**The rule (owner, 2026-12-02, "ขยาย D722 ไปใช้กับ W99 ตามแนะนำ").** §10's moving branch, unchanged,
also for a W99 behaviour under `lineRest` (every W99 behaviour since D677), in any W99 mode, with
`CC0` as the standstill gap. The standing branch stays the prototype's: a W99 vehicle behind a
vehicle at rest already stops by LINE_QUEUE Q2 (D656). W74 stayed out: the same variant moved its
clamps only 10.53 → 10.35 per run (D723), but those were amber holds (D727).

**W74 too (D734, owner "เอาตามแนะนำ", [evidence](../evidence/w74-moving-floor.md)).** The same branch, and §12, for a
W74 behaviour under `lineRest`, with `ax` as the standstill gap. Against D732: every shipped project, the pin and
the weaving sweep byte-identical; `multra-w74-discharge-sweep` (amber fixture, seeds 42–81) clamps per run at dt
0.1 / 0.25 / 0.5: four-leg 0.33 / 0.25 / 0.82 → 0.03 / 0.03 / 0.23, M2.6 2.25 / 1.27 / 3.85 → 0.23 / 0.47 / 1.02;
headways and startup lost time unchanged to the fourth decimal.

**Measured (Linux, headless, against D724).**
- `multra-cli 42` and every shipped project, seeds 42–51: byte-identical except `line-stop-lab`, the
  one with W99 vehicles: safety clamps 85 → 51, mean delays move in the sixth significant figure.
- `multra-w99-discharge-sweep` (seeds 42–81): clamps per run on the four-leg 8.40 → 5.08 / 5.08 / 5.58
  at dt 0.1 / 0.25 / 0.5, on M2.6 33.77 → 18.12 / 18.07 / 18.25; mean headways and startup lost time
  unchanged to four decimals.
- `ctest` 261/261.

| Row | Case | Asserts |
|---|---|---|
| BA282 | W99 (§5's fixture), 0.8 m/s, 0.05 m beyond CC0, behind 0.37 m/s; and 1.0 m/s, 0.1 m beyond, behind 0.05 m/s | `lineRest` off: it clamps (forcing). On: no clamp within 20 ticks |
| BA283 | The same with `lineRest` off, under W99 and under W74 | Each still clamps (D734: W74 under `lineRest` is BA286's) |
| BA286 | BA282's cases and BA284's final millimetres under W74 (`ax` 2 m); 3 m/s in 5 mm | `lineRest` off: it clamps (forcing). On: no clamp within 20 ticks; beyond the maximum it still clamps |

`stopfloor` holds them.

## 12. The final millimetres behind a creeping vehicle (D728)

**Why ([evidence](../evidence/w99-remaining-clamps.md), D726).** With the amber keys (D727), what
was left behind a vehicle was a follower at 0.25–0.37 m/s a few millimetres beyond the standstill
gap of a leader at 0.0001–0.008 m/s. §10 fires, but its stop uses a 0.01 m guard, so the stop still
passes this tick's cap; §8's "final millimetres" (a cap hit within the maximum is braking) reads only
a standing leader.

**The rule (owner, 2026-12-02, "เอาตามแนะนำ", question 3).** In §10's scope (and §11's for W99), when
§10 fires and its floor's move still passes this tick's cap `now`, the follower lands at the cap
instead: `−v² / (2·now)` if it must stop within the tick (`v·dt/2 ≥ now`), else
`2·(now − v·dt) / dt²`, capped at the maximum. Beyond the maximum it still clamps. No threshold on
the leader's speed.

**The cap it lands at (D729, 2026-12-02).** The landing uses the engine's own cap for that move (`tickCap`,
MERGE_CLAMPS §2 B), not §10's mirror of it, one nanometre inside it: the mirror credits the leader the
follower's maximum braking where the engine credits the leader its own type's, and the two sums round
differently. The landing applies only where the vehicle leader's cap binds, not a nearer hold. §10's trigger
keeps the mirror. Measured against D728: every shipped project, the pin and the weaving sweep identical
except one `line-stop-lab` queue-length mean at its 15th digit; W99 amber sweeps, clamps per run at dt 0.1 /
0.25 / 0.5: four-leg 0.00 / 0.05 / 0.25 → 0.00 / 0.05 / 0.20, M2.6 0.65 / 1.20 / 1.73 → 0.33 / 0.42 / 1.40;
headways and startup lost time unchanged. Left on M2.6 at dt 0.1 (13 in 40 runs): all behind a leader on
another route, 12 joins and one at 0.02 m/s whose stop is beyond the maximum.

**Measured (Linux, headless, against D727).**
- `multra-cli 42` and every shipped project, seeds 42–51: byte-identical, except `line-stop-lab`:
  its one clamp → 0, delays unchanged.
- The weaving sweep (seeds 42–81, ×0.6–×1.2): identical.
- The amber sweeps (seeds 42–81), clamps per run at dt 0.1 / 0.25 / 0.5: W99 four-leg 0.25 / 0.05 /
  0.25 → 0.00 / 0.05 / 0.25; W99 M2.6 1.20 / 1.20 / 1.73 → 0.65 / 1.20 / 1.73; W74 unchanged (out of
  scope); headways and startup lost time unchanged.
- `ctest` 261/261.

| Row | Case | Asserts |
|---|---|---|
| BA284 | W99 and the prototype at 0.255 m/s, 6.7 mm beyond the standstill gap, behind 0.003 m/s; W99 at 3 m/s in 5 mm | Off (`lineRest` off; the prototype's switch off): it clamps (forcing). On: no clamp within 20 ticks. Beyond the maximum: it still clamps |
| BA285 | W99, M2.6's twelve cases left after D728 (5–27 mm beyond CC0, 0.27–0.58 m/s, behind 0.00003–0.03 m/s), at five positions on the road, the follower's maximum 8 or 6 m/s² behind a car's 8 | Every case whose stop fits the follower's maximum: no clamp on the tick (forcing: 55 of 120 clamped under D728) |

`stopfloor` holds it.
