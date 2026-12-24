# Node analysis A8: actuated control

**Contract of 2026-12-24 (D871), choices answered the same day (§9). Implemented: the formulas (A8.1, D872), the Node run for
protected turns (A8.2, D873) and for those that wait for a gap (A8.3, D874), the panel and a comparison (A8.4, D875).** Part of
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

*Highway Capacity Manual, 7th ed.*, PDF pages of the owner's copy ([BOOKS](BOOKS.md) §2). Every equation coded in A8.1 was
read from its formula image. Eq. 31-20's image is cut at the right; its last term is taken as in Eqs. 31-22 and 31-25.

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
- A phase that nothing ever calls takes no time. Eq. 31-37 alone would still give it its amber and all-red.
- A stream so dense that Eq. 31-4 has no value (1.5 s a vehicle in one lane) has no gap: its phase runs to its maximum.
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
| `NODE_ANALYSIS_ACTUATED_SHARED` | A head of the controller stands outside the Node, or the Node's turns answer to two controllers or to a fixed plan too | The Node is not analysed |
| `NODE_ANALYSIS_ACTUATED` | A head has a second phase, and is not that of a far turn from lanes of its own that yields in that phase to one opposing phase | The Node is not analysed (§5.1) |
| `NODE_ANALYSIS_NO_VOLUME`, and any fault of a turn in a fixed plan | A turn of the controller cannot be analysed by itself | The Node is not analysed |
| `NODE_ANALYSIS_ACTUATED_SECOND` | The controller has second-maximum times | Told: analysed with the first maximum |
| `NODE_ANALYSIS_ACTUATED_DELAY` | A detector has a delay | Told: the method has none, and it is left out |
| `NODE_ANALYSIS_ACTUATED_UNCALLED` | No demand, and no recall, for a whole phase | Told: that movement has no result; the rest are analysed |

The whole Node is refused because the phases share one cycle: a missing one would make every other wrong.

Which turns yield is read from the conflict areas authored in the Node, as for a fixed plan. A zone on a Connector path
counts for the lane that the path leaves.

### 5.1 Turns that wait for a gap (A8.3)

- **In a through phase only.** The turn is one of that phase's lane groups. Its `g_s` runs from the start of the phase to the last time
  its queue is gone, so the wait for the opposing queue is in it (PDF p. 3009). MAH has `3600/s_l − 2.5` for it (Eqs. 31-16, 31-18).
- **Also in its own phase** (a head with a second phase, exclusive lanes). Its own phase is timed by what is still queued when that
  phase starts; the second phase is timed without it (PDF p. 2931, rule c). The permitted window is where the second phase and the opposing
  one are both green. The start-up lost time and extension there are Exhibit 31-12's notes b and c.
- **In lanes shared with the through movement, two phases are refused.** The book sets such a turn's own phase to its minimum
  green (PDF p. 2942); MULTRA's detectors do not.
- **k:** the available capacity adds the rest of the maximum green at the rate that ends the phase (Eqs. 31-120, 31-123, 31-125).
- A window of 0.1 s or less counts as none: Step R does not settle closer. 900 random demands, leading, lagging and shared, settled within 8 repeats,
  but for one whose lane flows did not converge (A3's procedure); that one is refused.
- The queue of a permitted lane group is still not given (NODE_ANALYSIS_A3 §5).

## 6. What is shown

Per phase, in Results → Node analysis, the JSON and the CSV: average green and duration, MAH, `g_s`, `g_e`, probability of a call and of
max-out; for the Node, the average cycle. The label *average, HCM 7* stands beside them. In the JSON they are each Node's
`average`, and k is a lane group's `incrementalFactor`; the CSV has them in a table of their own after the lane groups. The panel has them on
a page of its own, *Average phases, HCM 7*, only when an actuated Node was analysed, with one line that says how a run differs. The existing columns stay as they are.

## 7. Slices

| Slice | Content | Rows |
|---|---|---|
| A8.1 | The formulas alone, pure, in `src/analysis/actuated.*`: **implemented** (D872) | NA31–NA34 |
| A8.2 | The Node: protected turns, one and two rings, codes of §5, k, JSON and CSV: **implemented** (D873) | NA35–NA38 |
| A8.3 | Permitted and protected-permitted turns, a head's second phase ([PERMITTED_TURNS](PERMITTED_TURNS.md)) included, in the layouts A3 has: **implemented** (D874) | NA39 |
| A8.4 | The panel in both languages; the eight-phase example analysed beside its Micro run: **implemented** (D875) | NA40, NA41 |

## 8. Acceptance rows

| Row | Case | Asserts |
|---|---|---|
| NA31 | λ, φ, Δ, MAH, p, g_e, p_x for one and two lane groups | Values worked by hand |
| NA32 | Example Problem 1, all six phases, from the exhibits' flows, saturation flows and turns' `g_s` (Exhibits 31-72, 31-76, 31-77, 31-79) | Durations within 0.15 s; cycle, MAH, `g_s` of phase 4 and `g_e` within 0.1; `p_c` 0.01; `p_x` 0.02 |
| NA33 | k: at and below half of the available capacity, at capacity, on maximum recall | 0.04 for a 2 s passage; 0.50; 0.50 |
| NA34 | Recalls, dual entry, longer change period at a barrier, no demand, over capacity | §3; a phase over capacity is at its maximum |
| NA35 | A fixed-time Node | Every byte as before |
| NA36 | Four phases in one ring; eight in two | The plan by hand; both rings meet at each barrier |
| NA37 | Each code of §5 | Its code at its place |
| NA38 | Every phase on maximum recall | Equal to a fixed plan with those greens |
| NA39 | Permitted and protected-permitted far turns | Settles; the windows are those of the average plan: a fixed plan with its greens gives the same turn. `g_s`, MAH, k and the extension of notes b and c by hand |
| NA40 | The panel, JSON and CSV | §6, both languages |
| NA41 | The eight-phase example, method and run | Both reported side by side; evidence, no pass mark: [node-analysis-actuated](../evidence/node-analysis-actuated.md) |

### 8.1 Against the book's example (NA32)

Phase durations 34.00, 10.15, 57.70, 34.00, 13.85 and 54.00 s for phases 2, 3, 4, 6, 7 and 8; the book has 34.0, 10.2, 57.6, 34.0, 13.8 and 54.0.
The cycle is 101.85 s against 101.8; phase 4's extension 7.82 s against 7.8 and its probability of max-out 0.176 against 0.18.

- The 0.10 s of phase 4 is within what the book's rounding allows: `g_s` of phases 3 and 7 go in with one decimal, and the duration is given with one.
- Exhibit 31-79's "maximum queue clearance time" fits as `g_s` **without** the 2 s start-up time: only so do phases 3 and 7 come out.
- **The whole example cannot be reproduced:** it has pedestrians crossing on every leg, and MULTRA's analysis has none (D375, 4a). NA32
  therefore takes the book's saturation flows as given.

## 9. Owner choices

Answered 2026-12-24: "ตามแนะนำ เริ่ม A8.1" takes the recommendation, **a**, on all three.

1. **Where the timing comes from.** (a, recommended) The Micro controller and its detectors, as in §4: one set of numbers for both
   methods. (b) A separate entry in the Node's form.
2. **No posted speed on an approach.** (a, recommended) Refuse and say which Link. (b) Assume a speed, which would need a source.
3. **A second maximum.** (a, recommended) Use the first, and say so. (b) Choose first or second in the Node's form: a stored field, so a
   schema step.
