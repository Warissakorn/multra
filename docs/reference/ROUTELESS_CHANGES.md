# Routeless vehicles: Connectors, lane changes by choice and laps (D796, D822–D830)

**Implemented; not validated.** A vehicle input on a Link with no route runs as Vissim's vehicles without a
route do ([evidence](../evidence/vissim-routeless.md), D821). The compile expansion is in
[SIMULATION](SIMULATION.md) ("Legacy routeless inputs"). Rows: `tests/routeless_tests.cpp` (D822) and
`tests/routeless_change_tests.cpp` RC1–RC4 (D823), `tests/lap_routing_tests.cpp` (D824–D828) and
`tests/routeless_lap_tests.cpp` L4–L9 (D829–D831). Laps round a loop are slice 3 (D796): core runs lap routes and
the compile builds them for a routeless input whose walk comes round, with changes by choice (§3).

## 1. Which Connector (D822)

The vehicle takes the first Connector path it reaches on its lane. Vissim: "Vehicles without a desired
direction and vehicle route always drive on the next connector with the criterion All", and "the first
connector it reaches". MULTRA's Connectors have no desired direction, so every one counts as All.

- Paths leaving at one station share equally (owner: "แบ่งเท่ากัน (แนะนำ)").
- A path leaving within `kRoutelessStubLength` (4.5 m) of the lane end leaves from the end (D44).
- With no path ahead, the vehicle leaves the network at the lane end. Vissim: "If a lane ends, the vehicle
  is removed from the Vissim network".
- D42's equal share over every way out is replaced.

## 2. Lane changes by choice (D823)

Owner: "เปลี่ยนช่องได้". A routeless vehicle may change to an adjacent lane by choice. From then on it
follows §1 from its new lane: it takes the first Connector from there, or leaves at that lane's end. Its
own lane's Connector no longer applies. Nothing makes it return to a lane with a Connector, so no
change is mandatory and no routeless path has a dead end.

- **Where changes are built.** Only when some behaviour makes changes by choice: D95's threshold or LC2013's
  `speedGainEagerness` ([OVERTAKING_INCENTIVE](OVERTAKING_INCENTIVE.md)). D95 is off in shipped data;
  the shipped default behaviour carries LC2013's keys (D841). Without either the compiled scenario is the same.
- **Which paths change.** Only free-walk paths: no placed decision's family, not a stub, not joined.
  Changes between a decision's paths stay D95's ([M3_8_CONTRACT](M3_8_CONTRACT.md) §Discretionary,
  item 1).
- **The routes they change onto.** Every lane section beside a stretch of such a path gets the free walk
  from that section's start (`routelessFrom`), with no input share: routes `link:<id>/change-k`.
  - Those routes change lanes in turn, so the set is closed over every section reached.
  - A section whose walk has an issue (a loop) gets no route and no change onto it.
- **The span.** From the path's stretch to the first route of that section, over the section alongside
  it only. The vehicle's mapped place therefore lies before that route's first Connector.
- **Connectors reached together.** The section's routes form a `RouteTie`, weighted by their §1 shares.
  - A change onto any member lands on one drawn by weight (`drawRouteTie`, `src/core/route_ties.cpp`).
  - The draw is hashed from the run seed, the vehicle's identity and the tick of the change (D830; before,
    its count of changes, which a lap's jump resets), so it takes
    nothing from the run stream.
  - A tie names known routes, each once, with finite positive weights: otherwise `UNKNOWN_ROUTE`,
    `DUPLICATE_ID` or `INVALID_SHARE` at `routeTies[i]`.
- **The decision to change** is the behaviour's, unchanged: D95 or LC2013, with their safety tests. The
  incentive compares vehicles only, so it does not weigh the Connector each lane leads to.

## 3. Laps (D824–)

A routeless vehicle on a loop draws at every pass, so the number of laps has no bound (Vissim states none).
Core carries it on a **lap route**: the lead-in, then the lap several times, as D165's circuit holds its lap.

**Core (D824).**
- A route may drive a section more than once. It runs while nothing on its sections is read once per route.
  A stub (a route with a dead end, or a span to or from one), parking lots, the lateral switch and a circuit
  flag are still read once (lane swaps and the lateral clear test find a lane by its first part on a route), so a lap route touching any of them reports `UNSUPPORTED_ROUTE_CYCLE`. The owner chose to
  lift these one at a time, each with its own D-row and rows.
- Signal heads and speed decisions are met once per pass over their segment, as speed areas already were
  (D825): a lap route meets them on every lap, a circuit on every copy, any other route once.
- A priority rule's line is met once per pass over its yield segment (D826); its major side was already read
  by segment, so a ring that has right of way needed no change.
- A conflict zone is met once per pass over its chain (`zoneIncidence`, D827): each meeting is its own area
  on the route, with its own line, entry and exit. The priority-line counter keys a passage by the meeting
  ([PRIORITY_LINES](PRIORITY_LINES.md)), so every lap counts.
- Stop lines, travel-time sections, queue counters (so Nodes too) and discharge measure a line at every pass
  (D846, `src/eval/line_passage.*`). A jump is a change of coordinates: the tick's drive ends where the front
  landed from, and the next starts where it landed. One car twice over a head in one green whose ranks are open
  stays `repeated_head_passage` ([DISCHARGE](DISCHARGE.md)).
- Lane-change spans between full routes are read by distance, so a lap route takes and gives changes by
  choice on every lap (D828). A jump clears the display traces; the editor then places the car plainly.
- A routing choice may carry `toAt`: the vehicle lands at `toAt` on the target, at `distance − at + toAt`.
  It is valid when, back from both stations over the longest vehicle type, the two routes hold the same
  segments at the same offset (`ROUTING_PREFIX_MISMATCH` otherwise), and `toAt` lies outside the target's
  conflict areas. A choice back onto its own route lands behind `at` (`INVALID_POSITION` otherwise).
- The jump clears the passed decisions and the display traces, and moves `freeFlowFrom` with the vehicle, so
  the free-flow time counts the lap driven again.
- A decision with `repeats` draws afresh at each passage: under `perInput` its hash takes the vehicle's
  identity and the tick it is met. Under shared streams every draw is already fresh.
- The tick's opening pass applies each decision at most once per vehicle, so jumps cannot loop within a tick.
- `nextRouteDecision` reads a per-route list sorted by station (`ScenarioIndex::decisionsOfRoute`).
- A conflict zone met past a lap route's jump (a decision whose every choice lands behind on the route
  itself) needs no room before the route's end (`CONFLICT_SINK_TOO_CLOSE`): no vehicle gets past the jump
  (D831; the route ends on the Connector that closes the lap, at a merge).

**Compile (D829).** Only a free walk that comes round, which D822's expansion reports as `ROUTELESS_CYCLE`,
takes this way; every other input compiles as before (`src/model/network/routeless_laps.cpp`).
- Each lane of the entry Link gets one route that follows the first Connector reached. Where several are
  reached together it takes the first in path order and records the draw.
- A walk that comes back to a state it had (the same lane, arrived at the same station) is a lap. A lane met
  again at another station is not, as D798 allows. The route is the lead-in, then the lap four times.
- A decision (`/lap`, `repeats`) stands a third of the way along the lap's longest stretch, two laps in, and
  lands the vehicle one lap back (`toAt`). The fourth copy keeps every look-ahead and sink on the route.
- Each draw becomes a decision (`/tie-n`) halfway along the lane it is made on, between the entry and the
  jump. It is drawn at every pass after the lead-in (`repeats`), with equal weights (owner, D822): the
  route itself, or an exit route that takes another Connector.
- An exit route (`/exit-n`) starts at the latest state that still lies the longest vehicle type behind the
  draw, so the vehicle's body is on the same segments when it lands. It walks on in turn (finite, or a lap
  route) and is shared by its start and Connector; past 256 routes is `ROUTELESS_TOO_MANY_PATHS`.
- The input's volume is split across its lanes as for a route; there is no compile-time split by draw.
- Still refused: a looping walk that reaches a Link with a placed routing decision (`ROUTELESS_CYCLE`), and
  a draw halfway along a lane inside a conflict area (`ROUTING_POSITION_IN_CONFLICT`). Inputs still start
  only on entry Links (`UNSUPPORTED_INTERNAL_INPUT`).

**Changes by choice in a loop (D830).** As §2, built only when a behaviour makes such changes.
- Every lane section beside a stretch of a lap or exit route gets the routes a vehicle landing there takes
  (`<prefix>/change-n`): one per Connector it reaches first from that section, each walking on as above
  (a lap route with its own draws and jump, or a finite route), with the exit routes they bring.
- Connectors reached together on that first lane are drawn on the change, equally (owner, D822), as a
  `RouteTie`; draws further on are the routes' own decisions. The first lane's draw is therefore not
  also a decision.
- A span lands on the target's first section only, so never past its jump.
- A section whose routes cannot be built (a loop under a placed decision, past 256 routes) gets no change
  onto it, as §2 for a section whose walk has an issue.
