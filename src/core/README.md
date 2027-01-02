# src/core

The deterministic C++20 microsimulation engine: a compiled `Scenario` and a seed in, `SimState`
snapshots and `SimEvent`s out. Units are metres, seconds, m/s and m/s². Contract:
[SIMULATION](../../docs/reference/SIMULATION.md), [M3_CONTRACT](../../docs/reference/M3_CONTRACT.md)
and the behaviour contracts linked per file below.

## Dependencies

Imports nothing outside this folder and a reviewed set of standard headers: no Qt, JSON, model
types, file I/O or wall clock; one seeded RNG in `SimState` (`multra-check-architecture`).
Everything the tick decides reads the immutable pre-step snapshot, so no decision depends on the
order vehicles are visited. Each optional behaviour below is off unless its key or switch is set,
and then the step is unchanged to the bit.

## Files

| File | Holds | Contract |
|---|---|---|
| `types.hpp` | The runtime contract: `Scenario`, `SimState`, `Vehicle`, `SimEvent`, behaviours (`effectiveBehaviour` by front segment), `upcomingArrivals` | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `state_types.hpp` | The run's state, included by `types.hpp`: `SimState`, `Vehicle`, input and lot states (D853) | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `branching_types.hpp` | `BranchingSpan` (compiled red-red branching: two Connector segments and the area's reach on each) and its index row `BranchSibling` | [M3_CONTRACT](../../docs/reference/M3_CONTRACT.md) branching (D623) |
| `event_types.hpp` | `SignalColor` and the run's events, the `SimEvent` alternatives | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `random_streams.hpp` | The `randomStreams` switch, stream keys, per-object seeding and the hashed routing draw | [INPUT_STREAMS](../../docs/reference/INPUT_STREAMS.md) |
| `simulation.*` | Public API: `createSimulation`, `stepSimulation`, `runSimulation`, `totalTicks`, `canonicalScenario`; `retuneSimulation` and `placeVehicle` (in `retune.cpp`, for the Behaviour Lab only); `signalColorAt` (in `signals.cpp`) and `headColorNow`, a head's colour under either control. `demand.cpp` draws arrivals | [SIMULATION](../../docs/reference/SIMULATION.md), [BEHAVIOUR_LAB §1](../../docs/reference/BEHAVIOUR_LAB.md) |
| `validate.*` | `validateScenario`, `assertValidScenario`, `onTimeGrid` | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `tick.hpp` | The tick's phases that `stepSimulation` calls: `insertArrivals` (`insertion.cpp`, source insertion, D108) and `publishMoves` (`publish.cpp`, phase 3: events and survivors), with `Move` and `Reaction` (D495) | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `detail.hpp` | splitmix64's finaliser and the canonical id order shared by create and retune | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `routes.*` | The run index: routes as segment indexes, `appendVehicleSpans` (the occupied spans every leader search reads) | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `routing.*` | Station route decisions: `routingIssues`, `nextRouteDecision`, `applyRouteDecision` (one seeded draw per selection) | [POSITIONED_ROUTING](../../docs/reference/POSITIONED_ROUTING.md) |
| `following.*` | `followingAcceleration` and `follow`, the one car-following entry every model runs through | [SIMULATION](../../docs/reference/SIMULATION.md), [W74 §6](../../docs/reference/W74.md) |
| `w74.*` | Wiedemann-74-structured car-following | [W74](../../docs/reference/W74.md) |
| `w99.*` | Wiedemann-99-structured car-following: the pure function, its thresholds, the CC0–CC9 key list and the hashed trait `zW` (not yet composed into the tick) | [W99](../../docs/reference/W99.md) |
| `leaders.*` | Leader searches: `forCoveredSpans` over every lane a straddling body covers; the search by rear on a queued tick (D738) | [LATERAL §6](../../docs/reference/LATERAL.md) |
| `lanes.*` | Lane changes: mandatory changes off stub routes, discretionary changes, keep-to-kerb (`kerbParameterIssues`), `decideLaneChanges`, `recordLaneChange`; `lane_swap.cpp` holds the D207/D446 swap partner (`yieldMutual`) and `acceptsAsLeader` | [M3_8_CONTRACT §2](../../docs/reference/M3_8_CONTRACT.md), [OVERTAKING](../../docs/reference/OVERTAKING.md), [MERGE_DECELERATION](../../docs/reference/MERGE_DECELERATION.md); `courtesy.cpp` holds `courtesyHolds`, cooperation and gap seeking (D458) |
| `speed_gain.*` | Route (i): SUMO LC2013's speed-gain and keep-to-kerb desires (`stepSpeedGain`, `speedGainIssues`); `lanes.cpp` supplies the speeds and distances | [OVERTAKING_INCENTIVE](../../docs/reference/OVERTAKING_INCENTIVE.md) |
| `route_ties.*` | D823: the draw among a routeless path's continuations when a vehicle changes lanes onto it (`drawRouteTie`, `routeTieIssues`, `indexRouteTies`) | [ROUTELESS_CHANGES](../../docs/reference/ROUTELESS_CHANGES.md) |
| `laps.*` | D824: which lap routes (routes that drive a section again) run, `lapRouteIssues` | [ROUTELESS_CHANGES](../../docs/reference/ROUTELESS_CHANGES.md) |
| `missed_exit.*` | A vehicle held `missedExitAfter` at its stub's dead end takes the full route sharing its lane (`applyMissedExits`, `missedExitRoute`, `MissedExitEvent`) | [LANE_LOCKS §2c](../../docs/reference/LANE_LOCKS.md) |
| `conflicts.*` | Crossing admission: zones by route distance, right of way, Stop and give-way service, commitment; `tickCap` and `relievedCap` (in `caps.cpp`) | [M3_CONTRACT §4](../../docs/reference/M3_CONTRACT.md), [COMMITMENT](../../docs/reference/COMMITMENT.md), [MERGE_CLAMPS](../../docs/reference/MERGE_CLAMPS.md), [STOP_DWELL](../../docs/reference/STOP_DWELL.md) |
| `line_stop.hpp` | `lineStopAcceleration` and `applyLineStop`: with `clampRules.lineRest` the nearest holding line has its own law, and W74/W99 brake with D258's floor (D652); the prototype eases into a line's stop by `idmLineAcceleration` (D665); `setBackHead` aims the law a behaviour's `lineSetback` short of a signal head (D670) | [LINE_STOP](../../docs/reference/LINE_STOP.md) |
| `line_state_types.hpp` | Per-vehicle state at a line kept between ticks: `StopService`, the `RedRelease` pairs | [M3_CONTRACT §5](../../docs/reference/M3_CONTRACT.md), [RED_RUNNING §3](../../docs/reference/RED_RUNNING.md) |
| `signal_actuation_types.hpp` | `Detector`, `ActuatedPhase`, `ActuatedController` and the controller's state between ticks, one `RingState` a ring | [SIGNAL_ACTUATION §2](../../docs/reference/SIGNAL_ACTUATION.md), [SIGNAL_RINGS §2](../../docs/reference/SIGNAL_RINGS.md) |
| `signal_actuation.*` | Actuated control: validation, detector zones by route, `advanceActuated` (one controller, one tick), `headColor` for programs and phases alike, and for a head with two (D869, [PERMITTED_TURNS](../../docs/reference/PERMITTED_TURNS.md)) | [SIGNAL_ACTUATION §3–§4](../../docs/reference/SIGNAL_ACTUATION.md), [SIGNAL_RINGS §3](../../docs/reference/SIGNAL_RINGS.md) |
| `red_running.*` | The red-runner draw, `redElapsed`, `letThrough` | [RED_RUNNING](../../docs/reference/RED_RUNNING.md) |
| `start_up.*` | Acceleration limit by speed (`maxAccelerationAt`) and temporary lack of attention (`inattentive`) | [START_UP](../../docs/reference/START_UP.md) |
| `diffusion.*` | A vehicle held `diffusionTime` at its stub's dead end leaves the run with a `DiffusedEvent` (`applyDiffusion`, `diffusionIssues`) | [DIFFUSION](../../docs/reference/DIFFUSION.md) |
| `yield_time.*` | Aimsun's gap reduction over a driver's hashed yield time and SUMO's impatience at conflict areas (`requiredGap`, `impatienceAfter`, `majorCanYield`, `countStandstill`) | [YIELD_IMPATIENCE](../../docs/reference/YIELD_IMPATIENCE.md) |
| `yield_types.hpp` | `GapReduction`, the place's final gap and timing factors | [YIELD_IMPATIENCE](../../docs/reference/YIELD_IMPATIENCE.md) §3 |
| `w99_types.hpp` | `W99Parameters` (CC0–CC9) | [W99](../../docs/reference/W99.md) §5 |
| `w74_types.hpp` | `W74Parameters`, a driver's `W74Traits` and `W74State`, `PerceptionParameters` | [W74](../../docs/reference/W74.md), [PERCEPTION](../../docs/reference/PERCEPTION.md) §6 |
| `join_anticipation.*` | `indexJoins`, `joinEntries`, `anticipateJoin`: a second following law across a join, only with `clampRules.joinAnticipation` | [JOIN_ANTICIPATION](../../docs/reference/JOIN_ANTICIPATION.md) |
| `rule_lookback.*` | `indexRuleLookback`, `upstreamBlocks`: a priority rule also reads the segment before its conflict segment, up to a head that is not green (D731) | [RULE_LOOKBACK](../../docs/reference/RULE_LOOKBACK.md) §8 |
| `turn_on_red.*` | `redTurnLine`, `redTurnClear`: a turn that stops at its red head and goes when nothing it would meet is coming (D905) | [TURN_ON_RED](../../docs/reference/TURN_ON_RED.md) §3 |
| `perception.*` | Perception keys and ranges, the reaction-time action FIFO, `perceivedLeaders` | [PERCEPTION](../../docs/reference/PERCEPTION.md) |
| `lateral_types.hpp` | `DrivingSide`, the compiled `SegmentCrossSection` | [LATERAL](../../docs/reference/LATERAL.md) |
| `text.hpp` | `isBlank`: the one blank-id rule (empty or only spaces, tabs, line breaks) every validator and codec uses (D600) | [PROJECT_SCHEMA](../../docs/reference/PROJECT_SCHEMA.md) |
| `lateral.*` | The lateral key table (one list for codec, validator and serializer), lateral spans and filters | [LATERAL §3, §9](../../docs/reference/LATERAL.md) |
| `lane_sharing.*` | The lane-sharing keys (M3.8): number-key list, position names and their validation | [MOTORCYCLES §6, §11](../../docs/reference/MOTORCYCLES.md) |
| `lane_sharing_target.cpp` | MOTORCYCLES §4 in the tick (M3.8): seek past a slow leader or settle in the lane; a target that lasts one tick | [MOTORCYCLES §4](../../docs/reference/MOTORCYCLES.md) |
| `lateral_motion.*` | Lateral motion toward a `lateralTarget` after the longitudinal step, admitted in vehicle-id order without 2D overlap; `lateralReach`, its clamp; `moveSideways`, the tick's one call for §4 and it (D753) | [LATERAL §7](../../docs/reference/LATERAL.md) |
| `speed_control.*` | Curve speed: the switch, key checks and `speedTarget` from `Segment::curvature` | [SPEED_CONTROL](../../docs/reference/SPEED_CONTROL.md) |
| `speed_decision_types.hpp` | A type's desired-speed range and curve; a desired-speed decision as run | [SPEED_DISTRIBUTION](../../docs/reference/SPEED_DISTRIBUTION.md), [SPEED_DECISIONS](../../docs/reference/SPEED_DECISIONS.md) |
| `speed_distribution.*` | Speed of a cumulative share and its inverse; moving a curve onto an edited range | [SPEED_DISTRIBUTION §3](../../docs/reference/SPEED_DISTRIBUTION.md) |
| `speed_decision.*` | Desired-speed decisions crossed this tick, by route distance | [SPEED_DECISIONS §3](../../docs/reference/SPEED_DECISIONS.md) |
| `speed_area.*` | Reduced-speed areas bounding the speed target | [SPEED_DECISIONS §7](../../docs/reference/SPEED_DECISIONS.md) |
| `parking_types.hpp` | A parking lot as the engine runs it (ids, resolved once by the index) | [ZONES_AND_PARKING §4](../../docs/reference/ZONES_AND_PARKING.md) |
| `parking.*` | The lot runtime: gate hold, admission, dwell, departures that keep their space until inserted | [ZONES_AND_PARKING §4](../../docs/reference/ZONES_AND_PARKING.md) |

## Entry points

`src/model/` and `src/project/` compile a document into a `Scenario`; `src/runner/`, `src/shell/`
and `multra-cli` step it; `src/eval/` observes the snapshots.

## Tests

`tests/core_tests.cpp` and most of the `multra-tests` groups (behaviour, conflicts, lane changes,
lateral, perception, speed, parking); `tests/seed_mixing_tests.cpp` for seeding.
