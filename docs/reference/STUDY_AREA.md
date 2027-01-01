# The study area, the run-time cut and stale marking (S5)

**Implemented** (S5.2–S5.5, D327–D332; single-type cuts D338). It fixes, for WORKFLOW §5 steps 3, 4, 7 and 8
([MULTI_LEVEL_WORKFLOW](../plans/MULTI_LEVEL_WORKFLOW.md)), which part of the network a Micro run keeps, where its boundary flows come from, when a
result is stale, and how an export says so. A cut moves a coarser model's flows to a finer one; it does not make either one right.

Section numbers are those the code and decisions cite; what they cite as §16–§22 is now in §3–§11. The choices the owner made (D326: a set of Nodes,
no clipping, three flow sources), the slices and the measurements are in [the version of 2026-12-27](../archive/STUDY_AREA-2026-12-27.md)
and [its as-implemented record](../archive/STUDY_AREA_IMPLEMENTED.md).

## 1. Scope

- **In:** the study area as a set of Nodes; Micro on the part it keeps, with gates at its open ends; typed gate flows, the Macro cut and the Meso
  cut; side files with provenance; stale marking by SHA-256; the export's marking lines; readiness warnings for `generated` objects.
- **Out:** calibration against counts; a Hybrid Meso–Micro run; the comparison of a gate's fed flow with Micro's throughput
  ([SUBAREA_CONSISTENCY](SUBAREA_CONSISTENCY.md), D553).
- **Fixed before it:** one document, cut at run time and never stored as a second file (D175); a boundary flow is cut from a coarser result or typed, and the
  result records which.

## 3. The study area

- **Stored** at the root as `"studyArea": {"nodes": ["<node id>", …], "flowSource", "gateFlows"}`, written only when it names a Node, at schema 55
  (`src/project/study_area_codec.*`). Below 55 the key is `EDIT_UNSUPPORTED_FIELD`; a file without it keeps its bytes.
- **Refusals** at its path: `STUDY_AREA_NODE_UNKNOWN`, `STUDY_AREA_NODE_DUPLICATE`, and `EDIT_STUDY_AREA_INVALID` for a malformed value.
- **Commands keep it whole:** `setStudyAreaNodes` (an empty list removes the area with its flows); `settleStudyArea`, inside `History::execute` after
  `settleNodes`, drops ids naming no Node; *Merge nodes* keeps its result in the area when any merged Node was in it.
- **Editing:** the Nodes tab's *Study area* column; each tick is one Undo step. The canvas fills the area's Nodes lightly.
- **No study area** means Micro runs the whole network.

## 4. The Micro cut

- **The kept set** (`studyAreaCut`, `src/model/network/study_area.*`):
  - for each area Node, the Links and Connectors `nodeMembership` puts inside it, and the Links of its legs;
  - every Link and Connector on a lane chain that joins an out-leg of one area Node to an in-leg of another without passing through a Node outside the
    area;
  - the Connectors whose two ends lie on kept Links.

  No Link is clipped: a kept Link runs whole. Right-of-way, speed decisions and areas on kept Links stay.
- **Refusals** before the compile, at `studyArea.nodes[i]`: `MICRO_AREA_NODE_COARSE` (no detail: *Fill defaults* or drawing first), then
  `MICRO_AREA_NODE_INVALID` with the membership codes; `MICRO_AREA_EMPTY` when no Link is kept. A leg must be a Link, so an area Node with only
  Link-less arms is coarse.
- **Gates:** a lane chain enters at its first kept Link's start, `gate:<link id>:in`, and leaves at its last kept Link's end, `gate:<link id>:out`. A zone
  connector on a kept Link stays a zone. Gates and these zones are the run's origins and destinations (`studyAreaEnds`, read by both the run and
  the dialog).
- **Demand is only the gate flows** (§5–§7), through the ordinary OD expansion and its rounding (M8.3). Every input, route, routing decision, route destination and
  OD matrix of the document is listed once as `MICRO_AREA_INPUT_IGNORED`, so the boundary flow has one owner.
- **A path that leaves and comes back** makes one trip per kept stretch.
- **The run-time copy** (`studyAreaDocument`, `src/project/study_area_run.*`) holds the kept set, gate zones and gate matrices. `compileDocument` and `runDiagnostics` use it
  whenever the area names a Node, so Run, batch, compare, readiness and the CLI all cut. It is never saved; object ids are the original ones.

## 5. Typed gate flows

- **Stored** in `studyArea.gateFlows`, used when `flowSource` is `"typed"`: rows of `{"periodId", "from", "to", "compositionId" | "modeId",
  "vehiclesPerHour"}`, where `from` and `to` are gate names or zone ids. They stay stored and unused under another source.
- **Refusals:** `STUDY_AREA_GATE_UNKNOWN` at run time, since gates are derived; `STUDY_AREA_PERIOD_UNKNOWN`; `OD_COMPOSITION_MISSING` and `OD_CELL_INVALID`.
- **Commands** (`node_commands.*`): `setGateFlows` replaces one (period, composition or mode) key; `setStudyAreaGateFlows` the whole list. Both drop zeros.
- **Dialog** (*Gate flows…* on the Nodes tab, `src/shell/gate_flow_dialog.*`): the source (typed, Macro, Meso), a period, composition or mode, and a grid of
  origins × destinations in veh/h. It is enabled when the area can run, keeps the typed values per key, and accepting it is one Undo step. A gate reads as its Street
  segment's or Link's name.

## 6. The Macro cut

- **Path flows.** Frank–Wolfe moves the load as x^{k+1} = (1 − λ_k) x^k + λ_k y^k, with y^k iteration k's all-or-nothing load. Keeping each path set with its weight
  decomposes the final link flows exactly: iteration j's paths carry λ_j Π_{i>j} (1 − λ_i), and the initial load's Π_i (1 − λ_i). `assignMacro(…,
  keepPaths)` returns them per class, sorted by (cell, links); without `keepPaths` every byte is unchanged.
- **The cut** (`macroGateFlows`, `src/project/study_area_macro.*`): for each study period wholly inside the run, each path's kept stretches (`cutTrips`) give trips with the path's
  veh/h, summed per (period, class, from, to). Units stay veh/h per class.
- **The source** is a fresh side file's period (§8), or else Macro run at compile (D329). Frank–Wolfe has no seed, so the result repeats.
- **Codes:** `MICRO_AREA_PERIOD_NOT_RUN` refuses when no period lies inside the run. Advisories at `studyPeriods[i]`: `MICRO_AREA_PERIOD_OUTSIDE` (partly inside),
  `MACRO_NOT_CONVERGED`, and `MICRO_AREA_CUT_UNMATCHED` (a stretch whose end is no gate or inside zone). Macro's own refusals pass through.

## 7. The Meso cut

- **Watched counts:** `loadMeso(…, watch)` copies, for each path and watched link, the path's cumulative PCU entering the link: the route counts the loading already keeps.
  They rest on FIFO per link (Yperman 2007 §3.2, "FIFO conditions", and Eq. 5.2). With no watch nothing is added.
- **The cut** (`mesoGateFlows`, `src/project/study_area_meso.*`): each kept stretch gives a trip from its entry to its exit. Per Meso output slice, its vehicles are the entrance
  count's increase on the stretch's first link ÷ the class PCU.
- **Time profile:** one Micro interval per Meso slice (owner, D330). Merging slices would need a rule from a source.
- **Classes:** `composition:` and `type:` (D338). A type travels on run-time-only fields (`GateFlow::vehicleTypeId`, `OdMatrix::vehicleTypeId`) into the ordinary vehicle
  input; authored matrices and typed flows still need a composition or mode. Another prefix is advised `MICRO_AREA_CLASS_UNSUPPORTED` at `classes[i]`.
- **The source** is a fresh side file, or else Meso run at compile over the whole Micro run. A cancelled loading is refused, `MICRO_AREA_SOURCE_INCOMPLETE`;
  `MICRO_AREA_CUT_UNMATCHED` is advised at `studyArea`.

## 8. Side files and provenance

- **Files** (`src/project/side_files.*`): *Run Macro* and *Run Meso* on a saved project write `<project>.macro.json` and `<project>.meso.json`. The project file keeps its bytes; a write
  failure shows `EDIT_SIDE_FILE_WRITE` and the result stays.
- **They hold the cut's source only** (owner, D331), so a reopen shows one line, fresh or stale, and not the table:
  - `format`, `schema` 1, `projectSha256`, the run's settings and the input manifest;
  - Macro, one entry per period, replacing that period's: gap, iterations, convergence, named run, classes, the graph's arcs, and the paths when the area cuts Macro;
  - Meso: duration, links as arcs, each class's paths, the watched Links and counts. Run Meso watches the kept Links only when the area cuts Meso.
- **`projectSha256`** is the SHA-256 of the bytes saving would write, so an unsaved edit counts.
- **Untrusted input:** types, ranges and every index are checked; the first bad value is `MICRO_AREA_SOURCE_INVALID` at `macroSide…` or `mesoSide…` plus its JSON
  path. Before a stored index is used, the graph is compiled again and its arcs compared.
- **A file that cannot be used** (another graph, no paths, a kept Link not watched) is replaced by a run at compile, with `MICRO_AREA_SOURCE_STALE`. A missing
  file or period runs at compile without an advisory.
- **A cut Micro result** records `flowSource`, the side file's SHA-256, its periods and its own `projectSha256`; its JSON and CSV carry them (§11).

## 9. Stale

A result is **stale** when its `projectSha256` differs from the current document's, or, for a cut result, when its side file has changed or is itself stale. Both checks
survive a reopen, and undoing back to the same bytes reads fresh. A Micro run from a stale source runs, with the advisory `MICRO_AREA_SOURCE_STALE` at
`studyArea.flowSource`.

## 10. `generated` in the area

- **Micro readiness** lists one warning `MICRO_GENERATED_IN_AREA` at `nodes[i]` per area Node holding `generated` objects, with the count of Connectors, right-of-way objects, heads
  and controllers (`src/project/export_marking.*`). `MICRO_GENERATED_LINKS_IN_AREA` does the same for generated cut and pocket Links (D398). The run
  still starts.
- With no study area the rule reads the whole network, since Micro runs all of it.
- Selecting the row selects the Node on the Nodes tab.

## 11. Export marking

- **CSV and the TSV copy** gain, right after the not-validated line and only when they apply:
  - `# MULTRA - generated objects in the study area: <n>; stale inputs: <list or none>.` when n > 0 or something is stale. The stale tokens are
    `macroSide`, `mesoSide` and `project`;
  - `# MULTRA - study area flows: <source>; source <sha256 | run at compile | typed>; project <sha256>.` for a run over a study area.
- **JSON** gains `"marking": {"generatedInArea": n, "stale": [...]}` and `studyArea` under the same rules.
- This covers single, batch, comparison, Macro and Meso exports, from the editor and the CLI. A comparison writes each side's lines, prefixed `base:` and `alternative:`,
  and cuts each project from its own side files. Every other export keeps its bytes.

## 13. Open

- **Merging Meso slices** into coarser Micro intervals waits on a cited rule (§7).
- **M12's consistency report** compares the fed gate flows with Micro's throughput: [SUBAREA_CONSISTENCY](SUBAREA_CONSISTENCY.md).

## 15. Acceptance rows

Each row first asserts that its forcing worked. They are in ctest `studyarea`, with the editor's parts in `node-ui`, `macro-ui` and `meso-ui`, and SA18 in `cli-study-area`.
"D325's bytes" means the bytes of the build before S5.

| Row | Case | Asserts |
|---|---|---|
| SA1 | Byte identity | Every shipped project and fixture keeps its schema and bytes; Micro, Meso and Macro outputs of a file without `studyArea` are byte-identical to D325's; `studyArea` below 55 is `EDIT_UNSUPPORTED_FIELD` |
| SA2 | Codec | `studyArea` with nodes, `flowSource` and `gateFlows` round-trips at 55; an unknown or repeated Node gives its code at its path; an empty list is not written |
| SA3 | Commands | Deleting an area Node, merging two area Nodes, and ticking the column each keep the list whole in one Undo step; Undo restores the bytes |
| SA4 | Kept set | Two signalised four-arm Nodes joined by a mid-block Link split by a Connector: the area {A} keeps A's interior and its eight leg Links; {A, B} adds the mid-block piece; a Link beyond B is not kept |
| SA5 | Gates and typed run | With {A} and typed gate flows, Micro runs on the kept set only, with entries at the four in-legs and exits at the four out-legs; vehicles appear only at gates; the document's inputs give `MICRO_AREA_INPUT_IGNORED` once each; seed 42 gives the same bytes twice |
| SA6 | Area refusals | A coarse Node in the area gives `MICRO_AREA_NODE_COARSE`; a Node with `NODE_LINK_REENTERS` gives `MICRO_AREA_NODE_INVALID` with it; an unknown gate gives `STUDY_AREA_GATE_UNKNOWN` |
| SA7 | Path decomposition | A two-route Frank–Wolfe fixture, computed by hand: the summed path flows equal `classFlows` on every link to 1e-9, and the route split equals the fixture's |
| SA8 | Macro cut | On SA4's network with an outer zone pair whose paths cross A, the gate matrix equals the paths' flows through A's legs; a path leaving and re-entering {A, B} gives two trips |
| SA9 | Macro periods | Two periods with different matrices give two gate matrices; an interval whose period has no Macro run gives `MICRO_AREA_PERIOD_NOT_RUN`; a non-converged source passes its advisory on |
| SA10 | Meso FIFO counts | On a corridor whose upstream merge mixes two paths, a watched link's per-path exit counts sum to its aggregate exit curve, and each path's entrance-to-exit order is FIFO |
| SA11 | Meso cut | The gate matrices per slice sum to the watched entrance counts in vehicles (PCU ÷ class PCU); a cancelled run gives `MICRO_AREA_SOURCE_INCOMPLETE` |
| SA12 | Side files | Run Macro and Run Meso write their side files; the project file's bytes do not change; reopening reads them back equal |
| SA13 | Stale after reopen | Editing a Link, saving and reopening shows the Macro result stale; restoring the bytes shows it fresh; a Micro cut result is stale when its side file changes |
| SA14 | Marking line | An export with one F4 Node in the area carries the second header line with its count; with no generated object and nothing stale the bytes equal D325's |
| SA15 | Generated warnings | An F4 Node in the area gives one `MICRO_GENERATED_IN_AREA` with its counts; editing every generated object clears the row; the run starts in both cases |
| SA16 | Gate flows | `studyAreaEnds` lists the entry gates, then the zones on kept Links; `setGateFlows` replaces one (period, types) key and drops zeros; the dialog keeps each period's flows apart and returns the typed one; an area Node is filled on the canvas; *Gate flows…* is disabled while the area cannot run |
| SA17 | Meso single-type cut | Mixed type/composition classes retain each type, slice and entrance count divided by PCU; two types sharing the same gates stay separate; owned/external catalogs and source bytes stay unchanged; seed replay and fresh side-file cuts agree |
| SA18 | Study-area CLI | Real single, batch and comparison processes use absent/fresh/stale side files and export JSON/CSV with the exact source/project hashes, generated/stale marking and unchanged simulation outcomes |
