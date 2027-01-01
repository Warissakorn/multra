# Readiness, *Fill defaults* and Node proposals (S4)

**Implemented:** the readiness panel (D314), *Fill defaults* F1–F3 (D316), Node proposals (D317) and F4, a coarse Node's Micro
detail (D323–D325, amended by D327 and D382). Readiness says that a run will start, not that its results are right.

Section numbers are those the code and decisions cite. What they cite as §10–§12 is now in §3–§6, and §14–§16 in §13. The options
the owner chose between (D313, D323) and the slice histories are in
[the version of 2026-12-27](../archive/READINESS-2026-12-27.md).

## 1. Scope

This contract covers steps 3 and 6 of the workflow loop ([MULTI_LEVEL_WORKFLOW](../plans/MULTI_LEVEL_WORKFLOW.md) §5): what would
stop or weaken a run at each level, which absent values a command may fill, and which Nodes a result says to refine. Elsewhere: the
study area and its export marking ([STUDY_AREA](STUDY_AREA.md) §9–§11), and filling a junction template, the fifth fill kind
([JUNCTION_TEMPLATES](JUNCTION_TEMPLATES.md) §5–§8).

## 3. The readiness panel

`readiness(document, data, level, period)` (`src/project/readiness.*`) never throws and changes nothing. Each row is
`{code, path, objectId, selectId, severity}`.

| Level | Refusals: the run would not start | Warnings and advisories |
|---|---|---|
| Micro | `runDiagnostics`' draft and runtime rows | its advisories; `MICRO_GENERATED_IN_AREA` and `MICRO_GENERATED_LINKS_IN_AREA`, warnings per study-area Node (every Node without an area) holding generated objects (D332) |
| Meso | `mesoNetwork`'s issues; when the graph compiles, `mesoDemand`'s | `mesoNetwork`'s advisories |
| Macro | `macroNetwork`'s issues; when the graph compiles, `macroDemand`'s for the chosen period (empty or unknown: the first). No period at all is `MACRO_PERIOD_UNKNOWN` | both functions' advisories |

- **Every level** then lists `seamChecks` for the level, each a warning or an advisory, and `junctionSeamIssues` as advisories (D410).
- **An unreadable catalog** is one refusal row named by the exception, for example `EDIT_CATALOG_READ`.
- **Agreement (RS2):** the panel calls the functions that the runs call, in their order, so "no refusal" holds exactly when the run
  starts. For Meso and Macro the refusals equal the run's by code and path. For Micro there is a refusal exactly when
  `compileDocument` refuses; its rows carry the diagnostics' paths, not the compile's.
- **Paths** under `network.` resolve to an object id: Links, lanes, Connectors, heads, Street segments and Nodes. Links and
  Connectors are selectable on the canvas.

## 4. *Fill defaults*

A default is an absent field, and no default is uncited. So a fill writes a present field from a value the project already cites, is
listed with that source, and is applied only when ticked. All ticked fills are one Undo step, and nothing is filled during a run.

| Fill | Clears | Offered for, and the value |
|---|---|---|
| **F1** Link type | `MACRO_LINK_TYPE_MISSING` | A Link with `streetSegmentId` and no type, whose Street segment's template names one. That type; the source is "template \<id\>: \<its source\>". The Link stays attached |
| **F2** Jam density | `MESO_JAM_DENSITY_MISSING` | A project-owned type without one; installed types are never offered. 118.0605 pc/km/ln (190 pc/mi/ln, HCM 7th ed. Exhibit 10-7), with the shipped catalog's source word for word. Only where the value passes `linkTypeIssues` for that type, so a fill never trades one refusal for another |
| **F3** A Street segment's Links | `SEAM_STREET_SEGMENT_NOT_GENERATED` | A Street segment without Links whose template resolves; *Apply template* (D305) |
| **F4** A coarse Node's Micro detail | `NODE_NO_TURN` | §13 |

- `fillOffers` and `applyFills` (`src/commands/fill_commands.*`) list by kind (F1, F2, F3, junction, F4), then in document order.
  Listing changes nothing. Each chosen offer is checked against a fresh listing; one that no longer applies is `EDIT_FILL_STALE`.
- **Not fillable:** a vehicle type's PCU (D267: none ships, so `MODE_PCU_MISSING` stays the user's), and a signal's cycle or stages
  ([NODES](NODES.md) §5: a signal needs values that the user enters).

## 5. Node proposals

After a run the program lists the Nodes worth refining; it never refines one itself. `macroProposals` and `mesoProposals`
(`src/project/node_proposals.*`) never throw and change nothing. A run whose revision is not the document's proposes nothing.

- **Hot arcs.** Macro: a `link` arc with load / capacity ≥ 1.0, which is capacity by definition, so no threshold is chosen. Meso: a
  link with spill-back in at least one slice.
- **A Node's leg:** the arc's source names one of the Node's `nodeLinkLegs` or `nodeStreetSegmentLegs`, and its station range reaches
  that leg's crossing from the outside, within `streetSegmentEndTolerance`. Macro keeps a detailed Node's Links whole and Meso cuts
  them at the boundary; the range rule serves both.
- **No Node:** a hot arc that no Node claims gives one row per end that is a junction (a Macro node with a Connector arc, a Meso node
  with turns and no Node), named `<source>@<station>`. An end at the network's edge gives none.
- **Order:** Node rows in Node order, then no-Node rows by end; legs in graph order.

## 6. Editor

- **Problems tab:** a level selector and, for Macro, the period. Choosing either is a check, and *Recheck* repeats it. The list is
  computed only on request; after an edit it says "Edited since the last check: Recheck to renew this list".
- ***Fill defaults…*** beside the selector lists every offer with its value, what it clears and its source, none ticked. A Node that F4
  cannot fill shows its reason and cannot be ticked. Confirm applies, then checks the level again.
- **Nodes tab:** under the table, the proposals with their legs' v/c or spill-back slices and the revision, Macro first. Selecting a
  row selects the Node. A no-Node row names *Suggest nodes* or a drawn Node: *Suggest nodes* finds junctions with conflicts, so a plain
  diverge needs a drawn one.

## 9. Acceptance rows

Each row first asserts that its forcing worked. RS1–RS3 are in `readiness`, RS4 in `tables-ui`, RS5–RS8 in `filldefaults` and
`road-ui`, RS9–RS10 in `nodeproposals` and `macro-ui`, RS11–RS19 in `nodedetail`.

| Row | Case | Asserts |
|---|---|---|
| RS1 | Byte identity | Opening the panel or listing fills changes no byte and no revision |
| RS2 | Agreement | For each level, on the shipped projects and a Street segment-only fixture, the panel has a refusal row exactly when the run is refused, as §3 says |
| RS3 | Seams in the panel | A lane-count seam shows at Micro as a warning and at Meso as an advisory, as `seamChecks` gives |
| RS4 | Stale | An edit after *Recheck* marks the panel stale; *Recheck* renews it |
| RS5 | F1 | A generated Link without a type gets its Street segment template's type, and Macro's refusal for it goes, in one Undo step; the Link stays attached |
| RS6 | F2 | An owned type without jam density gets 118.06 with the HCM source, and Meso's refusal goes; an installed type is not offered |
| RS7 | F3 | A Link-less Street segment gets its Links, and Micro's not-generated row goes |
| RS8 | Chosen only | Unticked fills change nothing, and Undo removes every ticked one at once |
| RS9 | Proposals | A Macro result with v/c 1.2 on a Node's leg proposes that Node; v/c 0.9 does not; a Meso result with spill-back on a leg proposes it; an edit makes both stale |
| RS10 | No Node | A link end with v/c ≥ 1 and no Node is listed by its end, with *Suggest nodes* offered |
| RS11 | F4 offers | A four-arm coarse Node over F3's Links is offered, clearing `NODE_NO_TURN`; a Node with detail is not listed; the refusals of §13.1 are listed with their codes and not applicable |
| RS12 | Cuts | Each leg ends or starts where its surface meets another arm's; `streetSegmentId` kept; *Apply template* again changes no byte |
| RS13 | Turns | One Connector per allowed turn, none for a banned turn or a U-turn; a two-lane approach shares by §13.3; `nodeMembership` then gives exactly the coarse turns, with no issue |
| RS14 | Priority | Minor arms yield with Stop to major through; equal ranks stay automatic; deleting the generated detail derives back the same `major` and `bannedTurns` |
| RS15 | Signal | The controller's cycle and each group's green follow §13.5; derive back gives the same stages |
| RS16 | `generated` | Written only when true; editing an object clears its flag; schema 54 gated |
| RS17 | One step | Unticked changes nothing; Undo restores every byte |
| RS18 | Runs | The four-arm fixture, with priority and with a signal, runs at Micro (seed 42) with no refusal, and Node evaluation has a row for every turn |
| RS19 | Arm outside (D382) | A Node narrower than its arms' carriageways is `FILL_NODE_ARM_OUTSIDE`; the same arms under a wider Node still fill |

## 13. F4: a coarse Node's Micro detail

F4 draws what a coarse Node says: a Connector per allowed turn, conflict areas from major and minor, a controller and heads from the
stages, all `generated`. The plan is pure (`src/model/network/node_detail.*`); the command is `generateNodeDetail`
(`src/commands/node_detail_commands.*`), which also deletes the Node's `coarse` in the same step. What it draws runs; it is not a
calibrated junction.

### 13.1 What is offered

One offer per Node without detail, without a junction template (its own fill draws it) and with at least two arms. An arm is a
Street segment. A Node that F4 cannot fill is listed with the
first of these that applies:

| Refusal | When |
|---|---|
| `FILL_NODE_STREET_SEGMENT_NOT_GENERATED` | A Street segment ending in the Node has no Links: F3 first |
| `FILL_NODE_ARM_OUTSIDE` | One of its Links passes beside the Node, which is narrower than the carriageway |
| `FILL_NODE_ARM_NOT_GENERATED` | A leg Link has no Street segment, or its template does not resolve, so its uncut shape would be lost |
| `FILL_NODE_ALL_WAY_STOP` | All-way stop control: the Micro engine has none |
| `FILL_NODE_PRIORITY_UNDETERMINED` | Three arms or more, and neither the Node's `major` nor the arms' link-type ranks (`majorByRank`) decide |
| `FILL_NODE_MAJOR_ARMS` | Three arms or more, unless exactly two are major and there are at most four: the two-way stop shape that the ranks of §13.4 are written for. It applies at a signal too |
| `FILL_NODE_CUT_OUTSIDE`, `FILL_NODE_CUT_UNMEASURED` | A cut (§13.2) at or outside the polygon; an overlap that cannot be measured |
| `FILL_NODE_NO_TURN` | Every turn is banned |
| `FILL_NODE_SIGNAL_GRID`, `FILL_NODE_INTERGREEN`, `FILL_NODE_TURN_UNSERVED`, `FILL_NODE_STAGES_SPLIT` | §13.5 |

**Turns** are every (in arm, out arm) pair of different arms minus `bannedTurns`. U-turns are never generated.

### 13.2 Where the legs end

- **The cut:** an in-leg ends where its lane surface first meets another arm's leg surface, where a drawn junction has its stop line; an
  out-leg starts where its surface last meets one. The opposite Link of the same Street segment is not another arm, only an overlap
  reaching this Node's side of the crossing counts, and a leg meeting no other arm keeps its end. The cut takes no number. T template
  fills extend the stem only in their measuring copy ([JUNCTION_SIGNALS](JUNCTION_SIGNALS.md), D416).
- **Measured on the uncut geometry,** which is the template's. The Link keeps `streetSegmentId`, and *Apply template* on a Street segment
  ending in a Node that holds a generated Connector cuts its Links there again (`generatedCuts`), so a re-apply changes no byte.
- **The end away from the Node stays as it is** (D327): a leg that `splitStreetSegment` split there is 0.1 m shorter than its template.

### 13.3 Connectors and lanes

- **One Connector per allowed turn,** from the in-leg's cut end to the out-leg's cut start, with `connectorEquation`'s default curve and
  the in-leg's level. It is added through `addConnectorRange`, so D75's fit narrows a range more than two lanes wider than its out end.
- **In end:** the turns from one in-leg are ordered by their sweep from the kerb side (`drivingSide`). With *k* turns over *n* lanes
  counted from the kerb, turn *i* takes lanes ⌊*i*·*n*/*k*⌋ to ⌈(*i*+1)·*n*/*k*⌉ − 1. Two lanes and three turns give the kerb lane to the
  kerb turn and through, and the far lane to through and the far turn.
- **Out end:** as many lanes, capped at the out-leg's count, from the kerb; the far turn of two or more takes them from the far side.
- Pockets and exclusive turns are the user's to draw.

### 13.4 Priority

- **Areas:** at three arms or more, each automatic conflict between generated turns from different arms and of different ranks gets
  authored areas (one per lane pair, a waiting line 1 m short, D63; a merge is taken whole).
- **Who gives way** (`movementRank`): HCM 7th ed., Ch. 20 §2, "Relative Priority of Various Movements at the Intersection" (owner's copy,
  PDF p. 1590). Rank 1: major through and major kerb turn; 2: major far turn and minor kerb turn; 3: minor through, and the minor far
  turn at a three-arm junction; 4: the minor far turn at a four-arm one. The HCM writes right-hand traffic: its right turn is the kerb
  turn here, its left the far turn. Through is a turn to the other arm of the same class. The higher rank yields; crossings of equal
  rank stay automatic.
- **Merges:** every pair of a generated merge is ordered by one total order, rank and then drawing order. A merge is taken over whole, so
  mixing rank priorities with the takeover's own order made `CONFLICT_PRIORITY_CYCLE`.
- **Control:** at a priority Node a minor arm's yielding areas get *Stop* at their waiting line, two-way stop control as Ch. 20 models it.
  At a signal nobody Stops, and two turns decide only when they are green in a common stage.
- **Gap time and headway:** `data/priority-rules/default.json`'s 3.0 s and 7.0 m, as every derived rule, with their "not calibrated" note.
- **Derive back** (`deriveCoarse`): an arm is minor when each of its turns that meets a decided conflict yields in one; an arm with a turn
  that meets some and never yields is major.

### 13.5 Signals

- **One controller** named after the Node (else its id), with the coarse cycle, offset 0 and one group per turn ("in -> out", amber 3 s).
  Each path of a turn's Connector gets a head at station 0.
- **Layout:** stages in their stored order, each followed by an intergreen of (cycle − Σ green) / stages, rounded down to the run's time
  step; the last takes what remains (20/3 s on 0.1 s: 6.6, 6.6 and 6.8). A turn is green from its first stage's start to its last
  stage's end, wrapping past the cycle's end where its stages do.
- **Refused:** the cycle or a green off the time step (`_SIGNAL_GRID`); the shortest intergreen below the 3 s amber (`_INTERGREEN`); an
  allowed turn in no stage (`_TURN_UNSERVED`: banning it is the user's call); a turn's stages not consecutive, the last running into the
  first counting as consecutive (`_STAGES_SPLIT`).
- **Derive back** returns the same stages when no turn spans two. A turn that does stays green through the intergreen between them, and
  derive back reports that span as a stage of its own, so each turn's g/C stays exact (owner, D325).

### 13.6 `generated`

- Connectors, waiting lines, conflict areas, priority rules, Stop controls, heads and the controller that F4 creates carry
  `"generated": true`, written only when true, from schema 54; an older file with it is `EDIT_UNSUPPORTED_FIELD`, and any value but `true`
  is `EDIT_GENERATED_INVALID`. Links carry it from schema 62 (D398).
- **The first edit clears it:** `settleGenerated` runs in `History::execute`, and an object the Command changed is the person's from then
  on. A copied object never carries it.
- The study area reads it: generated objects inside count as missing for Micro ([STUDY_AREA](STUDY_AREA.md) §10).
- **Junction templates** use the same flag and the same refinement. Choosing or detaching a template keeps `coarse` (D393); how the Node's
  own flag and polygon behave is in [JUNCTION_TEMPLATES](JUNCTION_TEMPLATES.md) §5–§8.
