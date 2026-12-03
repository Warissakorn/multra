# Motorcycle lab (D751)

[MOTORCYCLES](MOTORCYCLES.md) §10 slice 3: a shipped project, `data/projects/motorcycle-lab.traffic.json`, with three
small scenes where riders filter, pass inside a wide lane and keep the kerb. It is watched in the editor.

It is a development bed, as the [lateral lab](LATERAL_LAB.md) is (D457). It is not a study and not an acceptance
fixture for any gate. Nothing measured in it is a claim about a real road (rule 4). Its results stay "not yet
validated" until M6.

## 1. The exception to D178

- **The only shipped project with a lane-sharing key:** one behaviour, `motorcycle-lab-rider`, carries
  MOTORCYCLES §6's keys, so `LateralIndex::sharing` is on. No other shipped project does (BA300; BA288 names this file
  as its one exception).
- **Lab placeholders,** allowed by MOTORCYCLES §7: uncited, not a preset, and never to be copied into a study.
- **Every behaviour** carries the lateral lab's keys (`labLateralKeys()`: 0.5 m, 1.0 m, 1 m/s).
- **The rider behaviour** is a copy of the catalog's first behaviour, with these values:

  | Key | Value | Why |
  |---|---|---|
  | `lateralMinDistanceStanding` / `lateralMinDistanceAt50` | 0.2 m / 0.5 m | A rider's own, smaller clearance. With 0.5 m, a 0.8 m body needs 1.8 m between two queues, and two 1.8 m cars in 3.5 m lanes leave 1.7 m |
  | `maxLateralSpeed` | 1 m/s | The lateral lab's value |
  | `filterBelowSpeed` | 5 m/s | Filter past standing and crawling traffic only |
  | `filterStartGap` | 30 m | |
  | `desiredLateralPosition` | `kerb` | |
  | `discretionaryLaneChangeThreshold` / `acceptedDecelerationTrailingVehicle` | 0.5 / 1 | D95's pair, so the two-lane scene has lane-change spans that let a body cross the line between the queues (LATERAL §7's clamp) |

  The `motorcycle` type's `behaviourId` is `motorcycle-lab-rider`.
- **Volumes:** plausible round numbers, not counts.

## 2. Scenes

- **Common:** left-hand traffic, travel along +x, lane 0 the kerb lane.
- **Layout:** scenes lie 60 m apart. Inputs run 0–600 s, and the run lasts 900 s at dt 0.1.
- **Signal heads:** at 350 m on a 400 m approach, each on its own fixed-time controller: 60 s cycle, 30 s green,
  3 s amber.

| # | Scene | Layout | Inputs (veh/h) | What to watch |
|---|---|---|---|---|
| 1 | Signal queue | 2 lanes of 3.5 m, a head on each | Car 900, motorcycle 600 | Riders filter between the two queues to the line and start first at green |
| 2 | Wide lane | 1 lane of 4.5 m, a head | Car 400, motorcycle 300 | Riders pass a standing car inside the lane; two abreast |
| 3 | Kerb riding | 1 lane of 3.5 m, 1000 m, no head | Car 400, motorcycle 300 | Riders settle at the kerb; cars follow them (MOTORCYCLES §4's stated limit) |

## 3. Builder and rows

- **Builder:** `tools/motorcycle_lab_network.hpp`, using the editor's own commands.
- **Regenerate:** `multra-motorcycle-fixture data data/projects/motorcycle-lab.traffic.json`. Never edit the JSON by
  hand. The builder reads `data/` to capture the catalogs the project owns.
- **Rows:** in `tests/motorcycle_lab_tests.cpp` (group `motorcyclelab`) and `tests/lane_sharing_ui_tests.cpp`
  (desktop, `lane-sharing-ui`).

| Row | Fixture | Required outcome |
|---|---|---|
| BA300 | The committed file and `motorcycleLab(data)` | The file is the builder's output (structure and text exact, numbers to 1e-9), it reopens exactly, `LateralIndex::sharing` is on, and no other shipped project carries a §6 key |
| BA301 | Each scene alone, seeds 42–51, 900 s | Every vehicle that departs arrives; no 2D overlap; no vehicle removed. Scene 3 has no safety clamp. Scenes 1–2 count theirs (§4) |
| BA302 | Scenes 1–2, and scene 3, seed 42, 300 s | Scenes 1–2: a rider beside a car in one lane at some tick, and never with the rider behaviour's §6 keys removed. Scene 3: more than half of the rider-ticks on the kerb side (lateral above 0.2 m), and none with the keys removed |
| BA303 | The behaviour dialog on a behaviour with all three keys | `filterBelowSpeed` and `filterStartGap` are optional number rows and `desiredLateralPosition` a list (not set, kerb, centre, offside, any), after the lateral group. An edit round-trips. Unticking `filterStartGap` alone keeps the dialog open with the validator's issue at that key. "Not set" is shown in English and Thai. BA289's dialog case moves to this test |

## 4. Stated limit: safety clamps beside a faster rider

Scenes 1–2 count safety clamps with the keys (seeds 42–51, 900 s): 15–74 in scene 1 and 6–17 in scene 2. Without the
§6 keys, scene 1 has 0–4 and scene 2 none. No clamp ever comes with a 2D overlap or a removed vehicle. The
figures are in [the evidence](../evidence/motorcycle-lab.md).

**The cause is LATERAL §6, not §4.** `dLat(v)` grows with speed. A body beside a vehicle, clear at one speed, falls
inside its widened band once it speeds up. It then counts as a leader at a negative gap, and the vehicle is clamped.
- **Who it happens to:** a rider pulling away beside a standing car, and a car speeding past a rider between the
  lanes.
- **Not filtering-specific:** the run without §6 keys shows it too.
- **D752** removed §4's own share of the clamps (§4's swept clear test; D208's lane-based test skipped for a §4
  target): from 39 and 31 at seed 42, 300 s, to 6 and 7.

**The fix belongs to the longitudinal step.** A vehicle passing a body beside it would keep to the speed whose
`dLat` the lateral gap allows, as Vissim's overtaking speed rule does. That is a LATERAL §6 change for every lateral
run, so it waits for its own contract and the owner's decision (NEXT).

## 5. Cost (MOTORCYCLES §8, D750)

- **Setup:** the whole lab, seed 42, 900 s, Release libraries, callgrind.
- **Result:** `stepSimulation` is 1,466.9 M Ir with the rider behaviour's §6 keys and 941.2 M without (+55.9 %).
  §4 itself is 343.3 M. Most of it is rebuilding the published bodies near a rider (about 172 M of
  `appendVehicleSpans`).
- **D750's rule:** this is over the 10 % bar, so sharing the published bodies between §4 and `moveLaterally` becomes
  its own slice.
- **That slice (D753):** one build for both passes gave −0.13 % (within layout noise), since the second build was only
  80 M and each pass still scans every vehicle to pick its bodies. Not kept; only `moveSideways` (one call for the
  sideways step) ships. §4's cost is its own work: 114 M in its loops, 52 M in `lateralReach`, 29 M in its clear tests.
