# SUMO LC2013's speed-gain and keep-right rules, read for route (i) — 2026-12-16

**Not validated.** Source reading for the overtaking incentive ([OVERTAKING_INCENTIVE](../reference/OVERTAKING_INCENTIVE.md),
D815). Owner, choosing the model: "SUMO LC2013 (แนะนำ)". Nothing here changes code.

## 1. Sources

- **Code.** Eclipse SUMO, tag `v1_29_0`, `src/microsim/lcmodels/MSLCM_LC2013.cpp` (2,295 lines) and
  `MSLCM_LC2013.h`, read from raw.githubusercontent.com. Line numbers below are in that `.cpp`.
- **Documentation.** SUMO, "Definition of Vehicles, Vehicle Types, and Routes", lane-changing model
  parameters (sumo.dlr.de/docs), read 2026-12-16:
  - `lcSpeedGain`: "The eagerness for performing lane changing to gain speed. Higher values result in
    more lane-changing. default: 1.0, range [0-inf) A value of 0 disables lane changing for speed gain".
  - `lcKeepRight`: "The eagerness for following the obligation to keep right. Higher values result in
    earlier lane-changing. default: 1.0, range [0-inf) A value of 0 disables this type of changing".
  - `lcSpeedGainRight`: "Factor for configuring the threshold asymmetry when changing to the left or to the
    right for speed gain. By default the decision for changing to the right takes more deliberation.
    Symmetry is achieved when set to 1.0. default: 0.1, range [0-inf)".
  - `lcSpeedGainRemainTime`: "Minimum duration (s) that can be driven on the new lane after changing for
    speed gain. default: 20 (LC2013)".
  - `lcSpeedGainLookahead`: "Lookahead time in seconds for anticipating slow down. default: 0 (LC2013)".
  - `lcOvertakeRight`: "The probability for violating rules against overtaking on the right default: 0".

SUMO drives on the right, so its "right" is the kerb side and its "left" the passing side. Below,
**kerb** stands for SUMO's right and **outward** for its left. MULTRA's `towardKerb` (D215) already
names the side on both driving sides.

## 2. What drives a change for speed

These are internal states, not probabilities in the statistical sense: they are accumulated desires.
- **State** (l. 101–103): `mySpeedGainProbabilityLeft`, `mySpeedGainProbabilityRight` and
  `myKeepRightProbability`, all starting at 0. Since #2578 the two speed-gain states are separate
  (the v1_21_0 code still had one signed value).
- **Reset** (`changed()`, l. 1089–1093; `resetState()`, l. 1110–1112): all three return to 0 after every
  lane change.
- **The speeds compared** (l. 1581–1582): `thisLaneVSafe` and `neighLaneVSafe`. Each is the speed the
  vehicle may drive next behind the nearest leader on that lane, `anticipateFollowSpeed`, capped at the
  lane's maximum speed for the vehicle (`vMax`, l. 1325–1326).
  - With an accelerating leader on either lane, it is the car-following speed one second ahead.
  - Otherwise it is the safe following speed.
  - With `lcSpeedGainLookahead` 0, the LC2013 default, the look-ahead averaging is skipped (l. 1942).
- **Relative gain** (l. 1724–1725): `(neighLaneVSafe − thisLaneVSafe) / max(neighLaneVSafe, 10 m/s)`.
  The constant is `RELGAIN_NORMALIZATION_MIN_SPEED` 10.0 (l. 63).
- **Thresholds** (l. 148–149, 153), with Δt the action step:
  - outward: `0.2 / lcSpeedGain`;
  - kerb: `(0.2 / lcSpeedGainRight) / lcSpeedGain`, which is 2.0 at the defaults;
  - keep-right reference: the kerb threshold, with `lcSpeedGain` taken as 1 when it is ≤ 0.
  - `lcSpeedGain` ≤ 0 makes both speed-gain thresholds infinite (l. 144–146).
- **Outward state** (l. 1849–1856):
  - this lane faster: × 0.5^Δt;
  - equal: × 0.8^Δt;
  - otherwise: + Δt · relativeGain.
- **Outward change** (l. 1882–1884): the state exceeds the outward threshold, **and** relativeGain >
  `NUMERICAL_EPS`, **and** `neighDist / max(0.1, v) > lcSpeedGainRemainTime`. `neighDist` is how far the
  vehicle can stay on the target lane along its route.
- **Kerb state** (l. 1742–1748):
  - this lane faster than the kerb lane by more than 5/3.6 m/s: × 0.5^Δt;
  - otherwise: + Δt · relativeGain.
- **Kerb change for speed** (l. 1837–1838): the state exceeds the kerb threshold and the same remain-time
  test holds. There is no relativeGain test on this side.
- **Keep right** (l. 1750–1815), on the "otherwise" branch above:
  - **acceptance time:** `acceptanceTime = 7 · roadSpeedFactor · max(1, v)` (l. 1756, the legacy
    default, `lcKeepRightAcceptanceTime` −1), where `roadSpeedFactor = vMax / speed limit`;
  - **free-driving time on the kerb lane:** `fullSpeedDrivingSeconds = min(acceptanceTime, fullSpeedGap / vMax)`,
    where `fullSpeedGap = max(0, neighDist − brakeGap(vMax))`. A slower kerb-lane leader shortens it to
    the gap beyond its secure gap over `vMax − v_leader` (l. 1773–1778);
  - **update:** `myKeepRightProbability −= Δt · threshold · (fullSpeedDrivingSeconds / acceptanceTime) / KEEP_RIGHT_TIME`,
    with `KEEP_RIGHT_TIME` 5.0 s (l. 67, l. 1785–1786);
  - **change toward the kerb:** when `myKeepRightProbability · lcKeepRight < −threshold` (l. 1814).
  - In words: a vehicle that could drive on the kerb lane at full speed for the whole acceptance time moves
    there after about 5 s.

## 3. What MULTRA can take, and what it leaves

| LC2013 | In MULTRA |
|---|---|
| `anticipateFollowSpeed` (l. 1931–1960) | **Corrected by D819 (§5).** A leader accelerating on either lane: `v + a·1 s` from MULTRA's own `follow`, capped at the desired speed (l. 1576–1578). Otherwise SUMO's generic safe speed from `MSCFModel.cpp` (v1_29_0, l. 888–907 and 958–966), which is not Krauss-specific: stop within the gap plus the leader's braking distance, or within the lane's remaining distance. D815 had used the one-second speed for every leader. MULTRA has no per-lane maximum speed. |
| Δt, the action step | The scenario time step. MULTRA decides every tick. |
| `neighDist` | Distance from the vehicle to the target route's dead end, or its end. |
| `roadSpeedFactor` | 1, SUMO's vType `speedFactor` default 1.0 (contract §3 rule 4). |
| `brakeGap(vMax)` | `vMax² / (2·comfortableDeceleration)`, MULTRA's own stopping distance for the behaviour. |
| Secure gap to a slower kerb leader | MULTRA's standstill distance plus the following time at `vMax` (contract §3 rule 4). |
| `stayOnBest` (VARIANT_21, l. 1454–1472, `TURN_LANE_DIST` 200 m, l. 71) | **Taken, after the first measurement (§4).** A change by choice never goes from the vehicle's best lane onto one that leads elsewhere within 200 m: in MULTRA, onto a stub whose dead end is less than 200 m ahead of the mapped place. MULTRA changes by choice only from a full route, so the vehicle is always on a best lane (`bestLaneOffset` 0). |
| Overtake-right avoidance (`lcOvertakeRight` 0, l. 1360–1385) | **Left out.** D215's undertaking cost stays the rule for passing on the kerb side. |
| Urgency, cooperation, roundabouts, pedestrians, opposite lanes | **Left out.** They are not speed-gain rules. |
| Safety (`blocked`) | MULTRA's own tests are kept: D95's `safeAt` with `acceptedDecelerationTrailingVehicle`, the hold, the stub check (D797) and `lateralStart`. |

None of these gaps changes the design. They are mapping choices, written into the contract.

## 4. Measurements (D817), 2026-12-16

`multra-lane-change-sweep . --project <p> --seeds 42-81 --thresholds absent,0.5,lc1 --hold 3`: `lc1` is
`speedGainEagerness` 1 with LC2013's other defaults, `acceptedDecelerationTrailingVehicle` 1 and D101's 3 s hold
on every behaviour; `0.5` is D95's threshold for comparison. Returns are changes back to the lane left within
10 s, as a share of the changes by choice (A53's cap is 1 %).

**First run, without `stayOnBest`:**

| project | D95 0.5: returns | lc1: changes by choice | lc1: mandatory (absent) | lc1: returns | clamps (absent) |
|---|---|---|---|---|---|
| lane-change lab | 4.09 % | 23,310 | 8,042 (8,042) | 198 = 0.85 % | 0 (0) |
| four-leg-signalised | 42.22 % | 21,336 | 15,123 (3,190) | 8,657 = 40.57 % | 0 (0) |
| M2.6 template | 14.95 % | 34,283 | 12,337 (12,336) | 1,380 = 4.03 % | 6 (1) |

On four-leg the mandatory changes rose fivefold: vehicles kept to the kerb onto turn lanes and had to change
back. That is the gap LC2013's `stayOnBest` covers, so it was added (§3).

**With `stayOnBest`:**

| project | lc1: changes by choice | mandatory (absent) | returns | clamps (absent) | mean delay, absent → lc1 |
|---|---|---|---|---|---|
| lane-change lab | 23,310 | 8,042 (8,042) | 198 = 0.85 % | 0 (0) | 8.99 → 6.31 s |
| four-leg-signalised | 9,866 | 3,190 (3,190) | 385 = 3.90 % | 0 (0) | 48.05 → 46.31 s |
| M2.6 template | 34,283 | 12,337 (12,336) | 1,380 = 4.03 % | 6 (1) | 45.93 → 43.35 s |

A53 passes on the lab and fails on four-leg and M2.6. No value was tuned: every value is LC2013's default.

## 5. Diagnosis of BA328 (D819), 2026-12-16

A scratch classifier (not committed) re-ran four-leg and M2.6 (seeds 42–81, `lc1`, 3 s hold). For each change by
choice it read the vehicle's desires before the step, and for each return within 10 s, the two changes' reasons.
Its totals match the sweep to within 2 % (its return rule counts slightly wider).

- **One pattern dominates:** keep-to-kerb, then back outward for speed: 326 of 392 returns on four-leg and 1,204 of
  1,408 on M2.6 (with D817's rules). The outward change follows 4–10 s later (about 75 % at 6–10 s), at 200–400 m
  before the route's end, i.e. on the approaches to the signals.
- **At the keep-kerb change** the kerb lane's nearest vehicle is usually 50–200 m ahead, often stopped or slower.
  **At the return** the vehicle is 30–60 m (or less) behind a stopped or slower leader on the kerb lane: it has
  kept to the kerb onto a signal queue, and leaves it for the shorter outer one.
- **The extra clamps on M2.6** are not near a change: every one came 10 s or more after the vehicle's last change,
  or on a vehicle that never changed.

Two mapping errors were found in D815–D817 and corrected, each cited and each with a row shown failing first:

1. **Anticipated speed (BA329).** For a leader that is not accelerating, LC2013 anticipates the safe follow speed,
   which a stopped queue 100–200 m ahead hardly lowers. D815 used `v + a·1 s` from MULTRA's following, which
   brakes for that queue much earlier. That made the kerb lane look slow too late and the outer lane look fast
   too early.
2. **Keep-kerb only onto a lane that is not much slower (BA330).** LC2013's keep-right request (l. 1814–1819)
   sits inside the branch where the kerb lane is not slower by more than 5 km/h (l. 1711–1820). Only the
   speed-gain-right request (l. 1837) is tested on every step. D815 tested keep-kerb on every step.

**After both** (`multra-lane-change-sweep … --thresholds absent,lc1 --hold 3`):

| project | changes by choice | returns | clamps (absent) |
|---|---|---|---|
| lane-change lab | 23,261 | 197 = 0.85 % | 0 (0) |
| four-leg-signalised | 8,518 | 316 = 3.71 % | 0 (0) |
| M2.6 template | 32,917 | 1,203 = 3.65 % | 11 (1) |

The corrections change little: the pattern stays. At the keep-kerb moment the queue is still far enough that both
LC2013 speeds see a free kerb lane, and its keep-right desire is built over the long upstream Link. The only
queue-aware rules in LC2013 are strategic (lane `occupation` for the route's best lanes, l. 1322–1324), not
tactical, so no LC2013 rule left out covers the pattern. M2.6's clamps rose from 6 to 11 with the corrections;
like the earlier ones, none is within 10 s of a change.

**Conclusion:** with LC2013's rules as written and its defaults, A53's 1 % cap fails on the two signalised projects
because of kerb-keeping onto signal queues. Whether that cap applies to signal approaches, or the keys stay off,
is the owner's decision. No value was tuned.

## 6. Looking for a cited fix to BA328, 2026-12-18

The owner, asked whether to ship the keys with BA328 failing: "ปิดไว้ก่อน แก้ BA328".

- **SUMO has no other rule for it.** `MSVehicle::updateBestLanes` (v1_29_0) ranks a vehicle's best lanes by length
  only; `occupation` enters only LC2013's strategic distances. The keep-right block (LC2013 l. 1742–1786) matches
  MULTRA's mapping, including the free-driving time to the kerb lane's leader.
- **`lcSpeedGainLookahead` makes it worse.** LC2013 l. 1963–1980 (default 0; SUMO's SL2015 uses 5 s) averages
  the anticipated speed toward a slower leader. A first probe (not committed, 5 s, seeds 42–81, `lc1`, 3 s hold)
  did not follow SUMO: its secure gap was `minGap + headway·v`, it took the leader's speed when the leader
  accelerates, and it skipped the accelerating branch. It gave four-leg 5.67 %, M2.6 5.80 % (13 clamps). A second
  probe follows the source: the gap less `minGap`, the secure gap `max(0, v(τ + v/2b) − v_L²/2b)` (MSCFModel.cpp
  l. 178–184, ballistic `brakeGap` l. 87–97, the leader's deceleration taken as the vehicle's own, the
  braking-anyway reduction l. 185+ left out), the leader taken at the vehicle's desired speed when it accelerates
  (l. 1964, in place of its lane's maximum), both branches. It gives four-leg 650 returns = 6.50 % (0 clamps), M2.6
  2,588 = 6.77 % (12 clamps), lab 0.87 %, against 3.71 %, 3.65 % and 0.85 %. Why it rises was not measured.
- **Literature on queue-aware lane choice is mixed and gives no rule.** Akçelik and Besley (2001, §5,
  [reprint](https://www.sidrasolutions.com/media/130/download), read) call "assigns individual vehicles to the
  shortest queue" a traditional shortcoming and ask for user lane-utilisation rates instead. Two more were seen only
  in a web search's summary, their reports not read (FHWA's download was refused twice): an FHWA driving-simulator
  study (FHWA-HRT-19-025), where a shorter queue raised a lane's choice probability to 0.39, and a study of
  auxiliary through lanes ([ROSA P 35655](https://rosap.ntl.bts.gov/view/dot/35655/dot_35655_DS1.pdf)), where queue
  length had no effect. None gives a rule for when a driver stops keeping to the kerb lane ahead of a queue.
- **No return follows a mandatory change.** The tally (`src/eval/lane_changes.cpp`) counts a change by choice back
  to the route the previous change left, whatever that change was. Re-run with returns after a mandatory change
  left out: the same 316, 1,203 and 197.
- **The 1 % cap has no source either.** A53 ([M3_ACCEPTANCE](../plans/M3_ACCEPTANCE.md)) says "cap proposed
  2026-10-02, the owner may move it"; no observed rate of returns within 10 s has been found, so neither 3.7 % nor
  1 % is known to be realistic on a signal approach.

- **Two uncited rules, probed only to size the gap (not committed):** keep-kerb withheld while the kerb lane's
  leader is halted (< 0.1 m/s, SUMO's halting speed): four-leg 3.35 %, M2.6 3.36 % (11 clamps), lab 0.85 %; withheld
  while that leader is more than 5 km/h slower than the vehicle (l. 1742's margin): 2.71 %, 2.70 % (10 clamps),
  0.58 %. Neither reaches 1 %.

No value was tuned, and the code is unchanged.

## 7. Returns observed on real signalised arterials (NGSIM), 2026-12-18

The owner, given D837's choices: "หาข้อมูลจริงก่อน". Source: NGSIM vehicle trajectories (FHWA, 10 Hz), dataset
`8ect-6jqj` on data.transportation.gov, the two arterial sites with signals: Peachtree Street, Atlanta (873,887 rows;
two through lanes a direction mid-block) and Lankershim Boulevard, Los Angeles (1,607,319 rows; three or four).
Counted with `tools/ngsim_returns.py`, A53's rule on NGSIM's lanes:

- A change is a move between through lanes 1–4 within one mid-block section (`int_id` 0, `section_id` > 0);
  moves into turn bays (11, 12, 31) and inside intersections are left out. A track splits at a gap over 1 s.
- A return is a change back to the lane the previous change left, within 10 s of it.
- NGSIM's `lane_id` flickers at the line. A lane held under the hold is merged away; MULTRA's runs use a 3 s hold,
  so 3 s is the like-for-like row. The other rows show how much the answer depends on it.
- Unlike A53 the count cannot tell a change by choice from one made to reach a turn, so both are in it.

| site | hold | changes | returns | % (95 % Wilson) |
|---|---|---|---|---|
| Peachtree | 0 s | 22,817 | 22,264 | 97.58 (flicker) |
| Peachtree | 1 s | 435 | 90 | 20.69 |
| Peachtree | 2 s | 322 | 33 | 10.25 (7.39–14.04) |
| Peachtree | 3 s | 280 | 15 | 5.36 (3.27–8.65) |
| Lankershim | 0 s | 1,363 | 146 | 10.71 |
| Lankershim | 1 s | 1,089 | 65 | 5.97 |
| Lankershim | 2 s | 932 | 25 | 2.68 (1.82–3.93) |
| Lankershim | 3 s | 781 | 8 | 1.02 (0.52–2.01) |

**Reading.** At the like-for-like 3 s hold the two observed rates are 1.02 % and 5.36 %; MULTRA's four-leg
3.71 % (3.33–4.13) and M2.6 3.65 % (3.46–3.86) lie between them, above Lankershim's interval and below Peachtree's.
The samples are small (8 and 15 returns), the result moves strongly with the hold, and NGSIM's lane assignment is
noisy, so these bound the realistic rate on signal approaches rather than fix it: roughly 1–5 %, not below 1 %.
Freeway sites (I-80, US-101) were not counted; the lab's 0.85 % is on a road without signals.

## 8. M2.6's clamps traced and fixed (D840), 2026-12-18

The owner, after D839: "หาสาเหตุ clamp". A temporary print at each clamp (not committed), seeds 42–81, `lc1`, 3 s hold:

- **9 of the 11 clamps had one cause.** The clamped car was following at 12–16 m/s about 1 m behind a car that
  had changed lanes that same tick, by choice, about 5 m past where the target lane begins (`lane-33` 4.9 m in,
  `lane-45` 4.8 m in). The clamped car was still on the Connector feeding that lane (`connector-53`,
  `connector-50`), on another route. The target route reached the lane by its own Connector (`connector-58`), so the
  lane was part way along it, where two streams merge.
- **Why the change was admitted.** The trailing-vehicle check (`around`, `lanes.cpp`) looks behind along the target
  route's own segments, plus (D459) the segments feeding a joined route's first lane. A car on another stream's
  Connector into a lane part way along the route was never seen, so the change landed ~1 m in front of it.
- **The other 2** (seeds 80, 81) were ordinary following at 2–3 m/s, the same kind as the one clamp without the keys.

**Fix (D840).** Every lane on a route now has its feeders outside the route indexed, so the follower check sees a
car still on any of them, as SUMO looks for the target lane's follower on every lane leading into it
(`MSLane::getFollowersOnConsecutive`). BA331 was shown failing first on both shapes.

**After:** M2.6 `lc1` 1 clamp (1 without the keys), returns 1,207 = 3.66 %; four-leg 316 = 3.71 %, 0 clamps; lab
unchanged (0.85 %, 0). All 14 shipped projects are identical (keys off), and ctest 403/403.
