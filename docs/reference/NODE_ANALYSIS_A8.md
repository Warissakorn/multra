# Node analysis A8: actuated control

**Contract, proposed 2026-12-24 (D871). No code yet; it waits for the choices of §9.** Part of
[NODE_ANALYSIS](NODE_ANALYSIS.md) (M13, slice A8). Analytical (HCM 7), not simulated, not validated.

## 1. What it is for

HCM Node analysis refuses every turn under an actuated controller (`NODE_ANALYSIS_ACTUATED`,
[SIGNAL_ACTUATION §10.5](SIGNAL_ACTUATION.md)), because its green has no fixed length. HCM 7 gives a method for the
**average** length of each phase. With it, a junction with detectors gets capacity, delay, LOS and queue from the
formulas, beside what the Micro run gives.

In this contract: the isolated, fully actuated junction with one ring or two. Not in it:
- coordination and force-off; pedestrian calls; right-turn overlaps; volume-density functions;
- Meso, the NEMA check and UTDF export, which keep refusing. Meso could later use §3's average plan.

## 2. Sources

*Highway Capacity Manual, 7th ed.*, PDF pages of the owner's copy ([BOOKS](BOOKS.md) §2). Eqs. 31-4 to 31-7, 31-9, 31-28 to
31-30, 31-32 and 31-34 were read from the formula images; the slice that codes any other equation reads its image first.

| Part | Where |
|---|---|
| Average phase duration | Ch. 31 §2, Steps A–R, PDF pp. 2913–2946 |
| Probability of max-out | Eqs. 31-43 to 31-45, PDF pp. 2947–2948 |
| Incremental delay factor k | Ch. 19 Step 8C, Eqs. 19-22 to 19-25, PDF pp. 1476–1477 |
| Worked example | Ch. 31 Example Problem 1, PDF pp. 3132–3145 |

## 3. The method

Start with each green at its maximum, then repeat until no green moves by 0.1 s or more (Step R):

1. **Queue service** `g_s` of each lane group from its queue polygon (Eq. 31-9; A3's polygon when permitted). The longest in the
   phase counts.
2. **Calls that extend the green:** the flow parameter λ, bunching φ and bunched headway Δ of the phase (Eqs. 31-3 to 31-8). Two
   phases that end at one barrier with simultaneous gap-out are taken together.
3. **Maximum allowable headway** MAH: the passage time plus the time a vehicle takes over the zone (Eqs. 31-10 to 31-19),
   weighted over the phase's lane groups (Eqs. 31-20 to 31-26).
4. **Green extension** `g_e = p²(1 − pⁿ)/(q*(1 − p))` (Eqs. 31-28 to 31-30).
5. **Probability of a call** `p_v = 1 − e^(−q_v* C)`; 1 on any recall (Eq. 31-32, Step L).
6. **Green** `G_u = max(l_1 + g_s + g_e, G_min) p_v ≤ G_max`, with no pedestrians; `G_max` on maximum recall (Step M).
7. **Rings.** The first phase of a pair keeps its own length; the second takes what is left to the barrier (Eqs. 31-38 and
   31-39). At a barrier both use the longer change period (Step A). The cycle is the sum of ring 1 (Eq. 31-42).

The result is an **average plan**: one cycle, with each phase's average start, green, amber and all-red. The present analysis reads
that plan as it reads a fixed one, so lane groups, permitted turns, saturation, delay, LOS and queue stay one path.

**One thing differs after it:** k. For an actuated phase it is 0.04 to 0.50, from the passage time and the capacity at the maximum
green (Eqs. 19-22 to 19-25); 0.50 on maximum recall. Fixed-time results do not change by a byte.

**MULTRA's own, not the book's:**
- One ring: every phase keeps its own length and the cycle is their sum. The book gives this for split phasing only (Step O, rule 3).
- k is never below its smallest value `k_min` (Eq. 19-23). Eq. 19-22 alone goes below it under half of the available capacity.
- At most 100 repeats, then `NODE_ANALYSIS_NO_CONVERGENCE`. The book gives no limit.

**Known difference from the engine.** A MULTRA phase rests in green while nobody else calls (SIGNAL_ACTUATION §4). The method
spreads calls evenly instead, so at low demand its cycle is shorter than a run's. Said in the result, not corrected.

## 4. Inputs

Nothing new is stored: **no schema step**.

| Input | From |
|---|---|
| Minimum, maximum, passage, amber, all-red, recall, dual entry, simultaneous gap-out | The controller's phases |
| Rings, order, barriers | The controller ([SIGNAL_RINGS](SIGNAL_RINGS.md)) |
| Zone length | The phase's detectors, per lane |
| Volumes, %HV, grade, parking, buses, peak hour factor | The Node's analysis form, as now |
| Approach speed | The in-leg Link's posted speed: `S_a = 0.90 (25.6 + 0.47 S_pl)`, mi/h (Eq. 31-12) |

## 5. What is refused, and what is only told

| Code | When | Result |
|---|---|---|
| `NODE_ANALYSIS_ACTUATED_SPEED` | An in-leg of an actuated phase has no posted speed | The Node is not analysed |
| `NODE_ANALYSIS_ACTUATED_DETECTOR` | A phase not on maximum recall serves a lane with no zone, or with more than one, that calls it | The Node is not analysed: the method has one zone per lane |
| `NODE_ANALYSIS_ACTUATED_SHARED` | The controller also shows at another Node, or a Node's turns answer to two controllers | The Node is not analysed |
| `NODE_ANALYSIS_ACTUATED_SECOND` | The controller has second-maximum times | Told: analysed with the first maximum |
| `NODE_ANALYSIS_ACTUATED_DELAY` | A detector has a delay | Told: the method has none, and it is left out |

The whole Node is refused because the phases share one cycle: a missing one would make every other wrong.

## 6. What is shown

Per phase, in Results → Node analysis, the JSON and the CSV: average green and duration, MAH, `g_s`, `g_e`, probability of a call and of
max-out; for the Node, the average cycle. The label *average, HCM 7* stands beside them. The existing columns stay as they are.

## 7. Slices

| Slice | Content | Rows |
|---|---|---|
| A8.1 | The formulas alone, pure, in `src/analysis/actuated.*` | NA31–NA34 |
| A8.2 | The Node: protected turns, one and two rings, codes of §5, k, JSON and CSV | NA35–NA38 |
| A8.3 | Permitted and protected-permitted turns, a head's second phase ([PERMITTED_TURNS](PERMITTED_TURNS.md)) included, in the layouts A3 has | NA39 |
| A8.4 | The panel in both languages; the eight-phase example analysed beside its Micro run | NA40, NA41 |

## 8. Acceptance rows

| Row | Case | Asserts |
|---|---|---|
| NA31 | λ, φ, Δ, MAH, p, g_e, p_x for one and two lane groups | Values worked by hand |
| NA32 | Example Problem 1, phases 3, 7 and 4 from the exhibit's flows, saturation flows and `g_s` (Exhibits 31-76, 31-77, 31-79) | Durations 10.2, 13.8 and 57.6 s, cycle 101.8 s, within 0.1 s; `g_e`, `p_c` and `p_x` to the tolerance of §8.1 |
| NA33 | k: at and below half of the available capacity, at capacity, on maximum recall | 0.04 for a 2 s passage; 0.50; 0.50 |
| NA34 | Recalls, dual entry, longer change period at a barrier, no demand, over capacity | §3; a phase over capacity is at its maximum |
| NA35 | A fixed-time Node | Every byte as before |
| NA36 | Four phases in one ring; eight in two | The plan by hand; both rings meet at each barrier |
| NA37 | Each code of §5 | Its code at its place |
| NA38 | Every phase on maximum recall | Equal to a fixed plan with those greens |
| NA39 | Permitted and protected-permitted far turns | Settles; the windows are those of the average plan |
| NA40 | The panel, JSON and CSV | §6, both languages |
| NA41 | The eight-phase example, method and run | Both reported side by side; evidence, no pass mark |

### 8.1 Already tried

A throwaway script (not in the repository) gave Example Problem 1's phases from the exhibits' flows, saturation flows and `g_s`:

| | Phase 3 | Phase 7 | Phase 4 |
|---|---|---|---|
| `g_e`, script / book, s | 0.20 / 0.2 | 0.29 / 0.3 | 7.64 / 7.8 |
| Duration before the barrier, script / book, s | 10.15 / 10.2 | 13.85 / 13.8 | (set by the barrier) |
| Probability of max-out, script / book | 0.00 / 0.0 | 0.00 / 0.0 | 0.17 / 0.18 |

- `g_s` of phase 4 is 21.1 s by Eq. 31-9, 21.2 in the book. The script took one MAH for phases 4 and 8; the book weights the kerb turns, which
  is the likely cause of 7.64 against 7.8.
- Exhibit 31-79's "maximum queue clearance time" fits as `g_s` **without** the 2 s start-up time: only so do phases 3 and 7 come out.
- **The whole example cannot be reproduced:** it has pedestrians crossing on every leg, and MULTRA's analysis has none (D375, 4a). NA32
  therefore takes the book's saturation flows as given.

## 9. Owner choices

1. **Where the timing comes from.** (a, recommended) The Micro controller and its detectors, as in §4: one set of numbers for both
   methods. (b) A separate entry in the Node's form.
2. **No posted speed on an approach.** (a, recommended) Refuse and say which Link. (b) Assume a speed, which would need a source.
3. **A second maximum.** (a, recommended) Use the first, and say so. (b) Choose first or second in the Node's form: a stored field, so a
   schema step.
