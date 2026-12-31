# Owner sitting, part 2 — the Windows machine

Part 2 of [OWNER_SITTING](OWNER_SITTING.md), whose rules, build and screen settings apply here: the open items that need
the owner's eyes on Windows. Item names are never reused. Answered items, older packages and the owner's words on them are
in [the sheet of 2026-12-27](../archive/OWNER_SITTING_WINDOWS-2026-12-27.md).

## Package for the next sitting

**#209** ([run](https://github.com/Warissakorn/multra/actions/runs/52688844819), `0e730ca5` on
`claude/funny-sagan-9gvs2d`; built 2026-12-30, both jobs passed; artifact `multra-windows-x64`, kept until 2027-01-13). Early sanitizer #315 passed on
the same commit. Over #208, the last one checked on the owner's PC, it adds what that check found put right: a tooltip as wide as its own text, the
same conflict area chosen after Undo, table keys after a toolbar click, and dialogs no narrower than their content (D895). No simulation rule changed.
It does not have D896.

Name one package here. When a new one replaces it, rewrite this section: run, commit, date, both jobs' result, what it adds.

## Order

1. [L2](#l--detectors-and-actuated-signals-m41-d853d861): the M4 gate. Its timing sheet is found (D867).
2. [I.5](#i--utdf-probe-m14-u0): gates M13 and M14.
3. F15 and [M1](#m--the-urban-corridor-example-d876d880): nothing waits on them.
4. G1, H1; then C12 (the agent of 2026-12-27 measured m2.6 791 ms and t-junction 60 ms, medians, on #202) and I.2, optional.
5. [Older looks](#older-looks), whenever one comes up in use: nothing waits on them.

---

## C — Run view

12. **MSVC Release timing** (listed 2026-10-14, D163/D164). On P-cores, the M2.6 CLI run: the
   compile figure (≈116 ms before D163) and the wall time (before D164). Record both numbers; a
   session cannot measure this machine. *Owner:*
    Also (D597, D598): MSVC Release wall time of the Ratchada study and of
    `multra-engine-benchmark 48 900`, before and after; Linux callgrind showed −32.9 % Ir on the benchmark.

## F — Dialogs

15. **Paste from Excel** (listed 2026-12-22, D852; package #192). With real Excel: copy an OD matrix with its zone
    names and paste it into the grid of an OD matrix; copy a speed curve of more points than the dialog has and paste it on
    the first point; then paste a value that cannot fit. Do the values land as in Excel, and is the message beside the cell
    seen and clear? Nothing waits on it. *Session note (Linux, no verdict):* `table-paste-ui` covers the rules with
    Excel's text format, not Excel itself. *Session note (an agent on the owner's PC, package #202, 2026-12-27, no verdict):*
    in real Excel the values came back in the same cells and `abc` and `1,5` were refused by cell; zones in another order are refused
    with a message about size, not order. *Owner:*

## G — Object interchange

1. **M1.23.1 object table CSV** (listed 2026-10-27, D365). On packaged Windows, open a project,
   make an unsaved name edit containing Thai text, a comma and quotes, then use File → Export
   object table (CSV) for Links, Connectors, inputs, routes and decisions. Do Unicode filenames
   and nested JSON cells open correctly in the study's spreadsheet/CSV reader? Check an empty
   draft, Cancel, a failed destination and refusal to overwrite this window's project/recovery;
   confirm no dirty/revision/Undo or Run state changes. Does a name starting with `=` open as
   text with one leading `'` (D368)? *Owner:*
    *Takes in C2 (D104):* Results → Export results (CSV) after a run: does it open in a spreadsheet,
    marker line first, and is it greyed before the end?
    *Session note (an agent on the owner's PC, package #202, 2026-12-27, no verdict):* five CSV files opened whole in Excel, Thai and `=1+1` as text; Cancel and
    overwriting the project behaved. Not grey before the end: fixed (D888).

## H — Desktop automation on Windows

1. **D335/D336 desktop automation** (listed 2026-10-25,
   [DESKTOP_AUTOMATION](../reference/DESKTOP_AUTOMATION.md)). On a newly packaged build, run its
   PowerShell workflow: control the visible editor, watch playback, patch and Undo a Link,
   save/reopen and capture a screenshot. Is a duplicate endpoint refused, and do Unicode file
   paths work? From a second Windows account, does a pipe of the same name give
   `UNTRUSTED_SERVER`?
   *Session note (an agent on the owner's PC, package #202, 2026-12-27, no verdict):* the workflow, Thai paths and the duplicate endpoint passed; the second account
   was not tried. *Owner:*

## I — UTDF probe (M14 U0)

The junction, the steps and the answer table are on [UTDF_PROBE](UTDF_PROBE.md); write each answer there
(§6) verbatim and dated. I.1, I.3 and I.4 are answered (D602); the golden `u0-vistro.csv` is committed.

5. **First MULTRA-written file (UT10, D442, D443).** Import `tests/data/utdf/u2-u0-junction-geometric.csv` into
   Vistro: do geometry, volumes and timing match §1–§3 (as v3 did); are the empty `[Network]` cells accepted?
   *Session note (an agent on the owner's PC, package #202, 2026-12-27, no verdict):* not checked: Vistro 2026 has no licence there, and its demo refuses UTDF and
   Synchro import. It needs a licensed Vistro. *Owner:*

2. **Synchro import** (listed 2026-10-28; revised by D438). Can Synchro import UTDF? If so, import
   `u0-vistro.csv`. Does it take the lanes, pockets, volumes and timing as drawn? *Owner:* Optional. No Synchro on the owner's PC (2026-12-27).

## L — Detectors and actuated signals (M4.1, D853–D861)

2. **The M4 gate: an eight-phase plan from a real timing sheet** (listed 2026-12-23, D857–D861; package #209,
   and [a real sheet](../evidence/l2-timing-sheet.md), or one of your own). It closes M4 with M4.1.
   - Look first at *File → Open example → Four-leg junction, eight phases in two rings*: run it once.
   - Open *Four-leg signalised junction* under a new name and start a clock. *Signal controllers → the controller →
     Operation: Actuated by detectors → Two rings.* Give each approach the number of its through phase; its signal heads
     follow. *Add phase* for the turns. Enter the sheet's times and confirm.
   - Give each right-turn signal head its turn's phase, then place a detector on each lane at the line. Is anything left in
     orange or red? Run. **How many minutes?** The gate is under 8, with no error.
   - Do the numbers, the drawn rings and the words match how you read the sheet?

   *Session note (Linux, no verdict):* `ring-ui` makes this plan in the same dialog, and four heads are left to change. The
   sheet's own geometry may differ from the example's; the exercise is the plan. *Owner:*
   *Session note (an agent on the owner's PC, package #202, 2026-12-27, no verdict):* the plan was made through the dialog, read back equal to the
   sheet, and ran to its end with nothing in orange or red. What was in its way (the dialog off the screen, one phase in view, new detectors
   past the stop line) is fixed after #202 (D887).
   *Session note (an agent on the owner's PC, package #209, 2026-12-31, no verdict):* entered on the screen in 3 min 58 s after one rehearsal, equal to the
   sheet in every cell, nothing in orange or red; it ran to 1200 s with no error, 494 vehicles and 26.5 s mean delay, the same on Linux from the same file.
   Still to be answered by the owner: do the numbers and rings match the sheet, and may the agent's entry stand for yours?
   *Owner, 2026-12-23, on #193 (the example, not the timing sheet):* "เมื่อเปิดโปรแกรมใหม่ เปิดไฟล์ สี่แยกสัญญาณแปดเฟสสอง
   ring แล้วกดเริ่มจำลอง มีการเปลี่ยนสถานะ window จากเป็นจอ เป็นไม่เต็ม และขยายใหญ่ขึ้น"; "panel object เมื่อขยายให้สูงขึ้น
   ไม่สามารถย่อกลับได้". Both fixed after #193 (D862). On #195: maximise, Run, and drag the lower panel down again.
   Properties is new there too (D863): select a Link, a Connector and a signal head. Is what you need under the first headings?

## M — The urban corridor example (D876–D880)

1. **Is it plausible?** (listed 2026-12-24; package #209). *File → Open example → Urban corridor, eight junctions*: Run it
   fast. Do the layout, the turning lanes, the 6 m corners, the queues and the drivers at the eight junctions look like a
   town road to you? What is out of place? Nothing waits on it; it says what the example should show next.

   *Session note (Linux, no verdict):* over seeds 42–45 every vehicle finishes, and the mean delay is 71.4 s. Every number in
   it is an example.
   *Session note (an agent on the owner's PC, package #202, 2026-12-27, no verdict):* no vehicle stood at a clear green and no lane overflowed in the pictures
   looked at; a bus turning right at junction 5 sweeps the island's corner; queued vehicles are drawn over each other. The last was the
   drawing, not the run, and is changed by the owner's choice (D889): does a vehicle finishing its slide while it stands look right?
   *Session note (an agent on the owner's PC, package #205, 2026-12-28, no verdict):* seven changes seen ended straight within 5.5 s; one still picture in 20 had
   two vehicles overlapping, one of them in mid change.
   *Session note (an agent on the owner's PC, package #206, 2026-12-28, no verdict):* one vehicle in mid change was drawn over a waiting one.
   *Session note (the same, package #207, 2026-12-29, no verdict):* none in 20 still pictures at four junctions. *Owner:*

## Older looks

*Session note (an agent on the owner's PC, package #202, 2026-12-27, no verdict):* M1.29 1, M1.30 1–2, 4, 6–7, 10 and M3.2.10 1, 3 behaved as described; the
looks are still the owner's. Nothing waits on these. Each closes on the owner's yes, at 100/150/200 % on Windows; the milestones they came from closed without
them or stay open on their own gates. The full wording and steps are in
[the list they came from](../archive/OWNER_LOOKS_CARVED.md), under the same names. *Owner:* write the answer beside the item.

**M1.29**
1. D83/D84 controls and gestures: chevrons, one Thai/English baseline, 24 px fields; plain left click never authors. Is Ctrl+right
   too slow for heavy route and counter work?
2. PRs #73–#75, interaction on curved and overlapping roads.
3. M1.19/M1.20 Connectors: none deleted by a Link drag unexpectedly; half a lane width as the "off the Link" distance; lanes meet
   middle on middle. A Connector the drag deletes is named now (D888); the drag keeps
   deleting it (D890, owner: "ย้ายตาราง คงการลบ Connector ตามแนะนำ").

**M1.30**
1. C8/C9 zones, OD table, parking lot (D161/D162).
2. C10/C11 Behaviour Lab and its review fixes (D165–D174).
3. C13 vehicle library and colours at high DPI (D333/D334).
4. E2 canvas grid at 125 %; E6 Ctrl+A wireframe (D100).
5. E9 positioned routing (D119): is the one-timestep recognition boundary acceptable for a study?
6. E10 wheel and hover in panels (D151).
7. E11 OSM background on a packaged build (D150).
8. E16 grouped Objects navigation (D194); E17 Properties presentation (D195), with its two open findings; E19 canvas HUD (D197);
   E20 run casings and signal shapes (D199); E21 lane markings at overview zoom (D200); E23 tool pointers (D306).
9. F1 volume from turning counts (D142); F3 behaviour library (D128).
10. G2 network PNG (D367).
11. H2 AI control on Windows (D344–D350).

**M3.2.10**
1. D90 cooperative braking on the M2.6 East approach: do lane-2/3 left-turners slip into lane 1 with the vehicle behind slowing, not
   stopping dead?
2. D93 downstream decision on the four-leg West pocket: changes toward the turn with no `LANE_UNSERVED`?
3. D86/D72 conflict areas follow a dragged Link, and go when it is dragged clear; Ctrl+Z restores them.
4. D80 four-point mouths at 45–179°, 1–3 lanes, kerb or median lanes added or dropped.

**M3.2.13**
1. C3 rear-axle turning, phases 1–3, and the D102 lane-change display.
2. D3 edited Connector lane centres (D114): do vehicles, heads, waiting bars and coverage follow?
3. D4 overlap display (D115/D117/D118) on oblique, mid-Link and curved mouths.
4. [MERGE_MOUTH](../reference/MERGE_MOUTH.md) MM1–MM7 and [STOP_LINES](../reference/STOP_LINES.md) SL1–SL8 with the Stop line tool.

**M14** (Thai and English)
E24 Street segments workflow (D385), E25 posted speed (D390), E26 J3b *Fill defaults*, E27 J4 template signals, E28 J5/J6
transitions and overlap preview, E29 J6 surfaces, E30 J4T protected T and polygon fitting, E31 J7 Node analysis.
