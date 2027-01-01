# UI_GEOMETRY — dialog geometry checked on Linux (contract)

Written 2026-11-27 (D678). The owner chose U1 and U2, both implemented (§5, D680).

## 1. The problem

Several owner findings were geometry that a test could have seen:
- F8: a cell editor sat 4 px right and 2 px down of a 99 × 23 cell, and was 24 px tall (D676);
- earlier F items: clipped labels and buttons at 150 %.

Linux tests check behaviour, plus `requireFitsScreen` in 13 dialog tests (`tests/dialog_fit_support.hpp`): the
dialog shrinks to a laptop screen and Confirm stays visible. Nothing checks that what is inside a dialog is laid out.

## 2. Checks proposed

Each check runs offscreen in English and Thai, at scale 1 and 1.5 (`QT_SCALE_FACTOR`).

| Check | Fails when |
|---|---|
| G1 cell editor | An editable table's editor geometry differs from its cell's rect (D676's row, generalised) |
| G2 clipping | A visible child's rect leaves its visible parent's rect, outside a scroll area |
| G3 overlap | Two visible siblings in one layout overlap by more than 1 px |
| G4 text fit | A label without word wrap or elision is narrower than its text's width |

## 3. Options

| Option | What | Cost and risk |
|---|---|---|
| **U1** | A helper `requireLaidOut(QWidget&)` running G1–G4, called where the 13 dialog tests already call `requireFitsScreen` | Small. It covers only dialogs that tests already open |
| **U2** | U1, plus a sweep test that triggers every dialog action by object name, runs the checks and saves PNGs for review | Medium. It needs a list of actions that open a modal, and one fixture project that enables them all |
| U3 | Pixel snapshots compared with golden images | Breaks with every font, Qt or style change. **Not recommended** |

**Not measured yet:** how many false positives G2–G4 give today. U1's first slice measures it on the 13 dialogs and
reports the count before any fix.

## 4. Recommendation

**U1, then U2.**
- U1 is cheap and gives the false-positive count.
- U2 then reaches every dialog, so the owner's Windows look is left for what a person must judge: wording, colour
  and whether a layout makes sense.

## 5. The owner's choice and the implementation (D680)

The owner chose "UI_GEOMETRY U1, U2" on 2026-11-27.

- **U1:**
  - `tests/ui_geometry_support.hpp` holds `uiGeometry::findings` (G1–G4). `requireFitsScreen` (`tests/dialog_fit_support.hpp`)
    now also calls `requireLaidOut`, so the 22 dialog checks in 12 UI suites run G2–G4.
  - G1 runs in the sweep only. Opening an editor moves a table's current cell, which a test still driving the dialog
    must not have changed. In `junction-recipe-ui`, G1 also met `EditorInteraction`'s focus rule (an editor's
    focus sets its table's current cell) in a loop; the sweep sets the current cell first, as a click does.
  - The rules exempt:
    - Qt's own parts: scroll bars, headers, tab, combo and spin internals (G5 checks a header's text, D707);
    - the direct children of a scroll area's viewport, which is scrolling;
    - a label's mnemonic `&`, which is not drawn.
  - G1 makes the first editable cell of each enabled table current, opens its editor and reverts it with `closeEditor`.
  - With `MULTRA_UI_GEOMETRY_REPORT` set, findings are reported and do not fail.
- **Forcing rows UG1–UG5** (`ui-geometry`):
  - each check fires on a dialog built to break it: Qt's delegate under the style's cell padding, a child past its
    parent's edge, two widgets in one grid cell, and a label and a button narrower than their text;
  - a plain form passes.
- **U2** (`ui-dialog-sweep-1x`, `-1.5x`, `-2x`): `tests/ui_dialog_sweep_tests.cpp` opens
  `four-leg-signalised` and `macro-four-step`.
  - In English and Thai, it triggers every enabled editor action that is not a run, file, tool, toggle or delete action.
  - It checks each dialog that opens, then opens the Add/Edit dialogs that dialog's buttons open (two levels).
  - It checks each dialog twice: as opened, and again with every box ticked, so gated fields and tables are laid out.
  - `MULTRA_UI_SWEEP_PNG=<dir>` saves each dialog for review.
- **Measured** (one pass per scale):
  - U1: 111 checks in 11 suites at scales 1 and 1.5, **0 findings**.
  - U2: 104 dialog views per scale (26 dialogs × 2 projects × 2 languages) at scales 1, 1.5 and 2, **0 findings**.
  - One false-positive kind was found and removed: Qt's colour-picker labels measured with their mnemonic `&`.
- **Forcing on real code:**
  - With D676's cell-editor delegate removed, the sweep reports G1 on `editorCatalogSpeedCurve` and
    `editorCatalogAccelerationCurve` with every box ticked: "editor 4,2 91x24 on cell 0,0 99x23", the owner's F8 finding.
  - With it in place, the sweep passes.
- **Selections (D683):** after the actions enabled with nothing selected, the sweep selects on the canvas the first
  Link, the first Connector and the first two Links, then in each table of the window its first row and, where several
  rows may be selected, its first two. After each selection it triggers the actions that became enabled.
  - An action that edits instead of opening a dialog (Reverse, Opposite, Number nodes) is undone at once, so each
    selection sees the project as opened.
  - The example-project actions are skipped: they open another project.
  - Reached: 222 actions and 124 dialog views per scale (104 before).
- **G1 for cell widgets (D683):** a widget set on a cell (`setCellWidget`) must cover its cell, like a delegate's
  editor. The check runs the view's deferred layout first.
  - First measurement: 376 findings per scale in 6 dialogs:
    - combos 24 px tall in 23 px rows (junction template roles: the D679 note);
    - spin boxes and line edits 24 px tall, top-aligned in 28 px rows (decision flows, OD grid, controller, parking lot);
    - spin boxes wider than their column (decision flows 112 in 99 px, OD 109 in 108 px).
  - Fixed:
    - a field in a table fills its cell's height (`editor_style.cpp`);
    - a field's minimum width (`EditorInteraction`, so the value is not clipped) now widens its column, grid line
      included, instead of running past the cell;
    - a Stretch column ignores a set width, so for one the header's minimum section size is raised instead. PR #233's
      Windows run found the case: Thai headers left the controller's group-name column 23 px for a 35 px field.
      Forcing row UG7 squeezes a Stretch column and failed before this (a 57 px field on a 23 px cell).
  - After the fix: **0 findings** at scales 1, 1.5 and 2. Forcing row UG6: a widget taller than its row is caught; a
    combo on a cell under the editor style passes.
- **Not reached (measured, D683):** dialogs opened from panels rather than actions, and 34 actions the sweep prints as
  never enabled. Among them: the Edit actions of conflict areas, counters, sections, speed decisions and areas, cross
  sections, street segments, zone connectors and modes; the Node actions; OD matrix edit; templates; and results
  copy/export.
  - Diagnosed (D702): the Conflict areas table fills only while its tab is shown (`automaticShown`), and both projects'
    areas are automatic. The sweep now shows each table's tab before selecting its row, and an Edit that authored instead
    of opening is triggered once more. `editorConflictDialog` is checked (from `macro-four-step`; `four-leg-signalised`'s
    first group is branching, where Edit is disabled). Measured: 226 actions, 126 dialog views per scale, 0 findings,
    32 not reached.
  - D703: the sweep also opens `signalised-node-analysis` and `t-junction-priority`, the only shipped projects that
    reach more (each of the twelve was swept alone). 464 actions, 260 dialog views per scale, 0 findings, 20 not
    reached; Counter, Section, Street segment, Node, Node junction, Junction cross section and Node analysis are checked.
  - D704: with a table's first row kept, the sweep also selects the first row of each other table on the same tab, then
    the first canvas Link: a zone's connectors are listed only for a selected zone, and Add origin/destination connector
    need a zone and a Link. 478 actions, 270 dialog views per scale, 0 findings, 17 not reached;
    `editorZoneConnectorDialog` is checked.
  - D705: the sweep then opens its own fixture (`tests/ui_sweep_fixture.hpp`), built at run time from `macro-four-step`
    with a speed decision, a reduced speed area, an OD matrix naming a mode, two plain Nodes and a Street segment.
    640 actions, 366 dialog views per scale, 0 findings, 8 not reached, 43 distinct dialogs.
  - The 8 left need a finished run (results copy and export), a map (go to, retry, remove) or a study area (gate
    flows), or are the automation server's lifecycle (disable, endpoint).
- **Panel buttons (D706):** the sweep also presses the buttons that open a dialog without an action: the six Macro set
  editors (`…Open`, on Results tabs) and the manual analysis window, each on its tab shown. A probe of every window
  button under every selection found no other. 426 dialog views per scale, 49 distinct dialogs, 0 findings; 6 of 7
  pressed (the manual window needs a Node analysis report).
  - Found: at scales 1.5 and 2 the Procedures dialog's steps table overlapped its Feedback box (G3), the dialog squeezed
    below its minimum on a short screen. It now scrolls (`scrollingBody`, sideways too) with its buttons in the footer.
- **G5, column headers (D707):** a table's column header must show its whole text. The owner found Fill from model's
  preview headers cut on package #157 (an empty table keeps Qt's default 100 px); the exemption of Qt's headers had
  hidden it. G5 found 54 more per scale in five dialogs and `junction-recipe-ui` one more; `fitHeaderWidths` (`table_layout.*`)
  fixes all seven, 0 findings.
  Forcing row UG8.
- **W1 and M1 (D708), from the owner's look at package #157:**
  - W1: no field in a reached dialog keeps Qt's `WheelFocus`. A wheel over a table's field had focused it and made its
    cell current, which reads as editing. `EditorInteraction` now gives every field `StrongFocus`.
  - M1: the owner's message written into each empty `…Error`/`…Issues` label moves no button and adds no G1–G5 finding.
    Buttons had moved in nine dialogs. A message line now keeps room for two lines (`reserveMessageLines`), and period
    factors scrolls as Procedures does.
  - 0 findings at scales 1, 1.25, 1.5 and 2. With each fix removed, W1 reports 282 fields and M1 24 views.
- **Panel buttons again, and L1 (D783), preparing item 42:**
  - Since the task groups became docks that are opened one at a time (D764), the sweep had pressed 0 of the 7 panel
    buttons and still passed. It now opens a button's closed dock first, and it fails when more than one is not pressed.
    6 of 7 are pressed again; the manual analysis window still needs a report.
  - The PNGs showed each Macro set editor's ID cut on its current cell ("town-..."). The 2 px current-cell frame was
    missing from the width a column fits to. A table cell's sides now keep a transparent 2 px border. This is pinned in
    `table-grid-ui`, which compares the delegate's width for the current cell with the column.
  - L1: in Thai, no button keeps Qt's English OK or Cancel. It found Period factors, the automation endpoint prompt and
    Keyboard shortcuts; the junction polygon, preview and UTDF export set Cancel the same way.
- **A defect found (D681):** U1's layout pass made `junction-recipe-ui`'s dialogs active before the test drove them.
  *Add lane* in the junction lane override then recursed through `EditorInteraction`'s table focus rule until the
  stack overflowed. The rule is fixed.
- Nothing here validates a look on Windows (rule 3). It removes geometry from what the owner must check.

## 6. Rhythm: a run that moves nothing, text in the middle, rows no taller than they need (D865)

The owner, on package #194: "ต้องการให้เสถียรระหว่างรัน ไม่ขยับขึ้นลงตอนรัน", "ความกระชับของ UI ทั้งหมด ให้เหมือน UI ของโปรแกรมมาตรฐาน",
"ความกึ่งกลางระหว่างบนล่างของข้อความต่างๆ". `tests/ui_rhythm_tests.cpp` (`ui-rhythm-en/-th`, at scales 1 and 1.5) holds all three.

- **Movement.** Over 900 steps of the eight-phase example no visible widget changes its place or height. Before, the line on
  crossing the barrier wrapped to more lines than it reserved and pushed the phase cells down, 4 times in 500 steps; and a
  red ring's title took the error label's padding. **In a panel that a run rewrites, a line of words is an `ElidedLabel` of
  fixed height:** a short form in the line, the whole sentence in its tooltip.
- **Middle.** Each text is written as a capital H and its ink measured against its box: within 1 px. Before, at scale 1, headers
  and inner tabs stood 1.5 px high, cells, dock titles and the two lines above the canvas 1 px. The bundled face has more
  ascent than descent, so text centred by its line stands high in a box of odd height; those boxes now give 1 px of their
  lower padding to the upper one. A form label has a field's height, so a two-line label's first line is level with its field.
- **Height.** A tool's row 24 px (28), the two lines above the canvas 47 px (65), the menu bar 28 (32), the signal status of two
  rings under 440 px (756). The palette's view button stands beside *Visible level*, not on a row of its own, so all 17
  tools show without scrolling at 1536 × 816. Table rows stay at 28 px, the owner's choice (D777).
- Found on the way: the controller dialog's timing bars were squeezed to 60 px, which cut the seconds and the legend; an
  empty table's longer headers were cut at both ends. Both are held (`minimumSizeHint`; `ui-rhythm`).
