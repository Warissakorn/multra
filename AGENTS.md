# MULTRA

Standing orders for anyone, human or model, working in this repository. The user's current instruction outranks
everything here; without one, follow [NEXT](docs/NEXT.md) in the owner's order.

MULTRA (Multi-Level Traffic Analysis) is a traffic simulator for engineering studies, with its own Micro, Meso and Macro
engines in C++20 and a Qt 6 desktop (D15, D38). The licence is GPL-3.0-or-later (D285); a CLA comes before any outside contribution.

## A session

1. **Read [NEXT](docs/NEXT.md),** then the row for your task in [the reading map](docs/README.md#read-by-task). It names the
   contract and the code to open.
2. **Read the contract, the `README.md` of each `src/` module you touch, and the decisions the contract cites.** Look up a
   decision by its id: `grep -hn 'id="d123"' docs/decisions/RECORD*.md`. Done when you can say which rule
   and which acceptance rows your change touches.
3. **Take one topic at a time,** each finished and in its own commits before the next.
4. **Write the interface first,** then failing tests, then the smallest version that passes. An engine behaviour that is
   new, or has more than one defensible option, needs a contract with measured options and the owner's choice before code; a
   fault with one right answer starts from the test that fails on it
   ([DEV_PIPELINE](docs/plans/DEV_PIPELINE.md) has every stage and its gate).
5. **Check** ([commands](#commands)): the touched test group first, `check` before the commit. Report each check that failed or
   could not run, with its platform: a green Linux run says nothing about Windows, and a headless build nothing about the desktop.
6. **End the session** ([below](#session-end)) when the topic is done.

Read first, when the case arises: [ARCHITECTURE](docs/ARCHITECTURE.md) before adding a system or a module dependency,
[PROBLEM](docs/PROBLEM.md) before proposing a feature, [PRINCIPLES](docs/PRINCIPLES.md) before arguing with a choice,
[ENGINEERING_NOTES](docs/reference/ENGINEERING_NOTES.md) before optimising, caching or quoting a measurement,
[BOOKS](docs/reference/BOOKS.md) before citing a textbook.

## Commands

```bash
cmake --preset desktop
cmake --build --preset desktop
ctest --preset desktop
cmake --build build/desktop --target check
./build/desktop/bin/multra-check-docs .
./build/desktop/bin/multra-check-file-sizes .
```

`check` builds every executable and runs every test. Use `--preset headless` when Qt is unavailable
([BUILDING](docs/BUILDING.md)). If a clean checkout fails, fixing that comes before any feature.

## Hard rules

Cited across the docs by these numbers. The reasoning is in [PRINCIPLES](docs/PRINCIPLES.md); rule 5's is D7.

1. **`core/` imports nothing** but its own headers and the reviewed standard ones: no UI, I/O, JSON, model type or wall clock.
2. **Runs are reproducible.** Same scenario, seed, engine and toolchain give the same trajectory: ordered iteration, seeded
   randomness and thread-independent arithmetic in `core/` and `eval/`.
3. **One source of truth.** If two places need a value, move the boundary instead of syncing them.
4. **Claim only measured fidelity.** Until M6 passes, every results screen carries the "not yet validated" marker.
5. **Content is data, not code.** Vehicle types, behaviour presets and LOS thresholds live in `data/`.
6. **Code files stay at or under 500 lines,** split along a seam; joining lines to fit is not a split. A doc is warned about at 500 and
   fails at 800.
7. **The build stays green.** If it cannot be made green, revert to the last green commit and record the attempt.
8. **A milestone closes on its gate, by the owner's word.** Merged code is not a passed gate. What ships incomplete is carved into a
   new numbered milestone in [ROADMAP](docs/ROADMAP.md) in the same session.

**Values need a source (D178).** A number that shapes behaviour enters with a citation you have read, flagged uncertain where it
is; an example value is labelled an example.

## Documentation authority

| Information | Its one home |
|---|---|
| Next work | [NEXT](docs/NEXT.md) |
| Everything waiting on the owner | [OWNER_SITTING](docs/plans/OWNER_SITTING.md) and its Windows sheet |
| Milestone scope, status and gates | [ROADMAP](docs/ROADMAP.md) |
| Behaviour and file semantics | The contract in [reference/](docs/reference/README.md) |
| Module boundaries; what each file holds | [ARCHITECTURE](docs/ARCHITECTURE.md); each `src/*/README.md` |
| Why something is as it is | [The decision index](docs/decisions/README.md) |
| What a session did | [PROGRESS](docs/PROGRESS.md), then the [archive](docs/archive/README.md) |
| Measurements, recipes, reverted ideas | [ENGINEERING_NOTES](docs/reference/ENGINEERING_NOTES.md), [evidence/](docs/evidence/README.md) |

Dated audits, plans and archive entries describe their own date, and a supplied specification describes a target, not what is
built. When sources disagree, the code and tests show what runs and the latest decision what was meant: record the
discrepancy, and leave an owner's gate to the owner.

## Recording work

- **A decision** is a choice between options, or a change of results, file format or rule. It gets the next D-number: one row appended
  to `docs/decisions/RECORD.md` with a shell append (what, why and evidence, in a few sentences), and one line at the top of the
  list in the [index](docs/decisions/README.md).
- **Anything smaller** (a UI fix, a test, docs) is recorded by its commit message.
- **PROGRESS** gets one entry a day: a few lines, each linking what holds the detail. At most twelve entries (D585); move older ones
  whole to the archive.
- **NEXT** is rewritten, not appended, and stays under 10,000 characters. Finished work leaves it.
- **The owner's words** are quoted verbatim, in Thai, with the date and the package. A session writes no verdict. Sort what you
  would ask with the skill in `.claude/skills/owner-check-triage` first.
- **A new doc** gets a row in its folder's README in the same commit; a new header gets a row in its module's README.
- **A contract** says what is implemented and what is not in its opening lines. Correct them in the commit that changes it.
- **A new BA row** takes the next free id; tests named for it stay in one group.
- Docs are in English; reports to the owner are in Thai.

## Session end

In order: build green, or reverted to green → NEXT rewritten so that it needs no questions → PROGRESS and decisions recorded →
commit → the outcome told to the user.

## Conventions the code does not show

**Naming**
- Screen words follow each level's reference program (Vissim's "link", "connector", "conflict area"). **Parameter names are never
  translated**, so users can find them in the project file. UI text lives in `data/locales/` only.
- The project file's `"format": "TrafficSim"` marker keeps the program's former name (D284, D286): changing it needs a schema step that
  still reads it.

**Engine and model**
- The default car-following is a reduced Wiedemann-inspired prototype; W74 and W99 are selectable. None is validated.
- Scenario JSON and editor `*.traffic.json` are different formats on purpose (D19a). A field the reader does not support fails on load
  rather than vanishing on save; a new feature is written only when used, so older files keep their schema and bytes.
- Authored routes name Links and Connectors, never lanes; `buildScenario` expands `routeLaneChains`. Run refuses a disconnected
  route (`UNSUPPORTED_ROUTE_TOPOLOGY`); authoring keeps it. What can be authored is not always what can run.
- Completed-trip delay includes source waiting and acceleration: it is not HCM control delay, and gets no LOS.
- Settled geometry reopens only on new measurements: mitred `offsetGeometry` (D23), the four-point mouth (D80). Read
  [CONNECTOR_PARITY_AUDIT](docs/audits/CONNECTOR_PARITY_AUDIT.md) before touching a Connector.
- `src/project/` never imports command or Qt types; the shell owns atomic file replacement (D16).

**Tests**
- A test that forces a failure first asserts that the forcing worked, then the consequence. Force it by a mechanism every platform has:
  POSIX permissions, root behaviour and `XDG_*` variables do nothing on Windows and macOS.
- A UI suite that builds an `EditorWindow` calls `useTestStorage()` (`tests/ui_test_storage.hpp`) after its `QApplication` (D320).
- The four TypeScript baselines replay under `SeedStart::raw` to 1e-7, used nowhere else. A port that fails them is wrong: the
  fixtures stay as they are ([MIGRATION](docs/reference/MIGRATION.md)).
- Benchmarks are outside `check`: re-run `tools/*_benchmark.cpp` before repeating a number. A harness that drives Qt pumps the event
  loop between iterations, or it times Qt's deferred work (D31).

**Editor**
- A new dialog is a free function in its own file (as `behaviour_editor.cpp`), not an `EditorWindow` member; one whose rows can grow uses
  `dialog_fit` (D318, D319).
- Read D28 before adding a cache: the one for Link geometry was measured and reverted.
