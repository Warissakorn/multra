# Nodes: a polygon over a junction (S0, M5.1)

**Implemented** (D261–D265, D278, D288–D290; coarse values D310, D311). A Node is a Micro evaluation object, the per-junction delay and queue a traffic
impact study reports, and the junction that Macro and Meso compile ([MULTI_LEVEL_WORKFLOW](../plans/MULTI_LEVEL_WORKFLOW.md) §3). Its Micro
numbers are **simulated, not HCM control delay**; [NODE_ANALYSIS](NODE_ANALYSIS.md) computes that.

Section numbers are those the code and decisions cite; what they cite as §11–§18 is now in §2–§6. The options the owner chose between (D260), the
slices and the mutations caught are in [the version of 2026-12-27](../archive/NODES-2026-12-27.md).

## 1. Scope

- **In:** the object and its file form; how its legs, turns, conflicts and control are derived from the Micro detail inside; Micro node evaluation, its
  Results table and comparison; the editor tool and *Suggest nodes*.
- **Elsewhere:** coarse values, crossings and the lifecycle ([STREET_SEGMENTS](STREET_SEGMENTS.md) §5, §6); *Fill defaults* ([READINESS](READINESS.md)); the study area
  ([STUDY_AREA](STUDY_AREA.md)); the junction recipe ([JUNCTION_TEMPLATES](JUNCTION_TEMPLATES.md)).

## 2. The object (schema 48)

```json
"network": { "nodes": [
  { "id": "node-12", "name": "Main St / 5th Av",
    "polygon": [ {"x": 10, "y": 4}, {"x": 60, "y": 4}, {"x": 60, "y": 52}, {"x": 10, "y": 50} ],
    "generated": true } ] }
```

- **Where it lives.** `Network::nodes`, after `travelTimeSections` (`src/model/network/network.hpp`, Node values in `node_values.hpp`;
  new fields go last). It is network geometry, unlike zones, which sit in the demand layer.
- **Fields:**
  - `id` comes from `allocateId(d, "node")` and is added to `documentIds`.
  - `name` is free text and never a key; empty shows the id.
  - `polygon` has at least 3 points, in project coordinates, and is simple. The rule is the zone
    polygon's (`simplePolygon`, `src/project/zone_codec.cpp`), moved to a shared helper.
  - `generated` is written only when true. It is cleared by the first edit of that Node
    (WORKFLOW §1.3).
  - `number` (schema 65, [UTDF_EXPORT §5](UTDF_EXPORT.md#5-node-and-link-numbers)) is the optional
    positive export id. Template Apply assigns one to an unnumbered Node. On the Nodes page,
    *Number Nodes* fills every unnumbered Node in one Undo step, and *Rename* edits the number. It
    leaves `generated` alone; `NODE_NUMBER_INVALID`/`NODE_NUMBER_DUPLICATE` refuse on commit.
- **File form.** The key is written only when a Node exists, so other files keep their bytes and
  schema. A file of schema 48 carries it. An older file that does is refused with
  `EDIT_UNSUPPORTED_FIELD network.nodes`.
- **Refused on load or edit** (`nodeIssues`, `src/project/node_codec.*`): `INVALID_ID`, `DUPLICATE_ID`; `NODE_POLYGON_INVALID` (fewer than 3 points, a non-finite coordinate, a
  self-crossing outline); `EDIT_NODE_INVALID` for a malformed Node, an unknown key or `generated` other than `true`.
- **Nodes may not overlap** (`NODE_OVERLAP`, also one wholly inside another), so each piece of road belongs to at most one Node.
- **Edits elsewhere never move a Node.** Membership is derived again on every read (§3). The optional inputs have their own contracts: `coarse`
  (STREET_SEGMENTS §6), `analysis` (NODE_ANALYSIS §4), and the junction recipe and compass overrides
  ([JUNCTION_TEMPLATES §4](JUNCTION_TEMPLATES.md#4-on-the-node-the-choice-and-its-site-values)). Their ids follow a split Link or Street segment.
- **Commands** (`src/commands/node_commands.*`): `putNode`, `renameNode`, `deleteNode`, `mergeNodes`, `suggestNodes`. Replacing or renaming clears `generated`.

## 3. What a Node holds: derived from the Micro detail

`nodeMembership(network, node)` (`src/model/network/node_membership.*`) derives it on every read; it stores nothing and never throws. The boundary counts as inside, and a touch
without a crossing cuts nothing.

- **Inside objects.** A Link or Connector whose centreline lies wholly inside the polygon is
  *internal*. A conflict area, waiting line or signal head is inside when its point (or both
  sides' entry points, for a conflict area) is inside.
- **Crossings** are taken on each Link's reference polyline (`link.geometry`), the line conflict,
  waiting-line and head stations are measured on, so a leg's station and a conflict side's station
  are in one coordinate (D262).
- **Legs are boundary crossings, not Links** (D262). A Link's entry crossing (outside → inside) is
  an **in-leg** and its exit crossing an **out-leg**. A Link that enters once and later leaves once
  gives one of each: the shipped T-junction's major roads are single Links running through the
  junction. A leg is named after its Link (Name, else id).
- **Pass-through.** A crossing Link counts only when something inside connects to it: an internal
  Connector ends on it inside its span, or a conflict area inside has a side on it. Otherwise it is
  ignored, such as an overpass or a road on another `level`. Street segments on different levels therefore
  never form a turn.
- **Refusals** are reported as advisory diagnostics; the Node then gives no rows, and the run still
  runs:
  - `NODE_LINK_REENTERS`: a connected Link crosses the boundary in any other pattern than one entry
    followed by one exit (a second entry, or an exit followed by a re-entry);
  - `NODE_CONNECTOR_CROSSES`: a Connector is partly inside;
  - `NODE_NO_TURN`: no turn is found.
- **Turns.** A turn is an (in-leg, out-leg) pair joined by a lane chain through internal objects.
  The chain is found with the same walk as `routeLaneChains` (`src/model/network/routing.cpp`)
  over the internal Links and Connectors. Several lanes of one pair make one turn. A turn is
  named "in-leg → out-leg". A U-turn that is drawn is a turn, and so is a Link's own run from its
  entry to its exit (a through movement).
- **Turn conflicts.** A conflict area whose two sides lie on paths of two different turns of this
  Node gives a row (turn A, turn B, kind, priority) of the Node's conflict table.
  A Link side of an area matches a turn whose span on that Link overlaps the side's stations; a Connector side matches a turn through that Connector.
- **Control:** `signalised` when a signal head is inside, or on an in-leg upstream of its entry; `unsignalised` when a priority rule, Stop control or prioritised conflict
  area is inside; none otherwise. A turn's g/C is read from its heads' program and is not stored.

## 4. Micro node evaluation

- **One section per turn** (`nodeSpecs`, `src/project/node_output.*`, `src/eval/nodes.hpp`): an automatic travel-time section
  ([TRAVEL_TIME_SECTIONS](TRAVEL_TIME_SECTIONS.md) §2) from the **start of the approach** (owner, D900, in place of D260's in-leg Link; [NODE_REPORT §6](NODE_REPORT.md#6-as-built)) to the out-leg's boundary crossing. A vehicle counts when it
  crosses both lines. Delay is travel time minus free-flow time over the same path.
- **The window includes start-up from rest:** vehicles enter the network from rest, so an approach that starts at a source carries that loss (about 3 s on the
  T-junction). A study that wants only junction delay draws a travel-time section past that start-up (D264); splitting the approach Link no longer does it (D900).
- **Rows:** **turn** (vehicles, mean delay, unfinished); **leg** (its turns weighted by vehicles, plus mean and maximum queue from an automatic counter at the
  leg's stop lines, or at its crossing when it has none, D900); **Node** (every turn weighted the same way). A group with no vehicle has no delay.
- **Letters:** a Node with a control type gives each row an LOS letter through `losLetter`, labelled as [LOS](LOS.md) §4. A batch letters the mean over seeds.
- **Output,** only when a Node exists, so every other output keeps its bytes:
  - JSON `nodes[]`: `{name, controlType, vehicles, delay, unfinished, los, legs[], turns[], conflicts[], issues[]}`; a leg adds `queueMean` and `queueMax`, a turn
    `travelTime`; a batch gives `{n, mean, sd, halfWidth95}`;
  - CSV, after the LOS block: the marker line `# Nodes from simulated section delay, not HCM control delay; not validated (M6)`, then rows at levels `node`, `leg`, `turn`.
- **Comparison** (`compareBatches`, [BATCH](BATCH.md) §7): Nodes match by name, then their in-legs and turns by name within them; unmatched names are listed, never
  dropped. It gives the differences of delay per Node, leg and turn, and of mean queue per leg. A difference has no letter.
- **Results → Nodes** (`src/shell/editor_results_nodes.cpp`): one table in the CSV's order for a single run, a batch or a comparison, with the marker first in its note; the
  note also says what is missing (no Node, no run, an unfinished run) and names unmatched rows. *Copy report table* there copies a batch's table per Node ([NODE_REPORT](NODE_REPORT.md)).
- **Cost:** with one Node, +40 % instructions on the four-leg (12 turns) and +26 % on the T-junction, in the section accumulator; none without a Node.

## 5. Coarse values and lifecycle

A Node without detail may carry coarse values: control, major legs, banned turns and a stage signal. Drawing detail deletes them and deleting the last detail
derives them back, each inside the Command that caused it; a two-leg Node with only defaults is merged away; a Node with detail or authored values is
never removed automatically. The rules are [STREET_SEGMENTS](STREET_SEGMENTS.md) §6 and its compile §9.

## 6. Editor

- **Node tool** (`N`): Ctrl+right-click adds the first vertex and plain clicks the next ones (D306), Backspace removes the last, Esc cancels. Enter commits from 3 vertices
  as one Undo step; fewer keep the draft. Moving a vertex is one step and clears `generated`.
- **Nodes tab** (`src/shell/nodes_panel.cpp`): name, control type, legs, turns, issues and the study area; rename, number, delete, *Merge nodes*, *Coarse values…*, *Suggest nodes*, *Gate
  flows…* and the analysis and template actions. Each edit is one Undo step.
- **Canvas** (`src/editor/canvas_zones.cpp`): a soft shade, lighter while `generated`, with the name at the centroid (D434). Selecting a row outlines the Node and lights its legs, each Link's
  span outside the polygon up to its crossing: in-legs filled, out-legs hatched. A Node with an issue has no legs, so only its outline is lit; a Link on a hidden
  level is not drawn.
- **Issues** are advisories at `nodes[i]` in the run's diagnostics; Run and save are never blocked.
- **Suggest nodes** (`nodeSuggestions`, `src/model/network/node_suggestions.*`) draws one `generated` polygon around each junction no Node covers, as one Undo step for the set.
  The rule is taken from the drawing:
- **Conflicts:** every authored conflict area and every automatic conflict, except the
    display-only branching kind.
  - **Clusters:** conflicts join through the Connectors on their sides. Connectors join when they
    leave, or arrive at, the same station of one Link. Links never join a cluster, because one Link
    can pass several junctions.
  - **A junction** is a cluster fed from at least two Links. A Connector feeds from its `from`
    Link; a Link side feeds from its own Link unless a Connector of the cluster arrives on it at or
    before that side. A lane added on one road (the four-leg's approach pockets) is not a junction.
  - **Polygon:** the convex hull of the cluster's Connector polylines and conflict points, padded
    by the widest lane at those Connectors' ends.
  - **Overlaps:** overlapping hulls merge into one. A hull overlapping an existing Node is dropped.

## 9. Acceptance rows

Each row first asserts that its forcing worked. ctest: `nodes` (N1–N4), `node-ui` (N5, N22), `nodemembership` (N6–N11), `nodeevaluation` (N12–N17), `nodesuggest` (N18),
`node-results-ui` (N19–N21); the comparison's rows are CMP8–CMP10 in BATCH §7.

| Row | Case | Asserts |
|---|---|---|
| N1 | A project with no Node | Saved bytes and schema unchanged; no `nodes` key |
| N2 | One Node | Schema 48 round-trips; 47 carrying `network.nodes` refused at its path |
| N3 | Bad polygons | Fewer than 3 points, non-finite, self-crossing: `NODE_POLYGON_INVALID` at the point's path; two overlapping Nodes: `NODE_OVERLAP` |
| N4 | `generated` | Written only when true; moving a vertex clears it in the same Undo step |
| N5 | Editor | The tool commits one Node as one Undo step; Enter with 2 vertices keeps the draft; delete and rename are one step each |
| N6 | The four-leg junction (shipped `four-leg-signalised`) with a polygon over it | 4 in-legs, 4 out-legs and the drawn turns, named "in → out"; control `signalised` |
| N7 | The T-junction (shipped `t-junction-priority`) | 3 in-legs and 2 out-legs (the major Links run through, D262), 4 turns, control `unsignalised`; the conflict table lists its conflict areas by turn pair |
| N8 | An overpass Link crossing the polygon unconnected | Ignored: not a leg, no issue |
| N9 | A connected Link that leaves and re-enters; a Connector partly inside | `NODE_LINK_REENTERS`, `NODE_CONNECTOR_CROSSES`; the Node gives no rows; the run still runs |
| N10 | A polygon with no turn | `NODE_NO_TURN` |
| N11 | Editing the network (split, delete, reverse a Link) | Membership follows; no Node field changes |
| N12 | No Node | Single-run and batch JSON/CSV byte-identical |
| N13 | A turn's section | Start at the approach's start (§4), end at the out-leg's boundary crossing; a vehicle counts only after both lines |
| N14 | A free-flowing turn (lone vehicles, no conflict), its in-leg starting downstream of the source (D264) | Delay ≤ 0.1 s; at a source the same vehicles show the start-up loss |
| N15 | Leg and Node rows | Vehicle-weighted means equal a hand computation over the turn rows; a group with no vehicle has no delay |
| N16 | Queue and letters | Leg queue equals a hand-placed counter at the same stop lines; letters from `losLetter` with the Node's type; the CSV marker line |
| N17 | Batch | `{n, mean, sd, halfWidth95}` per row; the same seeds give the same bytes |
| N18 | Suggest nodes | One `generated` polygon per junction (§6) not already covered by a Node, whose membership has no issue on the shipped junctions; overlapping hulls merge, apart junctions do not; one Undo step |
| N19 | The T-junction with Suggest nodes, one finished run | 1 + 5 + 4 rows equal to `runReport()->nodes`; the queue cells only on legs; the LOS as `losCell`; the marker first |
| N20 | The same, seeds 42–43 | Rows equal to `aggregate(runs).nodes` (n, mean, CI, LOS on the mean); an edit returns the tab to no run |
| N21 | No Node, or a comparison | The four-leg without a Node shows the no-Node note and no rows. A comparison with a busier copy gives 8 rows × 12 columns: each row's two sides, difference and CI as `Comparison::nodes` holds them, with queue cells on legs only. A Node renamed in the alternative gives no rows, and the note names it base-only and the new name alternative-only |
| N22 | The drawn triangle (refused), then the four-leg's suggested Node | The triangle's outline is lit with no legs. The suggested Node draws exactly its 4 in-legs and 4 out-legs, each tagged by Link id and direction as `nodeMembership` names them. Clearing the row returns the plain shade with no outline or legs. A deleted Node is not highlighted |

## 10. What stays out

- HCM control delay, v/c and capacity: a Micro Node reports simulated section delay only.
- Node delay in Macro: link VDFs and fixed turn penalties first (WORKFLOW §9 answer 10).
- Node shapes other than one simple polygon, and Nodes nested inside Nodes.
