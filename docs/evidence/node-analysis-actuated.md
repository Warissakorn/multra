# The eight-phase example, by HCM 7 and by a run (NA41)

2026-12-24, D875. [NODE_ANALYSIS_A8](../reference/NODE_ANALYSIS_A8.md) analyses a Node under an actuated controller on average phase
durations. Here its result stands beside the same junction's Micro run. **Evidence, no pass mark: neither side is validated**, and HCM
control delay and simulated Node delay are different quantities.

## How

`multra-node-actuated-comparison data` (`tools/node_actuated_comparison.cpp`). The eight-phase example with a Node over the junction,
50 km/h posted on the approaches, its own demand times 0.5, 1 and 1.5, cars only. The volumes in the analysis are those of the run.
Seeds 42–51, 300–3900 s, 300 s to clear. Two cases: right turns in their own phase only, and also in the through phase (D869).
± is the 95 % interval of the mean over the seeds.

## Delay

HCM / run, s per vehicle:

| Demand | Right turns' phase | HCM cycle, s | Node | West | East | South | North |
|---|---|---|---|---|---|---|---|
| 0.50 | own | 32.98 | 13.40 / 10.13 ± 0.25 | 13.40 / 9.04 ± 0.38 | 13.40 / 9.49 ± 0.34 | 13.37 / 11.82 ± 0.36 | 13.45 / 12.09 ± 0.56 |
| 1.00 | own | 42.13 | 16.24 / 16.72 ± 0.48 | 15.57 / 15.66 ± 0.30 | 15.36 / 15.70 ± 0.79 | 17.80 / 18.65 ± 0.73 | 17.84 / 19.01 ± 1.11 |
| 1.50 | own | 58.12 | 21.19 / 22.59 ± 0.61 | 19.85 / 20.64 ± 0.58 | 19.73 / 20.83 ± 0.90 | 24.22 / 26.22 ± 1.21 | 23.88 / 26.74 ± 1.05 |
| 0.50 | own and through | 32.98 | 12.14 / 8.99 ± 0.28 | 12.16 / 7.85 ± 0.50 | 12.15 / 8.49 ± 0.42 | 12.05 / 10.64 ± 0.43 | 12.16 / 10.79 ± 0.68 |
| 1.00 | own and through | 42.12 | 14.64 / 14.11 ± 0.28 | 13.84 / 12.91 ± 0.36 | 13.67 / 13.40 ± 0.53 | 16.40 / 15.82 ± 0.54 | 16.50 / 16.39 ± 0.39 |
| 1.50 | own and through | 56.02 | 18.09 / 19.34 ± 0.42 | 16.79 / 17.71 ± 0.62 | 16.29 / 17.40 ± 0.50 | 21.29 / 22.77 ± 0.86 | 21.16 / 23.31 ± 0.54 |

## Green as a share of the time

HCM / run, right turns in their own phase only (2, 4, 6 and 8 are the through phases):

| Demand | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 |
|---|---|---|---|---|---|---|---|---|
| 0.50 | 0.06 / 0.07 | 0.16 / 0.33 | 0.03 / 0.03 | 0.14 / 0.20 | 0.05 / 0.06 | 0.17 / 0.35 | 0.03 / 0.03 | 0.15 / 0.21 |
| 1.00 | 0.08 / 0.09 | 0.25 / 0.32 | 0.05 / 0.05 | 0.14 / 0.21 | 0.08 / 0.08 | 0.25 / 0.34 | 0.04 / 0.05 | 0.15 / 0.23 |
| 1.50 | 0.11 / 0.11 | 0.31 / 0.36 | 0.06 / 0.07 | 0.17 / 0.22 | 0.10 / 0.11 | 0.33 / 0.36 | 0.05 / 0.05 | 0.18 / 0.24 |

## What it shows

- **At the example's demand and half as much again** the Node's delay differs by at most 1.4 s. Both have the side road (South, North)
  above the main road, and both have less delay when the right turns also go in the through phase.
- **At half the demand** the run is about 3 s lower. The main road's through phases (2, 6) have about twice HCM's green share there: a phase
  rests in green until another calls, which the method does not have (§3 of the contract).
- **The run's through phases are longer at every demand** (16 to 17 s against 10.5 to 10.7 s for phases 2 and 6 at the example's own). Resting is
  one cause; how much is due to queues that leave more slowly than HCM's saturation flow was not separated here.
