# M6 re-run on the current engine (D739), 2026-12-02

Every M6 run, re-run unchanged on build `e048cf2` after the owner's "ทำ M6 ต่อ". The first runs (D535–D546,
2026-11-12/13) ran on an earlier law. Since then:
- `lineRest` is always on and `lineSetback` is 1 m by default (D677);
- LINE_APPROACH §10–§12 apply (D722–D736);
- a priority rule reads one segment upstream (D732).

NEXT asked for this re-run if M6 resumed. **Same tools, contracts, documents, seeds and bands; nothing tuned, no
calibration (D544).** The first runs' files stay as they are: they are the history of the earlier law.

## Runs

```bash
B=build/release-headless/bin CC=build/release-headless/compile_commands.json
$B/multra-m6-s1-run data/projects/m6-s1-approach.traffic.json data $CC <dir> [--candidate B|C|D]
$B/multra-m6-s2-run c|ab data $CC <dir>                       # ab also with --candidate B|C|D
$B/multra-m6-u-run run|split data $CC <dir>                   # run also with --candidate B|C|D|E|DE
```

- **Build and inputs:** build `e048cf2` (Linux, GCC 13.3, Release), seeds 42–81, every metadata file with
  `complete: true`. The 16 runs took 25 min on four cores.
- **Copied here:** `m6-rerun-{s1,s2c,s2ab,u,u-split}-{summary,metadata}.json`, per-seed rows
  `m6-rerun-{s2c,s2ab,u}-runs.csv`, and the sweep's `m6-rerun-sweep-{s1,s2,u}-<candidate>-{summary,metadata}.json`.
- **Completeness:** every S1 cycle as before (1,600 usable); no S2 level with a missing seed, an overloaded seed, an
  unfinished window trip or a vehicle pending at the source; U's saturated-gap share 0.991–0.999, so every level
  is available.

## S1: saturation flow (band ±5 %)

| Figure | First run (`2a9e2cc`) | Now, mean of 40 (95 % CI) | Reference | Difference | Verdict |
|---|---|---|---|---|---|
| S1-a | 1,944.0 | **1,894.7** (± 1.6) | 1,900 (HCM 7 base) | −0.3 % | **pass** (was pass) |
| S1-f | 1,944.0 | 1,894.7 | 2,083 ([AkcBes02]) | −9.0 % | miss (was miss) |
| S1-d, banded ranks 2–9 | 3 of 8 pass | **7 of 8 pass** | Bonneson / Lee–Chen bands | rank 2 misses (2.95 s) | shown (D720) |

Rank headways now (s): 0.90, 2.95, 2.26, 2.07, 1.97, 1.92, 1.90, 1.89, 1.88 … 1.88 (first run 1.38, 2.67, 2.21,
2.02, 1.92 … 1.82). The queue is now more evenly spaced, and its standing spacing is 6.5 m. S1's part of the gate is
still S1-a alone (D720), and it still passes.

## S2: signal delay

**S2-c** against FCTL (band ±15 %): all three levels pass, as before.

| `x` | Δ first run (s) | **Δ now** (s) | Reference | Difference | Verdict |
|---|---|---|---|---|---|
| 0.5 | 11.83 | **11.79** (± 0.32) | 10.98 | +7.4 % | pass |
| 0.7 | 14.13 | **14.46** (± 0.43) | 13.49 | +7.2 % | pass |
| 0.85 | 19.79 | **21.65** (± 1.32) | 19.57 | +10.6 % | pass |

**S2-b and S2-a** against HCM 7's `d1 + d2` (band ±15 %):

| `x` | Δ first run (s) | **Δ now** (s) | `d1 + d2` | Difference, first → now | S2-b | S2-a |
|---|---|---|---|---|---|---|
| 0.5 | 18.51 | **19.46** (± 0.77) | 19.98 | −7.4 → −2.6 % | pass (pass) | |
| 0.7 | 21.04 | **22.53** (± 0.88) | 25.09 | −16.2 → −10.2 % | **pass** (miss) | |
| 0.85 | 24.61 | **28.66** (± 1.64) | 33.90 | −27.4 → −15.5 % | miss (miss) | miss (miss) |
| 0.95 | 32.09 | **46.98** (± 5.83) | 54.34 | −40.9 → −13.5 % | **pass** (miss) | **pass** (miss) |
| 1.0 | 42.42 | **84.07** (± 14.45) | 86.94 | −51.2 → −3.3 % | | **pass** (miss) |
| 1.05 | 69.55 | **161.68** (± 22.13) | 147.81 | −52.9 → +9.4 % | | **pass** (miss) |

**S2-b now passes 3 of 4 levels (was 1), S2-a 3 of 4 (was 0).** The level both miss, `x` 0.85, misses by 0.5 point.
Near and above `x` 1 the engine's delay rose most. A reading, not bisected (D744):
- **The saturation flow:** `x` is set against 1,900 veh/h, and the engine now discharges at 1,895 rather than 1,944,
  so it is no longer under-saturated where HCM is saturated.
- **The start-up:** the first ranks changed too (rank 1 1.38 → 0.90 s, rank 2 2.67 → 2.95 s, rank 3 2.21 →
  2.26 s), which moves the green's effective length.
- **Not separated:** no run takes these two apart.

The CIs at `x` 1.0 and 1.05 are wide (± 14 and ± 22 s), as they were.

## U: minor-movement capacity (band ±15 %)

| `v_c` | Engine first run | **Engine now** (95 % CI) | U-a ref. (6.2 / 3.3 s) | U-a | U-c ref. (now) | U-c diff. | U-c |
|---|---|---|---|---|---|---|---|
| 200 | 228.5 | **445.7** ± 2.3 | 844.2 | −47.2 % miss | 465.9 | −4.3 % | **pass** (miss) |
| 400 | 196.0 | **355.6** ± 2.3 | 655.7 | −45.8 % miss | 392.1 | −9.3 % | **pass** (miss) |
| 600 | 159.4 | **274.5** ± 3.1 | 507.3 | −45.9 % miss | 326.2 | −15.9 % | miss |
| 800 | 119.2 | **198.8** ± 2.9 | 389.9 | −49.0 % miss | 267.9 | −25.8 % | miss |
| 1,000 | 81.6 | **134.3** ± 2.8 | 300.1 | −55.2 % miss | 218.6 | −38.5 % | miss |

- **Pooled headways:** follow-up mean `t_f` **6.54 s** (first run 13.67 s; HCM 3.3 s). Siegloch now has a positive
  intercept: `t_0` 2.81 s, slope `t_f` 6.65 s, `t_c` **6.13 s** (first run 4.65 s; HCM 6.2 s).
- **U-c passes 2 of 5 (was 0), U-a 0 of 5 (was 0).** The engine's critical gap is now close to HCM's.
  - What still separates it from HCM is the follow-up: 6.5 s against 3.3 s.
- **The split (mode `split`, D543)** says where the 6.5 s goes, at every level:
  - **move-up** from the leader's crossing to the follower's Stop service: 6.6 s (first run 10.7–12.2 s);
  - **service:** 0.1 s;
  - **release:** 0.04–0.08 s (first run 1.6 s).

  The follower now stands at the line (`standDistance` 0.0 m, first run 3.2 m), and settles in 1.1 s (first run
  3.8 s). It covers 9.6–10.1 m at a peak of 3.1–3.2 m/s.
  - That reads as D677 (`lineRest` always on): the car now creeps to the line before its Stop instead of stopping
    3.2 m short and releasing from there. This reading is not bisected.

## The sweep, re-run (D545–D546; decides nothing, nothing adopted)

| Candidate | S1-a (veh/h) | S2-ab differences at `x` 0.5 … 1.05 (%) | U capacity at `v_c` 200 … 1,000 | U `t_f` (s) |
|---|---|---|---|---|
| base | 1,894.7 | −2.6, −10.2, −15.5, −13.5, −3.3, +9.4 | 446, 356, 275, 199, 134 | 6.54 |
| B `standstillDistance` 0.95 m | 1,974.3 | −4.1, −13.2, −24.1, −36.2, −42.9, −42.0 | 462, 369, 287, 211, 149 | 6.28 |
| C `followingTime` 1.0 s | 2,044.2 | −4.9, −14.9, −27.2, −42.9, −54.5, −59.2 | 489, 386, 294, 211, 142 | 5.89 |
| D `standingTarget` | 1,894.7 (= base) | −2.6, −10.2, −15.4, −13.5, −3.3, +9.4 | 455, 362, 279, 201, 135 | 6.38 |
| E `stopArrival` | | | 471, 372, 284, 204, 137 | 6.18 |
| DE | | | 481, 380, 289, 207, 138 | 6.00 |

- **D is now (almost) the base engine.** On S1 it is identical, on S2-ab identical but for one level's last digit,
  and on U +0.5–2 %. On the first runs it halved U's `t_f`. The behaviour it switched on is now the default (D677),
  as the split also shows.
- **No lever brings U-a within its band.** The largest U capacity (C at `v_c` 200, 489) is 42 % below U-a's 844.
- **B and C widen every S2-ab miss.** B keeps S1-a inside its band (+3.9 %); C takes it past (+7.6 %).

## What this decides

The owner took these figures as M6's verdicts, the first runs kept as history ("เอาตามแนะนำ", D740). The gate stays open: U-a misses at every
level, U-c at three, and S2-a and S2-b at `x` 0.85. The misses are still the uncalibrated engine's known deviations
(D544), and calibration still waits for independent data (U-e inD, R7; Thai data, Q4 (d)).
