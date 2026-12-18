# W99's join clamps on M2.6: the give-way rule's sight (D730)

> **Correction (D731).** This note missed [RULE_LOOKBACK](../reference/RULE_LOOKBACK.md) (D674–D675), which had already
> measured a look-back (G1, G1R) and kept it out for its cost. L1/L2 below are G1 bounded to one segment; the
> `signalised-node-analysis` change is G1's (looking past red signals). With the red-signal rule the project is
> byte-identical, and the recommendation below is replaced by RULE_LOOKBACK §8.

Written 2026-12-02 after D729, on the owner's "ทำต่อตามแนะนำ" (trace the 12 joins from another route).
No code: one prototype was measured and reverted. Not validated; development evidence.

## Setup

W99 amber fixture (`w99-discharge-behaviour-amber.json`) on `m2.6-study-template`, seeds 42–81, dt 0.1,
D729's code: 13 clamps in 40 runs. A probe replayed each clamp with the 12 previous seconds of state. Route
and segment names are read from the state's own scenario (`createSimulation` reorders them; earlier
probes printed names from the input scenario, which are not reliable — only their counts and
same-route flags were used).

## What the 13 are

| Seeds | Count | What happened |
|---|---|---|
| 49, 51, 53, 68, 73, 77, 78 | 7 | A minor crossed its give-way line at 8.1–11.2 m/s, committed, when the major was 0.74–1.12 s from the conflict point (10.5–17.7 m) |
| 45, 65, 75 | 3 | A minor crossed at 0.03–1.6 m/s with the major 1.9–2.6 s away (26–33 m) |
| 53, 81 | 2 | A minor that crossed 6–7 s earlier (major 66–84 m away), still at 2.7–3.7 m/s, caught by the major (MERGE_CLAMPS's J2) |
| 58 | 1 | Not a join: a follower at 0.021 m/s behind a standing vehicle on another path of its link; its stop is beyond the maximum |

All twelve joins are the derived merge rules `give-way/connector-55/to/connector-50` and
`give-way/connector-58/to/connector-53` (and `connector-56/to/connector-52`), each with `gapTime` 3 s and
`headway` 7 m. The leader then has part of its body still on its own connector (0.3–9.4 m hidden). The
follower reads the leader's rear at the join, standing, while it reads the leader's speed as its true
speed.

## Why the rule let them go

A rule's gap test reads only the vehicles on its conflict segment (`simulation.cpp`, the
`buckets.start[conflict]` loop). The conflict connectors here are 21.4 m long. A major at 13–16 m/s
covers 40–48 m in the rule's 3 s. So a major 1–3 s away is often still on the lane before the connector,
and the rule does not see it. In 10 of the 12 joins the major was inside the 3 s when the minor crossed
(0.74–2.6 s). In 7, the minor came at speed, so it was `committed` by the time the major entered the
connector.

MERGE_CLAMPS §1 states the fact ("a merge's rule sees only the major connector") but not that the
connector is shorter than the gap time covers.

## Options measured (prototypes, reverted)

Seeds 42–81 for the M2.6 counts; every shipped project, seeds 42–51, for the rest.

| Option | W99 M2.6 clamps (40 runs) | Prototype law, shipped M2.6 (40 runs) | Elsewhere |
|---|---|---|---|
| D729 today | 13 | 10 | — |
| `joinAnticipation` on (existing key, off by default, D254) | 8 | 7 | Not measured here; D253 measured it moving the T-junction (+0.8–1.1 s majors) |
| P: the following law sees a partly entered leader's rear where it really is | 20 551 | 771 | Not pursued |
| L1: the rule also reads one segment upstream of its conflict segment, every vehicle there | 1 | 1 | `signalised-node-analysis` delay 34.9 → 149.2 s, completed 670 → 559 |
| **L2: as L1, counting only vehicles whose route reaches the conflict segment** | **1** | **1** | See below |

L2 against D729 (multra-cli, seeds 42–51):
- **Byte-identical:** the `multra-cli 42` pin, the weaving sweep, four-leg, T-junction, priority-rule
  lab, yield-impatience lab, lane-change lab, lateral lab, line-stop lab, M6 S1 approach.
- **M2.6:** delay 45.915 (±0.904) → 45.967 s; clamps 3 → 0; completed unchanged.
- **Ratchada–Lat Phrao:** delay 649.05 (±15.98) → 649.51 s; completed 6450.7 → 6450.8.
- **`signalised-node-analysis`:** delay 34.90 (±1.26) → 42.38 s; completed 670.0 → 669.0; clamps 0 → 0.
  Four of its six derived rules have their conflict point 2.7 m into the conflict connector, so today
  they see 2.7 m of the major approach, and their 3 s gap barely acts. Which of its movements carry the
  added delay was not broken down.

The one clamp left under L2 on M2.6 is seed 58's (not a join).

## Questions for the owner

1. **Should a give-way rule see the major approach beyond its conflict segment?** As L2: one segment
   upstream, vehicles routed onto the conflict segment only. It is a rule-behaviour change, not a clamp
   patch. It changes `signalised-node-analysis` by +7.5 s delay (+21 %), and M2.6 and Ratchada within
   their confidence intervals.
2. **If yes, how far?** L2 reads one segment back, a fixed step that depends on how the network is cut.
   A distance would not depend on that: for example, `gapTime` × the major's desired speed, or a fixed
   look-back length per rule as an authored key. A Vissim conflict marker has a look-back distance of
   its own; the session has not checked its default against the manual.
3. **Or leave it,** with the 12 recorded as a known limit of the rule's sight, as MERGE_CLAMPS §5 does
   for J1 and J2.

*Session's recommendation:* 1 yes, with 2 as a distance, `gapTime` × the major approach's
speed (the distance a gap of `gapTime` covers), checked against Vissim's manual before the contract,
and `signalised-node-analysis`'s +21 % broken down by movement first. Write a contract (a MERGE_CLAMPS or PRIORITY_RULES section) and rows first.
