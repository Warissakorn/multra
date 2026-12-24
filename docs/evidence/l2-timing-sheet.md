# A real timing sheet for the M4 gate (L2)

2026-12-23, D867. The owner asked whether a sheet could be found for L2: "ค้นหาข้อมูลมาใช้กับ L2 ได้หรอไม่".

## Source

*Traffic Signal System Coordination Study*, Spring Hill, Tennessee (field inventory of May 2008, analyses of October 2008),
published by the city: [PDF](https://springhilltn.org/DocumentCenter/View/635/SPRING-HILL-SIGNAL-TIMING-REPORT?bidId=).
The sheet is **US 31 and Kedron Road / Kedron Parkway (#3)**, inventoried on 2008-05-13: page B-4 (PDF p. 55); its layout is
page C-4 (PDF p. 62). Read as a picture as well as text. The PDF is not in the repository.

| Phase | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| Movement there (drives on the right) | SB left | NB | EB left | WB | NB left | SB | WB left | EB |
| Leg in *Four-leg signalised junction* (drives on the left) | West right | East | South right | North | East right | West | North right | South |
| Minimum green, s | 5 | 10 | 5 | 8 | 5 | 10 | 5 | 8 |
| Passage, s | 3 | 6 | 3 | 3 | 3 | 6 | 3 | 3 |
| Max 1, s | 15 | 40 | 15 | 40 | 15 | 40 | 15 | 25 |
| Yellow, s | 4 | 4 | 4 | 4 | 4 | 4 | 4 | 4 |
| Red clearance, s | 1 | 2 | 1 | 2 | 1 | 2 | 1 | 2 |
| Vehicle recall | off | min | off | off | off | min | off | off |
| Non-locking memory | on | off | on | on | on | off | on | on |
| Dual entry | – | on | – | on | – | on | – | on |

*Non-locking on* is *Lock calls* off. Simultaneous gap-out is not on the sheet and stays on, as the editor proposes.

## What the sheet has and package #195 does not

- **Max 2** (80 s on 2 and 6, 20 s on 4 and 8, 15 s on the turns; 6–8 AM and 4–6 PM): Max 1 is used for L2. Added after
  this sheet ([SIGNAL_ACTUATION §14](../reference/SIGNAL_ACTUATION.md), D870); packages #195 and #196 do not have it.
- **Detector delay:** 5 s on phases 1 and 5, 10 s on 7. Added after this sheet ([SIGNAL_ACTUATION §13](../reference/SIGNAL_ACTUATION.md), D868);
  package #195 does not have it.
- **Protected-permitted turns:** the turns there may also go on the through green. Added after this sheet
  ([PERMITTED_TURNS](../reference/PERMITTED_TURNS.md), D869); package #195 does not have it.
- The 6 s passage of 2 and 6 belongs to loops set back from the line. With zones at the line those greens end later.

The other three eight-phase sheets of the study (#7, #8, #9) have the delays and the protected-permitted turns too; #8 also has a
pedestrian interval.

## Checked on Linux (no verdict on the gate)

- `ring-ui` enters these values in the controller dialog, starting from the fixed four-leg project: saved as entered, no
  issue, no crossing pair, four signal heads left to change.
- `four-leg-eight-phase` with these values, seeds 42–44, 504 vehicles a run on average: no safety clamp, none left pending.
  The junction's geometry and demand are the example's, so its delays say nothing about Spring Hill.
