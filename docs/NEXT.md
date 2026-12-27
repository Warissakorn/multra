# NEXT — what a session does first

The single live to-do, **open items only**. Rewrite it at session end; `multra-check-docs` fails past 10,000 characters.
Gates are in [ROADMAP](ROADMAP.md); what shipped is in [PROGRESS](PROGRESS.md) and the
[decision index](decisions/README.md); the whole file before the last cut is
[NEXT-state-2026-12-27](archive/NEXT-state-2026-12-27.md).

## Now

**Milestone: M4.1, actuated signals.** Its code is in (D853–D870). What closes M4 is the owner's timing-sheet exercise,
[L2](plans/OWNER_SITTING_WINDOWS.md#l--detectors-and-actuated-signals-m41-d853d861).

1. **Package.** #201 ([run](https://github.com/Warissakorn/multra/actions/runs/52058674134), `9d7e1698`) is #200 plus D882
   (a run and an edit in about half the time). When both jobs and the early sanitizer have passed, name it in the
   [Windows sheet](plans/OWNER_SITTING_WINDOWS.md#package-for-the-next-sitting) in place of #200 and tell the owner.
2. **While L2 waits,** take work from *Open without the owner* below, one topic at a time.
3. After L2: the owner chooses the next milestone.

## Waiting on the owner

The lists are [OWNER_SITTING](plans/OWNER_SITTING.md) and its [Windows sheet](plans/OWNER_SITTING_WINDOWS.md), which holds the
order: L2 → I.5 → B48 → F15, M1 → G1, H1 → C12, I.2. What each one holds up:

| Item | What waits on it |
|---|---|
| L2 | The M4 gate |
| I.5, the UTDF file in Vistro | M13 and M14; the Vistro median patch, also on Vistro's link numbering |
| B48, the Study periods table | Moving the other object tables to it (D525) |
| A3 and B4, a real study's counts and image | M5.7 and the M5 gate |
| B26, B29 | Hybrid meso–micro; the Road-model follow-ups |
| Boyles et al. 2025, the owner's copy (D315) | M11's benchmark, its only open gate item |
| inD (the owner applies at its site), or other independent field data | M6's calibration; weaving times and capacity |
| *Go* on slice D of the canvas ([CANVAS_STYLE](plans/CANVAS_STYLE.md)) | That slice |
| The verdict on lag and Run in the urban corridor (D881, D882) | Whether zoom needs more work |

**Asked in chat, not answered:** fill the white gaps between Connectors in template-made junctions only? D460 keeps the holes.

**On GitHub:** the owner makes `Native C++` a required check before merging to main.

## Open without the owner

**Large networks ([NETWORK_CAPACITY](reference/NETWORK_CAPACITY.md)).** Two costs still grow with the network: each zoom step
redraws everything, and each edit checks the whole document.

**Editor.**
- `EditorWindow` keeps the Objects dock, Problems and the Results tables; every tab of authored objects is a panel
  (D685–D701). `NetworkTables` holds its no-echo rule twice (`syncing_` and the signal blockers); dropping one is a small
  decision of its own.
- If the UI sweep's watchdog reports "no progress … at start-up", start at `recoverDialog(true)`: it may be offering a
  sibling scale's draft (D694, seen once).
- The sweep reaches every dialog that needs no run, map, study area or automation server
  ([UI_GEOMETRY §5](reference/UI_GEOMETRY.md)).

**Engine (Micro).**
- **Priority rules** see only their conflict segment and one segment upstream (D732,
  [RULE_LOOKBACK §8](reference/RULE_LOOKBACK.md#8-reopened-g1r-1-one-segment-upstream-d731)): a known limit.
- **Clamps:** what is left per run is in [coarse-dt-clamps](evidence/coarse-dt-clamps.md). Reopen only with new data.
- **Startup lost time** is 0.72–0.95 s against S1-g's 1.79 s (D744): no reaction at green. A `reactionTime` value needs a
  citation (D178).
- **Speed:** measure with callgrind and event hashes ([ENGINEERING_NOTES](reference/ENGINEERING_NOTES.md)). `stepSimulation`'s
  phase 1 is one body (D495); split it only with callgrind before and after.

**Levels.**
- Macro: whether the Furness target and cap become a setting is open since D1 of [TRIP_DISTRIBUTION](reference/TRIP_DISTRIBUTION.md).
- Meso: priority at a Node waits on Brilon and Wu (2001). Meso and UTDF refuse an actuated controller
  ([SIGNAL_ACTUATION §10.5](reference/SIGNAL_ACTUATION.md)).
- Project schema (D558–D636): every root feature is mapped up to `procedures`; the next slice is the owner's pick.

**Docs, second round (D884), once the owner has seen [READINESS](reference/READINESS.md), the pilot:** merge each contract's "as implemented"
sections into its rules, checked against the code, and keep section numbers that code cites. Start with the five `*_IMPLEMENTED` files, then
NODES and NODE_ANALYSIS; then shorten ROADMAP's M2 and M3.

**User guide:** no Thai edition (D502).

## Ask first

These were weighed and left; each starts only on the owner's word.

- Sorting tables by header click, and cell selection in one-object lists (D490).
- A routing decision on a weave ([WEAVING_FIXTURE](reference/WEAVING_FIXTURE.md)).
- A passing-speed rule for riders, to end the clamps of the motorcycle lab's scenes 1–2
  ([MOTORCYCLE_LAB §4](reference/MOTORCYCLE_LAB.md)), and picking bodies by segment to cut the lateral switch's cost (D750, D753).
- Lane position and W74 keys for riders, and M3.7.1, lane parking (D763).
- More tuning of the [Ratchada study](../studies/ratchada-latphrao/README.md) (D544).
- Lateral and gap seeking beyond D458, closed by the owner.

## Standing facts

- **Windows CI builds without precompiled headers.** After including a header whose type is used whole, and before a Windows
  package, run `python3 tools/check_no_pch.py build/desktop` (about 10 minutes).
- **M0 is closed** (D369). A change that moves `multra-cli 42` reopens it.
- **`types.hpp` includes `state_types.hpp`** (D853), so every core user rebuilds on either.
- **Four-leg example in a test:** a test that needs `four-leg-signalised` without its cool-down clears it with
  `changeEvaluationPeriod(d, 0, std::nullopt, 0)` ([shipped projects](../data/projects/README.md)).
- **Generated geometry differs by platform in the last bit** (D880, D881): compare it to a micrometre, and test a committed file by
  loading it, not only by building it again.
