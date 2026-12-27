# Motorcycles contract: lane sharing and filtering (M3.8.0)

Written 2026-12-03 (D745), after the owner's "เริ่ม M3.8". **Slices 1–3 implemented: the keys at schema 89 (D748), §4 in
the tick (D749, amended by D752), and the motorcycle lab with the dialog's fields ([MOTORCYCLE_LAB](MOTORCYCLE_LAB.md),
D751).** Slice 4, cited values: a rider preset that is not auto-loaded, `rider-lateral-cited.json` (D757, D759, D761).
It is the first M3.8 contract ([ROADMAP](../ROADMAP.md#m38--motorcycles-and-lane-sharing),
[review](../audits/DRIVING_BEHAVIOUR_REVIEW.md) §3 I). It builds on [LATERAL](LATERAL.md) (M3.7.0, slices 1–4 in) and
does not reopen it. Rule 4 applies: nothing here is validated, and the not-yet-validated marker stays.

Rows BA288–BA299, BA304 and BA305 are in §9; the lab's BA300–BA303 are in [MOTORCYCLE_LAB](MOTORCYCLE_LAB.md) §3. The choices marked **(item 57)** were
answered as recommended (D746, D747).

## 1. Scope

**In scope (this contract):**
- **Filtering:** a rider passes a slow or standing leader on either side when the gap is wide enough, inside its
  lane or along a lane line.
- **Lane sharing:** two riders, or a rider and a car, side by side in one lane where the widths allow it.
- **Forming at the stop line:** a consequence of the two above. A rider that filters past a standing queue stops at
  the route's line beside the vehicle standing there. No new line rule.
- **Return:** once there is nothing to pass, a rider on a lane line moves back inside its own lane.
- **Desired position in the lane** (added by D746, item 57 (4)): `desiredLateralPosition` puts a vehicle at the kerb
  side, the centre or the offside of its lane when nothing is to be passed. It is SUMO's `latAlignment` idea
  (vocabulary only), with the kerb resolved from the network's `drivingSide`.

**Out of scope, each its own later contract or slice:**
- **An advanced stop line ("motorcycle box"):** a second line ahead of the cars' line. It needs authored geometry.
- **Smaller accepted gaps at priority rules:** today one `gapTime`/`headway` per rule. It overlaps M3.9's
  per-driver gaps.
- **PCU hand-off to Macro (M10):** an output measured on runs (M6), not an input.
- **The rest of M3.7.1:** overtaking inside a lane by a car, position by turning direction, swept-body clearance.
  §4's desired position is any behaviour's key, so M3.7.1's free-flow position item is delivered here. Its
  overtaking item is what lets a car pass a rider at the kerb of a narrow lane (§4, stated limits).
- **Filtering on Connector paths:** a body never spans another path (LATERAL §5). On a Connector, a rider keeps its
  lateral offset inside the path's width, as LATERAL §7 already does.
- **Values:** none ship here (§7).

**Order.** D177 put M3.8 after M3.7. M3.7's own gate is still open: its contract slices are in, but M3.7.1
(desired position, overtaking inside a lane) is not. The owner started M3.8 now ("เริ่ม M3.8"). §4 is therefore
the second writer of `lateralTarget`, after M3.4's lane change (LANE_CHANGE_DURATION), and M3.7.1 stays open.

## 2. What the engine already gives

| Fact | Where |
|---|---|
| A vehicle has `lateral`, `lateralSpeed` and an optional `lateralTarget` | `Vehicle`, `src/core/types.hpp:405-406` |
| A body covering two lanes emits a span on each, so both lanes' searches see it | LATERAL §5, `appendVehicleSpans` (`routes.cpp`) |
| A span counts as a leader only if it overlaps the follower's body widened by `dLat(v)` on each side; two riders abreast with more than `dLat` between them are not each other's leaders | LATERAL §6 |
| A straddler also searches the lanes it covers | LATERAL §6, D210 |
| Lateral moves are clamped to the carriageway, to the current lane unless a lane-change span covers that side, and admitted in vehicle-id order with no 2D overlap | LATERAL §7, `moveLaterally` (`lateral_motion.cpp`) |
| The only product writer of `lateralTarget` is the lane change | `lanes.cpp:171` |
| The switch: `ScenarioIndex::lateral` is true iff a behaviour carries a lateral key | LATERAL §8 |
| A motorcycle vehicle type ships: 2.1 × 0.8 m, desired speed 40–60 km/h, `maxAcceleration` 3.0 m/s² (D333, display and fleet data; not validated) | `data/vehicle-types/motorcycle.json` |

So once a rider's `lateralTarget` points beside its leader, the leader drops out of its search, and the rider
advances alongside. The existing laws then do the rest: following, line stops, priority rules and zones. What is
missing is the rule that chooses that target. §4 is that rule.

**Discrepancy recorded.** SIMULATION.md said "Motorcycles are not offered", but the type has shipped as data since
D333. Corrected there in the same commit: the type is offered; its lane sharing is not modelled until this
contract's slices land.

## 3. Who filters, and who keeps a position

A vehicle filters iff its behaviour carries the filtering keys of §6 **(item 57 (1): behaviour keys, not a type
flag)**. A vehicle keeps a desired position iff its behaviour carries `desiredLateralPosition`. §4 runs for a
vehicle with either.
- **Why behaviour keys:** filtering is how a rider drives, not what the vehicle is. Behaviours already reach a type
  through the library's class assignment (D126–D127), so "motorcycles filter" is data, and a study can switch it
  off on one road type.
- **Cars:** a car's behaviour carries no filtering key, so a car never seeks. A car may still be passed, and it
  may share a lane with a rider when the widths allow.

## 4. The filtering target

Run once per tick, in the lateral phase, immediately before `moveLaterally`. It reads this tick's published bodies.
Vehicles are taken in vehicle-id order (as phase 2 and LATERAL §7), and a target written earlier in the order does
not change what a later vehicle reads.

For a vehicle `m` that §3 names, with speed `v`, front `f`, rear `r` and current lane `ℓ`:

1. **Precedence.** If a lane change is under way (LANE_CHANGE_DURATION owns `lateralTarget`), §4 writes nothing.
2. **Something to pass.** Take `m`'s physical leader `L` (LATERAL §6's filtered search), at gap `g`. `m` seeks iff:
   - `m` filters (§3), and `L` exists;
   - `g ≤ filterStartGap`;
   - `L`'s speed is below `filterBelowSpeed`.

   Otherwise go to step 5.
3. **Candidate positions.** For each side `s` of `L`, the candidate `y_s` is the lateral position nearest `m`'s
   current one at which `m`'s body clears `L`'s body by exactly `dLat(v)`.
   - **Side order:** first the side away from the kerb, from the compiled `drivingSide` (the right on a
     left-hand-traffic network), then the kerb side **(item 57 (2))**.
   - **Ties and rounding:** a candidate is compared in the carriageway frame, at the cross-section of `m`'s front,
     as LATERAL §7 reads it.
4. **Admission of a candidate.** `y_s` is taken if both hold:
   - **Reachable:** it lies inside LATERAL §7's clamp (the carriageway edges; the current lane, unless a lane-change
     span covers that side);
   - **Clear:** no published body other than `L` overlaps, longitudinally, `[r, L's front]` and, laterally, the band
     `m`'s body sweeps from where it stands to `y_s`, its body at `y_s` widened by `dLat(v)` on each side (D752: so a
     candidate beyond a body is not taken across it). Exact touching counts as overlapping, as in LATERAL §6.

   The first admitted side in step 3's order becomes `lateralTarget`. If neither side is admitted, `m` writes
   nothing and keeps following `L`, as today.
5. **Settle.** If `m` does not seek, its candidate depends on `desiredLateralPosition`:
   - **`kerb` / `offside`:** the position whose body edge on that side lies `dLat(v)` inside that edge of `ℓ`. The
     kerb is the left on a left-hand-traffic network and the right on a right-hand one (`drivingSide`, LATERAL §3).
     A lane narrower than the body plus `2 · dLat(v)` gives the centre instead.
   - **`centre`:** `lateral` 0.
   - **`any`, or the key absent:** if the body crosses a lane line of `ℓ`, the nearest position with the whole body
     inside `ℓ`; otherwise none, and the vehicle keeps its offset.

   A candidate is taken only if step 4's clear test holds for it over `[r, f + G]`, with no exception for `L`. `G`
   is `filterStartGap` for a filtering vehicle and 0 otherwise. Otherwise §4 writes nothing.
   - **Why the test:** without it, a rider still alongside the car it has just passed would move back toward that car,
     and the car would become its leader again while beside it.

`moveLaterally` then moves and admits as LATERAL §7 states, with one change for a §4 target (D752): D208's
lane-based test does not refuse its step over a line. A refused move keeps the rider where it is, so a target can be
written in one tick and reached over several.

**Amendment (slice 3, D752), found by the lab's clamps:**
- **D208 is skipped for a §4 target.** It reads whole lanes: a rider between two queues always has a vehicle of the
  lane it reaches into alongside, and that lane's nearest leader may lie outside its band. §4's own clear test reads
  the band, and 2D overlap still refuses (BA304).
- **The clear test reads the swept band.** In a wide lane, a kerb target beyond a car beside the rider is clear where
  it lies but not on the way. The rider stepped toward the car until the car fell inside its band (BA305).
- **Tried and not kept:** `dLat` at the speed reachable by the next tick; a leader and follower acceptance in the
  clear test; holding a refused §4 move in place instead of stepping back. Each changed the lab's clamps by at most a
  few, so the contract keeps `dLat(v)` as written.

**Implementation notes (slice 2, D749):**
- **The target lasts one tick.** §4 writes `lateralTarget`, `moveLaterally` takes one capped step, and the targets §4
  wrote are cleared again (`clearLaneSharingTargets`). §4 runs every tick, so it writes the target again while it still
  holds. The seven places that read a present `lateralTarget` as "a lane change is under way" (D206) never see a
  filtering target, and step 1's precedence holds as written. `Vehicle` does not change.
- **The clamp is shared.** Step 4's "reachable" is `lateralReach` (`lateral_motion.hpp`), the clamp `moveLaterally`
  applies.
- **A margin of 1e-6 m.** Step 3's candidate clears the leader by `dLat` plus 1e-6 m, a numerical margin. Touching
  counts as overlapping (LATERAL §6), so a body exactly `dLat` away would still follow its leader and never pass.
- **Only nearby bodies are built.** The published bodies are rebuilt only for vehicles on a named vehicle's segments
  from its rear to `filterStartGap` ahead, and on the lanes beside them (D209's pattern). Without a §6 key nothing runs
  (`LateralIndex::sharing`).
- **A stated limit.** The clear test reads the vehicle's own route parts and the lanes beside them on the same
  carriageway. A body on another carriageway is not read.

**What follows without new code:**
- **Passing:** once `m` clears `L` by `dLat`, `L` is no longer `m`'s leader, and `m` follows whatever is next.
- **Forming at the line:** a rider that filters past a standing queue stops at its route's line beside the
  first vehicle there.
- **Two abreast:** two riders whose bodies are more than `dLat` apart do not follow each other.
- **Cars behind riders:** a car follows a rider ahead of it whenever their bodies overlap laterally (LATERAL §6).
  So riders at the line start first, and the car waits for them.

**Stated limits:**
- **One leader.** A rider passes one leader at a time. It does not plan a corridor past several vehicles; each one
  in turn triggers step 2.
- **Zones.** A rider straddling a lane line is not held at the other lane's zone (LATERAL §6's stated limit).
- **Lateral speed.** It is a capped rate, not an acceleration (LATERAL §7).
- **A car behind a rider at the kerb** passes it inside the lane only where the lane leaves room: the car's body,
  widened by its own `dLat`, must clear the rider's. In a 3.5 m lane a centred 1.8 m car does not clear a 0.8 m rider
  at the kerb. Shifting the car toward the offside to pass is M3.7.1's overtaking inside a lane, not this contract.
  Two riders abreast, or a rider beside a car in a wide lane, do follow from it.
- **The kerb clearance is `dLat`,** the vehicle-to-vehicle clearance, reused for the lane edge. A separate key waits
  for data that shows they differ.

## 5. The switch and identity

- **§6's keys need the lateral keys.** A behaviour carrying one must also carry LATERAL §9's three keys. So
  `ScenarioIndex::lateral` is on whenever §4 can run.
- **Without a §6 key,** §4 does nothing. Every shipped project, the CLI seed 42 pin and the frozen baselines
  are byte-identical (BA288), and so are lateral runs without the keys, the lateral lab among them.

## 6. Parameters (hard rule 5: data, never code defaults)

Optional behaviour keys, on both models. Absent means no filtering and no desired position.

| Key | Range | Meaning |
|---|---|---|
| `filterBelowSpeed` | > 0 and ≤ 13.8889 m/s, finite | A leader slower than this is passed |
| `filterStartGap` | ≥ 0 m, finite | Seeking starts at this gap to the leader or closer |
| `desiredLateralPosition` | `kerb`, `centre`, `offside` or `any` | Where in its lane the vehicle settles when not seeking (§4 step 5); `any` behaves as the key absent |

- **Both or neither:** a behaviour carrying one filtering key must carry both. Any §6 key needs LATERAL §9's three
  (`INVALID_BEHAVIOUR_PARAMETER`, with the path to the first missing key).
- **Codec:** D136/D179's single key table, read by the parser, the serializer and the range check. The schema is the
  next free number at implementation time. Older files keep their bytes, and an older schema carrying a key is
  refused.
- **The dialog:** a later slice. It shows the keys with the lateral group, on both models.

## 7. Values

None ship with this contract (D178):
- **Implementation slices:** tests carry their own numbers.
- **The motorcycle lab (slice 3):** carries lab placeholders, labelled as such, as the lateral lab does (D457).
- **A preset:** comes from cited published values the session has read, flagged uncertain in data and results.
  The owner's research replaces them through data.

**Read (D754, [evidence](../evidence/motorcycle-sources.md)):** Minh, Sano and Matsumoto (2005) give centre-to-centre
spacing between two motorcycles only (Hanoi, 12.5–38.7 km/h), with no body width and nothing beside cars. That is no
preset for §6's keys, but a check for two riders abreast. Wong, Lee and Chen (2016, D755) give a rider's lateral
spacing to the vehicle beside it by speed: its lower tail is a candidate for LATERAL §6's clearances (OWNER_SITTING
item 60, taken as 0.36 / 0.60 m by D756). `maxLateralSpeed` 0.6 m/s is from Agrawal et al. (2026) (item 61, D757). The cited rider preset `data/driver-behaviour/presets/rider-lateral-cited.json` carries these three keys and `reactionTime` 0.79 s (Minh et al. 2007, D759) on SUMO's `w74` defaults, not loaded. The preset also carries `filterBelowSpeed` 8.3333 m/s and `filterStartGap` 14 m (D761). No source yet for `desiredLateralPosition`.

Candidate sources found 2026-12-03 (Minh 2005 read since, D754; the rest not read):
- Minh, C. C., Sano, K., Matsumoto, S. (2005). Characteristics of passing and paired riding maneuvers of
  motorcycle. *JEASTS* 6, 186–197 (lateral spacing in passing and paired riding; Hanoi).
- Lee, T.-C., Wong, K. I. (2016). An agent-based model for queue formation of powered two-wheelers in heterogeneous
  traffic. *Physica A* 461, 199–216.
- Lee, T.-C., Polak, J. W., Bell, M. G. H., Wigan, M. R. (2010). Motorcycle PCU values estimated with an agent-based
  simulator, with an advanced stop line among the conditions. WCTR, Lisbon.
- Powell, M. (2000). A model to represent motorcycle behaviour at signalised intersections incorporating an
  empirical study of motorcycle behaviour at signalised intersections. *Transportation Research Part A* 34(7), 497–514.
- MKJI (1997), the Indonesian Highway Capacity Manual: a motorcycle equivalence of 0.2 at signals (known only from
  secondary sources).
- Minh, C. C., Sano, K. (2003), *JEASTS* 5: Bangkok, PCE 0.18 (as in [m6-ngsim-sources](../evidence/m6-ngsim-sources.md)).

## 8. Performance

- **Cost:** one extra leader-side test per seeking rider per tick. Each candidate scans the buckets of the lanes
  the body would cover, `O(k)` for `k` neighbours.
- **Measured:** slice 2 re-runs `multra-engine-benchmark` before and after. A regression above 10 % with filtering on
  needs its own decision (D164). With it off, no change is expected, and the slice shows that.
- **Slice 2's measurement (D749,
  [evidence](../evidence/lane-sharing-target.md)):**
  - **Off:** `48 900` 10,560,354,564 → 10,560,525,527 Ir (+0.0016 %).
  - **On:** the BA290 scene (five cars and one rider, 20 × 95 s) costs 263.8 M Ir for `stepSimulation` without the
    keys and 395.1 M with them (+50 %); §4 itself is 115.9 M. This is over the 10 % bar. The owner accepted it for
    now, to be measured again on slice 3's lab (D750).
- **The lab's measurement (D751, [MOTORCYCLE_LAB](MOTORCYCLE_LAB.md) §5):** the whole lab,
  900 s, costs 941.2 M Ir for `stepSimulation` without the rider's §6 keys and 1,466.9 M with them (+55.9 %); §4 is
  343.3 M. Still over the bar, so sharing the published bodies with `moveLaterally` is its own slice (D750).
- **Sharing the bodies (D753):** measured at −0.13 % and not kept. Only the seam, `moveSideways`, ships. §4's cost is
  its own scans (MOTORCYCLE_LAB §5).

## 9. Failure-first acceptance rows

Each row is written as a test that fails before its slice, and is shown to fail.

| Row | Fixture / forcing condition | Required outcome |
|---|---|---|
| BA288 | Every shipped project and the CLI seed 42 pin, with the slices in and no §6 key | Byte-identical to before; so is the lateral lab |
| BA289 | Behaviours with one filtering key; with §6 keys but no lateral keys; `filterBelowSpeed` 0 and 13.89 m/s (refused) and 13.8889 (taken); an unknown or non-text `desiredLateralPosition`; a §6 key in a schema below its floor; an edit of another field through the behaviour dialog | Each refused with `INVALID_BEHAVIOUR_PARAMETER` (or `EDIT_UNSUPPORTED_FIELD` below the floor) at the path of the first offending key; a valid set round-trips byte-identically; the dialog edit keeps the §6 keys unchanged |
| BA290 | Two 3.5 m lanes with a dashed line (change spans both ways), a red head, five standing cars centred in the left lane; one filtering rider arrives at 30 km/h in that lane | The rider reaches the line before green, beside the first car, without a clamp or a 2D overlap at any tick. With the lateral keys but no filtering keys, it stops behind the fifth car (today's behaviour) |
| BA291 | One 3.5 m lane, solid edges (no change span), a standing 1.8 m car centred; `dLat` at standstill 0.3 m | The rider does not pass: 0.85 m each side is less than the rider's 0.8 m plus 0.3 m of clearance from the car. It stops behind the car with `lateral` unchanged |
| BA292 | As BA291 with a 4.5 m lane (1.35 m each side) | The rider passes on the side away from the kerb and stands at the line beside the car |
| BA293 | (a) As BA292, two filtering riders arriving 1 s apart. (b) One 3.5 m lane with solid edges and no car: a red head, two filtering riders arriving 1 s apart | (a) The first stands at the line on the side away from the kerb, the second on the kerb side. (b) The first stands centred at the line, and the second stands beside it (1.35 m each side of a centred 0.8 m rider). In both, no 2D overlap at any tick, and once abreast neither is the other's leader |
| BA294 | As BA290, the leader moving at 50 km/h with `filterBelowSpeed` 5 m/s | No lateral target is written; the rider follows as today |
| BA295 | BA290 at green | The rider starts first; the first car's leader is the rider while their bodies overlap laterally; a rider on the lane line returns inside its lane only once no body overlaps the return position (widened by `dLat`) from its rear to `filterStartGap` ahead; it never moves back toward a car it is alongside |
| BA296 | BA290 run twice with the same seed, and with the vehicle-id order of two riders swapped by their insertion | Identical trajectories for the same seed; the outcome for swapped riders follows vehicle-id order as stated in §4 |
| BA297 | One 3.5 m lane, left-hand traffic, free road; a rider with `desiredLateralPosition` `kerb` and `dLat` 0.3 m at both speeds, inserted centred | It settles with its left body edge 0.3 m inside the lane's left edge (`lateral` 1.05 m) and stays there; no overlap, no clamp. With `centre` it stays at 0; with `any` or no key it keeps its offset |
| BA298 | One 4.5 m lane, left-hand traffic: a rider at the kerb at 30 km/h, a car centred at 60 km/h behind it; every behaviour's `dLat` 0.2 m at both speeds | The car passes the rider inside the lane: the car's widened body reaches 1.1 m, and the rider's starts at 1.25 m. In a 3.5 m lane with the same values it follows the rider (§4, stated limits) |
| BA299 | BA290 with the rider set to `kerb` | After passing the queue's head it settles at the kerb only once no body overlaps the kerb position, widened by `dLat`, from its rear to `filterStartGap` ahead; no move toward a car it is alongside |

| BA304 (D752) | BA290 with both lanes queued (five cars in lane 0, six in lane 1); the rider stands 2 m behind lane 0's fifth car, with lane 1's sixth car beside it | It filters between the queues to the line: level with both first cars, beside each, `lateral` below −1.2 m; no overlap, no clamp. Without D752's skip of D208 it stays behind |
| BA305 (D752) | One 5 m lane at red: a standing car centred short of the line, a `kerb` rider standing beside it on the offside, 0.4 m between their bodies (`dLat` 0.3 m) | The rider never moves toward the car while beside it, and settles at the kerb (1.8 m) once the car has gone; no overlap, no clamp. Without the swept band it steps toward the car and is clamped |

Measurements of queue length and discharge with riders are M6's (ROADMAP M3.8's gate), not rows here.

## 10. Delivery order

One slice per session:
1. **Keys and codec:** schema step, key table, refusal (BA289); BA288 kept.
2. **The target and its rows:** §4 in core (BA290–BA299), with the benchmark before and after.
3. **A motorcycle lab:** a shipped project with lab placeholders, and the dialog's keys; the owner's look on Windows
   ([MOTORCYCLE_LAB](MOTORCYCLE_LAB.md), D751; in).
4. **Values:** cited sources read, a preset flagged uncertain (D178), then M6 measurements of motorcycle discharge
   before any result is reported as more than not-yet-validated.

BA288 runs in every slice. The later M3.8 items (§1's out-of-scope list) each get their own contract.

## 11. Slice 1's interface (D747)

Designed before code. Three modules change, and one is new in each of core and project.

**Where the values live: inside `LateralParameters`.**
- `LaneSharingParameters { optional<double> filterBelowSpeed, filterStartGap; optional<LateralPosition>
  desiredLateralPosition; }` is a member `sharing` of `LateralParameters` (`lateral_types.hpp`), with
  `enum class LateralPosition { kerb, centre, offside, any }`.
- **Why there:** the keys mean nothing without the lateral keys (§5), so one value holds both and one function
  validates both. `DriverBehaviour` and `types.hpp` do not change. `lateralParameterKeys()`, `hasLateral` and
  `lateralSwitch` keep their meaning: the three LATERAL §9 keys.
- **Rejected:** adding the keys to `lateralParameterKeys()`. That table is three numbers that must come together, and
  five consumers (parser, serializer, schema floor, schema rows, dialog) loop over it as numbers. A text key and a
  different completeness rule would add a special case to each. The Lab panel names the three and edits them in
  place, so it keeps `sharing` as it is.
- **Rejected:** a sibling field of `DriverBehaviour`. It splits one rule (§5) across two values.

**Core: `lane_sharing.hpp` (new; slice 2 adds §4's targets to the same module).**
- `laneSharingNumberKeys()`: the two numbers, `{name, member}`, the one list the codec and validator read
  (D136/D179).
- `kDesiredLateralPositionKey`, `lateralPositionName(LateralPosition)` and
  `lateralPositionFromName(std::string_view) → optional<LateralPosition>`: the enum's names exist once
  (as `stopModeName` does for Stop controls).
- `laneSharingIssues(const LateralParameters&, const std::string& path) → vector<ValidationIssue>`: §6's ranges, both
  or neither, and "needs the lateral keys". One `INVALID_BEHAVIOUR_PARAMETER` at the path of the first offending key.
  `lateralParameterIssues` calls it, so the two existing validator call sites (`validate.cpp:297`, `:320`) do not
  change.
- `hasLaneSharing(const LaneSharingParameters&)`.

**Project: `behaviour_lane_sharing.hpp` (new).** The JSON seam, so the five loops stay as they are:
- `readLaneSharing(const Json& behaviour, const std::string& path, LaneSharingParameters&)`: a number for each
  number key, a text for the position; anything else throws `INVALID_BEHAVIOUR_PARAMETER` at the key. Ranges and
  unknown names are the validator's, as for the lateral keys.
- `writeLaneSharing(const LaneSharingParameters&, Json& behaviour)`: writes only present keys, after the lateral
  keys. Absent keys write nothing, which is BA288.
- `rejectLaneSharingBefore(const Json& document)`: a §6 key in a schema below `laneSharingVersion` is
  `EDIT_UNSUPPORTED_FIELD`, even null (D564's rule).
- **Callers:** `parse.cpp` (after `readLateral`) and `definition.cpp` (after the lateral loop) each add one call. The
  schema check calls the floor guard. `behaviour_library.cpp` is at 488 lines, so the guard does not go there.

**Schema rows (`network_fields.cpp`, `network_schema.cpp`).**
- The two numbers are `Kind::number` rows with floor `laneSharingVersion`, the next free schema number.
- The position is a new `Kind::lateralPosition`, a string `enum` built from `lateralPositionName`, as
  `Kind::stopMode` is.

**The dialog (`behaviour_editor.cpp`).** `keepShared` sets `to.lateral = {}` and rebuilds it from the three spin
boxes. Without a change, an unrelated edit would silently drop the §6 keys.
- **The change:** carry `either.lateral.sharing` through. If the lateral group is unticked while §6 keys are
  present, the validator's issue is shown, and nothing is dropped silently.
- **Not in slice 1:** fields for the keys come in slice 3 (D751, BA303). BA289's last case tests the carry-through.

**Tests through the interfaces, not past them:**
- core `laneSharingIssues` on plain structs;
- the codec on JSON text (refusals, byte-identical round trip, the floor);
- the dialog through the existing `behaviour-library-ui` harness.

BA288 is the existing pins plus `multra-cli 42`.
