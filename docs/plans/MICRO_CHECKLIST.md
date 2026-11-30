# Micro engine change checklist

What to check, in order, before, during and after a change to the Micro simulation
(`src/core/` and what compiles into it). Written 2026-11-30 at the owner's request
("เขียนสิ่งที่ต้องตรวจสำหรับพัฒนา Micro Simulation"). It collects rules that already exist and
links to where each one lives; when this list and its source disagree, the source wins and this
list is fixed. It holds no status: open engine items are in [NEXT](../NEXT.md#engine-micro), gates in
[ROADMAP](../ROADMAP.md). The stages are [DEV_PIPELINE](DEV_PIPELINE.md)'s.

## 1. Before writing code

- [ ] **Sort the change** ([DEV_PIPELINE](DEV_PIPELINE.md) stage 0). A question is answered with
      measured numbers. A change to engine behaviour goes through a contract first (§2).
- [ ] **Read the path:** [AGENTS](../../AGENTS.md), [NEXT](../NEXT.md), the Engine row of
      [the task map](../README.md#read-by-task), [`src/core/README.md`](../../src/core/README.md)
      and the contract its file row names. [SIMULATION](../reference/SIMULATION.md) holds the
      step, determinism and results semantics.
- [ ] **Check the do-not-retry list** in
      [ENGINEERING_NOTES](../reference/ENGINEERING_NOTES.md#do-not-retry-without-a-new-measurement).
      An idea already measured and reverted comes back only with a new measurement.
- [ ] **Settled choices stay settled** without new evidence: mitered `offsetGeometry` (D23), the
      reverted M1.17 mouth wedge, the closed lateral and gap-seeking work (D444–D458). Read
      [PRINCIPLES](../PRINCIPLES.md) before arguing with one.
- [ ] **One system per session.** If the change touches two behaviours, it is two changes.

## 2. Contract and sources (engine behaviour only)

- [ ] **Sources first.** Every new default or parameter value carries a citation (for
      `reactionTime`, D178). Cite only book pages actually read ([BOOKS](../reference/BOOKS.md)).
      No shipped preset without a citation.
- [ ] **Write the contract** in `docs/reference/`: implemented behaviour, planned behaviour and
      acceptance rows kept apart, with the verification platform and date
      ([docs README](../README.md#keeping-this-tidy)). Index it in
      [reference/README](../reference/README.md) in the same commit.
- [ ] **Measure every option** with temporary patches and probes before the owner chooses; use
      callgrind when the hot path moves. **The owner chooses**, not the session.
- [ ] **Acceptance rows take the next free BA id**, and the tests named for a row stay in one test
      group (D585).
- [ ] **Interface first:** the functions other modules will call, so a later session can build
      against them without reading the insides.

## 3. While coding in `src/core/`

- [ ] **`core/` imports nothing:** no Qt, JSON, file I/O, model types or wall clock; only its own
      headers and the reviewed standard headers (`multra-check-architecture`).
- [ ] **Determinism:** no unordered iteration, threads, `rand`, or fast-math. Random draws come
      only from the seeded RNG in `SimState`, in an explicit order; per-input streams follow
      [INPUT_STREAMS](../reference/INPUT_STREAMS.md).
- [ ] **Decisions read the pre-step snapshot,** so no result depends on the order vehicles are
      visited ([core README](../../src/core/README.md#dependencies)).
- [ ] **New behaviour is off by default** behind its key or switch, and with it off the step is
      unchanged to the bit.
- [ ] **Content is data:** vehicle types, presets and thresholds go in `data/`, not code.
- [ ] **Files stay at 500 lines or fewer.** The first engine slice that edits `Vehicle` or
      `SimState` splits `types.hpp` and measures the rebuild before and after (NEXT, standing facts).
- [ ] **Units** are metres, seconds, m/s and m/s². Simulation time is integer ticks.
- [ ] **Authored routes name Links and Connectors, never lanes;** a disconnected route reports
      `UNSUPPORTED_ROUTE_TOPOLOGY` and Run refuses it (AGENTS, model invariants).
- [ ] **Safety clamps are reported, not hidden:** keep the buffer, D50's setback, the maximum
      deceleration and genuine emergency reporting
      ([ENGINEERING_NOTES](../reference/ENGINEERING_NOTES.md#session-work-without-the-owner--details)).
- [ ] **Every new header gets a row** in `src/core/README.md` (`multra-check-docs` fails otherwise).

## 4. Tests

- [ ] **Rows first,** each with a check that forces the failure. **Assert that the forcing worked
      before asserting the consequence,** and never force with a platform-specific mechanism
      (AGENTS, project-specific rules).
- [ ] **A new test group is added to `MULTRA_TEST_GROUPS`** in `cmake/model_tests.cmake`, or
      `all-model-tests` fails (D70).
- [ ] **TS baselines are never regenerated** to make a port pass: they compare at 1e-7 on physical
      values and exactly on ids, ticks, counts and categories
      ([SIMULATION](../reference/SIMULATION.md#determinism-snapshots-and-events)).
- [ ] **Lane-change work iterates in the lane-change lab first**
      (`data/projects/lane-change-lab.traffic.json`, group `lanelab`, D98).
- [ ] **Before/after comparisons of one movement use at least 40 seeds** (42–81, D88).

## 5. Local ladder before commit

[DEV_PIPELINE](DEV_PIPELINE.md) stage 3. Report any tool that was unavailable or any check that
failed, with its output.

- [ ] (a) The touched test groups, in seconds.
- [ ] (b) The touched groups under the sanitizer when tests were added or edited:

```bash
cmake --preset sanitizer
```

```bash
cmake --build --preset sanitizer
```

```bash
ctest --preset sanitizer -R '<group>'
```

- [ ] (c) `check`, which runs the architecture, file-size and docs checks:

```bash
cmake --build build/desktop --target check
```

  Use `build/headless` without Qt, and do not claim desktop verification from it.
- [ ] (d) **`multra-cli 42` byte-identical** to the build before the change whenever `core/`
      moved. A change to its output reopens M0 (D369); a change that is meant to move it says so.
- [ ] (e) **Event hashes identical** on every shipped project that runs and the counted study,
      seeds 42 and 43, for a change meant to keep results ([ENGINEERING_NOTES](../reference/ENGINEERING_NOTES.md)).
- [ ] (f) **Hot path:** callgrind before and after on the study, M2.6 and the `48 900` benchmark,
      same compiler, Release `-g1`. A few percent is resolved with callgrind, not the clock;
      benchmarks are not in `check` and are re-run before a number is repeated (D31).
- [ ] (g) After adding an include of a header used whole, `python3 tools/check_no_pch.py build/desktop`
      (Windows CI builds without precompiled headers).

## 6. Claims and record

- [ ] **Never claim fidelity that has not been measured.** The "not yet validated" marker stays
      until M6 passes; W74 and the prototype are not validated, W99 is not composed into the tick.
- [ ] **Completed-trip delay is not HCM control delay or LOS** ([SIMULATION](../reference/SIMULATION.md#evaluation-and-extension-points)).
- [ ] **"Verified" says where:** Linux only unless Windows CI or the owner checked it. No session
      closes a milestone gate; merged code is not a passed gate.
- [ ] **Record:** a RECORD row with its index line, a PROGRESS entry (or a bullet for a small
      change, D682), NEXT rewritten when an item opens or closes, and the Windows sheet when the
      owner must look ([AGENTS](../../AGENTS.md#session-end)).
- [ ] **Build green before commit,** or reverted to the last green commit with what was tried
      written down.

## 7. After push

- [ ] `early (sanitizer)` passes on the `claude/**` push; the full `native.yml` matrix passes on
      the pull request ([DEV_PIPELINE](DEV_PIPELINE.md) stage 5).
- [ ] One pull request per topic; the owner merges.
