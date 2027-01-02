# US 31 × Kedron Road / Kedron Parkway, Spring Hill, Tennessee

**The M5.7 rehearsal (D903, D904).** One real four-leg signalised junction with its counts, its timing sheet and an aerial image, all public, drawn and run.
The owner asked not to draw it ("ไม่ต้องวาดเองได้หรือไม่", 2027-01-02), so a program drew it through the editor's own commands. It shows that the project can hold
and report a real junction. It does **not** show that an engineer can draw one in the editor without help. Traffic drives on the **right**.
Not a shipped example, and no result from it is validated (rule 4).

| File | What it holds |
|---|---|
| `counts.csv` | The manual turning count of Thursday 2008-04-24: 24 intervals of 15 min (07:00–09:00, 11:00–13:00, 16:00–18:00), 12 movements, all vehicles together |
| `aerial.png` | 400 m × 400 m, north up, 1000 × 1000 px, so **0.4 m per pixel**; 1.5 MB. The junction is at the centre. Flown 2021-12-12, 0.6 m source resolution |
| `spring-hill-kedron.traffic.json` | The project, with the image in it: 2.1 MB, against the 32 MiB cap. Regenerate it, never edit it by hand; `kedronstudy` fails when it differs |

```bash
./build/desktop/bin/multra-kedron-study studies/spring-hill-kedron studies/spring-hill-kedron/spring-hill-kedron.traffic.json
```

## Result: PM peak hour, seeds 42–51 (Linux)

`multra-cli --project studies/spring-hill-kedron/spring-hill-kedron.traffic.json --seeds 42-51 --report table.html`. Simulated delay, not HCM control delay,
mean ± 95 % interval; HCM letters on it.

| Approach | Left, s | Through, s | Right, s | All, s | LOS | Mean queue, m | Maximum queue, m |
|---|---|---|---|---|---|---|---|
| Northbound | 21.5 ± 2.1 (C) | 22.2 ± 1.2 (C) | 15.7 ± 1.1 (B) | 21.2 ± 1.0 | C | 10.8 ± 0.8 | 110.8 ± 8.3 |
| Southbound | 31.0 ± 3.3 (C) | 19.5 ± 1.1 (B) | 16.1 ± 1.1 (B) | 21.0 ± 1.3 | C | 13.4 ± 1.2 | 111.5 ± 12.3 |
| Eastbound | 39.2 ± 2.6 (D) | 45.0 ± 3.3 (D) | 58.6 ± 3.8 (E) | 45.3 ± 2.4 | D | 6.9 ± 0.5 | 36.0 ± 5.8 |
| Westbound | 46.4 ± 6.0 (D) | 50.2 ± 5.2 (D) | 50.8 ± 4.2 (D) | 49.4 ± 4.8 | D | 15.7 ± 2.1 | 90.7 ± 19.0 |
| Junction | | | | 27.1 ± 1.5 | C | | |

No vehicle was left waiting or unfinished; 0.4 safety clamps a run.

## Assumed, not measured

- **No right turn on red.** MULTRA has none (ROADMAP, open); Tennessee drivers may turn. The right turns' delays are too high, the eastbound one (E) above all:
  its lane has no detector, so it also waits for another vehicle to call the phase.
- **5 % heavy vehicles** (`urban-mixed`); the count has no classes. Speeds are the catalogue's, not the posted ones, which were not found.
- **Detector zones:** the schematic is not to scale. Read by its lane width: 14 m at the stop line, and a loop 25 m before it on US 31's through lanes.
- **Lanes, stop lines and pocket lengths** were read off the image by eye, to about a metre; lanes are 3.6 m. Driveways and side streets are not drawn.
- **Gap acceptance** of the permitted left turns is 3 s and 7 m, not a local value.
- The neighbouring signals are not drawn: arrivals are random, not in platoons.

## Sources

- **Counts, timing, lanes:** *Traffic Signal System Coordination Study*, published by the city:
  [PDF](https://springhilltn.org/DocumentCenter/View/635/SPRING-HILL-SIGNAL-TIMING-REPORT?bidId=). Counts on page A-5 (PDF p. 24), peak-hour factors A-15
  (p. 34), timing B-4 (p. 55), lanes and phases C-4 (p. 62). `counts.csv` was read from the PDF's text; its 12 column sums equal the sheet's TOTAL row.
- **Image:** USDA NAIP, quarter quad `m_3508617_ne_16_060_20211212`, public domain, exported from the
  [USGS NAIP Plus service](https://imagery.nationalmap.gov/arcgis/rest/services/USGSNAIPPlus/ImageServer) for 505690–506090 E, 3955705–3956105 N (NAD83 / UTM 16N).

## What was entered

- **PM peak hour, 16:30–17:30** (1,998 vehicles): the four intervals of that hour in `counts.csv`, after a warm-up of 16:15–16:30 with its own
  count, and a 900 s cool-down.

  | veh/h | Left | Through | Right |
  |---|---|---|---|
  | Southbound, US 31 (from the north-east in the image) | 126 | 679 | 49 |
  | Northbound, US 31 (from the south-west) | 47 | 552 | 101 |
  | Westbound, Kedron Road (from the south-east) | 86 | 98 | 110 |
  | Eastbound, Kedron Parkway (from the north-west) | 59 | 61 | 30 |

- **Lanes:** left, through and right on US 31 both ways and on Kedron Parkway; left and a shared through-right on Kedron Road.
- **Signal:** actuated, eight phases, with protected-permitted left turns. The values are in [the timing sheet](../../docs/evidence/l2-timing-sheet.md#source).
  *Max 2* applies in this hour (16:00–18:00): 80 s on phases 2 and 6, 20 s on 4 and 8, 15 s on the turns.
- **Compass:** US 31 runs south-west to north-east, close to 45°. Each approach's direction is set on the Node, so the report table has compass names.

## What the data does not say

- **The image is 13 years younger than the counts.** Lanes and stop lines may have changed: where they differ, the 2008 schematic goes with the counts.
- No vehicle classes: the heavy-vehicle share is an assumption (above). No pedestrians, no speeds, no measured delay.
- No queue or delay was measured, so this can rehearse the workflow (M5.7) but cannot validate or calibrate anything (M6).
- It is not a Thai junction: no motorcycles and right-hand traffic.
