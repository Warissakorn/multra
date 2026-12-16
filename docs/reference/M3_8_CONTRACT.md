# M3.2.8 behaviour contract

M3.2.8 adds driver behaviour on top of the M3.2 right-of-way runtime
([`M3_CONTRACT.md`](M3_CONTRACT.md)). It is two systems, each with its own section here:
**M3.2.8a**, a commitment rule at waiting lines (§1), and **M3.2.8b**, mandatory lane
changing, with the one cooperation rule it could not run without (§2). Visibility,
discretionary changes (contract D95 below, implemented and off, D102) and the rest of cooperation are **M3.2.8c**. Nothing here is calibration: the
not-yet-validated marker stays, and gap acceptance remains a deterministic threshold until M6
evidence exists.

## 1. Commitment at a waiting line (M3.2.8a)

### Why

The T-junction sweeps (M3.2.7b/c, `docs/evidence/m3.2.7-sweep.md`) clamp 3–10 minor vehicles
per run. Every one is a minor vehicle within 1.5 m of its line when the gap closed: a line closes
the tick a major vehicle enters the gap-time window, and a driver already too close to stop is
halted by the emergency clamp (D66). A real driver in that position does not stop; they go.

### The rule

A vehicle short of a line it must give way at is **committed** to that line when

    v² > 2 · maxDeceleration · gap

- `v` is its speed and `gap` the distance from its front to the line, both from the tick's
  pre-step snapshot.
- `maxDeceleration` is its vehicle type's (car 8 m/s², heavy vehicle 6 m/s² in the shipped
  catalog): the vehicle physically cannot stop before the line.
- Equality can stop, so it is not committed.
- **The owner first chose `comfortableDeceleration`.** Measured, it committed drivers up to
  about 2 s ahead of a major vehicle. It clamped the major road at the T-junction and at an M2.6
  merge, which breaks this section's gate. The owner then chose `maxDeceleration`
  (`docs/evidence/m3.2.8a-commitment.md`).
- **Since D219** a behaviour may carry `commitmentDeceleration`, and the lower of it and the type's
  maximum is used here ([COMMITMENT](COMMITMENT.md)). Absent, this section is unchanged.

Commitment is read off positions and speeds and is **never stored**. `SimState` does not change,
so a copied state replays exactly (A25). A committed vehicle that a leader slows until it can stop
again is not committed any more, and is held as before.

### What it overrides, and what it never does

A committed vehicle ignores the **anticipation** part of the gap test at that line:
- a major vehicle within `headway` of the entry (or conflict point);
- a major vehicle arriving sooner than `gapTime`.

It never ignores:
- **Occupancy.** For a zone, a major vehicle whose front is past the entry and whose rear is
  not clear of the exit. For a derived rule, a major vehicle whose front is past the conflict
  point and whose rear is not.
- **An unserved Stop** (contract §5). A Stop line is approached braking anyway, because it holds
  until served.
- **Receiving space**: a standing leader that leaves no room past the chain's exit, and the
  shared room of same-tick requests (phase 2).
- **The phase-2 swept check**: a major vehicle's front reaching the area within the tick.

If one of these halts a committed vehicle it cannot stop for, the safety clamp fires and is
counted, as today. Commitment converts the too-late anticipation stop into going; it does not
hide a physical conflict.

### Where it applies

- **Authored crossing and merge zones** (the M3.2.3 solver, the minor side's waiting line).
- **Derived M3.1 merge rules** (`PriorityRule`, the stop line 1 m short of the join). This is
  the owner's ruling. It re-publishes the four-leg and M2.6 numbers that D59 kept fixed (D39):
  - the four-leg report did not move;
  - the M2.6 report moved by at most 0.13 s per movement.

  Both are in `docs/evidence/m3.2.8a-commitment.md`. A derived conflict point is the join
  itself, so a major vehicle occupying it is also the committed driver's car-following leader,
  and occupancy is guarded twice there.
- It does **not** apply to signal heads: amber stays red until M4 (D36).

One predicate (`committed`, `src/core/conflicts.hpp`) serves both runtime paths.

### Consequences to measure, not assume

- A committed driver accepts a shorter effective gap than `gapTime`: up to the time it takes to
  cover its stopping distance, under a second at urban speeds. Minor delay therefore falls. This
  is reported, not tuned.
- The major road must stay at zero clamps. If it does not, the rule goes back to the owner
  rather than being adjusted.
- The existing threshold predicates (`tjunction_controlled.*`) are unchanged: a standing or
  slow minor vehicle is never committed.

## 2. Mandatory lane changing (M3.2.8b)

The owner's ruling (D71): **Vissim's way**. A movement's volume enters on every lane of its
entry Link, and a vehicle on a lane that cannot reach its destination changes lanes before it
has to. One cooperation rule came with it, by a second owner ruling in the same session, because
the measurement without it was not usable (§2, "Cooperation"). Visibility, discretionary changes
(D95, below), `laneChangeDistance` and any further cooperation are M3.2.8c.

### Why

Before M3.2.8b a movement entered only on the lanes that reach it (`routeLaneChains`), and a
vehicle kept its lane for the whole trip. Lane choice was an insertion artefact, not behaviour:
every left-turner of an M2.6 approach appeared in the kerb lane at the network edge.

### Families, stubs and spans — compiled, never authored

- **A family** is one authored route, or one destination of a routing decision on the entry
  Link. It compiles into **one chain per lane of its entry Link**.
  - A chain that reaches the end of the family is **full**, exactly as before.
  - A chain that cannot is a **stub**. It follows its own lane through the family's objects as
    far as they lead, and stops on the lane where the next object leaves from another lane.
- **A lateral span** joins a stub to another chain of its family on an **adjacent lane of the
  same Link** (by the Link's lane order), over the stretch both chains travel. It carries both
  chains' route distances at each end and maps between them linearly. Stations are matched
  across lanes by `matchedStation`, so the ends are square on a curve; between the ends a curved
  Link is approximated.
- **A dead end** is the stub's last span end: the last metre at which a change is still possible
  (the adjacent chain leaves the lane there, or the lane ends).
  - **Since D579, a change that still leads to a full chain.** A span onto a full chain counts to its end. A span
    onto another stub counts only as far as that stub's own dead end, carried back across the span,
    and spans are cut at their stub's dead end. Before, a left-turner two lanes out was held at the
    end of its own lane, past where the kerb lane's left Connector leaves. The only change left there
    led to another stub, so it stood for the rest of the run ([LANE_LOCKS](LANE_LOCKS.md) LL1).
- A stub is kept only when a run of neighbouring lanes, each with a chain, leads from it to a full
  chain on the entry Link. Every chain covers that Link from its start, so each step of the run
  is a change a vehicle can make there. Any other stub is not emitted, and its lane gets no share
  of that family, which is the pre-M3.2.8b behaviour. A stub that still ends up with no span is
  refused by core validation (`LANE_CHANGE_DEAD_END_UNREACHABLE`) rather than losing its volume.
- **A joined chain (D459)** starts on a later Link's lane that no chain of the family enters, and
  follows the family's remaining objects.
  - **When it is kept:** when neighbouring lanes on that Link lead from it to a full chain (D794;
    D459 kept one only for a stub's run). A full one gets discretionary spans (D95) from the arrival.
    D797: a joined stub is kept beside a full chain on its first Link, with a run to one on its last.
  - **No input:** it has no first-Link lane, so no input enters it. Vehicles reach it only by
    changing onto it.
  - **Free-flow time:** its route carries a lead-in, the distance before its first Link, which the
    trip's free-flow time counts.
  - **Rear check:** a change onto it also sees vehicles on the segments feeding its first segment,
    such as the ramp at a gore.
- **A routing decision's family has no joined chain,** so it cannot change lanes on a later Link.
  Where a named Connector fans out (one lane, several lane paths, as a generated pocket taper
  does), its chain takes the first path that reaches the destination, not simply the first drawn
  (D501). A route keeps the first path and enters the pocket by a joined chain. An entry
  decision's destination that no lane serves takes no share and is named: advisory
  `ROUTING_DECISION_UNREACHABLE`.
  - **Scope:** this is what lets a weave drawn with two entries run. Downstream routing decisions
    (D93) never build one.
- The core gets spans and dead ends as data (`ScenarioDefinition::laneChanges`,
  `::routeDeadEnds`, filled by the compile step next to the routes they join). It never sees
  geometry, lanes or Links. Neither is in the project file.

Routeless free walk with no decision stays lane-fixed. Downstream decisions use D93/D94's
family/stub rules in §2 "Downstream routing decisions" and can change lanes on that Link. When a full chain branches after its destination, a stub vehicle joins the
lowest-slot chain, which shifts those downstream proportions. This is recorded, not modelled.

### The rule

A vehicle on a stub route tries, every tick and as soon as it can, to change to the adjacent
chain with the fewest changes still to make (`remaining`, derived by the index from the spans).
Ties go to the lower route slot. It changes when all of these hold in the tick's pre-step
snapshot:

1. **It is wholly inside a span.** Its rear is at or past the span start and its front is at or
   short of the span end.
2. **It is not inside a conflict area** on its current route or its target route (between a
   zone's waiting line and its exit), and it holds no Stop service.
3. **Forward safety.** At the mapped position, the vehicle's own `followingAcceleration` behind
   the nearest vehicle ahead on the target route is at least `−comfortableDeceleration`. Its move
   this tick at that acceleration also fits inside the gap less its `standstillDistance`.
4. **Rearward safety.** The same two tests for the nearest vehicle behind it on the target route,
   with the changer as its leader, in that vehicle's own type and behaviour.
5. **Nothing overlaps it.** No vehicle on the target route lies alongside the mapped position.

Both safety tests reuse the car-following model; nothing new is calibrated. `comfortableDeceleration`
is the vehicle type's (car 2 m/s²), the conservative choice: §1's measurement showed what
accepting `maxDeceleration` for other drivers costs. The move-fits test was added after the
first measurement: without it, a change 2 m behind a faster leader passed the acceleration test
and was clamped the next tick, because the move is capped at the gap less the standstill
distance whatever the model asks.
Since D221 a behaviour may carry `mandatoryDecelerationOwn` and `mandatoryDecelerationTrailingVehicle`;
a mandatory change then uses them in place of the comfortable values ([MERGE_DECELERATION](MERGE_DECELERATION.md)).

**Same tick.** Candidates are decided in vehicle-id order. A later candidate is also tested
against the new positions of those already accepted this tick. A vehicle that changed away
still counts at its old place, which is conservative.

**Instantaneous.** The change happens at the start of the tick, before car-following. A vehicle
occupies exactly one lane in every snapshot. There is no between-lanes state, so a change takes
no time and blocks nothing behind it on the lane it left. That is a documented limit, not a
claim. Car-following, priority rules, zones and the phase-2 checks then run on the post-change
snapshot, which every vehicle shares.

**Dead end.** A stub vehicle is held at its dead end by the stop-line mechanism, exactly as a red
head holds one, and waits there for a gap. It never arrives on a stub. Since D456 the dead end is also a
**second obstacle**: behind a nearer moving leader, car-following runs once more against the dead end and keeps
the harder braking, as for the courtesy hold, so a leader that goes on past it never hides it (BA196–BA197,
[evidence](../evidence/dead-end-second-obstacle.md)).

### Cooperation: holding back for a waiting vehicle

The rule above, measured alone, left M2.6 vehicles waiting at a dead end, one for 404 s,
blocking the kerb lane. Mean delay rose from 50.1 to 61.6 s and 4 vehicles were still pending
at the end: a queue or a dense stream rarely leaves a gap both safety tests accept. The owner then ruled that the
smallest cooperation rule comes with this slice.

- **Who is waiting.** A stub vehicle at walking pace (below 0.5 m/s) that car-following has
  brought as close to its dead end as it goes (`stopLineReach`, the Stop-line reach of §5). Its
  target is the one rule 1 would pick.
- **Who holds back.** Among the vehicles behind its target place on the target route, nearest
  first, the first that can stop short of it: `v² ≤ 2 · comfortableDeceleration · room` and
  `v · dt ≤ room`, where room is the gap less its `standstillDistance`. Nearer vehicles cannot
  stop comfortably, and they pass first. A vehicle alongside is not asked.
- **How.** The holding vehicle treats the target place as a standing obstacle: its move is capped
  at the gap less its standstill distance, and its acceleration is the lower of its ordinary one
  and the one behind that obstacle. This is a second obstacle, not a replacement leader. A nearer
  moving leader would otherwise hide it.
- **Stateless.** The stopping test is kinematic, not the model's commanded braking. Once a vehicle
  holds back, its stopping distance only shrinks, so the same vehicle is chosen tick after tick.
  Nothing is stored; replay is unaffected.
- The waiting vehicle still changes only when rules 1–5 hold. Cooperation opens the gap; it never
  waives a safety test.

This is not Vissim's cooperative lane change: it has no deceleration parameter and no look-ahead,
and a vehicle not yet stopped is not helped. Those are M3.2.8c, below.

**A swapping pair: the rear one yields (owner, D207).** Two stub vehicles side by side, each needing
the other's lane, each lie alongside the other's target place, so rule 5 refuses both for ever and
both approaches jam at their dead ends. For a stub vehicle X, a *partner* is a stub vehicle Y lying
alongside X's target place or less than Y's `standstillDistance` behind it, whose own target route
runs on the lane X is on (matched by segment: the two may belong to different families). The rear
one of the pair yields: Y if its front is behind X's mapped front, and on a level pair the higher id.
Y treats X's target place as a moving obstacle at X's speed (a second obstacle, as above), braking
no harder than its type's `comfortableDeceleration`. Every tick decides afresh; nothing is stored.
Once Y is a standstill distance back, rules 1–5, the waiting hold and cooperative braking apply as
before, and Y changes into the lane X left. It applies with and without the lateral switch (D206),
and it never waives a safety test. **While X's change is under way (D446)**, switched on, Y beyond its
standstill distance is still X's partner as long as it would not accept X at X's target place as its
leader (`acceptsAsLeader`, the test D208 uses before X covers Y's lane), so the pair cannot ride side by
side with neither covering. Switched off no change is under way, and nothing differs.

**At a shared dead end (D450).** Two stub routes often end at the same station, as at a weave's end.
The [weaving lab](WEAVING_FIXTURE.md) found two ways a pair there locks for good. Once both stand,
nobody can yield, and nothing is removed (M3 §4).

- **(a) The pair keeps its partner while X closes in.** Once X brakes for its dead end (D90's
  look-ahead, `deadEndGoverns`) or waits there, Y stays X's partner at any distance behind X's
  target place. Before, Y dropped out whenever it fell more than its standstill distance behind.
  Once X stood, Y drove back up into that distance and stood there, and each refused the other.
  The yield itself is a moving obstacle at X's speed. While Y is still free of the place, its
  acceleration is unchanged.
  - **Its braking (D454):** once X closes in, Y brakes up to the larger of its comfortable
    deceleration and its behaviour's `maxDecelerationCooperativeBraking` (M3.2.8c below). Before
    that, and for a behaviour without the key, it brakes no harder than comfortable.
  - **Why (D454):** an X that reaches its dead end fast stops harder than comfortable. Y, capped at
    comfortable, then stood inside the standstill distance, and the pair locked (lab ×0.6, seed 49).
    The key is the help a target-lane vehicle already gives a stub, so Y is asked for no more. Rows
    BA192–BA193.
- **(b) A change does not land in a waiting partner's place.** A mandatory change onto a route that
  is still a stub is refused when the changer's body on the landing lane would lie inside the target
  place of a stub W on its next target lane, widened by W's standstill distance on both sides. W
  must need the landing lane and be waiting at its dead end or inside its look-ahead. Before, a
  two-change stub could move into the very place W waited for, and the two then stood alongside,
  each needing the other's place. The changer keeps its target and tries again next tick.

Both rules apply with the lateral switch off and on. They add no parameter and no state, and never
waive a safety test. Rows BA184–BA185, and BA183 in the lab.

**Switched on, a change under way hid the pair (D451).** A crossing lasts seconds. Until it
crossed, the changer was still a stub of its old lane and no one's partner, so an approaching
partner drove on and arrived too fast to yield. D451 revises (b) and adds (c):

- **(b), revised: where the partner will wait.**
  - **Which partner counts:** as in D450, W counts while it waits or is inside its look-ahead.
  - **Where W is taken:** a W not yet waiting is taken where it will wait, its front anywhere within
    its stop-line reach of its dead end.
  - **What the changer occupies:** still a stub, the changer goes on to its own dead end, so it takes
    the lane from where it lands up to there.
  - **How the lane is found:** W's place on the landing lane is found by lane section, because a
    dead end often lies exactly at a join (D444).
- **(c) A change under way counts as on its target route.** While a change leads onto a route that
  is still a stub, D207's partner test (with D450 (a)) also treats the changer as already on that
  route. Its partners there then yield from the start of the crossing, not from its end.
  - D206 already treats a change under way as holding its target place for other changes.
  - Switched off no change is under way, so (c) does nothing.

Rows BA186 (a unit row, switched on) and BA187 (the lab).

**No courtesy for a change that may not land (D452).** Courtesy (the D71 waiting rule and
M3.2.8c's cooperative braking below) is not given to a changer whose landing (b) refuses.

- **Before:** a follower on the landing lane held back for that changer, which never went.
  - It could stand short of the standstill distance behind a waiting partner's place. It had
    arrived too late to hold back comfortably for that place.
  - The partner then never went either. Lab seed 45: a lane-0 stub, a two-change stub on lane 2
    and a lane-1 follower between their places.
- **Now:** the follower holds back for the next changer whose change can land, or for no one.
  - The refused changer keeps its target and goes once the partner has left.
- **Unchanged:** no parameter, no state; (a), (c) and D207 are unchanged.

Rows BA188 (a unit row) and BA189 (the lab).

**A change under way that may not land claims nothing (D453).** Switched on, a crossing can be held
in its own lane for many metres (D208, D447) and complete near its dead end. While (b) refuses its
landing, a change under way:

- **(B) does not move outward:** the body stays in its lane, stepping back as D447 does. (b) is now
  checked on every outward step, not only at the start.
- **(C) is no partner for D451 (c):** nobody yields to it as if it were already on its target route.
- **(E) holds no target place for other changes (D206).**

**Why all three.** Each one alone kept the lock in another form:
- Without (B), the held crossing completed beside the partner.
- Without (C), the partner yielded to it and stood short of its own dead end. There it no longer
  counted as waiting, and (b) lapsed.
- Without (E), the partner could not start into the place the held change reserved.

Switched off no change is under way, so D453 does nothing. No parameter, no state. Rows BA190 (a unit
row, switched on) and BA191 (the lab).

### Cooperative braking: helping a vehicle before it stops (M3.2.8c)

M3.2.8c step 5 showed that the time M3.2.8b costs is the left-turn dead-end waits
(`docs/evidence/m3.2.8c-east-approach.md`, D89). The owner chose the look-ahead and the
parameter (2026-10-01).

- **The parameter.** `maxDecelerationCooperativeBraking` (m/s², positive) on the driver
  behaviour. It is named after Vissim's "Maximum deceleration for cooperative braking" and is
  data (`data/driver-behaviour/default.json`: 3). **A behaviour without it does not brake
  cooperatively**, and a scenario whose behaviours all lack it runs exactly the D71 rule above.
- **Who needs help.** A stub vehicle that is not waiting (the rule above serves that one), wholly
  inside a span with a target (rule 1's), and inside its **look-ahead**. It is inside its
  look-ahead once its dead end, taken as a standing obstacle, already governs its car-following:
  `followingAcceleration` behind `Leader{deadEnd − front, 0}` is not in free mode. So help
  starts when the dead end starts to make it brake, in its own type and behaviour. The model's
  approach test already includes `v² / (2 · comfortableDeceleration)` plus its following time
  and safety gap; at 10 m/s with the default behaviour that is about 50 m. No length parameter
  is added. The first draft used `v² / (2 · comfortableDeceleration) + stopLineReach` alone.
  The model brakes earlier and more gently than that, so the vehicle only reached that window
  as it stopped, and no moving changer was ever helped (A36 failed).
- **Who helps.** Among the vehicles behind its target place on the target route, nearest first,
  the first whose behaviour has the parameter `c` and that can fall in behind it. With
  `room = gap − standstillDistance`, that means `room ≥ 0`, and, when it is faster than the
  changer, `(v − v_changer)² ≤ 2 · c · room`. Nearer vehicles that cannot pass first. A vehicle
  alongside is not asked.
- **How.** The helper treats the changer's target place as a second leader moving at the
  changer's speed. Its acceleration behind that leader is bounded below by `−c`, and it takes the
  lower of that and its ordinary acceleration. Its move is not capped, since the obstacle is not a
  vehicle on its lane. When one vehicle is asked by several changers, the nearest place counts.
  The waiting rule above keeps its standing obstacle and its cap.
- **Stateless and ordered** as the rule above: read off the post-change snapshot, nothing
  stored, and replay is unaffected. The changer still changes only when rules 1–5 hold.
  Cooperative braking opens the gap; it never waives a safety test, and the follower's rule 4 test
  stays at `comfortableDeceleration`.
- Vissim also has a cooperative lane change, in which a vehicle moves out of the way. That is not
  modelled.

**Gap seeking (D455, D458)** has its own contract, [GAP_SEEKING](GAP_SEEKING.md): a follower opens a
gap anywhere in the span (slice 1), and a refused changer falls back behind its blocker (slice 2).

### Downstream routing decisions (M3.2.8c, D93 — implemented 2026-10-01; tests green in Linux CI since PR #84)

The owner's ruling (2026-10-01): a routing decision placed on a Link **D** downstream of the
entry Link works like an entry decision. This is Vissim's way, as in D71. Before D93 such a
decision was lane-fixed: a vehicle drew only among the destinations its lane reaches, so the
proportions shifted towards what the lanes allow. It is `Walk::decideDownstream` in
`routeless.cpp` now; rule 4 is `unkeptStubs`, and rule 5 is `FamilyRoute::after`. Free walk with no
decision stays lane-fixed. A vehicle with no destination has no mandatory change, and anything
else is discretionary (D95, below).

1. **Where it acts.** The decision acts when a vehicle comes onto D, as in M2.1: its station along
   D is not modelled.
2. **The draw.** A lane of D **serves** a destination when it has a full chain to it, or a kept
   stub (rule 4). A vehicle arriving on lane k draws among the destinations lane k serves, by
   their relative flows. When every lane that receives vehicles serves every destination, the
   typed proportions hold exactly, whatever the arrival lanes. Otherwise they hold exactly for
   the lanes that serve all of them and shift, as today, on the others.
3. **The family.** One destination of one downstream decision, within one input's walk, is a
   family. Its routes are each walked prefix up to D, followed by the destination's chain from
   the arrival lane on D (`routeLaneFamily`, full or stub). Every route of a family starts on the
   input's entry Link. Movement reporting, which groups by (first Link, last Link), is therefore
   unchanged: a vehicle that changes lanes still arrives under its own origin.
4. **A kept stub.** A stub on lane k of D is kept only when a run of neighbouring lanes of D, each
   with a route of the same family, leads from it to a **full** route of the family, as in §2.
   - A target route's prefix may differ from the stub's, since a change maps route distances on
     D. No route is synthesised for a lane that no walk from the entry reaches: a target needs
     the same entry Link, or the movement would be misreported.
   - When no stub is kept, lane k keeps today's lane-fixed draw for that destination, and the
     decision gets the advisory `ROUTING_DECISION_LANE_FIXED`.
5. **Where it may change.** Only at or after its arrival on D. The vehicle does not know its
   destination before the decision. `appendLaneChanges` would also find spans on Links the
   prefixes share (two prefixes on adjacent lanes of the entry Link, say), so spans that end
   before the stub route reaches D are dropped, and one that starts before D is clipped to it.
   The dead end is the last span end that remains, as in §2.
6. **Behaviour unchanged.** Rules 1–5, the same-tick order, the instantaneous change, the
   Stop/zone exclusions, waiting cooperation and cooperative braking are exactly the ones above.
   There is no new parameter. Core gets ordinary spans and dead ends and sees nothing new.
7. **Limits, recorded and not modelled.**
   - Because the decision station is not modelled, a change may begin at D's upstream end even
     when the decision is drawn further along.
   - Stubs add paths, and the 256-path limit (`ROUTELESS_TOO_MANY_PATHS`) still applies.
   - An entry decision followed by a downstream one: a vehicle that changes on an entry stub
     joins the lowest-slot full route of the entry family (§2's rule), and that route already
     carries one downstream destination. That vehicle therefore skips the downstream draw, and
     those proportions shift. This is §2's recorded limit, now reached through a decision.
   - A downstream stub vehicle that never finds a gap waits at its dead end and blocks its lane,
     as an entry stub does.

### Discretionary lane changes (M3.2.8c, D95; item 7 amended by D101 — implemented and off, D102)

The owner's rulings (2026-10-02): a vehicle changes lanes **by choice** when the adjacent lane
lets it accelerate harder by at least a threshold. Lanes are chosen freely, as in Vissim's
"Free lane selection". The trailing vehicle is protected more strictly than for a mandatory
change. The default behaviour has it on, and the published reports move. (Superseded
2026-10-02: A53 failed and the owner kept D95 and the hold off, D102; no shipped behaviour carries
their fields.) Before D95, a vehicle on
a full route never changes lanes: spans are emitted from stubs only (`appendLaneChanges`), and
`decideLaneChanges` skips a route with no changes remaining.

1. **Where a vehicle may change (compiled, never authored).** A **discretionary span** joins two
   **full** routes on adjacent lanes of one Link, over the stretch both travel, by the same
   mapping as §2 (`matchedStation`).
   - Both routes belong to the same families (equal sets of family names, so any downstream
     destination is the same too) and end on the same Link.
   - Spans run in both directions. D93's rule 5 clip applies to downstream families.
   - D797: the target may be a joined stub, up to its dead end; a stub vehicle leaves only by §2's rule.
   - A discretionary change therefore never alters a destination or a movement row, and every
     compiled proportion (A40) holds.
   - Free walk with no decision changes by [ROUTELESS_CHANGES](ROUTELESS_CHANGES.md) §2 instead (D823).
2. **Incentive.** `a_here` is the vehicle's `followingAcceleration` behind the nearest vehicle
   ahead on its own route. `a_there` is the same behind the nearest vehicle ahead of the mapped
   position on the target route. Both use the vehicle's own speed, type and behaviour.
   - It wants to change when `a_there − a_here ≥ discretionaryLaneChangeThreshold` (m/s², a
     behaviour field). The name is ours: Vissim has no such parameter.
   - Only vehicles are compared, not signals, lines or dead ends. Both routes share the
     destination; a stub target is skipped once its dead end would hold the vehicle (D797).
   - This one test covers overtaking a slower vehicle and picking the shorter queue at a red.
   - With a candidate on each side, the larger gain wins, and a tie goes to the lower route slot.
     There is no side preference and no pull back to the kerb lane.
3. **Safety.** Rules 1–5 of §2 hold unchanged, plus one stricter test. The trailing vehicle's
   acceleration behind the changer must be at least `−acceptedDecelerationTrailingVehicle`, a
   field on the **changer's** behaviour.
   - The field is named after Vissim's "Accepted deceleration" for the trailing vehicle, but its
     value is ours and unmeasured.
   - The forward test keeps `comfortableDeceleration`: the incentive already requires a gain.
4. **Order within a tick.** Mandatory candidates are decided first, in vehicle-id order. Then
   discretionary candidates, in vehicle-id order, each tested against the moves already accepted
   this tick. The change is instantaneous, as in §2.
5. **No cooperation.** Nobody holds back or brakes for a discretionary changer: D71 and D90 serve
   stubs only. Nothing waives a safety test.
6. **Enablement and data.**
   - A behaviour without `discretionaryLaneChangeThreshold` makes no discretionary changes.
   - The threshold field needs `acceptedDecelerationTrailingVehicle`, and validation refuses one
     without the other.
   - `data/driver-behaviour/default.json` gets both. The proposed values are 0.5 m/s² and 1 m/s².
     The implementation session fixes them by measurement, trying the threshold at 0.25, 0.5 and
     1.0 (A55).
7. **One record per vehicle, and a hold time (D101, owner's ruling 2026-10-02).** The stateless
   rule failed A53: the incentive compares one tick of a car-following model with hard regime
   edges, and it is blind to a leader braking into its queue (PROGRESS "Why D95's changes
   reverse"). No stateless variant reached zero.
   - Every vehicle carries `lastLaneChange`: the tick of its last change of either kind and the
     route it left. It lives in `Vehicle`, so it is copied with `SimState` and a copied state
     still replays exactly. It is written by every change and read by nothing else in the core.
   - `discretionaryLaneChangeHoldTime` (s, a behaviour field) is the hold: while fewer than that
     many seconds of ticks have passed since the vehicle's last change, it makes **no
     discretionary** change. A mandatory change is never held: a stub must still leave its dead
     end.
   - Without the field there is no hold, and the decision is exactly D95's.
   - The name is ours; Vissim has no such parameter. Its value is unmeasured and chosen by A53.
8. **Limits, recorded and not modelled.**
   - No between-lanes state.
   - No change into a stub, which Vissim allows.
   - Signals are not compared.
   - No cooperative lane change.
   - Nothing is calibrated.

### Replay

There is no RNG draw. A change rewrites the vehicle's `routeIndex` and `distance` and, since
D101, its `lastLaneChange`, all inside `SimState`, and emits a `LaneChangeEvent`. A copied state
therefore replays exactly (A25, A52). A scenario with no spans runs exactly the code it ran before.

### Demand

- **An input's volume is split over every lane of its entry Link.** It is split equally, or by
  `laneShares`, which now carry one weight per lane of that Link. A stored size that no longer
  matches falls back to the equal split, as before.
- **A routing decision on the entry Link** (D43) now spreads each destination's flow equally over
  every lane of the Link, full or stub. The typed proportions still hold exactly at entry; the
  input's lane weights stay unused there, as before.
- **Movements** are reported from full chains only. A stub is never its own row.

### Consequences to measure, not assume

- Every published multi-lane movement whose lanes do not all reach it moves: the four-leg and
  M2.6 reports are re-published (`docs/evidence/m3.2.8b-mandatory.md`).
- Left-turn delay was not expected to fall, since a through vehicle in the shared kerb lane still
  blocks a Thai left turn. **Measured, it fell on all four M2.6 approaches** (by 1.7–11.1 s), with
  the lane changes and cooperation together. That is reported, not explained: no controlled case
  isolates why. **That was seed 42 only.** Over seeds 42–46 left turns fell on East and North
  only, the right turns rose on South and North in every seed, and mean delay rose in every seed
  (`docs/evidence/m3.2.8c-right-turns.md`).
- A turning vehicle held at a dead end blocks its own lane. That is real, and it is reported.
- The single-lane frozen baselines must stay byte-identical. They do.
