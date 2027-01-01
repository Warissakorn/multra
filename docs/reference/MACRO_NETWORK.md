# Macro network and static assignment (S2, M10.1)

**Implemented:** link types and VDFs (D273), the graph and demand (D273), multi-class Frank–Wolfe (D274), run settings, outputs and the CLI
(D275), Run Macro in the editor (D277), named runs (D339) and the published benchmark (D294, D786). The M10 gate is closed (D787). It says how one
drawn project compiles into a Macro network, and how a static user-equilibrium (UE) assignment of one study period runs on it. Every
Macro result carries the not-validated marker until M6's Macro benchmark passes.

Section numbers are those the code and other contracts cite; what they cite as §16–§18 and §20 is now in §3–§9. The options the owner
chose between (D272) and the slice histories are in [the version of 2026-12-27](../archive/MACRO_NETWORK-2026-12-27.md) and
[its as-implemented record](../archive/MACRO_NETWORK_IMPLEMENTED.md).

## 1. Scope

- **In:** the drawn Links and Connectors as a directed graph; link types and volume-delay functions (VDF) as data; one study period's
  demand in PCU; static UE assignment; link outputs, the CLI and the editor.
- **Elsewhere:** generation, distribution and mode choice (M10.2–M10.4: [TRIP_GENERATION](TRIP_GENERATION.md),
  [TRIP_DISTRIBUTION](TRIP_DISTRIBUTION.md), [MODE_CHOICE](MODE_CHOICE.md)); Street segments ([STREET_SEGMENTS](STREET_SEGMENTS.md)).
- **Out:** select-link and canvas volume bands (M10.5); Node delay (D175 answer 10); turn penalties (§8).
- **Modules:** `src/macro/` is pure and imports nothing; `src/model/demand/macro_compile.*` fills its graph; `src/project/` calls it.

## 3. The Macro graph

`compileMacroNetwork` builds it from the document, never from another level's graph (D145).

- **Nodes:** the two ends of every Link, and every station where a Connector leaves or arrives. An overpass joins the graph only through
  Connectors, as in Micro.
- **`link` arcs (capacitated):** each piece of a Link between two consecutive nodes. Length is the piece's; capacity is lanes × the type's
  `capacityPerLane`; free-flow time is length ÷ `freeSpeed`.
- **`connector` arcs (uncapacitated):** one per Connector, at a fixed time of its length ÷ the `from` Link's `freeSpeed`.
- **`centroid` arcs (uncapacitated, zero time):** each zone connector gets its own centroid node, joined to its Link's start (origin) or end
  (destination). So a cell keeps Micro's share split, and a centroid is never a through node.
- **A detailed Node is not read:** its interior Links stay links with their own type and capacity. A Node without detail and the Link-less
  Street segments ending in it compile as Street segment pieces joined by one `connector` arc per allowed turn
  ([STREET_SEGMENTS](STREET_SEGMENTS.md) §9).
- **One name across levels (D272):** a Macro link is named by its Link id and station range, and Meso uses the same names.
- **Order:** nodes and links by (Link id, station), then Connectors by id, then centroids. Every later loop runs in that order.

**Refusals,** before any assignment: `MACRO_LINK_TYPE_MISSING`, `MACRO_LINK_TYPE_UNKNOWN` and `MACRO_CAPACITY_BASIS_MISMATCH` at the Link's
`linkType`; `MACRO_VDF_UNKNOWN` at the type's `vdfId`; `MACRO_NO_PATH` at an OD cell none of whose connector pairs has an allowed path
(Micro's `OD_NO_PATH` rule); `MACRO_ZONE_STREET_SEGMENT_UNAVAILABLE` for a zone on a Street segment without such a piece.

## 4. Link types

```json
{ "id": "urban-arterial", "name": "Urban arterial", "capacityPerLane": 1440,
  "freeSpeed": 13.9, "vdfId": "bpr", "modes": ["car", "mixed"], "source": "…" }
```

- **Where they live:** `data/link-types/`, under the Demand catalog's presence rule (D269): `definition.linkTypes` absent means the
  installed files, present means the project's own, written from schema 50.
- **On the Link:** an optional `linkType`, written from schema 50 only when set; below it is `EDIT_UNSUPPORTED_FIELD`. Micro never reads it.
  Absent means that Macro refuses the Link: a default would be an uncited capacity.
- **Fields:** `capacityPerLane` (pcu/h per lane) and `freeSpeed` (m/s; the editor shows km/h), finite and > 0; `vdfId` (§5); optional `modes`,
  absent meaning every mode; `source`, a non-empty citation; optional `capacityBasis`, `practical` (when absent) or `ultimate`. A bad value or
  an unknown mode is `INVALID_LINK_TYPE` at the field; a malformed file is `EDIT_CATALOG_READ`.
- **Which capacity.** The BPR parameters 0.15 and 4 were estimated against the 1964 manual's *practical* capacity, about where speeds fall
  roughly 15 % below free flow. A secondary source (Boyles, Lownes and Unnikrishnan, *Transportation Network Analysis*, vol. I) warns against
  pairing them with a contemporary capacity. So `capacityPerLane` is **the capacity the VDF uses**, its `source` says which, and a type and
  VDF of different bases are refused.
- **Shipped:** eleven HCM 7 types (freeway and multilane, [STREET_SEGMENTS](STREET_SEGMENTS.md) §8), each `ultimate`. No `ultimate` VDF ships, so
  they need a cited one before Macro runs them.
- **Commands:** `putLinkType` owns the installed catalog first; `deleteLinkType` refuses with `EDIT_LINK_TYPES_NOT_OWNED`,
  `EDIT_LINK_TYPE_IN_USE` or `EDIT_UNKNOWN_OBJECT`; `setLinkType` sets or clears a Link's type.

## 5. VDF data

- **The form is code; the parameters are data.** `form: "bpr"` is t(v) = t₀ · (1 + α · (v / c)^β). An unknown `form` or a non-finite or
  negative parameter is `INVALID_VDF`.
- **Shipped:** `data/vdf/bpr.json`, α 0.15, β 4 (D158), `practical`. Its source is the 1964 manual as secondary texts report it; the manual
  itself has not been read.

## 6. Demand

- **One assignment per period:** the matrices naming the same `periodId`. A matrix with its own times is a period of its own. A period is
  named by the study period's id, or `matrix:<id>`; any other name is `MACRO_PERIOD_UNKNOWN`.
- **Flow:** each cell's trips × the origin and destination connector shares ([ZONES_AND_PARKING](ZONES_AND_PARKING.md) §3) ÷ the period's
  hours, in veh/h (the `mean` basis of D175). A connector pair with no allowed path is left out.
- **One class per mode:** the matrices that name a mode form that mode's class; one naming only a composition forms a class of its own. Its
  PCU is `modePcu`; while it is absent, `MODE_PCU_MISSING` at `odMatrices[i]` refuses the run. A class uses only the links whose type allows
  its mode; a composition class uses every link.
- **Advisories:** `MACRO_INPUT_IGNORED` (vehicle inputs, routes and routing decisions are Micro demand) and `MACRO_LOT_UNCAPPED` (a parking lot
  is not capacity-limited here). Signals, conflict areas and give-way rules are ignored with no row.

## 7. Assignment (`src/macro/`)

- **All-or-nothing loading:** Dijkstra over the arcs a class may use; on equal distance the lower link index is the predecessor.
- **Classes share one cost:** a link's load is Σₘ pcuₘ · vₘ and every class sees the same time, so the costs are symmetric and Frank–Wolfe
  minimises one Beckmann objective. One step size moves every class.
- **Frank–Wolfe** (LeBlanc, Morlok and Pierskalla, *Transportation Research* 9(5), 1975, pp. 309–318): start from all-or-nothing at free-flow
  times; each iteration loads all-or-nothing at current times and finds the step by 60 halvings of [0, 1] on the objective's directional
  derivative; a direction still descending at 1 takes the full step.
- **Relative gap:** (Σₘ Σₐ vₘₐ tₐ − Σₘ Σ_rs dₘ_rs κₘ_rs) / Σₘ Σₐ vₘₐ tₐ, with κₘ the class's shortest-path time on its allowed links.
  Definitions differ between sources (Boyce, Ralevic-Dekic and Bar-Gera, *J. Transp. Eng.* 130(1), 2004, pp. 49–55), so the output names the
  formula.
- **Stopping:** at the target gap or the iteration cap. `definition.macroSettings{targetGap, maxIterations}` is written from schema 51 only when
  present; absent means 10⁻⁴ and 1000. A target outside (0, 1), or a cap that is not a whole number from 1 to 100000, is
  `INVALID_MACRO_SETTING`. At the cap the result is written with the gap reached and flagged `MACRO_NOT_CONVERGED`.
- **Convergence record:** one entry {iteration, gap, step} per gap computed (iterations + 1), the last with step 0. An observer that returns
  false cancels before that step is taken; a cancelled run is never converged.
- **Determinism:** the same document, data and settings give the same bytes, whatever the document order of Links and Connectors.

## 8. Turn penalties

None. A turn costs its Connector's travel time. D175 answer 10 names fixed turn penalties as Macro's eventual junction cost; no cited value
exists, and the published test networks carry none.

## 9. Outputs

- **Per arc:** `kind`, `source`, station range, `linkType`, `flow` per class (veh/h), `load` (pcu/h), `vc` (null when uncapacitated),
  `freeTime`, `time`.
- **Per run:** period, revision, settings, the gap's formula, value and target, iterations, `converged`, `cancelled`, `convergence[]`,
  advisories, classes with their PCU, and the input manifest (JSON). The CSV has the marker line, the period, the gap with its formula, then
  one `flow:<class>` column per class.
- **CLI:** `multra-cli --project FILE --macro PERIOD [--csv FILE] [--data-dir DIR]`, JSON on stdout; a warning on stderr when not converged.
- **Editor** (`src/shell/macro_panel.*`): **Run Macro…** asks for the period and runs a copy of the document on the panel's worker, with the
  stages of §19 and Cancel; it adds no Undo step. **Results → Macro links** has one row per arc and a note with the marker, stages, summary and
  stale notice. A result is stale while the revision differs from the one it ran on, and Undo back clears that; New, Open and Recovery discard
  it. A refused or cancelled run keeps the previous result.
- **Settings and types:** *Run settings* holds the gap and cap, and defaults write no key. **Network → Link types** edits the types, and the Link
  page's **Link type (Macro)** sets the type of every selected Link in one Undo step.

## 10. Node coarse values

Fixed by [STREET_SEGMENTS](STREET_SEGMENTS.md) §6 (D310), which gave them their first reader; §3 says how they compile.

## 11. Benchmark

Sheffi, *Urban Transportation Networks* (1985), §5.2, Table 5.4 (book p. 120): Frank–Wolfe on Figure 5.1 (p. 114). Three parallel links, one
O–D pair, q = 10, tₐ = t₀ₐ (1 + 0.15 (xₐ / cₐ)⁴), t₀ = (10, 20, 25), c = (2, 4, 3), read from the printed figure (D786). The units are the book's, so
MA15 runs on a hand graph.
- **Two misprints:** iteration 2's direction (printed link 1; the arithmetic needs link 3) and iteration 3's t₃ (printed 35.3; 25.3 by its own
  flows).
- **Equilibrium:** equal times u = 25.456 at x = (3.583, 4.645, 1.772), z = 189.332. The book's last row prints z = 189.33.
- Evidence: [macro-sheffi-benchmark](../evidence/macro-sheffi-benchmark.md).

## 14. Acceptance rows

Each row first asserts that its forcing worked. MA1–MA6 are in `macronetwork`, MA7–MA11 and MA16–MA18 in `macroassign`, MA12–MA13 in
`macrooutput`, MA14 in `macro-ui`, MA15 in `macrobenchmark`; MA19–MA21 are in §21.

| Row | Case | Asserts |
|---|---|---|
| MA1 | Shipped projects; a Link given a `linkType` | Saved bytes and schema unchanged without one; Micro single-run and batch outputs byte-identical with one |
| MA2 | `linkType` and owned types | Round-trip at 50; 49 refused at the path; presence rule as D269; `INVALID_LINK_TYPE` at each bad field |
| MA3 | A Link with a Connector leaving mid-Link | Two Macro links split at the station, lengths and times as hand-measured; the Connector arc's time from its `from` Link's speed |
| MA4 | The shipped four-leg with types set | Every Link piece and Connector present; an overpass on another level joins nothing |
| MA5 | Zones | Centroid arcs at Link start and end; `MACRO_NO_PATH` where Micro has `OD_NO_PATH` |
| MA6 | Demand | veh/h per class = trips ÷ hours, by connector share; classes by mode (or composition) and period; `MODE_PCU_MISSING` at the matrix |
| MA7 | All-or-nothing loading | Hand-checked paths; a tie resolved by link order |
| MA8 | Two parallel BPR links | Flows equal the closed-form equilibrium (equal times) within the target gap, in one step of the exact line search |
| MA9 | Three routes, one never used | The unused route carries no flow at equilibrium; the used two have equal times |
| MA10 | Gap and cap | The gap equals §7's formula on hand values; a cap of 1 flags `MACRO_NOT_CONVERGED` and still writes the result |
| MA11 | Determinism | Same bytes twice; permuted Links and Connectors give the same bytes |
| MA12 | VDF data | Another α and β change the flows with no code edit |
| MA13 | Outputs | Every field of §9; the marker line in JSON and CSV |
| MA14 | Editor | Run Macro is one action and no Undo step; a table row per link; an edit marks the result stale |
| MA15 | Benchmark: Sheffi Fig. 5.1 (§11) | (a) Capped at k = 1–5 iterations, the flows, times, objective and step match Table 5.4's printed rows (±0.01, ±0.2, ±0.5, ±0.001; the misprinted t₃ excepted); (b) at the 10⁻⁴ target the run converges on the equal-time equilibrium within 10⁻³ and z within 0.005 of the printed 189.33 |
| MA16 | A mode banned on a link type | That class never uses the link; its flow takes the next allowed path; other classes still use it |
| MA17 | Two classes, different PCU, one shared link | The link's load is Σ pcu · v, and both classes see the same time |
| MA18 | Convergence record and cancel (§7) | One entry per gap computed (iterations + 1), the last equal to the gap; an observer's stop cancels with the flows reached, never converged |

## 15. Who reads it

The procedures of M10.2–M10.4 read the same graph and demand, and take skims from §7's shortest paths ([TRIP_DISTRIBUTION](TRIP_DISTRIBUTION.md)
§5). The study-area cut reads the path flows ([STUDY_AREA](STUDY_AREA.md) §6). A coarse Node takes its priority from the link types' ranks
([STREET_SEGMENTS](STREET_SEGMENTS.md) §6).

## 19. Run procedure

Studied in [macro-run-procedures](../evidence/macro-run-procedures.md): Visum's procedure sequence and Aimsun Next's scenario and experiment.
`runMacro` reports each stage as it enters it: **inputs** (read and hash the files), **period**, **graph**, **demand**, **assignment**,
**outputs**. A stage with an issue refuses the run, stops every later stage, and is never counted as done.

A project has one run setting (§7) and may name more (§21). A sequence of procedures is [PROCEDURE_SEQUENCE](PROCEDURE_SEQUENCE.md) (D483).

<a id="named-macro-runs"></a>

## 21. Named run definitions (D339)

- **Stored:** optional root `macroRuns`, from schema 56, omitted when empty; below it is `EDIT_UNSUPPORTED_FIELD`. Each row is exactly
  `{id, name, period, settings: {targetGap, maxIterations}}`. Malformed rows are `INVALID_MACRO_RUN`; ids must be nonblank (`INVALID_ID`) and
  unique (`DUPLICATE_ID`); settings follow §7.
- **Period:** a name of §6. Deleting its period or matrix keeps the definition for editing; running it gives `MACRO_PERIOD_UNKNOWN`.
- **Editing:** *Macro run definitions…* edits the ordered list; accepting is one History step. Definitions store no results.
- **Run:** the Run Macro dialog offers project settings or a saved definition, which uses its own period and settings without changing the
  project's. An unknown id is `MACRO_RUN_UNKNOWN`.
- **CLI:** `--macro-run <id>`, with the flags of `--macro`, which it excludes. Only a named run adds `runDefinition {id, name}` to the JSON and one
  identification line to the CSV.
- **Side files:** the latest result per period stands. A finished named run replaces that period's cut source with the settings used and its
  `runDefinition` (D342); hashes are of the original project bytes.

| Row | Case | Asserts |
|---|---|---|
| MA19 | Codec and commands | Schema 56 round-trip; no definitions keeps old bytes; older schemas refuse the field; bad shape, duplicate ids, bad settings and unsafe integer values refuse at row paths; accept is one Undo/Redo step and Cancel preserves bytes |
| MA20 | Named execution | Two definitions of one period use their own limits with unchanged source/global settings; explicit equivalent settings give equal assignment; missing ids/periods refuse; cancellation/stages and source hashes stay intact; unnamed output bytes stay unchanged |
| MA21 | Editor and CLI | Edit a list, save/reopen and select a definition; the worker uses it; JSON/CSV identify the selected run; CLI rejects selector conflicts and unknown ids; an unavailable period remains editable and refuses Run |
