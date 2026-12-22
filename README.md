# MULTRA

[![Package binaries](https://github.com/Warissakorn/multra/actions/workflows/package.yml/badge.svg)](https://github.com/Warissakorn/multra/actions/workflows/package.yml)

**MULTRA — Multi-Level Traffic Analysis.** One road network and one demand, analysed at three
equally weighted levels — **microscopic, mesoscopic and macroscopic** — with analytical (HCM 7)
junction capacity on the Node beside them, in its own **C++20 engines, link-based network model
and Qt 6 Widgets desktop interface** ([purpose](docs/PROBLEM.md), D378). The Micro level is built
to the modelling surface PTV Vissim users already know; the integrated model takes Aimsun Next as
its reference. Each level aims at the delay, queue and volume output that traffic studies need. The owner chose the name in D284. The project was called TrafficSim before;
project files keep `"format": "TrafficSim"` so that every saved file still opens.

`multra-desktop` opens the Network Editor:
- Links, Connectors and turn pockets, drawn on an aerial image or an OpenStreetMap background.
- Routes, vehicle inputs, routing decisions, fixed-time signal controllers, conflict areas with
  priority and Stop/Yield, queue counters and travel-time sections.
- Zones, OD matrices and capacity-limited parking lots.
- Run, Pause, Step and Reset on the same canvas; Results with per-movement delay, queues, section
  LOS, multi-seed batches with 95 % confidence intervals and scenario comparison, exportable as CSV.
- A Behaviour Lab window for tuning driving behaviour on a test circuit.

## Driving behaviour on road sections

Every frame below is the editor's own Run view, recorded from the shipped example projects with
`tools/readme_gif.py` ([scenes](docs/media/readme-scenes.json), seed 42). Where a caption says that
demand or the road differs, the scene list holds the change. Results are not yet validated (see the
marker below).

**Overtaking** (`lane-change-lab`, two-lane Link). The view moves with a slow truck in the kerb lane. A faster car comes up behind it, pulls out, passes and moves back to the kerb lane in front, after SUMO's LC2013 model ([OVERTAKING_INCENTIVE](docs/reference/OVERTAKING_INCENTIVE.md)). 2.5 times real time.

<img src="docs/media/overtaking.gif" alt="Fast cars overtake slow trucks and return to the kerb lane" width="100%">

**Lane drop** (`lane-change-lab`, with heavier demand, a shorter approach and one lane after the drop). The lower lane ends. Its vehicles change one by one into gaps in the lane that goes on, which its drivers open by cooperative braking. 2.5 times real time.

<img src="docs/media/lane-drop.gif" alt="Vehicles in the ending lane merge before the lane drop" width="100%">

**Signalised junction** (`four-leg-signalised`). The west approach's queue waits at red, discharges at green with start-up delay and stops again; the east approach goes next. Turning traffic uses the right-turn pockets. Four times real time.

<img src="docs/media/signal-junction.gif" alt="Queues form at red and discharge at green at a four-leg junction" width="100%">

**Motorcycles in a signal queue** (`motorcycle-lab`, with twice the motorcycles). Riders filter between the stopped cars to the stop line, share the lane there and pull away first at green ([MOTORCYCLES](docs/reference/MOTORCYCLES.md)). Three times real time.

<img src="docs/media/motorcycles.gif" alt="Motorcycles filter between queued cars to the stop line" width="100%">

**Priority T-junction** (`t-junction-priority`, with twice the minor-road demand). The minor road gives way: its queue waits at the line while the major stream passes, then its vehicles enter one after another when a gap opens. 2.5 times real time.

<img src="docs/media/priority-junction.gif" alt="A minor-road vehicle waits for a gap in the major stream" width="100%">

The controls are in English and Thai, with a bundled Noto Sans Thai font. Milestone status and
gates are in [`docs/ROADMAP.md`](docs/ROADMAP.md); what is next is in [`docs/NEXT.md`](docs/NEXT.md).

The supplied Link, Connector and Network Editor target specs are retained in
[`docs/specs/`](docs/specs/README.md), with a [code audit](docs/audits/SPEC_AUDIT.md). These documents
are not claims of Vissim parity.

**Not yet validated:** the default longitudinal model is a reduced Wiedemann-inspired prototype;
W74 is selectable and uncalibrated; nothing is a calibrated Vissim equivalent. Movement delay is
completed-trip delay, including source waiting and acceleration — **not HCM control delay** — and
LOS letters come from section delay with the same not-yet-validated marker.

## Build and run

Requires a C++20 compiler, CMake 3.24+, Ninja and nlohmann/json 3.11+.
The desktop additionally requires Qt 6.4+ Widgets/Network and PROJ (Qt Test when tests are enabled).
There is no Node.js, npm, browser, Python or server dependency in the application.

Ubuntu 24.04 development setup:

```bash
sudo apt-get install g++ cmake ninja-build nlohmann-json3-dev qt6-base-dev libproj-dev
cmake --preset desktop
cmake --build --preset desktop
ctest --preset desktop
./build/desktop/bin/multra-desktop
```

Windows instructions for Qt/Visual Studio and dependency paths are in
[`docs/BUILDING.md`](docs/BUILDING.md). Qt must match your compiler and architecture.

Headless build, with **no Qt dependency**:

```bash
cmake --preset headless
cmake --build --preset headless
ctest --preset headless
./build/headless/bin/multra-cli 42
cmake --build build/headless --target check
```

Data is copied beside the executables at build time. Both programs can start from a
different working directory. For a custom data installation use `--data-dir <directory>`;
for another M0 fixture use `--scenario <file.json>`. The desktop accepts `--language th`.
See [`tools/README.md`](tools/README.md) for all CLI and developer-tool commands.

To let an AI control the visible editor, launch `multra-desktop --automation multra-ai`
and send JSON commands with the compiled `multra-control` tool. See
[desktop automation](docs/reference/DESKTOP_AUTOMATION.md) for the Windows PowerShell
workflow, document edits, playback, results and screenshots. Updated binaries are required.

### Prebuilt binaries from CI

`.github/workflows/native.yml` builds and tests every push and pull request.
`.github/workflows/package.yml` produces downloadable builds for manual testing: open
**Actions → Package binaries → Run workflow** (or push a `v*` tag), then download the
`multra-linux-x86_64` or `multra-windows-x64` artifact. Each archive contains
`bin/multra-desktop`, `bin/multra-cli`, `bin/multra-control`, the `data/` catalogs and a `RUN.txt`.
The Windows build bundles its Qt runtime; the Linux build needs Qt 6 Widgets installed
(`sudo apt install libqt6widgets6`). These are unsigned test builds, not a release
installer — M7 owns installation.

## Implemented

| Part | Entry point | Behaviour |
|---|---|---|
| Simulation core | `src/core/simulation.hpp` | Fixed stepping, seeded arrivals, prototype or W74 car-following, fixed-time signals with amber, parking lots, conflict-area and merge right-of-way, commitment at waiting lines, mandatory lane changes with cooperative braking. Imports nothing. |
| Network and demand model | `src/model/` | Links, lanes, Connectors, routes, inputs, routing decisions, signal controllers, conflict areas, queue counters, sections, zones, OD matrices and parking lots, compiled into core inputs |
| Project files | `src/project/` | Strict load and save of `*.traffic.json` (reads schemas 1 to the latest and writes 17 to the latest by feature; `kLatestSchema` in `src/project/document.hpp`) and M0 scenario JSON, validation, movement evaluation and its CSV |
| Evaluation | `src/eval/` | Per-movement delay, approach queues, section delay/LOS, discharge and lot reports from one run's event stream |
| Batches | `src/runner/` | Independent seeds in parallel, 95 % CI aggregation and scenario comparison |
| Macro four-step model | `src/macro/` | Trip generation, gravity distribution, logit mode choice and multi-class Frank–Wolfe assignment, run singly or as a stored procedure (M10, gate open). Imports nothing. |
| Meso loading | `src/meso/` | Link-transmission loading of the whole run's demand, with signals as capacity and spill-back (M11, gate open). Imports nothing. |
| Analytical junction capacity | `src/analysis/` | HCM 7 Ch. 19 lane-group capacity, control delay, LOS and back of queue on a Node (M13, gate open). Analytical, not simulated. Imports nothing. |
| Desktop | `src/shell/`, `src/editor/` | The Network Editor, Run view, Results tab and Behaviour Lab, in English and Thai |
| CLI | `tools/run_simulation.cpp` | One seeded run, `--seeds` batches or `--compare` of a scenario or project; `--macro`, `--procedure`, `--meso` and `--node-analysis` for the other levels; summary JSON, optional events and `--csv` |

Validation against field data is M6 and has not passed; every result carries the not-yet-validated
marker. Read [`docs/reference/SIMULATION.md`](docs/reference/SIMULATION.md) for numerical behaviour.

## Migration evidence

The TypeScript baseline remains in Git at
[`70383db`](https://github.com/Warissakorn/multra/commit/70383db6ab884c718baef97a8ab81292fdc9d1b0).
The C++ tests compare four baseline seeds: all non-movement events and complete state
checkpoints every 10 simulated seconds, with a 1e-7 absolute tolerance on physical values.
Same-build C++ replay compares the full event stream exactly.

`multra-cli 42` (D159 seeding): 180 seconds, **45 completed, 1 active, 0 pending**, 1 safety
clamp, mean completed-trip delay **31.75870154816726 s**. The TS baselines replay under the old
seed mapping (`SeedStart::raw`). This is a regression fixture, not
scientific validation or a performance benchmark. See [`docs/reference/MIGRATION.md`](docs/reference/MIGRATION.md).

## Project map

AI development starts at [AGENTS.md](AGENTS.md); read only the task-specific context
selected by the documentation map.

[`docs/README.md`](docs/README.md) lists every document by purpose. The ones to read first:

| Document | Purpose |
|---|---|
| [`docs/NEXT.md`](docs/NEXT.md) | The one live to-do |
| [`docs/PROBLEM.md`](docs/PROBLEM.md) | Audience, scope and why this owns an engine |
| [`docs/PRINCIPLES.md`](docs/PRINCIPLES.md) | Correctness and working rules |
| [`docs/ARCHITECTURE.md`](docs/ARCHITECTURE.md) | Modules, dependencies and contracts |
| [`docs/ROADMAP.md`](docs/ROADMAP.md) | Milestones M0–M14, their status and acceptance gates |
| [`docs/PROGRESS.md`](docs/PROGRESS.md) | Session log and the decision record |
| [`AGENTS.md`](AGENTS.md) | Shared working instructions for humans and AI tools |
| [`CLAUDE.md`](CLAUDE.md) | Claude entry point, pointing to the shared instructions |

## Native network editor

Launch `multra-desktop --language th`; the editor is what the application opens. The Network Objects sidebar provides Links, Connectors,
Routes, Vehicle inputs and Signal heads. Ctrl+right-drag creates links and connector
lane ranges; the Objects dock has demand and signal-program editing actions.

Draw a network, add a route and vehicle input, then Run (F5) in the editor. Step (F6),
Reset, seed and playback speed operate on one explicit document revision. Successful
edits invalidate that run. Save/Open preserves geometry, demand, embedded images,
levels and display types; locked recovery copies protect unsaved work.

See [the editor guide](docs/reference/NETWORK_EDITOR.md) for controls and file semantics. M1's acceptance
record is [`docs/plans/M1_ACCEPTANCE.md`](docs/plans/M1_ACCEPTANCE.md). Accepting the editor does not close M0
plausibility or engine validation.

Map → **Map background settings** adds an OSM background using a fixed UTM
reference; the ordinary Canvas gestures pan/zoom it with the roads. See the
[map contract](docs/reference/MAP_BACKGROUND.md) for study extent, accuracy and
cache/network limits.

## License

Copyright (C) 2026 Warissakorn.

MULTRA is free software: you can redistribute it and/or modify it under the terms of the
[GNU General Public License](LICENSE) as published by the Free Software Foundation, either
version 3 of the License, or (at your option) any later version. It is distributed WITHOUT ANY
WARRANTY; see the License for details. The licence covers the program, not the results a user
produces with it.

Commits up to `2053141` (2026-10-20) were published under the MIT License and stay available
under it. Qt (with the third-party code inside it), PROJ, nlohmann/json, libthai, the code adapted
from SUMO and the bundled Noto Sans Thai font keep their own licences; see
[THIRD-PARTY-NOTICES.md](THIRD-PARTY-NOTICES.md) (D285, D844). Every build installs the licence, the
notices and the texts in [`licenses/`](licenses/), and the program shows them under
**Help → About MULTRA**.
