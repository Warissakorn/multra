# Motorcycle lab and the dialog's lane-sharing fields (M3.8 slice 3, D751, D752)

Contract: [MOTORCYCLE_LAB](../reference/MOTORCYCLE_LAB.md); amendment: [MOTORCYCLES §4](../reference/MOTORCYCLES.md#4-the-filtering-target)
(D752). Owner: "ตามแนะนำ" (D750), read as "accept the cost for now, measure it again on the lab, go on to slice 3".

## Forcing first

- **BA300–BA302**, written before the builder's output was committed:
  ```
  FAIL motorcyclelab.ba300_...: [json.exception.parse_error.101] ... attempting to parse an empty input
  FAIL motorcyclelab.ba301_...: tests/motorcycle_lab_tests.cpp:95: r.clamps == 0
  FAIL motorcyclelab.ba302_...: tests/motorcycle_lab_tests.cpp:102: run(lab.document, route, 300).sharingTicks > 0
  0 passed, 3 failed
  ```
  BA302 first failed for real: riders never shared a lane. Two causes:
  - the lab `dLat` (0.5/1.0 m) does not fit a 0.8 m body between two queues 1.7 m apart, so the rider behaviour got
    its own 0.2/0.5 m;
  - D208 refused every step over the line, 5,240 times at seed 42. This led to D752 (a).
- **BA303,** before the dialog had the fields: `FAIL: filterBelowSpeedSet`.
- **BA304** (D752 (a)): the rider stands 2 m behind lane 0's fifth car with lane 1's sixth car beside it.
  - Before D752 it never reaches the line.
  - With D752 (a) mutated back to D208 in full: `FAIL lanesharingtarget.ba304_...: alongside(state, rider, first)`.
- **BA305** (D752 (b)), with the swept band mutated to the target's band alone:
  `FAIL lanesharingtarget.ba305_...: r.clamps == 0` (11 passed, 1 failed).

## How D752 was found

BA301 first asked for no clamp. At seed 42, 300 s, scene 1 had 39 clamps and scene 2 had 31. Traced one rider at a
time (`SafetyClampEvent` with the cap's parts printed):
1. **The clamps were leader caps:** a car beside the rider, at a negative gap, inside the rider's band.
   - Rider 28 stood 0.252 m from a car's body. `dLat(0)` is 0.2 m, but `dLat(2.7 m/s)` is 0.258 m.
   - Pulling away, the rider's band reached the car, and it was clamped back to rest. This repeated every 1.2 m.
2. **§4 wrote a target every tick, but `moveLaterally` refused it.**
   - D208 compared the rider with lane 1's nearest leader, a car 1 m ahead outside its band.
   - D752 (a): 74 → 15 clamps in scene 1 (with an intermediate change since dropped).
3. **In scene 2 the kerb settle took a target beyond the car beside the rider.**
   - The target was clear where it lay but not on the way, so the rider stepped toward the car.
   - D752 (b): scene 2 50 → 7.

**Tried and not kept** (seed 42, 300 s, scene 1 / scene 2 clamps):

| Variant | Clamps |
|---|---|
| D752 (a) and (b), as kept | 6 / 7 |
| (b) on the target's band alone | 7 / 26 |
| Plus `dLat` at the speed reachable by the next tick | 8 / 12 (and 9 / 11 with the next variant) |
| Plus the nearest follower's acceptance, by its own band | 13 / 10 without it, 8 / 12 with it |
| Plus holding a refused §4 move instead of stepping back | no change |
| Only bodies alongside block a seek (not the corridor ahead) | 29 / 23, and BA293, BA296 fail |

The rest are LATERAL §6's speed-widened band (MOTORCYCLE_LAB §4): a rider pulling away beside a standing car, or a
lane-1 car at 6–8 m/s whose band (car `dLat` 0.5→1.0 m) reaches a rider between the lanes.

## BA301 and BA302 (seeds 42–51, 900 s, each scene alone)

| Scene | Keys | Departed = arrived | Clamps per seed (min–max, total) | Overlap / removed | Rider-ticks beside a car in one lane | Kerb side share |
|---|---|---|---|---|---|---|
| 1 Signal queue | with | 2,477 | 15–74, 325 | 0 / 0 | 33,216 | 0.67 |
| 1 Signal queue | without §6 | 2,477 | 0–4, 18 | 0 / 0 | 0 | 0.04 |
| 2 Wide lane | with | 1,226 | 6–17, 113 | 0 / 0 | 21,164 | 0.63 |
| 2 Wide lane | without §6 | 1,226 | 0 | 0 / 0 | 0 | 0 |
| 3 Kerb riding | with | 1,226 | 0 | 0 / 0 | 0 | 0.61 |
| 3 Kerb riding | without §6 | 1,226 | 0 | 0 / 0 | 0 | 0 |

"Without §6" removes the rider behaviour's lane-sharing keys and keeps its lateral keys.
- **Scene 1, without the keys:** riders still reach the kerb side now and then, through ordinary lane changes and
  `dLat` (0.04).
- **BA302 (seed 42, 300 s):** reads the same counts.

## Cost (MOTORCYCLES §8, D750)

- **Setup:** the whole lab, seed 42, 900 s (483 vehicles arrive either way). Built against the Release libraries,
  `valgrind --tool=callgrind`.

| Rider behaviour | `stepSimulation` Ir | `laneSharingTargets` | `appendVehicleSpans` (all callers) | `moveLaterally` |
|---|---|---|---|---|
| Without §6 keys | 941.2 M | — | 103.6 M | 55.9 M |
| With §6 keys | 1,466.9 M (+55.9 %) | 343.3 M | 275.6 M | 233.0 M |

- **Over the 10 % bar:** under D750, sharing the published bodies between §4 and `moveLaterally` becomes its own
  slice.
- **Most of §4's cost** is rebuilding the bodies near a rider: about 172 M of `appendVehicleSpans` beyond the run
  without keys.
- **`moveLaterally` grows too,** because riders now move sideways every tick.

## Shared bodies (D753)

- **Plan (`/codebase-design`, approved):** build the published bodies once for §4 and `moveLaterally`, behind one
  call `moveSideways`. Same setup as above; before is this file's code at `f43874f`, rebuilt now.
- **Traced first:** a shared superset of bodies is not safe. `landsInWaitingPlace` (`lane_swap.cpp`) reads every span
  along a target route, so each pass must keep its own set. The variants cache each body and gather each set from it.

| Variant | `stepSimulation` Ir | `appendVehicleSpans` | Kept |
|---|---|---|---|
| Before (each pass builds its own) | 1,467.1 M | 275.6 M (§4 91.5 M, `moveLaterally`'s set 80.4 M, its moves 16.4 M) | — |
| A vector per vehicle | 1,593.7 M (+8.6 %) | 246.6 M | No |
| One flat store, ranges per vehicle | 1,465.2 M (−0.13 %) | 195.0 M | No: within the ±0.3 % layout swing (D738) |
| `moveSideways` only (shipped) | the same code as before | | Yes |

- **Why so little:** the second build is 80 M, and gathering each set still scans every vehicle's route parts and
  copies the bodies (the flat store's `gather` is 89 M on its own).
- **Where §4's 343 M goes:** 114 M in its own loops, 52 M `lateralReach`, 29 M `clear`, 17 M `followerFilter`,
  91.5 M its bodies. A real cut would choose bodies by segment occupancy instead of scanning every vehicle.
- **Hashes:** FNV-1a over every event's JSON, seeds 42 and 43, of `motorcycle-lab`, `lateral-lab`, `lane-change-lab`
  and `weaving-lab`: identical for both variants and for what ships (e.g. motorcycle-lab 42: 319,985 events,
  `216ebe5dc6ea3877`). A refactor has no forcing test; the hashes are its guard.

## Kept

- **BA288:** names the lab as its one exception; the CLI pin is unchanged. `multra-cli 42` gives completed 45,
  meanDelay 31.75870154816726, and the output's SHA-256 `d1757a51…` equals the one before the slice.
- **Rows:** `lanesharingtarget` (BA290–BA299, BA304, BA305) 12 of 12; `lanesharingcodec` 8 of 8; `motorcyclelab` 3 of 3.
- **Shipped-project count:** SP1's count of shipped projects moves from 12 to 13, the motorcycle lab.
- **Desktop:** `lane-sharing-ui` (BA303, with BA289's dialog case moved in) passes, and `behaviour-library-ui` passes
  without it.
