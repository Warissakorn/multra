# PROGRESS archive — 2026-12-01

Whole entries moved from the live PROGRESS log, newest first.

## 2026-11-26 — The node-analysis clamps: diagnosed, E1 fixed, E2 measured and kept out (D672–D675)

- **Owner:** "ไล่หาสาเหตุ clamp บน signalised-node-analysis ต่อ".
- **Traced** ([evidence](../evidence/exact-line-rule.md)), seed 42:
  - A straight car resting at its red with its front exactly at a 2.73 m connector's start is read as on it by the
    merge rule `give-way/connector-44/to/connector-42`, so it holds the turner for the whole red (E1).
  - At green the turner is released while the next straight car, 1.35 s out on the link upstream, is invisible to
    a rule that scans only its conflict segment (E2), and that car is clamped behind it.
- **E1's fix, measured with a reverted [patch](patches/exact-line-rule-options.patch):** node analysis clamps
  4.7 → 0 (prototype), 19.0 → 15.7 (W74), 18.6 → 12.1 (W99). Every other shipped project is identical.
- **E1 fixed (D673, "ทำ E1 เลย"):** in `simulation.cpp` as measured, plus a guard for a marker at the segment's start. Row
  PR17; both mutations fail it (no fix, and no guard). E2 (PRIORITY_RULES §1's scan range) is open.
- **E2's contract** ([RULE_LOOKBACK](../reference/RULE_LOOKBACK.md), D674; "เขียน contract E2 และวัดทางเลือก"):
  - Vissim's manual defines the gap by "the first upstream vehicle", across connectors, with *Look beyond red
    signals* optional.
  - Measured with a reverted [patch](patches/rule-lookback-options.patch): G1R (upstream, stopping at a red head)
    is identical to today except on M2.6 (prototype clamps 0.2 → 0, W99 hard braking 646 → 603); G1 (past red)
    worsens node analysis by 7.5–13.7 s of delay.
  - Recommendation: G1R with an index and callgrind first. The owner chose it ("ตามแนะนำ").
- **G1R built and kept out (D675):** callgrind +3.31 % instructions on M2.6 and +1.80 % on node analysis, against a gain
  on M2.6 only. G0 stays as a known limit; the code is [a patch](patches/rule-lookback-g1r.patch).
- **Verified (Linux only):** `multra-cli 42` byte-identical; `check` passes (378 of 378).
