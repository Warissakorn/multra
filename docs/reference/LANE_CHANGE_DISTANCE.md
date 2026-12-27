# Lane-change distance contract (M3.4, G6)

Written 2026-12-15 (D806). The owner settled three choices on 2026-12-15, relayed from another of
their sessions: write this contract and its failure-first rows before the code; a fixed default of
200 m; route (i) (D201, discretionary changes) starts after it (it did: D815, [OVERTAKING_INCENTIVE](OVERTAKING_INCENTIVE.md)).
Rule 4 applies: nothing here is validated.

## 1. The gap

Measured in [lane-change-distance](../evidence/lane-change-distance.md) (D805): a mandatory span
covers the whole stretch two lanes share (`appendLaneChanges`), and the core takes it on the first
safe tick. A car on lane 2 of a 1,500 m Link whose exit leaves from lane 0 is in lane 0 by 12.7 m.
On a long route every vehicle for one exit queues in one lane from the start of the Link.

## 2. Source

PTV Vissim, *Attributes of connectors*: the lane change distance is the "Distance before reaching the
connector, from which those vehicles whose route or path leads via this connector attempt to select
the lane that enables them to reach the connector without changing lanes"; "Standard value: 200 m,
minimum value 10 m". Quoted with its URL in the evidence note; SUMO's `lcStrategic` and Aimsun's
look-ahead zones are the same idea with no comparable default used here.

## 3. The rule

- **Where it is measured.** A stub's dead end (D579) is where its last useful change ends: the point
  past which its lane no longer leads to the route's way on. The lane-change distance `D` is measured
  back from that dead end along the stub's own route.
- **What changes.** Every span from a stub (a mandatory change, contract §2 of M3_8_CONTRACT) starts
  no earlier than `deadEnd − D`. A span that ends at or before that point is dropped; one that starts
  before it is cut there, proportionally on the target as the dead-end cut already is.
- **What does not change.** Dead ends, the stubs and chains of a lane family, discretionary spans
  (D95, D797's choices onto a stub), routing decisions, and every span on a stub shorter than `D`.
- **Value.** `D` = 200 m, fixed, the Vissim standard value. It is not multiplied by the number of
  changes a vehicle needs (Vissim's per-lane option is off here, owner 2026-12-15). Slice 1 holds it as
  one constant in compile; a per-Connector key, as Vissim's attribute, is slice 2.
- **Before the window** a vehicle on a stub keeps its lane: it has no mandatory span there, and no
  discretionary one either while D95 is off (D201).

## 4. Consequences to watch

- Changes that used to spread over a long Link now crowd into its last 200 m. In congestion more
  vehicles may reach a dead end unchanged and wait there (D581 `missedExitAfter`, D613 diffusion).
  The shipped-project results that move are listed in the D-row.
- Inputs still split across every lane of the first Link (laneSplit), so a lane that must be left
  now carries its share for most of a long Link.
- Swap pairs now meet at dead ends (D807). Under D207/D450, a car x waiting at its dead end held its swap
  partner y, the rear one, behind x's target place even when y already stood beside that place, so
  neither moved (line-stop-lab seeds 12, 31 and 51). Now, once x stands at its dead end, a partner already
  beside its target place drives on if it has room before its own dead end; x takes the place behind it.

## 5. Failure-first acceptance rows

Each row is a test in group `lanechangedistance`. BA306 and BA307 fail before slice 1 and are shown to
fail; BA308 and BA309 guard what must not change and pass before and after. BA310 and BA311 (D807)
failed before the swap-pair fix and are shown to fail.

| Row | Fixture / forcing condition | Required outcome |
|---|---|---|
| BA306 | A 3-lane Link of 1,500 m; the route leaves by a Connector from lane 0 only (lanes 1 and 2 lead to another Link); shipped catalogs; one car placed on lane 2 at 10 m | Its first lane change is no earlier than 200 m before its dead end; it reaches lane 0 and arrives, with no vehicle left in the run |
| BA307 | The same Link, compiled | Every span from a stub starts at or after that stub's dead end minus 200 m and ends at or before its dead end; each stub keeps at least one span; the dead ends are those of today |
| BA308 | The same Link with every lane carried on by one 3-lane Connector | No dead end; the spans between full chains (D95's discretionary spans) still open at the Link's start |
| BA309 | A 2-lane Link of 150 m whose exit leaves lane 0 | Spans and dead ends identical to today: a stub shorter than 200 m is untouched |
| BA310 | A 2-lane Link a of 300 m: route X leaves from lane 1, route Y goes on from both lanes to a 2-lane Link b of 100 m and leaves b from lane 0. x (X on lane 0) stands 1 m before its dead end; y (Y on lane 1) stands beside it, its front 1.5 m behind x's; nothing else | No vehicle stands within 5 m of its dead end for 30 s; both arrive (before D807: x waited the whole 120 s) |
| BA311 | line-stop-lab (data/projects/line-stop-lab.traffic.json), seeds 12, 31 and 51 | No vehicle stands within 5 m of its dead end for more than 120 s, one signal cycle (before D807: 987 s in seed 12) |
