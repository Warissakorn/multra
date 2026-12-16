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
| `anticipateFollowSpeed` with SUMO's car-following | **No leader seen:** the desired speed (SUMO: the safe stopping speed over a long lane, capped at `vMax`). **A leader seen:** `v + a·1 s` from MULTRA's own `follow`, with D183's perceived leaders, capped at the desired speed; this is SUMO's one-second branch (the comment at l. 1577–1578). MULTRA has no per-lane maximum speed. |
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
