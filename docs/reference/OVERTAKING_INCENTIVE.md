# Overtaking incentive contract: a desire that builds over time, after SUMO LC2013 (M3.4, route (i))

Written 2026-12-16 (D815). This is route (i) of D102/D201: a better incentive for D95's changes by choice,
and the only way they reopen. Owner, on package #181: "ข้อ 8 ผ่าน, ข้อ 10 ผ่าน, เริ่ม route (i) ได้เลย".
Choosing the model, the owner answered "SUMO LC2013 (แนะนำ)". The sources are in
[lc2013-speed-gain](../evidence/lc2013-speed-gain.md). Rule 4 applies: nothing here is validated.

## 1. The gap

D95 changes lanes on one tick's acceleration gain (M3_8_CONTRACT §2). That gain has hard regime edges, so a
change made on one tick can reverse a few ticks later. A53 caps those returns at 1 % of changes; they are
4–7 % on the lab, four-leg and M2.6 (D101, [evidence](../evidence/m3.2.8c-discretionary.md); D215's kerb
bias, [evidence](../evidence/kerb-bias.md)). That is why D95 is off in shipped data. On a long route, a fast
car never passes a slow one (D805).

## 2. The keys (schema 90)

Optional behaviour keys, on prototype behaviours only. A W74 or W99 behaviour refuses them at every
version, as it refuses D95's keys.

| Key | LC2013 | Meaning | Absent | Range |
|---|---|---|---|---|
| `speedGainEagerness` | `lcSpeedGain` | Turns this incentive on; scales both speed-gain thresholds. 0 means no change for speed. | the incentive is off | finite, ≥ 0 |
| `kerbEagerness` | `lcKeepRight` | Scales the move back to the kerb lane; 0 disables it | 1.0 | finite, ≥ 0 |
| `speedGainKerbFactor` | `lcSpeedGainRight` | Asymmetry: the kerb-side threshold is the outward one over this | 0.1 | finite, > 0 |
| `speedGainRemainTime` | `lcSpeedGainRemainTime` | Change for speed only onto a lane the vehicle can stay on this long | 20 s | finite, ≥ 0 |

A key outside its range is refused at its path with `INVALID_BEHAVIOUR_PARAMETER`. The behaviour is also
refused in these cases:
- **without `speedGainEagerness`:** any of the other three keys present gives `INCOMPLETE_DISCRETIONARY_BEHAVIOUR`
  at that key;
- **with `speedGainEagerness` but no D95 safety key:** `acceptedDecelerationTrailingVehicle` missing gives
  `INCOMPLETE_DISCRETIONARY_BEHAVIOUR` at `.speedGainEagerness`;
- **with `speedGainEagerness` and an old incentive key:** `discretionaryLaneChangeThreshold` or
  `kerbLaneBias` present gives `CONFLICTING_DISCRETIONARY_INCENTIVE` at that key, because this incentive
  replaces both of them.

The schema is written as 90 exactly when an owned behaviour carries one of the keys. Below 90 a key is refused
with `EDIT_UNSUPPORTED_FIELD`. With no key, every run is byte for byte as before.

## 3. The rule (each tick, for a vehicle whose behaviour has `speedGainEagerness`)

Sides follow D215's `towardKerb`. **Outward** is SUMO's left and **kerb** is SUMO's right, on either
driving side. Δt is the scenario time step. For both sides the outward threshold is
θ_out = 0.2 / `speedGainEagerness` and the kerb threshold is θ_kerb = θ_out / `speedGainKerbFactor`. Both are
infinite when `speedGainEagerness` is 0.

Each vehicle carries three desires, `gainOut`, `gainKerb` and `keepKerb`, all 0 when it is inserted. A
vehicle skips the update in these cases, exactly where D95 skips the vehicle today, and its desires are then
neither updated nor decayed:
- it has no span by choice;
- it is serving a Stop;
- it is in a conflict area;
- it is in a lateral move;
- D101's hold is running.

For each side, the vehicle takes the first span on that side that holds here, in target-slot order. If none
does, that side is not updated.

1. **Speeds.** For each of the two lanes, the speed LC2013 anticipates there (`anticipateFollowSpeed`):
   - **A leader accelerating on either lane:** on both lanes, max(0, min(v_d, v + a·1 s)), where a is the
     acceleration D95 already computes for that lane ("comparing speeds for the near future (1s)").
   - **Otherwise (D819):** SUMO's generic safe speed, `maximumSafeFollowSpeed`/`maximumSafeStopSpeed` with
     `onInsertion` (MSCFModel.cpp l. 888–907, 958–966): v = −b·τ + √((b·τ)² + 2·b·G), within [0, v_d]. With a
     leader seen, G = max(0, s − standstill) + v_leader² / (2·b); with none, G is the distance left on the lane
     (to the target's dead end or route end; for this lane, its route end). b is the type's comfortable
     deceleration (the leader's taken as the vehicle's own), τ the behaviour's following time. D815 used the
     one-second speed for every leader; that was a mapping error, since this branch is not Krauss-specific.
   - D95's accelerations use perceived leaders under forward perception keys (D183), and the D448 and D797
     filters.
   - v_d is the vehicle's desired speed. MULTRA has no per-lane maximum speed, so both lanes are capped at v_d.
2. **Relative gain.** g = (v_there − v_here) / max(v_there, 10 m/s).
3. **Outward update:**
   - if v_here > v_there: gainOut ×= 0.5^Δt;
   - if they are equal: gainOut ×= 0.8^Δt;
   - otherwise: gainOut += Δt·g.
4. **Kerb update:**
   - if v_here − 5/3.6 > v_there: gainKerb ×= 0.5^Δt;
   - otherwise: gainKerb += Δt·g, and keepKerb −= Δt·θ_kerb·(T_free / T_acc) / 5 s. Only in this branch may
     keep-kerb change the lane (LC2013 l. 1814–1819 sit inside it; D819).
   - T_acc = 7·max(1, v). This is LC2013's legacy acceptance time, with SUMO's road speed factor taken as 1,
     the vType default `speedFactor` 1.0.
   - T_free = min(T_acc, G / v_d), where G = max(0, D − v_d² / (2·comfortableDeceleration)).
   - If the target has a leader slower than v_d at gap s, then G = min(G, max(0, s − (standstill + followingTime·v_d))),
     and T_free = min(T_free, G / (v_d − v_leader)).
   - D is the distance the vehicle can stay on the target: to its dead end, or else to its route's end.
5. **Change.** No candidate goes onto a stub whose dead end is less than 200 m ahead of the mapped place
   (LC2013's `stayOnBest`, `TURN_LANE_DIST`; added by D817 after the first measurement). Each candidate must also pass D95's tests: `safeAt` with `acceptedDecelerationTrailingVehicle`,
   the stub check (D797), the conflict-area check and `lateralStart`. The candidates are:
   - **outward**, when gainOut > θ_out, g > 0 and D / max(0.1, v) > `speedGainRemainTime`;
   - **kerb for speed**, when gainKerb > θ_kerb and D / max(0.1, v) > `speedGainRemainTime`;
   - **kerb by keep-kerb**, when keepKerb·`kerbEagerness` < −θ_kerb and the kerb lane is not slower by more than 5/3.6 m/s (rule 4).

   Choose by this priority:
   1. kerb by keep-kerb;
   2. kerb for speed;
   3. outward.
   This follows LC2013's order in `_wantsChange`, where the kerb side is checked before the outward one.
6. **Reset.** Any lane change resets all three desires to 0 (`changed()`). This covers mandatory and by-choice
   changes, instantaneous ones and lateral crossings. It is done in `recordLaneChange`.

Left out of LC2013, and why (evidence §3):
- the rule against passing on the kerb side (`lcOvertakeRight` 0): D215's undertaking cost is MULTRA's rule,
  and it is not used here;
- urgency and cooperation;
- the speed-gain look-ahead, which is 0 in LC2013;
- roundabouts, pedestrians and opposite lanes.

## 4. Rows (group `overtakingincentive` unless named)

| Row | Fixture / forcing condition | Required outcome |
|---|---|---|
| BA321 | Every shipped project, keys absent, seeds 42–51 (CLI) | Identical output to the commit before |
| BA322 | A behaviour with the four keys | Written at schema 90 and read back equal. Each key in a schema-89 document: `EDIT_UNSUPPORTED_FIELD` |
| BA323 | A key out of range; any of the other three without `speedGainEagerness`; `speedGainEagerness` without `acceptedDecelerationTrailingVehicle`; with the threshold or `kerbLaneBias`; on a W74 behaviour | `INVALID_BEHAVIOUR_PARAMETER`, `INCOMPLETE_DISCRETIONARY_BEHAVIOUR`, `CONFLICTING_DISCRETIONARY_INCENTIVE`, or the model's refusal, at the key |
| BA324 | Two-lane 1,000 m Link. A car wanting 20 m/s 60 m behind a car held at 8 m/s on the kerb lane; nothing outward | It changes outward only after gainOut passes 0.2, not on the first tick its gain is positive. Its first change comes no earlier than the tick that sum crosses 0.2 |
| BA325 | As BA324, but the outward lane ends 100 m ahead (a stub) | No change for speed onto it (remain time) |
| BA326 | As BA324, run on | It passes the slow car, and is back on the kerb lane after the pass, at least 5 s after its keep-kerb desire starts to build (KEEP_RIGHT_TIME), and before the Link's end. Its desires were 0 just after each change |
| BA327 | A53's stream: 200 m two-lane road, 1100 and 700 veh/h, 300 s, seeds 42–81, LC2013 defaults | Changes by choice > 0; returns within 10 s ≤ 1 % of them; no clamps |
| BA328 | four-leg-signalised and M2.6, seeds 42–81, LC2013 defaults on their behaviours (sweep tool) | Returns within 10 s ≤ 5 % (the owner's cap on signal approaches, D839; was 1 %); no clamps. A measurement in evidence, not a ctest |
| BA329 | `anticipatedSpeed` behind a stopped and a moving leader, with no leader on a short and a long lane, and with an accelerating leader (D819) | The safe speed −b·τ + √((b·τ)² + 2·b·G) with rule 1's G, capped at v_d; the one-second speed when a leader accelerates |
| BA330 | `stepSpeedGain` with keep-kerb past its threshold, the kerb lane 15 m/s slower, then as fast (D819) | No kerb candidate onto the slower lane; a kerb candidate onto the free one |
| BA331 | A change by choice onto a lane a few metres past its start, with a car on a Connector feeding that lane behind; the lane first on its route, then part way along it at a merge (D840) | No change while the car is on the feeder; the same change with the feeder empty (control). Shown failing first on both: before D840 and with feeders for the first lane only |

BA324–BA327 must be shown to fail before the code exists: with the keys unknown, the fixtures make no
change by choice.

## 5. What is not decided here

Whether shipped behaviours carry these keys was the owner's decision, made after BA327–BA328 were measured.
D841: the owner, "เปิดคีย์การแซง" then "เปิดที่ default"; `data/driver-behaviour/default.json` carries
`speedGainEagerness` 1 and `acceptedDecelerationTrailingVehicle` 1, no hold. The trailing value 1 m/s² is the one
every measurement used (§4, [evidence](../evidence/lc2013-speed-gain.md)); no source for it was found. The other
keys keep LC2013's defaults. A project that sets D95's threshold or bias on a copy of the default must clear
`speedGainEagerness` (`CONFLICTING_DISCRETIONARY_INCENTIVE`); W74 and W99 behaviours carry neither.
