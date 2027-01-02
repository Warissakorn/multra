# The junction table of the report (M5.1)

**Implemented** (D900–D902): R1–R3 of §4, as the owner chose in §3. What M5.1 needed before the rehearsal with a real study (M5.7): a Node's delay and
queue that do not depend on how its polygon was drawn, and a table that goes into a report as a table. The Node as built is [NODES](NODES.md); seeds and
confidence intervals are [BATCH](BATCH.md). Every figure is simulated, not HCM control delay, and not validated (rule 4).

## 1. What the gate asks, and what ran before

ROADMAP M5: "one intersection, ten seeds, one command → a movement-level LOS table with confidence intervals, ready to paste into a report".

| Part | Before R1 (main at `a7aeb4c`, Linux, seeds 42–51) |
|---|---|
| One command, ten seeds, intervals | Works: `signalised-node-analysis` in 1.6 s, M2.6 in 4.5 s |
| A letter per movement | Only with a Node or a typed section. `m2.6-study-template`, the file of M5.7, has neither: no letter at all |
| Delay per turn | Depends on the polygon (§2.1) |
| Queue per leg | Measured at the polygon's edge, not at the stop line (§2.2) |
| Paste into a report | *Copy results table* puts plain text on the clipboard, every block of the run one after another: 73 lines for the one junction of `signalised-node-analysis`. No table format, and turns are named by Link |
| A percentile queue; results on the canvas | None in Micro |

## 2. Measurements

The state before R1, on probe copies of the shipped files. §6 has the figures after it. M2.6 was given warm-up 900 s, end 3600 s and cool-down 900 s. *Suggested* is the polygon of *Suggest
nodes*; *wide* is a square of ±100 m that takes the pockets in.

### 2.1 Delay starts at the in-leg Link

A turn is timed from the start of its in-leg Link (D260, 1a). Where an approach widens into a pocket, that Link is the pocket: 44 m on M2.6. A
vehicle queued upstream of it is not yet timed.

| M2.6 leg, s (letter) | Suggested | Wide | From the approach's start | Maximum queue, m |
|---|---|---|---|---|
| West | 32.8 (C) | 41.7 (D) | 41.4 (D) | 86.7 |
| East | 38.3 (D) | 46.7 (D) | 46.5 (D) | 81.5 |
| South | 38.5 (D) | 42.9 (D) | 42.6 (D) | 52.6 |
| North | 41.8 (D) | 46.0 (D) | 45.7 (D) | 47.5 |
| Junction | 36.9 (D) | 44.2 (D) | 43.9 (D) | |

- The same run gives **two letters for one approach**, and the suggested polygon gives the lower delay: 7 s less over the junction.
- On `four-leg-signalised` the suggested polygon gives 39.1 s and the approach's start 45.3 s.
- The third column is travel-time sections from the first Link of the approach. It includes the start from rest at the source (D264, about 3 s on the T-junction).

### 2.2 Queue is counted at the polygon's edge

| M2.6 leg, mean queue, m | At the stop line (Queue counters) | Suggested | Wide |
|---|---|---|---|
| West | 18.6 | 14.4 | 0.2 |
| East | 18.8 | 14.0 | 0.1 |
| South | 11.4 | 5.7 | 0.0 |
| North | 10.0 | 4.6 | 0.0 |

So no polygon gives both figures: a wide one corrects the delay and loses the queue.

### 2.3 Percentile queues

Mean over ten seeds, m, at the edge of a ±30 m (M2.6) and a ±40 m (`signalised-node-analysis`) square.

| Leg | 95 % of ticks | 95 % of each cycle's maximum | Mean of the seeds' maxima (reported) |
|---|---|---|---|
| M2.6 West | 47.7 | 71.1 | 79.0 |
| M2.6 North | 17.2 | 33.4 | 35.1 |
| Node example, West | 7.5 | 28.2 | 28.2 |

The two percentiles differ by 1.5 to 4 times, so the name "95th percentile queue" alone says nothing. The one per cycle needs a cycle, which an
unsignalised leg does not have; a fixed interval in its place would need a cited value (D178).

## 3. The owner's choices

**Chosen: (a) throughout** (owner, 2027-01-02: "ตามแนะนำทั้งหมด เริ่มเขียนโค้ดเลย").

1. **Where a turn's delay starts.** (a) At the start of the approach: from the in-leg Link, upstream while exactly one Link feeds it, ending at a source, at
   another Node or at a merge. (b) At the in-leg Link, as now, with an advisory when a queue reaches past it. (c) At a distance the author types on each Node
   (a schema step). Option (a) changes the delay and letters of every Node whose in-leg has such a predecessor; no vehicle moves differently, and
   movements and sections keep their numbers.
2. **Where a leg's queue is counted.** (a) At the leg's stop lines: its signal heads or waiting lines, else the polygon's edge. (b) At the edge, as now.
3. **A percentile queue.** (a) Not now: the gate asks for none, and mean and maximum with their intervals stay. (b) Per cycle, signalised legs only.
   (c) Per tick.
4. **The report table.** (a) *Copy report table* on Results → Nodes: one table per Node with approach, turn (left, through, right), vehicles, delay ± 95 %,
   LOS, mean and maximum queue, and the seeds, period and not-validated line; on the clipboard as a formatted table with the plain text beside it. The CLI
   writes the same table as an HTML file. A turn without a compass name keeps its Link names. (b) Plain text, as now.
5. **Results on the canvas.** (a) After M5.7, if the rehearsal asks for it. (b) Now: delay and letter at each leg.

## 4. Slices

| Slice | What | Done when |
|---|---|---|
| R1 | Delay from the approach's start, queue at the stop lines (choices 1 and 2) | NR1–NR5 |
| R2 | The report table in the CLI and the editor (choice 4) | NR6–NR8 |
| R3 | `m2.6-study-template` carries its Node, an evaluation period and a cool-down | NR9 |

## 5. Acceptance rows

| Row | Case | Asserts |
|---|---|---|
| NR1 | M2.6, suggested and wide polygons | First that the two differ today; then that each leg's delay differs by less than 1 s and has one letter |
| NR2 | The walk upstream | Ends at a source, at another Node's polygon and at a Link fed by two; a lane drop or an ordinary split does not end it |
| NR3 | Queue | A leg with heads equals the head-derived counter of the same approach; with waiting lines, the line's; with neither, the edge |
| NR4 | No Node | Every output byte-identical; movements, sections and events identical with one |
| NR5 | An in-leg that starts at a source | Numbers as before the change |
| NR6 | The table | Every figure equals the batch's row; the not-validated line is in it |
| NR7 | The clipboard | Carries a formatted table and plain text with the same cells; names are escaped |
| NR8 | CLI and editor | The same bytes for the same project and seeds |
| NR9 | M2.6 as shipped, seeds 42–51 | A letter on all 12 turns; movements at the same period unchanged |

Tests: NR1–NR5 in `tests/node_measurement_tests.cpp`, NR6, NR7 and NR9 in `tests/node_report_tests.cpp`, NR7 and NR8 on the clipboard in
`tests/node_results_ui_tests.cpp`, the command in `tests/report_cli.cmake`.

## 6. As built

**Measurement (R1, `src/model/network/node_measurement.*`).**
- The walk upstream stops where a Connector joins part-way along a Link, where two Links feed it, at a Link or Connector inside another Node, and on a loop.
  A Link that is another Node's out-leg starts the approach at that Node's boundary.
- A leg's queue is counted at every signal head its turns pass, or at their waiting lines where a path has no head. A turn that leaves before any stop line
  (the free left turn of M2.6) adds none: counting at the edge for it would bring the polygon back into the figure. A leg with no stop line uses the edge.
- No vehicle moves differently. Movements, sections, approaches and seeds keep every byte; only Node rows change.

**Table (R2, `src/project/node_report.*`).**
- `multra-cli --project F --seeds LIST --report FILE.html`; *Copy report table* on Results → Nodes and in the Simulation menu. Both need a finished batch:
  a single run has no interval. Both use one function, so the bytes are the same. An existing file, or a project with no Node turn, is refused before any run.
- Rows follow the compass (Northbound, Southbound, Eastbound, Westbound), then left, through, right, then the approach, then the junction. The queue is an
  approach's figure, so a turn's cells are empty. If two approaches claim one direction or a turn is a U-turn, the whole Node keeps Link names.
- The lines above the tables give the not-validated statement, generated objects and edited-area flows as every export marks them, seeds, period, cool-down,
  the LOS pack, and the overloaded-seed and unfinished-trip warnings when they apply. The table is in English in both languages, as the CSV is.

**M2.6 as shipped (R3), seeds 42–51, Linux**, the suggested polygon, warm-up 900 s and cool-down 900 s:

| Approach | Delay, s | LOS | Mean queue, m |
|---|---|---|---|
| Northbound | 42.6 ± 1.5 | D | 11.4 ± 0.9 |
| Southbound | 45.7 ± 1.8 | D | 10.0 ± 0.7 |
| Eastbound | 41.4 ± 1.0 | D | 18.6 ± 1.0 |
| Westbound | 46.4 ± 0.8 | D | 18.8 ± 0.9 |
| Junction | 43.8 ± 0.8 | D | |

The volumes are placeholders. The queues equal the stop-line counters of §2.2.
