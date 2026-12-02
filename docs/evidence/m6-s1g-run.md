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

- **Saturation flow.** The engine discharges 5.8 % faster than Peachtree's through lanes did, against the source's
  mixed fleet. That is just outside the ±5 % mark, and it is shown only (D742).
- **Lost time.** This comparison is dominated by a declared difference, not by behaviour:
  - **Rank 1 by front:** the engine's rank 1 stands at its line (D677), so its front crosses 0.90 s after Go.
  - **Rank 1 by rear:** the source times the rear. The engine's rank 1 crosses at 8.1 km/h (S1 diagnostic), so a
    4–5 m car's rear would cross about 2 s later.
  - **The engine's own headways:** rank 2 is 2.95 s and rank 3 2.26 s against `H` ≈ 1.92 s. The lost time sits in
    ranks 2–3, not in a reaction at green.
  - This agrees with NEXT's known item: the engine's start-up lost time is below HCM's 2.0 s, a missing reaction
    at green.
- **Nothing here is a gate verdict.** S1's part of the gate stays S1-a alone, which passes (D720, D740).
