# Routeless vehicles: Connectors and lane changes by choice (D796, D822–D823)

**Implemented; not validated.** A vehicle input on a Link with no route runs as Vissim's vehicles without a
route do ([evidence](../evidence/vissim-routeless.md), D821). The compile expansion is in
[SIMULATION](SIMULATION.md) ("Legacy routeless inputs"). Rows: `tests/routeless_tests.cpp` (D822) and
`tests/routeless_change_tests.cpp` RC1–RC4 (D823). Laps round a loop are slice 3 (D796), still refused
(`ROUTELESS_CYCLE`).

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
  `speedGainEagerness` ([OVERTAKING_INCENTIVE](OVERTAKING_INCENTIVE.md)). Both are off in shipped data
  (D818, D820). Without them the compiled scenario is the same.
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
  - The draw is hashed from the run seed, the vehicle's identity and its count of changes, so it takes
    nothing from the run stream.
  - A tie names known routes, each once, with finite positive weights: otherwise `UNKNOWN_ROUTE`,
    `DUPLICATE_ID` or `INVALID_SHARE` at `routeTies[i]`.
- **The decision to change** is the behaviour's, unchanged: D95 or LC2013, with their safety tests. The
  incentive compares vehicles only, so it does not weigh the Connector each lane leads to.
