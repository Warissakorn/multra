# Dynamic assignment — the between-run path-cost loop (M9, D549)

**Implemented:** the loop, its cost measurement at Micro, the route-costs file, the CLI (D549), placed and positioned decisions
(D551) and the Results page (D552). M9 is closed (D719). The loop at Meso is [MESO_ASSIGNMENT](MESO_ASSIGNMENT.md). Every output
keeps the not-validated marker; reproducing a book number checks arithmetic, not behaviour.

Section numbers are those the code cites. The options the owner chose between, the slices and the fixture's amendments are in
[the version of 2026-12-27](../archive/DYNAMIC_ASSIGNMENT-2026-12-27.md) and
[its as-implemented record](../archive/DYNAMIC_ASSIGNMENT_IMPLEMENTED.md).

**Sources,** paraphrased and cited, never vendored: Ortúzar and Willumsen (2011), *Modelling Transport* 4th ed. (repository
`Modelling-Transport-4-edition-Markdown`, commit `1b3d41d`).
- **δ (Eq. 10.22, book p. 368):** the flow-weighted excess cost over each pair's minimum, divided by the flow-weighted minimum cost.
- **MSA (§10.5.4, Eq. 10.23, book p. 371):** the flows are the previous flows combined with an all-or-nothing load, with step φ = 1/n.
  Smock's rule gives each load equal weight and converges to Wardrop's equilibrium, though slowly (citing Sheffi 1985).
- **Examples 10.6 (p. 371) and 11.1 (p. 394):** §7's hand values
  ([book-copies-check](../evidence/book-copies-check.md) §5).
- **The relative gap (Eq. 11.11, p. 397)** is the link form of δ. Ortúzar cites Boyce et al. (2004) recommending at most 0.0001 for a
  final Macro calibration.

## 1. Scope

- **In:** the loop over a project's routing decisions (unplaced, placed and positioned) with their intervals; cost from a run; the MSA
  update; δ; the route-costs file and reading it back; writing the weights into the project from the Results page.
- **Out:** en-route rerouting, SUE and logit loading, departure-time choice, decisions with vehicle-type rules (refused, §2), and paths
  beyond the authored decision entries.

## 2. What is iterated

- **A cell** is one decision × one of its intervals, in order, then `"default"`: outside every interval the decision's whole-period
  `relativeFlow` applies.
- **A cell's choices** are the decision's entries in authored order, whether a `routeId` or a `destinationLinkId`.
- **Its weights** are the entries' flows normalised to shares. An all-zero interval takes the default shares, as `decisionFlowAt` does,
  and the loop then writes explicit shares for it.

`planDynamicAssignment` refuses before the first run, or skips:

| Case | Result |
|---|---|
| No routing decision, or none with two entries | `DYNAMIC_ASSIGNMENT_INVALID` at `routingDecisions` |
| A decision with `typeRules`, or with an all-zero default | `DYNAMIC_ASSIGNMENT_INVALID` at `routingDecisions[i]` |
| Two entries of a placed decision without a position that end on the same object (§15) | `DYNAMIC_ASSIGNMENT_UNSUPPORTED` at the later entry, `routingDecisions[i].routes[k]` |
| A positioned decision, at Meso | `DYNAMIC_ASSIGNMENT_UNSUPPORTED` at `routingDecisions[i]` |
| A decision with fewer than two entries, when others have them | Listed under `skipped`, not refused |

## 3. Cost measurement (one run)

For every vehicle whose route a decision set, the cost runs from that decision's moment to the vehicle's arrival, in simulated seconds
(`measureDecisionCosts`):

| Decision | The moment | The clock that picks the cell | The entry |
|---|---|---|---|
| Unplaced | Departure onto the network | Scheduled demand time | The one whose `routeId` is the authored origin of the departure route |
| Placed, without a position | Departure | Scheduled demand time | The one whose family the departure route carries (§15) |
| Positioned | The tick of the decision's `RoutingEvent` | Passage time | The one whose family the event's `toRouteId` carries |

- **Membership of an unplaced decision:** the vehicle's core input id is the id of an authored input naming the decision, or begins with
  it followed by `/`.
- **A choice's cost** is the mean over the cell's vehicles that chose it.
- **Censored:** a vehicle still on the network at the end counts with its elapsed time, a lower bound, and in the cell's `censored`.
- **An empty choice** takes its free-flow time and is listed in `freeFlowFilled`: the entry's route length ÷ the mean desired speed of the
  decision's vehicles, or of all departed vehicles when it had none. For a placed entry the length is the shortest runtime route of its
  family, less the gate distance when positioned; an entry whose family no runtime route carries is `DYNAMIC_ASSIGNMENT_INVALID` at
  `routingDecisions[i].routes[k]`. A run with no departure at all is `DYNAMIC_ASSIGNMENT_INVALID` at `routingDecisions`.
- **A vehicle that passes several decisions** is costed for each from its own moment. An upstream cost then includes the downstream
  choices' outcomes: a known limit of a decision-local loop, written in the output's notes.

## 4. The loop

- **Iteration 1** runs the project's own weights (φ = 1).
- **Iteration n ≥ 2:** in every cell the auxiliary share `yⁿ` is 1 on the cheapest choice of iteration n−1 and 0 elsewhere, a tie within
  1e-9 s splitting evenly; `wⁿ = wⁿ⁻¹ + (1/n)(yⁿ − wⁿ⁻¹)`; then it runs again.
- **Every run uses the same seed,** so run-to-run noise is not mistaken for a change of costs.
- **δ** of a run is Σ_cells Σ_k q_k (c_k − c*) / Σ_cells Σ_k q_k c*, with q_k the count on choice k and c* the cell's minimum cost.
  Censored vehicles count; a free-flow-filled choice has q = 0.
- **Stop** after the run whose δ ≤ `gap` (`converged` true), or at `maxIterations` (`converged` false).
- **The weights kept** are the last run's, the ones whose costs are reported, not an untried next update.

**Settings:** `maxIterations`, an integer in [2, 200], default 20; `gap`, finite and ≥ 0, default 0.05. That gap is far looser than
Ortúzar's 0.0001, a Macro figure: a simulation's noise sets a floor that is not measured.

`iterateMsa` (`src/project/dynamic_assignment.*`) is the pure loop behind a cost provider; `runDynamicAssignment`
(`dynamic_assignment_loop.*`) drives it with real runs.

## 5. The route-costs file

```json
{ "format": "MultraRouteCosts", "version": 1, "notValidated": true,
  "provenance": { "project": "<file name only>", "seed": 42, "maxIterations": 20, "gap": 0.05,
                  "tool": "<MULTRA version>" },
  "converged": true, "iterations": [ { "n": 1, "delta": 0.21 }, … ],
  "decisions": [ { "id": "rd-1", "cells": [
      { "interval": 0, "start": 0, "end": 900,
        "choices": [ { "entry": 0, "weight": 0.6, "cost": 1320.0, "count": 600 }, … ],
        "censored": 0, "freeFlowFilled": [] },
      { "interval": "default", … } ] } ],
  "skipped": [], "notes": [ … ] }
```

A Meso file adds `"level": "meso"` and has no `seed` (D550). No path beyond the file name is written (privacy).

**Reading it back:** `--route-costs FILE` with `--project` (a single run or `--seeds`; any other mode and `--compare` refuse it) replaces
each listed cell's flows with its weights: the default cell sets each entry's `relativeFlow`, interval k sets `intervalFlows[k]`, and a
cell the file omits keeps the project's flows. A run without the flag keeps its bytes.
- **`ROUTE_COSTS_STALE`** at `decisions[d]` when the decision is missing, or its entry count or an interval's bounds differ; at `level`
  when the file is another level's. The structure is the staleness key: the CLI has no content hash.
- **`ROUTE_COSTS_INVALID`** at its path: a wrong format or version, a weight that is negative or not finite, a cell whose weights sum to 0,
  or a 0 weight in a `default` cell (an entry's whole-period flow must be > 0, `INVALID_SHARE`). From a positive start MSA never writes one.

## 6. CLI

`--project P --dynamic-assignment OUT [--meso] [--iterations N] [--gap G] [--seed S]`, alone like `--macro` apart from `--data-dir`. It refuses an existing OUT before
running, prints one stderr line per iteration (`dynamic assignment: iteration n, delta d`), and writes OUT. When it stops unconverged it adds
`dynamic assignment: not converged after N iterations (delta d)` and still exits 0, so a batch is not broken. A refusal prints
`MULTRA: CODE: path` lines and exits 1.

## 7. Hand values and rows

**(a) Ortúzar Example 10.6, the pure loop:** costs `10 + 0.02 V` (town) and `15 + 0.005 V` (bypass) in minutes, 2000 vehicles, all on town
at first.

| n | town | bypass | c town | c bypass | δ |
|---|---|---|---|---|---|
| 1 | 2000 | 0 | 50 | 15 | 2.333333 |
| 2 | 1000 | 1000 | 30 | 20 | 0.25 |
| 3 | 666.667 | 1333.333 | 23.333 | 21.667 | 0.025641 |
| 4 | 500 | 1500 | 20 | 22.5 | 0.09375 |
| 5 | 800 | 1200 | 26 | 21 | 0.095238 |
| 6 | 666.667 | 1333.333 | 23.333 | 21.667 | 0.025641 |
| 7 | 571.429 | 1428.571 | 21.429 | 22.143 | 0.023810 |
| 8 | 750 | 1250 | 25 | 21.25 | 0.066176 |
| 9 | 666.667 | 1333.333 | 23.333 | 21.667 | 0.025641 |
| 10 | 600 | 1400 | 22 | 22 | 0 |

They equal the book's printed table (which rounds row 7 to 572 / 1428). Iteration 10 is Example 11.1's equilibrium.

**(b)** is §13's fixture. Rows DA1–DA3 are in `dynassign`, DA4–DA6 and DA9 in `dynassignrun`, DA7–DA8 in `dynassignloop`, DA10–DA13 in
`dynassignplaced`, DA14–DA17 in `dynamic-assignment-ui`. Each first asserts that its forcing worked.

| Row | Asserts |
|---|---|
| DA1 | The pure loop on (a) reproduces every row's flows to 1e-9 and stops at n = 10 with δ = 0 (`converged`); with `maxIterations` 9 it stops unconverged at δ 0.025641 |
| DA2 | δ by hand on a three-choice cell, censored vehicles counted, free-flow-filled choices weightless |
| DA3 | The update: an exact tie splits evenly; the weights at n = 2, 3, 4 are 1/2, 1/3, 1/4 steps; the written weights are the last run's |
| DA4 | On the four-leg's West approach with two intervals, each cell's cost equals the mean `travelTime` of its arrived vehicles, recomputed from the raw events, with the cell by `scheduledTime` |
| DA5 | An empty choice is filled with its free-flow time and listed; δ ignores it |
| DA6 | A vehicle still running at the end is counted with its elapsed time and in `censored` |
| DA7 | (b) converges within 20 runs at δ ≤ 0.05, from a first run with δ > 0.05 |
| DA8 | Two loops on (b) give identical bytes; `maxIterations` 2 with gap 0 writes `converged: false` and the stderr line, and returns normally |
| DA9 | File round trip; each STALE and INVALID case at its path; refusals of §2; a project run without `--route-costs` keeps its bytes |
| DA10 | A decision placed on the four-leg West upstream Link with entries through and left, both populated. Each entry's cost equals the mean arrival `travelTime` grouped by the arrival route's last Link, to 1e-9 |
| DA11 | The same decision at `position` 50 m. Each entry's cost equals the mean of arrival − that vehicle's `RoutingEvent` time, with the cell by passage time, to 1e-9 |
| DA12 | Refusals at their paths: two entries with one final object; a positioned decision on Meso ([MESO_ASSIGNMENT](MESO_ASSIGNMENT.md) §10) |
| DA13 | The loop over the placed decision repeats byte for byte; `maxIterations` 2 is flagged |
| DA14 | The page exists at the Micro level; a run of (b) shows δ rows equal to `runDynamicAssignment`'s, and cells equal to its file's |
| DA15 | Apply is one Undo step; afterwards the decision's shares equal the result's weights; Undo restores 19 : 1; the saved schema is unchanged |
| DA16 | An edit after the run makes it stale and turns Apply off; a project with no decision shows `DYNAMIC_ASSIGNMENT_INVALID` in the note |
| DA17 | Meso on the M11.5 fixture runs, with the seed disabled; Cancel before iteration 2 stops cancelled, with Apply off |

## 13. The two-route fixture

`fixture::twoRoute()` (`tools/two_route_network.hpp`), drawn before any run.

- **Geometry:** left-hand traffic, one 3.5 m lane everywhere. Origin (0, 0) → (100, 0). Short route (110, 0) → (400, 0), with a fixed-time head
  1 m before its end: cycle 60 s, green 20 s, amber 3 s. Long route (110, 10) → (150, 150) → (350, 150) → (390, 10), about 490 m,
  unsignalised. Both join the start of the destination, (410, 0) → (600, 0), so their order is derived (M3.1).
- **Demand:** one car input of 900 veh/h over 0–900 s, with a 300 s cool-down. The signal passes about 630 veh/h, so the equilibrium is
  interior.
- **Decision:** one unplaced decision {short, long} at 19 : 1. A 1 : 1 start is already within the gap and exercises no step, and 1 : 0 cannot
  be authored.
- **DA7 asserts the stopping rule alone.** A bound on the two costs' difference contradicts it: δ ≤ 0.05 at shares near ½ allows about 10 %.

**Observed at seed 42,** simulated and not validated. The one step from 19 : 1 happens to land inside the gap, so this is no measure of MSA's
speed.

| n | δ | short (s, vehicles) | long (s, vehicles) |
|---|---|---|---|
| 1 (19 : 1) | 0.8103 | 170.42 (216) | 92.04 (11) |
| 2 (0.475 : 0.525) | 0.0108 | 70.19 (111) | 68.68 (116) |

## 15. Placed and positioned decisions (D551)

`RoutelessDemand::expand` tags each runtime route with family names, kept as `RunSnapshot::routeFamilies`; `decisionFamilyName` gives the
name of entry k:
- **without a position:** `<decision>><final object of the entry's chain>`. Entries to the same object share a family and the walk cannot tell
  them apart, so such a decision cannot choose between routes to one destination. Use a positioned decision (Micro) or an unplaced one (Micro
  and Meso);
- **positioned:** `<decision>>route-<k>`.

A vehicle that never reaches a positioned decision's line has no cost for it. Lane changes stay inside one authored route (D95), so an
unplaced decision's origin does not change on the way.

## 17. The Dynamic assignment Results page (D552)

`editorResultsTabDynamic` (`src/shell/dynamic_assignment_panel.*`), at the Micro level after Nodes, left out of the strip in a project with no
routing decision.

- **Settings:** level (Micro, Meso), iteration cap, gap, and seed (default 42; disabled for Meso, which ignores it).
- **Run** works on a worker with a copy of the document and never edits it. **Cancel** is asked before each iteration (`keepGoing`): the page
  shows the iterations done, says so, and leaves Apply off.
- **The note** says converged, or capped with δ, or the refusal's codes and paths, and carries the not-validated marker.
- **Two tables:** n and δ; and decision, cell, entry, weight, cost (s), count, censored, free-flow filled. Copy and Export give both as marked
  CSV.
- **Apply weights** is one History step through `applyRouteCosts`. It is on only for a finished run of the document as it is now: any History
  change marks the result stale and turns it off. No schema changes.
- **Save route costs…** writes §5's file.
