# US 31 × Kedron Road / Kedron Parkway, Spring Hill, Tennessee

**Source data for the M5.7 rehearsal (D903): no project file yet.** One real four-leg signalised junction with its counts, its timing sheet and an aerial
image, all public. The rehearsal is to draw it from these, so nobody has drawn it here. Traffic drives on the **right**.

| File | What it holds |
|---|---|
| `counts.csv` | The manual turning count of Thursday 2008-04-24: 24 intervals of 15 min (07:00–09:00, 11:00–13:00, 16:00–18:00), 12 movements, all vehicles together |
| `aerial.png` | 400 m × 400 m, north up, 1000 × 1000 px, so **0.4 m per pixel**; 1.5 MB. The junction is at the centre. Flown 2021-12-12, 0.6 m source resolution |

## Sources

- **Counts, timing, lanes:** *Traffic Signal System Coordination Study*, published by the city:
  [PDF](https://springhilltn.org/DocumentCenter/View/635/SPRING-HILL-SIGNAL-TIMING-REPORT?bidId=). Counts on page A-5 (PDF p. 24), peak-hour factors A-15
  (p. 34), timing B-4 (p. 55), lanes and phases C-4 (p. 62). `counts.csv` was read from the PDF's text; its 12 column sums equal the sheet's TOTAL row.
- **Image:** USDA NAIP, quarter quad `m_3508617_ne_16_060_20211212`, public domain, exported from the
  [USGS NAIP Plus service](https://imagery.nationalmap.gov/arcgis/rest/services/USGSNAIPPlus/ImageServer) for 505690–506090 E, 3955705–3956105 N (NAD83 / UTM 16N).

## What to enter

- **PM peak hour, 16:30–17:30** (1,998 vehicles): the four intervals of that hour in `counts.csv`.

  | veh/h | Left | Through | Right |
  |---|---|---|---|
  | Southbound, US 31 (from the north-east in the image) | 126 | 679 | 49 |
  | Northbound, US 31 (from the south-west) | 47 | 552 | 101 |
  | Westbound, Kedron Road (from the south-east) | 86 | 98 | 110 |
  | Eastbound, Kedron Parkway (from the north-west) | 59 | 61 | 30 |

- **Lanes:** left, through and right on US 31 both ways and on Kedron Parkway; left and a shared through-right on Kedron Road.
- **Signal:** actuated, eight phases, with protected-permitted left turns. The values are in [the timing sheet](../../docs/evidence/l2-timing-sheet.md#source).
  *Max 2* applies in this hour (16:00–18:00): 80 s on phases 2 and 6, 20 s on 4 and 8, 15 s on the turns.
- **Compass:** US 31 runs south-west to north-east, close to 45°. Set each approach's direction on the Node, so the report table has compass names.

## What the data does not say

- **The image is 13 years younger than the counts.** Lanes and stop lines may have changed: where they differ, the 2008 schematic goes with the counts.
- No vehicle classes: the heavy-vehicle share is the author's assumption and must be stated in the report. No pedestrians, no speeds, no measured delay.
- No queue or delay was measured, so this can rehearse the workflow (M5.7) but cannot validate or calibrate anything (M6).
- It is not a Thai junction: no motorcycles and right-hand traffic.
