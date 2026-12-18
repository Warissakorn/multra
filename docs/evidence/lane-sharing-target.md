# M3.8 slice 2: the filtering target in the tick (BA290–BA299, BA288) — 2026-12-03

Branch `claude/vibrant-cerf-8nf4pu` on `0b90297` (D748) plus the slice. Local host: Linux, GCC 13.3.0, CMake 3.28.3.
Contract: [MOTORCYCLES §4, §8, §9](../reference/MOTORCYCLES.md#4-the-filtering-target); decision D749. The numbers in
the tests are the tests' own (D178): a 0.8 × 2 m "moto" type whose behaviour carries the keys, `dLat` 0.3 m (0.2 m in
BA298), `maxLateralSpeed` 1 m/s, dt 0.1 s, left-hand traffic.

## Forcing first

`tests/lane_sharing_target_tests.cpp` (group `lanesharingtarget`) was written against a stub: `laneSharingTargets`
returned nothing, and the wiring in `simulation.cpp` was already in place. The first stub run stopped on a fixture
error (the copied car type kept its axles, `INVALID_VEHICLE_AXLES`). With that fixed, the stub gives:

```
FAIL lanesharingtarget.ba290_a_rider_filters_past_a_standing_queue_to_the_line: lane_sharing_target_tests.cpp:93: rider.distance > first.distance - carLength(q.s)
PASS lanesharingtarget.ba291_no_room_in_a_solid_lane_means_no_pass
FAIL lanesharingtarget.ba292_a_wide_lane_lets_the_rider_pass_on_the_side_away_from_the_kerb: lane_sharing_target_tests.cpp:121: alongside(state, rider, car)
FAIL lanesharingtarget.ba293_two_riders_stand_abreast: lane_sharing_target_tests.cpp:134: first.lateral < -1.2
PASS lanesharingtarget.ba294_a_fast_leader_is_followed_not_passed
FAIL lanesharingtarget.ba295_at_green_the_rider_starts_first_and_returns_only_into_clear_space: lane_sharing_target_tests.cpp:181: riderStart > 0
FAIL lanesharingtarget.ba296_the_same_seed_gives_the_same_trajectories_and_ids_only_order_the_pass: lane_sharing_target_tests.cpp:201: byId(sc, 3)->lateral < -1.2
FAIL lanesharingtarget.ba297_a_desired_position_settles_on_a_free_road: lane_sharing_target_tests.cpp:221: std::abs(kerb - 1.05) < 1e-9
PASS lanesharingtarget.ba298_a_car_passes_a_kerb_rider_inside_a_wide_lane_only
FAIL lanesharingtarget.ba299_a_kerb_rider_returns_to_the_kerb_only_into_clear_space: lane_sharing_target_tests.cpp:260: rider && std::abs(rider->lateral - 1.05) < 1e-9
3 passed, 7 failed
```

- **What passes on the stub, and why:** BA291 (no room) and BA294 (fast leader) are "no pass" rows, so they pass on a
  stub by design. BA298 passes because a car passing a rider who is already at the kerb is LATERAL §6's existing
  behaviour.
- **Fixture fixes while making the rows pass, each stated:**
  - `road()` runs 60 s, so these rows set the duration to 300 s.
  - The rider stops where the line law puts it, about 2.5 m short of the line, so BA293(b) reads "at the line" within
    3 m, and the queue's first car stands 3 m short of it.
  - BA295's rider gets its own numbers: twice the car's acceleration with no curve, and the cars' desired speed after
    the green. With the car's acceleration it never got ahead of the first car, so the row's premise ("the rider
    starts first") could not occur.
  - BA295's "back inside its lane" reads the whole body inside the lane, at 1.35 m from the centre as step 5 states
    for `any`, not near the centre.
- **D749's check:** BA290 checks that the rider carries no `lateralTarget` at the end of any tick. It was added after
  the first mutation below found that nothing caught a target outliving its tick.
- **After the implementation:** 10 of 10 pass.

## Mutations

| Mutation | Caught by |
|---|---|
| Side order flipped (the kerb side first) | BA292, BA293, BA296 |
| Settle without its clear test | BA290, BA295, BA299 (a safety clamp) |
| The one-tick clear removed (`clearLaneSharingTargets` a no-op) | BA290 (`!kept`), only after that check was added |

```
FAIL lanesharingtarget.ba292_a_wide_lane_lets_the_rider_pass_on_the_side_away_from_the_kerb: lane_sharing_target_tests.cpp:122: rider.la
FAIL lanesharingtarget.ba293_two_riders_stand_abreast: lane_sharing_target_tests.cpp:134: first.lateral < -1.2
FAIL lanesharingtarget.ba296_the_same_seed_gives_the_same_trajectories_and_ids_only_order_the_pass: lane_sharing_target_tests.cpp:208: b
FAIL lanesharingtarget.ba290_a_rider_filters_past_a_standing_queue_to_the_line: lane_sharing_target_tests.cpp:92: r.clamps == 0
FAIL lanesharingtarget.ba295_at_green_the_rider_starts_first_and_returns_only_into_clear_space: lane_sharing_target_tests.cpp:187: r.cla
FAIL lanesharingtarget.ba299_a_kerb_rider_returns_to_the_kerb_only_into_clear_space: lane_sharing_target_tests.cpp:264: r.clamps == 0
FAIL lanesharingtarget.ba290_a_rider_filters_past_a_standing_queue_to_the_line: lane_sharing_target_tests.cpp:95: !kept
```

## Cost (§8)

- **Off** (callgrind, Release `-O3`, `multra-engine-benchmark 48 900`, no lateral key):
  10,560,354,564 → 10,560,525,527 Ir (+0.0016 %).
- **On:** the BA290 scene (five standing cars and one filtering rider, 950 ticks, 20 repetitions, Release libraries),
  with `stepSimulation` inclusive:

  | Keys | `stepSimulation` Ir | §4 (`laneSharingTargets`) |
  |---|---|---|
  | Lateral keys, no §6 key | 263.8 M | — |
  | With `filterBelowSpeed` 5, `filterStartGap` 30 | 395.1 M (+50 %) | 115.9 M |

  Inside §4:
  - rebuilding the published bodies: `appendVehicleSpans` 42.3 M and `bucketSpans` 11.4 M;
  - `lateralReach`: 10.8 M;
  - `followerFilter`: 5.5 M;
  - `resolveRefs`: 4.3 M;
  - the clear tests: 1.8 M.
  
  The rest of the 131 M gap is the different trajectories (the rider moves sideways, so `moveLaterally` runs).
- **The bar:** this is over the 10 % bar of §8, so it needs its own decision, which is left to the owner (NEXT).
- **The scene is a worst case for the ratio:** every vehicle is near the rider, so building only nearby bodies
  (D209's pattern) saves nothing here. In a network with few riders the cost follows the riders, not the fleet. No
  representative motorcycle run exists yet; that is slice 3's lab.
- **A lever not taken:** the post-publish bodies are built twice, by §4 and again by `moveLaterally`. Sharing them is
  an interface change to `moveLaterally`.

## BA288 kept

- `multra-cli 42`: completed 45, meanDelay 31.75870154816726.
- Headless suite: 263 of 263 pass, the lateral groups, the lateral lab and the frozen baselines among them.
- Sanitizer (ASan and UBSan): `lanesharingtarget`, `lanesharingcodec`, `lateralmotion`, `lanechangeduration` and
  `laterallab` all pass.
- Desktop suite (offscreen): 391 of 391 pass. `tools/check_no_pch.py build/desktop`: 719 units, 0 failed.
