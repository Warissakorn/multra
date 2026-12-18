# Routes whose lanes join part way along (M3.2.8b, D809–D810, D812)

Written 2026-12-15 from the owner's #178 findings (D808), on the owner's go-ahead: "แก้ทั้งสองข้อตามลำดับ".
Rule 4 applies: nothing here is validated.

## 1. The gap

A route names Links and Connectors; `routeLaneFamily` turns it into one lane chain per lane of the first
Link (M3_8_CONTRACT §2). A lane that cannot reach the end is a stub whose vehicles change lanes. D459 added
joined chains: a lane of a later Link that no chain enters, kept when a stub's change on that Link leads
to it. Two gaps showed on the owner's network (D808):

- **A routing decision onto such a route was dropped.** The walk for an input with no route
  (`routeless.cpp`) built the decision's families without joined chains. Where every lane from the
  decision's Link needs a change on a later Link, no leg was found and the decision was dropped without a
  word. The cars then followed their lanes to a lane's end and left the network there.
- **A route needing changes on two successive Links had no family.** A stub was kept only when its run of
  changes ended on a full chain on the Link it stops on. A run ending on a lane that is itself a stub,
  changing again on a later Link, did not count. No chain was left, and the Route tool refused the next
  object.

Vissim runs both: vehicles on a static route change to the lane that leads on, Link by Link.

## 2. The rule

- **D809, decisions.** An entry decision (on the input's own Link) whose destination no lane serves
  (no full chain and no stub from any lane of the Link) builds that destination's family again as a route on an input
  does, with its joined chains. A destination some lane serves keeps its family as before (D501: each
  lane tries every Connector path, so a pocket is reached by the taper's second path). Each joined chain becomes a path of that family with no
  input share, starting on its own Link. It carries a lead-in (`joinedLeadIn`) and the changes by choice
  onto joined stubs (D797), as `compile.cpp` gives a route on an input. A joined path never passes the
  decision, so station routing (`appendStationRouting`) gives it no gate. Downstream decisions are
  unchanged: their families still build no joined chain.
- **D810, successive changes.** A stub is also kept when a run of neighbouring lanes on the Link it stops
  on, each covered by a chain, leads to a chain that goes on past that Link and is itself kept: a full
  chain, or a stub kept by this rule that changes again later. The joined chains such a run reaches from
  a kept first-Link stub are used. The rule only adds chains: every family D459, D794 and D797 kept is
  kept as it was (`keepSuccessiveChanges`, `lane_family.cpp`).

## 3. Consequences to watch

- A vehicle may now need a change on several Links in a row; each stub's dead end and the 200 m window
  (LANE_CHANGE_DISTANCE) apply on each.
- A route whose only full chain is a joined one, starting on a later Link, is drawn and run. Its input
  enters on the stubs of the first Link.

## 4. Failure-first acceptance rows

Each row is a test in group `joinedroute` (`tests/route_joined_tests.cpp`). The network is the owner's
#178 shape: a 1-lane Link A feeds lane 2 of a 3-lane Link B, and Link C leaves B from lane 0. BA312,
BA314 and BA315 failed before their slice and are shown to fail. BA313 and BA316 guard what must not
change and pass before and after.

| Row | Fixture / forcing condition | Required outcome |
|---|---|---|
| BA312 | An input on A with no route, 600 veh/h for 300 s; a routing decision on A at 20 m sends all of it along A → B → C | Every car that leaves the run leaves from C (before D809: all left at the end of B's lane 2) |
| BA313 | The same route given to the input directly | Every car leaves from C, as before |
| — | `pocketdecision` `a_destination_reached_only_by_a_later_change_is_served` (was `a_destination_no_lane_serves_is_named`, D501) | The destination is served through a joined chain with its quarter of the flow; no `ROUTING_DECISION_UNREACHABLE` |
| BA314 | C has 3 lanes, is entered on lane 0, and Link E leaves it from lane 2; the route A → B → C → E | `routeLaneChains` is not empty; the family has at least two stubs and a joined full chain (before D810: no chain) |
| BA315 | That route on an input, 600 veh/h for 300 s, run 600 s | At least 45 cars leave, all from E |
| BA316 | The BA312 network's route A → B → C | Its family stays three chains: a stub, a joined full chain and a joined stub |

## 5. A Link the route passes twice (D812)

Added 2026-12-15 from the owner's #179 finding: "สามารถลากผ่าน connector ตัวที่ลากไม่ได้รอบที่แล้ว ได้แล้ว แต่พอถึง
connector ตัวในรูปที่ 2 ไม่สามารถลากต่อได้".

A route may pass one Link twice over stretches that do not overlap (D795). Each pass is a separate place:

- **Families.** A chain records each Link lane it covers with the route step of that pass (`LaneVisit`,
  `network_internal.hpp`). The runs of D459, D794, D797 and D810 look lanes up by Link *and* pass. Before
  D812 they used the Link alone. On the owner's route the run on the second pass over link-5 then matched
  the entry chain's lane from the first pass, and the chain leaving by connector-38 was dropped.
- **Compiled spans.** `FamilyChain::steps` carries each chain's pass steps into the compiled family
  (`FamilyRoute::steps`). `appendLaneChanges`, `appendChoicesOntoStubs` and `joinedLeadIn` pair two lane
  sections only on the same pass. A joined chain on a pass that no first-Link chain drives takes its lead-in
  along the joined chain that reaches that pass. A routing decision's paths carry the steps of their entry
  leg (`WeightedChain::steps`). A routeless path's passes after the route's end, and every path of a
  downstream decision, stay unknown, and unknown pairs as before. A path two families share keeps steps
  only when both routes give the same ones; otherwise they are unknown (D814).
- **Routing decisions (D814).** A decision's leg is the route's own chain and may pass one lane twice. Only
  a lane the walk covered before the leg is a cycle (`ROUTELESS_CYCLE`).

| Row | Fixture / forcing condition | Required outcome |
|---|---|---|
| BA317 | A (1 lane) joins lane 2 of B (3 lanes) at 160 m; B's end leads on lane 2 to C (3 lanes); D leaves C from lane 0 and comes back onto B's lane 0 at its start; E leaves B from lane 2 at 90 m. The route A → B → C → D → B → E | `routeLaneChains` is not empty (before D812: empty, so the Route tool refused the Connector to E) |
| BA318 | That route on an input, 600 veh/h for 300 s, run 900 s | At least 20 cars leave, all from E (before D812: the compile refused the family, `LANE_CHANGE_DEAD_END_UNREACHABLE`) |
| BA319 | An input on A with no route and a routing decision on A at 20 m sending all of it along that route | At least 20 cars leave, all from E |
| BA320 | One-lane loop: A joins L (1 lane) at 160 m; D leaves L's end and comes back onto L's start; X leaves L at 90 m. An input on A with no route and a routing decision on A at 20 m along A → L → D → L → X | No `ROUTELESS_CYCLE`; at least 20 cars leave, all from X (before D814: `ROUTELESS_CYCLE`) |

BA317, BA318 and BA320 were shown to fail first. BA319 was added with the fix and was not shown to fail first.
