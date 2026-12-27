# Street segments, cross-section templates and Nodes from crossings (S3)

**Implemented** (S3.2–S3.7, D304–D312, D340, D382, D385). It fixes the Street segment and its generated Links, cross-section templates, Nodes from
crossings, coarse Node values, seam checks, the HCM link types, and Street segment demand. Cited link-type values are inputs, not validation.

Section numbers are those the code and decisions cite; what they cite as §14, §15 and §17–§21 is now in §3–§9. The choices the owner made
(D304), the slices and the mutations caught are in [the version of 2026-12-27](../archive/STREET_SEGMENTS-2026-12-27.md) and
[its as-implemented record](../archive/STREET_SEGMENTS_IMPLEMENTED.md). Those versions, and decisions before D389, call a Street segment a *road*.

## 1. Scope

- **In:** the Street segment, the template catalog, *Apply template*, *Join opposite Links*, *Assign template*, detaching; *Find crossings*,
  overpasses, *Merge nodes*; coarse values with refine, derive back and the lifecycle; seam checks; HCM link types; the Macro and Meso compile
  of Link-less Street segments and coarse Nodes.
- **Elsewhere:** readiness and *Fill defaults* ([READINESS](READINESS.md)); the junction's recipe, fill, transitions and site forms
  ([JUNCTION_TEMPLATES](JUNCTION_TEMPLATES.md), [JUNCTION_TEMPLATE_EDITOR](JUNCTION_TEMPLATE_EDITOR.md)); Micro on part of the network
  ([STUDY_AREA](STUDY_AREA.md)). Turn pockets and approach widening belong to the Node, so they are not cross-section fields.
- **Rules it follows** ([MULTI_LEVEL_WORKFLOW](../plans/MULTI_LEVEL_WORKFLOW.md) §2–§7, §9–§11): a template is a creation tool, and a hand-edited Link is detached and
  shown as such; each crossing is a confirmed junction or overpass; a seam is adjusted only inside the Command the user chose; no value
  ships without a source.

## 3. The Street segment

```json
{ "id": "r1", "name": "Rama IV", "centreline": [[0,0],[400,0]], "crossSectionId": "urban-4-divided",
  "level": 0, "overrides": { "lanesForward": 3 }, "links": ["r1-f", "r1-b"] }
```

- **Stored** in `network.streetSegments` from schema 53 (written as `roads` and `roadId` below 59): the centreline in the forward direction,
  `crossSectionId`, `level`, `overrides` (any template field except `source`) and `links`, the ids of its generated Links, empty until applied.
- **Generated Links are ordinary Links** with an optional `streetSegmentId`, so Micro reads them unchanged and a project without Street segments keeps its
  bytes. A Link's direction is read from its ends' stations along the centreline (`forwardOnStreetSegment`), not from its place in `links`, which
  a detach shifts (D382).
- **Refusals** (`streetSegmentIssues`, `src/project/street_segment_codec.*`):
  - `STREET_SEGMENT_GEOMETRY_INVALID`: fewer than two points, a non-finite one, or two equal consecutive points;
  - `STREET_SEGMENT_CROSS_SECTION_UNKNOWN`: an unknown template;
  - `STREET_SEGMENT_LINK_MISMATCH`, both ways between `links` and each Link's `streetSegmentId`;
  - `EDIT_STREET_SEGMENT_INVALID` for a bad shape; below 53 each key is `EDIT_UNSUPPORTED_FIELD` at its path.
- **Apply template** (`applyTemplate`, one Undo step):
  - each direction's Link sits half the median plus half its own width from the centreline, the backward one reversed, with `laneOffset` 0;
  - lane widths and `linkTypeId` come from the template, and so does the posted `speedLimit` when it has one (D390); `boundaryMarkings` are default;
  - a re-apply keeps Link and lane ids and routes, and reanchors Connectors;
  - several selected Street segments apply in table order in one Undo step, and one refusal leaves the whole Command unapplied (D385);
  - it refuses `EDIT_STREET_SEGMENT_NO_TEMPLATE`, `STREET_SEGMENT_CROSS_SECTION_UNKNOWN`, `EDIT_STREET_SEGMENT_DIRECTIONS` (also two listed Links
    running one way), `EDIT_REFERENCED_LANE`, and `JUNCTION_STREET_SEGMENT_DETAIL` once a junction fill has cut its Links: delete those Links,
    apply, then fill again (D401, D402; [JUNCTION_TEMPLATES](JUNCTION_TEMPLATES.md) §5).
- **Detached:** changing a generated Link's geometry, lanes or widths, reversing, splitting, moving or rotating it clears its `streetSegmentId` in that
  Command and drops it from `links`; deleting it drops it too, and a duplicate carries none. Nothing is regenerated silently.
- **Join opposite Links** (`joinOppositeLinks`, D308) makes one Street segment without a template from two Links, the first selected forward; neither
  moves. Its centreline is `meanCentreline`: equal vertex counts pair vertex by vertex, otherwise each vertex pairs with its closest point on the
  other line. The tolerance is the owner's: 15° off opposite, and every vertex within half of both widths plus 30 m. It refuses
  `EDIT_STREET_SEGMENT_JOIN_TAKEN`, `_LEVEL`, `_DIRECTION` and `_PARALLEL`.
- **Assign template** (`assignTemplate`) sets or clears `crossSectionId` on several Street segments in one Undo step and generates no Link, so a Micro
  study is never rewritten by an assignment.
- **Delete** keeps the Links, detached.

## 4. Cross-section templates

```json
{ "id": "urban-4-divided", "name": "Urban, 2+2 lanes, divided", "directions": 2,
  "lanesForward": 2, "lanesBackward": 2, "laneWidth": 3.25, "median": 2.0,
  "linkType": "urban-arterial", "speedLimit": 60, "source": "…" }
```

- **Where they live:** `data/cross-sections/` under the Demand catalog's presence rule (D269), or owned by the project from schema 53. None ships until
  the owner names the Thai editions (B12), so that directory is absent and a study states its own source.
- **Fields:** `directions` (1 or 2); lanes per direction; `laneWidth`, or `laneWidths` per lane, m; `median`, m, 0 allowed; optional `linkType`; optional
  `speedLimit`, km/h (D390); `source`, a non-empty citation. There is no `shoulder`: nothing reads one (D305).
- **Errors:** a bad field is `INVALID_CROSS_SECTION` at its path; a malformed file is `EDIT_CATALOG_READ`; deleting a template a Street segment names is
  `EDIT_CROSS_SECTION_IN_USE`.

## 5. Nodes from crossings

- **`findCrossings(network, tolerance)`** (`src/model/network/street_segment_crossings.*`) runs on demand. For each pair of Street segments on one level that is not an
  overpass, it records each crossing of the centrelines and each end of one within the tolerance of the other.
  - Events on one level within the tolerance of one another are one place, at their mean (D382). Each Street segment appears there once, with its
    station, as an *end* when it is within the tolerance of either end.
  - A place is listed with three legs or more (2 per Street segment passing through, 1 per one ending), and only where no Node covers it. The list is
    sorted by level, x, y.
  - A two-leg end-to-start pair with different cross-sections is a *Transition* row with an explicit template and no default
    (D406, [JUNCTION_TEMPLATES §7](JUNCTION_TEMPLATES.md#7-transitions-two-street-segments-end-to-end-with-different-cross-sections)).
- **`applyCrossings`** takes every row's choice in **one Undo step**; one refused split refuses the batch.
  - **Overpasses first:** every pair of the place's Street segments is stored in `network.overpasses` (schema 53) and not offered again. Where a Street
    segment ends there the choice is `EDIT_CROSSING_OVERPASS`; a pair naming no Street segment, or one twice, is `STREET_SEGMENT_OVERPASS_UNKNOWN`.
  - **Then each junction:** the Street segments passing through are split, and a `generated` Node is added, a 16-gon around the place. Its radius is the
    largest of (each generated Link's distance from the place plus half its width) plus the widest lane there (D265's rule). A Street segment without
    Links uses its template's median/2 plus its wider direction. With nothing to measure it is twice the tolerance.
- **`splitStreetSegment`:** the first part keeps the id; the rest is a new Street segment with the same name, template, overrides and level. Each generated Link is
  split by `splitLink`, which keeps routes, heads, decisions and zone connectors: the forward Link's id stays on the first part, the backward Link's goes
  to the new one. Overpass pairs are copied, and coarse values and recipes at the moved end name the new Street segment (D382, D394). A station within 0.2 m
  of an end is `EDIT_SPLIT_RANGE`.
- **A Node narrower than its arms** (found before a template gave the Street segments their width) is refused at F4 as `FILL_NODE_ARM_OUTSIDE`
  ([READINESS](READINESS.md) RS19). The dialog marks a place with a Street segment that has neither a template nor Links in the warning colour, with
  a tooltip and one note; Confirm is not blocked (D385).
- **`mergeNodes`** (`src/commands/node_commands.*`), for roundabouts: the first Node takes the convex hull of all and keeps its id and name; it stays `generated` only if all
  were. Fewer than two, or an unknown id, is `EDIT_NODE_MERGE`. When an input held valid detail and the result has membership issues, those issues are
  thrown at `nodes[k]` and nothing changes.

## 6. Coarse Node values

```json
{ "id": "n1", "polygon": [...], "coarse": { "control": "signalised", "major": ["r1", "r1~2"],
  "bannedTurns": [["r2", "r1~2"]], "signal": { "cycle": 90, "stages": [ { "green": 40, "turns": [...] } ] } } }
```

- **Fields** (schema 53): `control` (`priority`, `signalised`, `allWayStop`; absent is priority), `major`, `bannedTurns` as `[in, out]` Street segment pairs beyond
  U-turns, and `signal {cycle, stages[{green, turns}]}`. A field at its default is not written, so an all-default value is `{}`.
- **Detail** (`nodeHasDetail`, D311) is the Node's interior: a Connector with a run inside the polygon, or a Link wholly inside. A Link that only
  reaches in is a leg (`nodeLinkLegs`). The Connectors `splitLink` adds between split pieces are detail, so a junction made over generated Links
  is Micro's until they are deleted.
- **Legs** (`src/model/network/coarse_nodes.*`) are the Street segments with an end inside the polygon, named by id, at the last boundary crossing before that
  end. One that passes through without ending is not cut: it is the advisory `NODE_STREET_SEGMENT_THROUGH`, and *Find crossings* splits it.
- **Priority by hierarchy:** a link type's optional integer `rank`, higher being major. `majorByRank` gives the legs of the highest rank. A leg without a
  rank, or every leg sharing the top one, leaves it undetermined, and Macro and Meso advise `NODE_PRIORITY_UNDETERMINED` for a priority Node of three
  legs or more without `major`. Neither reads priority yet (D297). The shipped types are unranked.
- **Checks:** `NODE_COARSE_WITH_DETAIL` at `.coarse`; `NODE_COARSE_UNKNOWN_LEG` at the entry; `NODE_COARSE_SIGNAL_INVALID` at `.signal` for a signalised Node without a
  signal, a signal on another control, no stages, a cycle or green that is not positive, or greens above the cycle; `EDIT_NODE_INVALID` for a bad shape.
- **`setNodeCoarse`** stores the values, an all-default value as none, and clears `generated`.
- **`settleNodes`** runs inside `History::execute` on every Command, between the change and the check, over Nodes present before and after:
  - **Refine:** a coarse Node that gains detail loses `coarse`. A junction recipe may stand beside coarse values until then (D393).
  - **Derive back:** a Node that lost its last detail, with no `coarse` or recipe, takes `deriveCoarse` of its detail as it was, when every Street
    segment it names is still a leg.
  - **Lifecycle:** a Node whose legs became exactly two in this Command, with no `coarse`, recipe, detail or Link leg, is deleted and its Street
    segments joined, when both are Link-less, share template, level and overrides, and meet end to start. The first keeps its id, and the second's is
    renamed in overpasses and other Nodes' coarse values. A Node drawn with two legs is kept, and so is a dead-end Node.
- **`deriveCoarse`** reads `nodeMembership`, and derives nothing if a leg Link has no Street segment ending in the Node.
  - **Control:** signalised from the heads, otherwise priority.
  - **Major:** an arm is minor when each of its turns that meets a decided conflict yields in one; an arm with a turn that meets some and never yields
    is major (D324).
  - **Banned turns:** every pair of different Street segments with no turn.
  - **Signal:** the turns' green intervals over their common cycle, cut at every interval end; each span with a different set of green turns is a stage,
    and one running over the cycle's end is one stage. Without a common cycle or any green there is no signal, and control stays priority.

## 7. Seam checks

`seamChecks(network, types, templates, level, speedJump)` (`src/model/demand/seam_checks.*`) runs on demand and in readiness. It returns rows sorted by code and path; none
refuses a run or changes the document.

| Code | Path | Micro | Meso, Macro |
|---|---|---|---|
| `SEAM_STREET_SEGMENT_NOT_GENERATED`: a Street segment without Links | `network.streetSegments[i]` | Advisory; left out of the run | No row (compiled, §9) |
| `SEAM_LANE_COUNT`: a generated Link whose lane count differs from its Street segment's for that direction (override, else template) | `network.links[i]` | Warning, with the two fixes | Advisory |
| `SEAM_SPEED_JUMP`: consecutive links whose types' free speeds differ by more than the threshold | `network.connectors[i]`, or the later Street segment | Warning | Warning |
| `SEAM_LINK_DETACHED`: a Street segment with Links but fewer than its template's directions | `network.streetSegments[i]` | Advisory | Advisory |

- **Consecutive links** are joined by a Connector outside every Node, or are two Link-less Street segments meeting end to start outside one: a turn inside
  a junction is not a corridor.
- **The threshold,** 20 km/h by default, is a display choice, kept in the dialog for the session and not stored.
- **Fixes,** each one Undo step on the side chosen: `useLinkLanes` (*Use Link*) stores the Link's lane count as the Street segment's override;
  `useStreetSegmentLanes` (*Use Node*) applies the template again. A Link without a Street segment is `EDIT_SEAM_NOT_GENERATED`.
- The dialog and readiness also list junction seams (`SEAM_JUNCTION_DIFFERS`, [JUNCTION_TEMPLATE_EDITOR](JUNCTION_TEMPLATE_EDITOR.md)).

## 8. HCM-cited link types

Read in the owner's copy of HCM 7th edition (`Warissakorn/highway-capacity-manual-7edition-markdown` @ `74f4bc3`), with page numbers of the source PDF.

| Value | HCM | Page |
|---|---|---|
| Basic freeway capacity: `c = 2,200 + 10(FFS − 50)`, `c ≤ 2,400` pc/h/ln, 55 ≤ FFS ≤ 75 mi/h; tabulated 2,250 / 2,300 / 2,350 / 2,400 / 2,400 at FFS 55 / 60 / 65 / 70 / 75 | Exhibit 12-4, Exhibit 12-6 | 818–819, 822 |
| Multilane highway capacity: `c = 1,900 + 20(FFS − 45)`, `c ≤ 2,300` pc/h/ln, 45 ≤ FFS ≤ 70 mi/h; tabulated 1,900 / 2,000 / 2,100 / 2,200 / 2,300 / 2,300 at FFS 45 … 70 (65 and 70 extrapolated, not field data) | Exhibit 12-4, Exhibit 12-6 | 818–819, 822 |
| Base saturation flow at a signalised intersection: 1,900 pc/h/ln (metro population ≥ 250,000), otherwise 1,750 | Exhibit 19-11 | 1430 |
| Jam density: default 190 pc/mi/ln, range 150–270 | Exhibit 10-7 | 657 |
| Urban street base free-flow speed: computed from the speed limit and segment inputs, no single value | Chapter 18, §3 | — |

- **The capacity basis.** BPR's 0.15 and 4 were fitted to the 1964 *practical* capacity ([MACRO_NETWORK](MACRO_NETWORK.md) §4), while HCM's values are base (ultimate) capacities
  and saturation flows. So link types and VDFs carry an optional `capacityBasis`, `practical` (also when absent) or `ultimate`; `bpr` is `practical`. Macro
  refuses a Link whose type and VDF differ, `MACRO_CAPACITY_BASIS_MISMATCH`; Meso reads any basis.
- **Shipped** in `data/link-types/`, each citing its exhibits: `freeway-55` … `freeway-75` and `multilane-45` … `multilane-70`, with the tabulated capacity,
  `freeSpeed` = FFS × 0.44704 m/s, `jamDensity` 190 pc/mi/ln = 118.06 pc/km/ln, `vdfId` `bpr` and basis `ultimate`. Macro therefore refuses them until an
  `ultimate` VDF is cited, as intended.
- **Not shipped:** urban street types. Their free speed is site-specific (Ch. 18), so the editor
  offers a preset with 1,900 or 1,750 pc/h/ln and the jam density, where the user enters the speed
  and the source becomes "HCM 7 Exhibit 19-11 and Exhibit 10-7; speed: user".
- **Units:** pc against PCU. HCM's passenger-car equivalents are taken as PCU, as D272 shares
  capacity in PCU. Base conditions assume no heavy vehicles, and the source says so.

## 9. The Macro and Meso compile

- **A Street segment with Links** compiles from its Links. **One without** compiles through `compileStreetSegments` (`src/model/demand/coarse_compile.*`): one piece per direction of its
  template, trimmed at the legs of the Nodes without detail it ends in; lanes are the override, else the template's, and the type is the template's.
- **Refusals** at `network.streetSegments[i].crossSectionId`: `MACRO_STREET_SEGMENT_TEMPLATE_MISSING`, `STREET_SEGMENT_CROSS_SECTION_UNKNOWN`, `MACRO_LINK_TYPE_MISSING`,
  `MACRO_LINK_TYPE_UNKNOWN`, and a basis mismatch.
- **Joins:** a Node without detail, with or without `coarse` (absent fields are the defaults); and a group of free Street segment ends within 2 m of one
  another. At a Node, Link legs are arms beside the pieces, named by their `streetSegmentId` or their own id, and the part of a leg inside the Node
  is dropped (D311).
- **Turns:** every (in, out) pair of different Street segments minus `bannedTurns`, with no free time (D301). At a signalised Node a turn's g/C is the greens of
  the stages that serve it over the cycle (D299); one no stage serves gets 0.
- **Meso** gets one link per piece (`source`: the Street segment id) and one node per join. **Macro** gets a `link` arc per piece, between nodes
  `<street segment>:forward|backward@<station>`, and an uncapacitated `connector` arc per turn (`source`: the Node id).
- **Micro** runs Links only: a Link-less Street segment is left out and reported (§7), and demand on it is refused.
- **Byte identity:** a project without Street segments, templates, overpasses, `coarse`, `rank` or `capacityBasis` keeps its schema and bytes (RD1).

## 10. Sources

- **HCM 7th edition**, Exhibits 10-7, 12-4, 12-6 and 19-11 (§8): national US norms for base conditions.
- **Thai standards** (Department of Highways, Department of Rural Roads): not read; the editions are open (B12).

## 13. Acceptance rows

Each row first asserts that its forcing worked. RD1–RD3 are in ctest `streetsegmentcatalog`, RD5–RD11, RD32 and RD33 in `streetsegments`, RD12–RD15 and RD30 in
`streetsegmentcrossings`, RD4 and RD16–RD20 with RD27 and RD31 in `streetsegmentcoarse`, RD20–RD22 and RD29 in `streetsegmentseams`, and the editor's (RD23–RD26, RD28,
RD34, RD35) in `street-segment-ui`. §22 has its own rows, whose ids RD30–RD34 repeat.

| Row | Case | Asserts |
|---|---|---|
| RD1 | Byte identity | Every shipped project and fixture keeps its schema and bytes; a Street segment, template, `streetSegmentId`, overpass, `coarse`, `rank` or `capacityBasis` makes the file 53, and each key below 53 is `EDIT_UNSUPPORTED_FIELD` at its path |
| RD2 | HCM catalog | Every shipped type parses; capacities equal Exhibit 12-4's table at each FFS; `freeSpeed` = FFS × 0.44704; `jamDensity` 118.06 ± 0.01; each `source` names its exhibit and page |
| RD3 | Capacity basis | Macro on a shipped `ultimate` type with `bpr` gives `MACRO_CAPACITY_BASIS_MISMATCH` at the link; a project-owned `practical` type runs as before; Meso runs on both |
| RD4 | Rank | Two legs of rank 2 and two of rank 1 give the rank-2 legs as major; a tie gives `NODE_PRIORITY_UNDETERMINED` |
| RD5 | Template codec | A project-owned template round-trips at 53; each bad field gives `INVALID_CROSS_SECTION` at it; absent means the installed directory |
| RD6 | Apply template | A two-way 2+2 template on a straight centreline gives two Links, reversed, at offsets ±(median/2 + lane widths), with the template's widths and type, in one Undo step; Undo restores the bytes |
| RD7 | Re-apply | Changing the template's lanes and re-applying keeps the Link ids, reanchors Connectors and keeps routes valid |
| RD8 | Detach | Editing one generated Link's lanes clears its `streetSegmentId` and drops it from the Street segment's `links` in the same Command |
| RD9 | Street segment refusals | `STREET_SEGMENT_GEOMETRY_INVALID`, `STREET_SEGMENT_CROSS_SECTION_UNKNOWN` and `STREET_SEGMENT_LINK_MISMATCH`, each at its path |
| RD10 | Join opposite | Two opposite Links made by `oppositeLink` join into one Street segment whose centreline lies midway; non-parallel or same-direction Links are refused |
| RD11 | Assign template | Assigning to three Street segments is one Undo step and generates no Link |
| RD12 | Find crossings | A grid of two Street segments by two on one level gives four crossings; one Street segment on level 1 gives none with it |
| RD13 | Junction split | Confirming one junction splits both Street segments and their Links, remaps a route across it, creates one `generated` Node, all in one Undo step |
| RD14 | Overpass | An overpass is stored and not offered again; Undo removes it |
| RD15 | Merge nodes | Four generated Nodes of a roundabout merge into one hull; a merge whose result fails `nodeMembership` is refused with its issues |
| RD16 | Coarse codec | `coarse` round-trips at 53; on a Node with detail it is `NODE_COARSE_WITH_DETAIL`; unknown legs and bad signals give their codes |
| RD17 | Refine | Drawing a Connector inside a coarse Node deletes `coarse` in that Command; Undo restores it |
| RD18 | Derive back | Deleting the four-leg fixture's detail derives `control` `signalised`, its stages' greens and its banned turns, in that Command |
| RD19 | Meso and Macro from coarse | A coarse signalised four-leg compiles in Meso with 12 turns and their stages' g/C, and in Macro with 12 connector arcs; a banned turn is absent from both |
| RD20 | Street segments without Links | A Street segment network without generated Links compiles in Macro and Meso with one link per direction split at Nodes; Micro reports `SEAM_STREET_SEGMENT_NOT_GENERATED` and refuses its routes |
| RD21 | Lane-count seam | A 3-lane Link into a 2-lane leg gives `SEAM_LANE_COUNT`; *use Link* and *use Node* each fix it in one Undo step |
| RD22 | Speed seam | A 100 → 60 km/h jump warns at every level and refuses none |
| RD23 | Cross-sections tab | Add owns the catalog and stores every field in one Undo step; Edit commits; the Street segment tool can choose the template |
| RD24 | Street segment tool | O chooses the tool and the Street segments tab; one point makes nothing; with no template Enter draws a Street segment without Links; with one, the Street segment and its two Links are one Undo step, lit on the canvas; Undo and Redo |
| RD25 | Street segments tab | An override is stored alone; *Apply template* keeps the Link ids and adds the lane; a template a Street segment names is not deleted |
| RD26 | Detached display | Editing a generated Link's lanes detaches it; the Street segment is partly detached in the table and drawn in the warning colour with only its remaining Link lit; Delete keeps the Links |
| RD27 | Lifecycle | Deleting a T's stem merges the Node away and joins the two Street segments, renaming the overpass; a Node with `coarse`, two templates, or drawn with two legs is kept |
| RD28 | Coarse dialog | *Coarse values…* is disabled on a Node with detail; on one without, it stores a signalised stage in one step, and back to defaults stores none |
| RD29 | Detached and continuation seams | A Street segment that lost a generated Link gives `SEAM_LINK_DETACHED` at every level; two Link-less Street segments continuing at 100 → 60 km/h give `SEAM_SPEED_JUMP` |
| RD30 | Levels (D382) | Two crossings at one x, y on levels 0 and 1 are two places, each listing only its level's Street segments |
| RD31 | Split and coarse (D382) | Splitting a Street segment between two coarse Nodes succeeds; the far Node names the new Street segment, the near one the old |
| RD32 | Direction after a detach (D382) | With the forward Link detached, *use Link* sets `lanesBackward`, and *Apply template* keeps the backward Link's direction and adds a forward one |
| RD33 | Direction on a U (D382) | On a U-shaped Street segment whose ends point the same way, each generated Link's direction is read correctly |
| RD34 | Apply on several Street segments (D385) | Three selected Street segments apply in table order in one Undo step, and Undo restores the bytes; with one Street segment lacking a template the document is unchanged |
| RD35 | Crossings without a template (D385) | A place with a Street segment that has neither a template nor Links is marked in the warning colour with a tooltip and one note; Street segments with a template give neither; Confirm is not blocked |

## 16. The editor

- **Street segment tool** (**O**; D307): Ctrl+right-click starts the centreline, plain clicks add points in the forward direction, Backspace drops the
  last, Esc cancels. Enter commits; with a template in the Street segments tab's combo, the Street segment and its Links are one Undo step, and a
  refused apply keeps the draft. Every centreline shows as a thin line under the tool.
- **Street segments tab** (`src/shell/street_segments_panel.*`): id, name, template, lanes, Links and status. Actions: *Apply template*, *Assign template* (both on every
  selected row), *Join opposite Links* (exactly two Links selected), *Edit*, *Delete*, *Find crossings*, *Seam checks…*. In the edit dialog a field at its
  lowest value means "from template" and stores no override.
- **Status:** no template, unknown template, not applied, applied, or partly detached (*k of n Links*). A Street segment keeps no record of a Link it lost, so
  one whose every Link was detached reads as not applied.
- **Canvas** (`src/editor/canvas_street_segments.cpp`): the selected Street segment's centreline, direction arrowhead and generated Links are lit, in the warning colour while partly
  detached. A detached Link is not lit.
- **Cross-sections tab** (`src/shell/cross_sections_panel.*`): the installed templates are read-only until *Add* owns them. Per-lane widths are kept only while the lanes and the
  width are unchanged.
- **Find crossings** (`src/shell/editor_crossings.cpp`): the snap tolerance (2 m by default), *Search again*, and one row per place. **Merge nodes** is on the Nodes tab, with the
  current row first.
- **Coarse values…** (`src/shell/editor_coarse.cpp`), on the Nodes tab for a Node without detail: control, major legs, a turn table with *Allowed* and one column per
  stage, the cycle and the greens. Confirm is one Undo step.

## 22. Street segment-only Macro demand (D340)

A Macro study can attach its OD layer directly to Street segments without generating Micro Links. Meso reads the same targets
([MESO_STREET_SEGMENT_DEMAND](MESO_STREET_SEGMENT_DEMAND.md), D341).

### Interface and storage

- A ZoneConnector targets exactly one of:
  - the existing `linkId`, with its unchanged schema-31 JSON;
  - `streetSegmentId` and required `streetSegmentDirection`, `"forward"` or `"backward"`, at schema **57**.
- `direction` still means `"origin"` or `"destination"` relative to the zone. Travel direction is
  along or against the Street segment's centreline. Origin attaches to that direction's compiled start;
  destination to its compiled end (the boundary where a coarse Node trims it, when applicable).
- The target Street segment must have no generated Links. On load/commit, an unknown target is
  `ZONE_CONNECTOR_UNKNOWN_REF` at `.streetSegmentId`; a Street segment already carrying Links gives
  `ZONE_CONNECTOR_STREET_SEGMENT_HAS_LINKS`. Bad shape, extra keys or a direction other than the two above
  gives `EDIT_ZONE_INVALID`, including JSON with both/neither targets. A command supplying
  both/neither targets gives `ZONE_CONNECTOR_TARGET_INVALID`. Either new key below 57 gives
  `EDIT_UNSUPPORTED_FIELD` at that key.
- Empty Street segment targets are not stored; a file without one keeps its feature schema and bytes.
  No inferred direction, mid-Street segment station or extra demand table is introduced.

### Readers and editing

- `compileMacroNetwork` connects the centroid arc to the selected Street segment piece. An unavailable
  direction (including a backward connector on a one-way template, or no surviving piece) gives
  `MACRO_ZONE_STREET_SEGMENT_UNAVAILABLE` at `zoneConnectors[i].streetSegmentDirection`. Existing graph/template
  refusals still apply. Demand shares, modes, PCU, periods, assignment, named runs and exports
  use the existing Macro pipeline unchanged. Mixed Link/Street segment connector pairs can run.
- Micro refuses Street segment targets with `ZONE_CONNECTOR_STREET_SEGMENT_REQUIRES_LINKS` at the connector;
  this prevents a successful empty run or a partial OD expansion. A Micro study-area cut still
  keeps only its Links and takes outside demand from the selected cut source (S5).
- The Zones tab keeps its selected-Link actions and adds *Street segment connector…*. Its dialog selects
  a Link-less Street segment, zone direction, travel direction and share; Cancel changes nothing. Editing a Street segment connector can change its direction
  and share. The table names the Street segment and direction, and the canvas line follows the chosen end.
- *Apply template* remaps all of that Street segment's connectors to the corresponding generated Link in
  the same Command, retaining connector ids, zone ids, direction and shares. A one-way template
  cannot accept a backward connector: the Command refuses before mutation with
  `ZONE_CONNECTOR_STREET_SEGMENT_REQUIRES_DIRECTION`. Re-apply and Link edits then follow the existing rules.
- `splitStreetSegment` retains the endpoint: forward origins/backward destinations stay on the first
  piece; forward destinations/backward origins move to the second. Delete cascades connectors
  as Link deletion does, keeping zones and matrix counts. The two-leg lifecycle remaps external
  endpoints to the joined Street segment, but keeps the Node and both Street segments if a connector uses their
  shared end (merging would turn that endpoint into an unsupported internal station).

### Acceptance rows

| Row | Case | Asserts |
|---|---|---|
| RD30 | Codec | Both travel directions round-trip at 57; either key below 57 refuses at its path; malformed/ambiguous targets fail; existing Link JSON and shipped project bytes stay unchanged |
| RD31 | Assignment | A Street segment-only corridor with OD has exact forward/backward flows and PCU, stable replay, shared connector weights and period isolation; one-way backward and banned turns refuse; a mixed Link/Street segment path runs |
| RD32 | Lifecycle | Apply remaps all four origin/destination and travel-direction combinations in one Undo/Redo; one-way refusal is atomic; split retains ends; delete preserves matrix counts; lifecycle merges only when it preserves connector endpoints |
| RD33 | Editor | Add/Cancel, direction/share edit, Undo/Redo, endpoint drawing, generated-Street segment refusal and save/reopen, in English/Thai; existing Link actions/dialogs remain usable |
| RD34 | CLI and refusals | Real CLI Macro JSON/CSV and named execution keep original source hashes and input bytes; Micro readiness/execution refuse Street segment targets; D341 adds Meso success/refusal coverage (MR6) |
