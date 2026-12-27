# NODE_ANALYSIS: analytical junction capacity (HCM 7, M13)

**Implemented:** pretimed signals with exclusive and shared lanes, critical v/c and queues (D372, D374); permitted and protected-permitted turns
([A3](NODE_ANALYSIS_A3.md), D377); actuated control ([A8](NODE_ANALYSIS_A8.md), D872–D875); the [editor](NODE_ANALYSIS_EDITOR.md) (D418) and
[*Fill from model* with the Micro comparison](NODE_ANALYSIS_MODEL.md) (D421, D422). Not built: two-way stop, all-way stop, timing proposal and roundabouts
(§12). [ROADMAP](../ROADMAP.md) M13 owns status.

Section numbers are those the code and decisions cite. The choices the owner made (D371) and the slice notes are in
[the version of 2026-12-27](../archive/NODE_ANALYSIS-2026-12-27.md). *Far* and *kerb* turn are HCM's left and right turn, on either driving side.

## 1. What it is and where it sits

- **Analytical, deterministic and flow-based:** formulas over an analysis period, with no vehicles, seed or run clock. It is macroscopic, at the scale of one
  junction, unlike M10's network-wide assignment.
- **A fourth method beside Micro, Meso and Macro (D145).** It reads the same network and demand (hard rule 3), and its unit is the [Node](NODES.md). Micro's movement
  delay stays simulated travel-time delay; this method computes HCM control delay.
- **Published methods only:** HCM 7 (the owner's copy, [BOOKS](BOOKS.md) §2, commit `74f4bc3`) and Webster (1958, TP39) for timing. SIDRA's own formulas are not reproduced.
- **Not validation.** Reproducing an HCM example checks arithmetic, not behaviour (BOOKS §1). Every result carries the not-validated marker.

## 2. What is reused

| Need | Read from |
|---|---|
| Legs, turns, control, per-turn g/C | The Node's Micro detail (NODES §3) |
| Signal timing | The programs and heads, never copied ([JUNCTION_SIGNALS](JUNCTION_SIGNALS.md)) |
| Base saturation flow | HCM 7 Exhibit 19-11: 1,900 pc/h/ln, or 1,750 below 250,000 metro population (PDF p. 1430); a sourced override |
| Volumes | Entered counts, or *Fill from model* ([NODE_ANALYSIS_MODEL](NODE_ANALYSIS_MODEL.md)) |

The junction template's `approachLayout` ([JUNCTION_TEMPLATES §6](JUNCTION_TEMPLATES.md#6-the-lane-layout-derived-and-never-stored-d272)) is separate: it labels approaches, and lane groups and storage are
still derived from the drawing, never from the recipe. Adopting it needs byte parity on NA1–NA23 and the owner's storage choice (B29 (e)).

## 3. The method: HCM 7 Chapter 19, core motorized vehicle methodology

An isolated intersection without an initial queue. `src/analysis/` is pure and imports nothing. Equations by number, with the copy's PDF page; ✓ marks a formula image
read on 2026-10-27.

| Step (Ch. 19 §3) | Quantity | Source |
|---|---|---|
| 1 | Movement groups and lane groups | Step 1, PDF p. 1462 |
| 2–3 | Demand flow rate per movement group and lane group (hourly volume ÷ PHF) | Steps 2–3, PDF p. 1463–1464 |
| 4 | Adjusted saturation flow, `s = s0 fw fHVg fp fbb fa fLU fLT fRT fLpb fRpb fwz fms fsp` | Eq. 19-8 ✓, PDF p. 1465; factors Eqs. 19-9 to 19-14, PDF p. 1467–1470 |
| 5 | Proportion arriving during green `P` (= g/C for random arrivals, platoon ratio 1) | Eq. 19-15, PDF p. 1472 |
| 6 | Phase duration: pretimed, from the program | Step 6, PDF p. 1472 |
| 7 | Capacity `c = N s g/C`; `X = v/c` | Eqs. 19-16, 19-17, PDF p. 1473 |
| 8 | Control delay `d = d1 + d2 + d3` | Eq. 19-18, PDF p. 1474 |
| 8A | Uniform delay `d1 = PF · 0.5 C (1 − g/C)² / (1 − min(1, X) g/C)` | Eq. 19-19 ✓, PDF p. 1475 |
| 8A | Progression factor `PF = (1 − P)/(1 − g/C) × (1 − y)/(1 − min(1, X) P) × [1 + y (1 − P C/g)/(1 − g/C)]`, with `y = min(1, X) g/C` | Eqs. 19-20 ✓, 19-21, PDF p. 1475 |
| 8B | Initial queue delay `d3 = 0` (no initial queue) | Step 8B, PDF p. 1475 |
| 8C | Incremental delay factor `k = 0.50` for pretimed phases | Step 8C, PDF p. 1476 |
| 8D | Incremental delay `d2 = 900 T [(XA − 1) + √((XA − 1)² + 8 k I XA / (cA T))]`, `XA = v/cA`, `cA = c` without initial queue, `I = 1` isolated | Eqs. 19-26 ✓, 19-27, PDF p. 1479 |
| 8F | Approach and intersection delay: flow-weighted means of lane-group delay | Eqs. 19-28, 19-29, PDF p. 1480 |
| 9 | LOS by control delay, F when X > 1 for a lane group; approach and intersection by delay only | Exhibit 19-8 ✓, PDF p. 1422 |
| 10 | Back of queue and queue storage ratio | Step 10, PDF p. 1481 → Ch. 31 §4 (§11) |

**Units.**
- MULTRA stores metres and seconds.
- HCM factors with thresholds in feet (lane width, Eq. 19-8's `fw`) compare after converting
  exactly: 1 ft = 0.3048 m.
- Output delay is in s/veh, flow in veh/h, saturation flow in veh/h/ln.

## 4. Inputs, and who owns each

**Rule:** a field is stored only once something reads it (D272), and what is already in the document is read, never copied.

- **Derived from the Node:** legs, turns, control, each turn's program, g/C and cycle; lane groups, lane counts and widths; and the approach's posted speed, the in-leg Link's
  `speedLimit` (schema 60, D390; schemas 58–59 stored it on the approach, and reading such a file moves it).
- **Stored** in `network.nodes[i].analysis`, schema 58 ([PROJECT_SCHEMA](PROJECT_SCHEMA.md)), through `setNodeAnalysis`, which stores an all-default value as none:
  - per turn, named by in-leg and out-leg Link id: hourly volume and %HV;
  - per approach: grade, parking manoeuvres per hour, buses stopping per hour;
  - per Node: PHF, CBD, the analysis period T, and a base saturation flow override with its source text.
- **Ids follow a split** of an in-leg to the piece at the Node (D383).
- **Advisories** (`node_analysis_compile.hpp`): `NODE_ANALYSIS_NEEDS_DETAIL` (a Node with no turn; coarse lane groups are not built), `NODE_ANALYSIS_NO_VOLUME`, `NODE_ANALYSIS_STALE_TURN` and `_STALE_APPROACH` (a row naming
  nothing at the Node, D383), and a membership issue under its own code. A value outside the method's range is `ANALYSIS_*` on the lane group, with no
  number.

## 5. Outputs

- **Per lane group:** its turns and kind, v, s, c, X, g/C, d1, d2, d3, d, LOS, shares, and the queue (Q, Q95, storage and ratios).
- **Per approach:** d and LOS. **Per Node:** d, LOS and critical v/c. Approach and Node values are also given when a lane group was refused, under
  `NODE_ANALYSIS_PARTIAL`; whether they should be is open ([OWNER_SITTING](../plans/OWNER_SITTING.md) B29 (d)).
- **Each result names** the method, every default used and every refused lane group.
- **Format:** JSON and CSV with `validated: false`, the marker and the label "analytical (HCM 7), not simulated". CLI: `multra-cli --project F --node-analysis [--csv F]`. LOS bounds are the pack
  `data/los/hcm7-signalised.json`, used by this method only.
- **No Micro, Meso or Macro output changes,** and a project without analysis inputs keeps its bytes.

## 6. Workflow in the editor

1. Draw the junction, or make it from Street segments and a template.
2. Nodes → **Analysis…**: volumes (typed or *Fill from model*), %HV, PHF, adjustments, base saturation flow.
3. **Analyse:** a pure function of the document, on the UI thread. Results → *Node analysis* shows it; an edit makes it stale.
4. Optional: compare with a finished Micro batch, labelled as different quantities, and export.

## 7. Slices

A1 (§10), A2 (§11), [A3](NODE_ANALYSIS_A3.md), [A8](NODE_ANALYSIS_A8.md) and A9 are implemented. A4–A7 are outlined in §12; each starts with its own contract and rows. Its gate is the rows passing,
the marker kept, and other levels' bytes unchanged.

## 9. Acceptance rows

NA1–NA8 are in `tests/node_analysis_tests.cpp` (ctest `nodeanalysis`) with an end-to-end CLI run on the four-leg (`tests/node-analysis-four-leg.traffic.json`), NA9–NA14 in `node_analysis_a2_tests.cpp`. NA15–NA20 are in
[A3](NODE_ANALYSIS_A3.md) and NA24–NA30 in [NODE_ANALYSIS_MODEL](NODE_ANALYSIS_MODEL.md).

| Row | Checks |
|---|---|
| NA1 | `s` from Eq. 19-8 with every factor 1 equals `s0`; each factor moves `s` as its equation says, one hand-computed case each |
| NA2 | `c = N s g/C` and `X = v/c` on a hand case |
| NA3 | With `P = g/C` (random arrivals), `PF = 1` to 1e-12, and `d1` matches a hand value |
| NA4 | `d2` matches a hand value for X = 0.5, 1.0 and 1.2 with T = 0.25, k = 0.5, I = 1 |
| NA5 | Approach and intersection delay are flow-weighted (Eqs. 19-28, 19-29) |
| NA6 | LOS letters at Exhibit 19-8's bounds (10, 20, 35, 55, 80 s; X > 1 → F) |
| NA7 | A shared or permitted lane group is refused with a named advisory and no number |
| NA8 | Every Micro, Meso and Macro output, and every project without analysis inputs, keeps its bytes |
| NA9 | Lane-flow procedure by hand: t+sr converges to equal v/s; a one-lane approach; P_lc at v_app 0, s_lc/2 and above s_lc |
| NA10 | Eqs. 31-61 and 31-63 by hand; exclusive groups keep A1's numbers exactly; Exhibit 31-11's polygon integrated equals Eq. 19-19 |
| NA11 | Xc on a tiled four-stage program by hand; an overlapping program takes the larger chain; a refused turn gives no Xc |
| NA12 | d_a, t_f (both branches), Q1, Q2, Q95 (v < c and v ≥ c), R_Q by hand |
| NA13 | Exhibit 19-41: 29 cells within ±5 %, the seven above pinned |
| NA14 | Refusals: permitted far turn in a shared lane, layout outside Exhibit 31-6, two programs in a shared lane, no speed limit |
| NA21 | Splitting the A1 fixture's in-leg `link-4` keeps all 12 lane groups and the Node delay; turn `in` and approach rows follow the end at the Node to the downstream piece, as destination zone connectors do. An out-leg split keeps its id |
| NA22 | A turn row naming no turn of the Node is `NODE_ANALYSIS_STALE_TURN` at `analysis.turns[k]`, an approach naming no in-leg `NODE_ANALYSIS_STALE_APPROACH` at `analysis.approaches[k]`; neither changes a lane group |
| NA23 | A polygon taking in the pockets (±70 m) is advised under its membership code (`NODE_CONNECTOR_CROSSES`), not `NODE_ANALYSIS_NEEDS_DETAIL`, which stays for a Node with no turn |

## 10. Factors and defaults of the exclusive lane group

Each value was read from the copy's image or text layer on 2026-10-27.

| Factor | Value | Source |
|---|---|---|
| `fw` | 0.96 below 10.0 ft, 1.00 from 10.0 to 12.9 ft, 1.04 above; refused below 8 ft | Exhibit 19-20, PDF p. 1466 |
| `fHVg` | `(100 − 0.79 P_HV − 2.07 P_g)/100` downhill, `(100 − 0.78 P_HV − 0.31 P_g²)/100` otherwise; P_HV ≤ 50 %, −4 ≤ P_g ≤ 10 % | Eqs. 19-9, 19-10, PDF p. 1467 |
| `fp` | `(N − 0.1 − 18 N_m/3,600)/N ≥ 0.050`; 1.00 without parking; N_m ≤ 180/h | Eq. 19-11, PDF p. 1468 |
| `fbb` | `(N − 14.4 N_b/3,600)/N ≥ 0.050`; N_b ≤ 250/h | Eq. 19-12, PDF p. 1469 |
| `fa` | 0.90 in a CBD, else 1.00 | PDF p. 1469 |
| `fLU` | Through 1.000 / 0.952 / 0.908; left (far) 1.000 / 0.971; right (kerb) 1.000 / 0.885, by lanes; more lanes take the smallest | Exhibit 19-15, PDF p. 1444 |
| `fRT`, `fLT` | 1/1.18 kerb turn, 1/1.05 far turn (protected) | Eqs. 19-13, 19-14, PDF p. 1470 |
| Others | `fLpb`, `fRpb`, `fwz`, `fms`, `fsp` = 1 (protected, no work zone or spillback) | Eq. 19-8 |

HCM's right turn is the kerb turn and its left turn the far turn on either driving side. A turn
within 45° of straight on is through.

A turn within 45° of straight on is through.

- **Defaults** (Exhibit 19-11, PDF p. 1430–1431), listed in each result's `defaults`:
  - s0 1,900 pc/h/ln;
  - T 0.25 h;
  - PHF 0.92 at ≥ 1,000 veh/h entering, else 0.90 (1.00 when T is not 0.25 h);
  - 3 % heavy vehicles.

  Effective green is g = G − l1 + e with l1 = e = 2.0 s (Eq. 19-1's definitions, PDF p. 1415), so
  g = G. P = g/C (Eq. 19-15, PDF p. 1472, platoon ratio 1); k = 0.50 and I = 1.

## 11. Shared lanes, critical v/c and queues

Formula images were read on 2026-10-27; pages are the copy's PDF pages. The code is `src/analysis/lane_flow.*`, `critical.*` and `queue.*`.

**Lane groups are lane-based** (Ch. 19 Step 1, PDF p. 1462–1464).
- Per in-leg, adjacent lanes serving the same single turn form one exclusive lane group, and each
  lane serving two or more turns is its own shared lane group.
- **Analysed layouts** are Exhibit 31-6's (PDF p. 2952): exclusive l, t, r; shared sl, sr, lr; and a
  one-lane approach serving every turn. Any other layout gives `NODE_ANALYSIS_LANE_LAYOUT` for the
  approach.
- **An approach with a shared lane is analysed whole or refused,** every turn with the same code: a permitted turn outside A3's layouts
  (`NODE_ANALYSIS_PERMITTED`, `_PERMITTED_LAYOUT`), or two programs in one lane (`NODE_ANALYSIS_SIGNAL`).

**Approach flow distribution** (Ch. 31 §2, Eqs. 31-46 to 31-66, PDF p. 2949–2960).
- **Inputs:**
  - `P_lc = 1 − (2 v_app/s_lc − 1)² ≥ 0`, with `s_lc = 3,600/3.7` and `v_app` per Eq. 31-51 (31-52 for
    an lr lane);
  - `E_L,m = (E_L − 1) P_lc + 1` with E_L 1.05, and `E_R,m = (E_R − 1) P_lc + 1` with E_R 1.18;
  - fLpb = fRpb = 1 ("no pedestrian or bicycle conflict", a listed default).
- **Iteration:** Steps B–H repeat until the shared lane flows change by less than 0.1 veh/h. A cap
  of 100 iterations gives `NODE_ANALYSIS_NO_CONVERGENCE`.
- **Which lane groups exchange flow:** the flow-ratio equalisation (Eq. 31-64) runs over the lane
  groups that can trade vehicles: the through-serving lanes, plus the exclusive lanes of a turn that
  also uses a shared lane. A turn without a shared lane keeps all its flow in its exclusive lanes;
  that is Eq. 31-55 with `v_sl,lt = 0`.
- **Saturation flow per lane, before Eq. 19-8's other factors** (protected; permitted in [A3](NODE_ANALYSIS_A3.md))**:**
  - sr: Eq. 31-61, `s_th/(1 + P_R (E_R,m − 1))`;
  - lr: Eq. 31-63;
  - sl (protected, split phasing): Eq. 31-63's form with `P_R = 0` (MULTRA's reading; Eq. 31-59 is
    for permitted operation);
  - t: Eq. 31-62 with `f_s = 1` (protected).
- **Exclusive lane groups use §10's factors exactly**, including fLU (Exhibit 19-15) for more than one
  lane. A shared lane group has fLU = 1 (Ch. 19, PDF p. 1469) and its shared factor in place of fLT/fRT.
- **Capacity and delay:** `c = N s g/C`. Uniform delay is Exhibit 31-11's polygon, which Ch. 31 §3
  says also applies to split phasing and to shared through-and-right lane groups (PDF p. 3002,
  3028). For one green it equals Eq. 19-19; NA10 integrates the polygon to show that.

**Critical v/c** (Eqs. 19-30, 19-31, PDF p. 1485), generalised to signal-group programs.
- Each analysed lane group has `y = v/(N s)` and its displayed green interval.
- **Critical chain:** the set of lane groups whose displayed greens are pairwise non-overlapping
  around the cycle, with the largest Σy (on a tie, the larger Xc).
- **Lost time and Xc:** `L = C − Σ g` over the chain, which is Σ lt when the chain's phases tile the
  cycle, as a dual-ring critical path does. Then `Xc = C/(C − L) · Σ y`.
- **Status:** this is MULTRA's generalisation and equals HCM's result on a ring/barrier program. It
  is not HCM text.
- A Node with any refused turn has no Xc (`NODE_ANALYSIS_PARTIAL`).

**Back of queue and storage ratio** (Ch. 31 §4, PDF p. 3016–3039): basic arrival–departure polygon
(Exhibit 31-25), which PDF p. 3028 applies to every lane group here.

| Quantity | Formula | Source |
|---|---|---|
| `d_a` | `[1.47 (S_a − S_s)]²/(2 · 1.47 S_a) · (1/r_a + 1/r_d)`, S_s 5 mi/h, r_a 3.5, r_d 4.0 ft/s² | Eq. 31-131, p. 3022 |
| `S_a` | `0.90 (25.6 + 0.47 S_pl)`, S_pl the posted limit, mi/h | Eq. 31-132, p. 3023 |
| `t_f` | Eq. 31-137 if `d_a ≤ (1 − P) g X`, else Eq. 31-138 | p. 3033 |
| `N_f`, `Q1` | Eq. 31-139 or 31-140 (same branch); `Q1 = N_f` | p. 3034 |
| `Q2` | `c_A d2/(3,600 N)`, `c_A = c` | Eq. 31-142, p. 3035; "conditions for use: none" (Exhibit 31-56, p. 3108) |
| `Q3` | 0 (no initial queue) | Eqs. 31-143 to 31-148 with `Q_b = 0` |
| `Q95` | `(Q1 + Q2) f_B% + Q3`, z 1.64, I 1 | Eqs. 31-150, 31-151 (v ≥ c), 31-153 (v < c), p. 3037–3038 |
| `R_Q`, `R_Q95` | `L_h Q/L_a`, `L_h = 25 (1 − 0.01 P_HV) + 0.01 · 45 · P_HV` ft | Eqs. 31-154 to 31-156, p. 3038–3039 |

- **Image check:** Eq. 31-151's image is clipped at its right edge after `(1.0 − e^(2−2X_A)`. The
  copy's PDF text layer closes it with `)`, and that reading is used.
- **Flow cap:** `q` is capped at the lane group's capacity (PDF p. 3024), so `min(1, X)`.
- **Inputs:**
  - **Speed limit:** the in-leg Link's posted `speedLimit` (km/h, J1, D390, schema 60). Schemas
    58–59 stored it on the approach row; reading such a file moves it to the Link. An in-leg without
    one has no queue, and its lane groups are listed under `NODE_ANALYSIS_NO_SPEED`; every other
    result stays.
  - **Storage `L_a`:** the in-leg Link from its start to where the lane group's first turn leaves it
    (its Connector's `from` station, else the Link's end), the stop line. Lanes run the whole Link.

**Exhibit 19-41** (PDF p. 1570–1571).
- **Inputs,** from its notes: 0 % HV, PHF 0.92, 12 ft, 0 % grade, pretimed C 90 s, an exclusive
  protected left lane at g/C 0.10, right turns in a shared lane, 10 % left and 10 % right, no
  parking or buses, and non-CBD. N through lanes means an approach of N − 1 exclusive through lanes
  plus one sr lane.
- **Service volume:** the largest total approach volume whose approach delay is within the letter's
  bound and whose through lane groups have X ≤ 1. The note gives "v/c > 1.0" as an E threshold. The
  exclusive left lane caps at 1,665 veh/h, which the exhibit exceeds, so its X is not applied.
- **Result:** 29 of 36 cells are within ±5 %.
- **The seven exceptions,** computed value against the exhibit:

  | Cell (g/C, lanes, LOS) | Computed | Exhibit | Deviation |
  |---|---|---|---|
  | 0.40, 1, B | 142 | 130 | +9 % |
  | 0.40, 3, E | 2,193 | 2,000 | +10 % |
  | 0.45, 3, D | 2,289 | 2,000 | +14 % |
  | 0.45, 3, E | 2,482 | 2,250 | +10 % |
  | 0.50, 2, D | 1,885 | 1,790 | +5 % |
  | 0.50, 3, D | 2,490 | 2,000 | +25 % |
  | 0.50, 3, E | 2,773 | 2,500 | +11 % |

  Three of them are the exhibit's "2,000" entries, which look capped.
- **NA13** checks the 29 cells to ±5 % and pins the seven at their computed values. Nothing is tuned
  to close them. The C++ engine gives the prototype's values to 0.5 veh/h.

## 12. Outlines of later slices

No formula, value or row is written until the slice's own contract, which follows the owner's answers and a reading of the formula images.

- **A4, two-way stop (Ch. 20):** is the major street read from the Node's control or stored; are flared approaches and two-stage gap acceptance in or refused?
- **A5, all-way stop (Ch. 21):** only the geometries the chapter supports; where is the control read from?
- **A6, timing proposal (Webster, TP39), isolated:** is the plan written back as a program in one Undo step, or only shown; where does lost time per phase come from?
- **A7, roundabouts (Ch. 22),** over merged Nodes (STREET_SEGMENTS RD15): single-lane and two-lane entries only; how is circulating flow derived from the Node's turns?
- **Corridor offsets (Ch. 16, 18)** are a contract of their own, and so are stored lane groups for a coarse Node.
