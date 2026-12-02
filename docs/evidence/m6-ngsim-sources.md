# M6: independent data found, NGSIM and a published Peachtree figure (D741), 2026-12-02

Written after the owner's "หา ข้อมูลอิสระ: ได้หรือไม่" and "ตามแนะนำ" (start on NGSIM). No engine run, and no figure
computed from the trajectories. Development evidence; decides nothing.

## What is reachable from the session

| Source | Access | What it holds | Fit |
|---|---|---|---|
| **NGSIM** (FHWA, `data.transportation.gov` dataset `8ect-6jqj`, DOI 10.21949/1504477) | Open, CC BY-SA 3.0; downloaded here | Trajectories every 0.1 s on Lankershim Blvd (Los Angeles, 2005), Peachtree St (Atlanta, 2006), US-101 and I-80, with lane, intersection, direction and movement per row | S1-e (saturation headway at stop lines), possibly S2; US-101 and I-80 for weaving (M3.4) |
| **inD** (ika / levelXdata) | Free for non-commercial research after a reviewed application by a named person; no redistribution; host unreachable from the session | Drone trajectories at four German intersections, unsignalised among them | U-e, the calibration path (R7). The owner must apply; a commercial MULTRA needs a purchased licence |
| **Thai data** | Nothing open found | Minh & Sano (2003, *JEASTS* 5): Bangkok saturation flow 2,253 PCU/h and a motorcycle PCE of 0.18, in PCU with mixed traffic; PDF host unreachable | Not comparable with S1 as it stands; no Thai critical-gap study for cars was found |

## NGSIM Peachtree as downloaded

- **Files:** `Peachtree-Street-Atlanta-GA.zip` (50.7 MB). It holds:
  - the trajectories, `NGSIM_Peachtree_Vehicle_Trajectories.csv`, SHA-256 `1ec10349…`, 873,887 rows, 1,545 vehicles;
  - signal-change logs per intersection, approach and period (green, yellow and red onsets of each cycle);
  - timing sheets, CAD and GIS files;
  - two data-analysis reports (Cambridge Systematics).
- **Intersections:** 1, 2, 3 and 5 are signals 51, 52, 53 and 73. **Intersection 4 is Stop-controlled**, a possible
  later field site for kind U.
- **Not usable as it stands for a figure of the session's own:**
  - **One period only.** The trajectory file spans one period: frames 2–10,329, 1,044 s of `Global_Time`. The
    consolidated dataset holds the same 873,887 rows. The reports describe two periods (12:45–13:00 and 16:00–16:15).
  - **No matching time base.** The signal logs run to frame ≈18,000, the trajectories to 10,329, and
    `Global_Time` is not a valid epoch. Aligning signal onsets with trajectories would need an offset found
    from vehicle motion, which is the quantity S1 measures.
  - **Lankershim's signal package is missing.** Its timing sheets and cycle-by-cycle split reports (RSM) are named
    in its metadata but not among the dataset's attachments.
  - **Trajectory errors.** Coifman & Li (2017) found raw NGSIM trajectories that drift ahead of the real vehicles
    as a stop wave passes, and re-extracted them from the video.

## A published figure from the same data

[AbdelRahim11] Abdel-Rahim, A., Kyte, M., Dixon, M. (2011). *Improved simulation of driver behavior: modeling
protected and permitted left-turn operations at signalized intersections.* Final report KLK716 / N11-06, National
Institute for Advanced Transportation Technology, University of Idaho (rosap.ntl.bts.gov, dot/23613). It uses
NGSIM Peachtree and Lankershim. Read here (text layer, pp. 12–14):

- **Method (p. 12):**
  - Headways are measured at the stop bar by rear bumper.
  - Rank 1 is measured from the start of green.
  - A queued vehicle stood for a significant time at or near the bar, cross-checked on the video.
  - The saturation headway is the mean headway from **the 4th queue position to the last**.
  - The start-up lost time is the excess of the first three headways over it.
- **Table 5 (p. 14):** through-only lanes, sample 86: saturation headway **2.03 s** (SD 0.66), **1,773 veh/h**.
  Exclusive left 2.56 s (1,406), shared through–left 2.28 s (1,579).
- **Table 4 (p. 13):** start-up lost time, through-only lanes 1.79 s (SD 0.68, sample 69).
- **Not stated in the text read:**
  - what a "sample" is (a cycle or a headway);
  - whether heavy vehicles were excluded;
  - which periods and approaches enter the through-only figure.

  The fleet is the field's (mixed), and the lanes are Peachtree's, not HCM base conditions.

## Against the engine (arithmetic, not a verdict)

The engine's S1-a figure (D739, ranks 5–12, cars only) is 1,894.7 veh/h, 6.9 % above 1,773. The definitions differ
in the first rank (4 against 5), the last rank (the last queued against 12), the fleet, and the crossing point (rear
against the engine's front). No band applies until a contract fixes the comparison. Both figures were seen before any
such contract.

## Question for the owner (OWNER_SITTING item 56)

Take [AbdelRahim11] Table 5 as an M6 S1 reference? The options:
- **(a) Shown**, like S1-f: a known deviation of the uncalibrated engine. S1's part of the gate stays S1-a alone (D720).
- **(b) Gate:** S1 then needs it too.
- **(c) Not taken.**

If (a) or (b), a contract fixes the engine-side reduction first (ranks 4–12, rear crossing, cars only), and only then
is it run. The session's own figure from the raw Peachtree trajectories is dropped for the reasons above.

*Session's recommendation:* (a). It is a published, independent field figure from the same data NGSIM offers, and
it shows the engine on a real US arterial. It is US data with a mixed fleet, so it does not show that S1-a's 1,900 is
the wrong base for Thai studies (D720's trigger). The owner's inD application stays the route for kind U.

## Sources

- NGSIM: U.S. DOT FHWA (2016). *Next Generation Simulation (NGSIM) Vehicle Trajectories and Supporting Data.*
  ITS DataHub, data.transportation.gov, doi 10.21949/1504477.
- [AbdelRahim11] as above.
- Coifman, B., Li, L. (2017). A critical evaluation of the Next Generation Simulation (NGSIM) vehicle trajectory
  dataset. *Transportation Research Part B* 105 (not read; known from a search result).
- [inD] as in [m6-benchmark-options](m6-benchmark-options.md).
- Minh, C. C., Sano, K. (2003). Analysis of motorcycle effects to saturation flow rate at signalized intersection in
  developing countries. *Journal of the Eastern Asia Society for Transportation Studies* 5 (not read; pages not
  confirmed).
