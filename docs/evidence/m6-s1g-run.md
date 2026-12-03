# M6 kind S1-g: the engine against a published NGSIM saturation flow (D743), 2026-12-02

The S1-g reduction of [M6_S1_RUN §8](../reference/M6_S1_RUN.md#8-s1-g-a-published-ngsim-figure-shown-d742) was written
before code (D742, row MS12 tested on hand values first) and run once. **Shown, not gate** (owner, D742).
Nothing was tuned.

## Run

```bash
build/release-headless/bin/multra-m6-s1-run data/projects/m6-s1-approach.traffic.json data \
    build/release-headless/compile_commands.json <new-output-dir>
```

- **Build and seeds:** build `dff706d` (clean), seeds 42–81, 1,600 usable cycles (40 per seed), no seed without
  one.
- **Copied here:** [summary](m6-s1g-summary.json) and [metadata](m6-s1g-metadata.json).
- **The other figures:** every figure but `s1g` equals the D739 re-run's summary exactly.

## Result (mean of 40 seeds, 95 % CI)

| Figure | Engine | [AbdelRahim11] | Difference | Mark |
|---|---|---|---|---|
| `s`, ranks 4–12 | **1,876.4 veh/h** (± 1.6) | 1,773 veh/h (through-only lanes, 2.03 s) | +5.8 % | miss (±5 %), shown |
| Start-up lost time, ranks 1–3 over `H` | **0.35 s** (± 0.01) | 1.79 s | −80 % | shown, no band |

For comparison: S1-a (ranks 5–12) is 1,894.7 veh/h, so starting at rank 4 lowers the engine's figure by 1 %.

## Reading

Corrected 2026-12-03 (D744): the first reading put the lost-time gap mostly on the crossing point. That was wrong
arithmetic, and the bounds below replace it.

- **The crossing point, bounded.** The engine times the front; the source times the rear. Let `δ_r` be the time
  rank `r`'s rear takes to cross after its front.
  - **Bound on `δ_r`:** a car still speeding up crosses its own 4.5 m (`car.json`) at least as fast as its speed at
    the line, so `δ_r ≤ 4.5 / v_r`.
  - **Line speeds:** from the run's `diagnostic.speedByRank` (in [the summary](m6-s1g-summary.json)), rank 3
    crosses at 30.1 km/h (`δ_3 ≤ 0.54 s`). Rank 12 crosses at 44.4 km/h, near its cruise, so `δ_12 ≈ 0.36 s`.
  - **Rank 1 cancels.** By rear, `h[1] + h[2] + h[3]` is Go to rank 3's rear. Rank 1's own `δ_1` lengthens `h[1]`
    and shortens `h[2]` by the same amount, so only `δ_3` stays. The same holds for `H`, which by rear moves by
    `(δ_12 − δ_3) / 9`.
- **Saturation flow.** By rear, `s` would lie between 1,876 (`δ_3 = δ_12`) and 1,895 veh/h (`δ_3 = 4.5 / v_3`),
  +5.8 to +6.9 % against 1,773.
  - So the declared crossing point can only widen the shown gap, never close it.
  - Against the source's mixed fleet, the engine discharges faster than Peachtree's through lanes did. It is shown
    only (D742).
- **Lost time.** By rear, `L = 0.35 + (4/3) δ_3 − δ_12 / 3`, so between 0.72 and 0.95 s: still 47–60 % below 1.79 s.
  - The crossing point explains at most 0.60 s of the 1.44 s gap. **The larger part is behaviour**, not definition.
  - The engine's rank 1 stands at its line (D677) and its front crosses 0.90 s after Go. Its rank 2 is 2.95 s and
    rank 3 2.26 s against `H` ≈ 1.92 s.
  - This agrees with NEXT's known item: the engine's start-up lost time is below HCM's 2.0 s, a missing reaction at
    green. Neither figure here measures that reaction directly.
- **Nothing here is a gate verdict.** S1's part of the gate stays S1-a alone, which passes (D720, D740).
