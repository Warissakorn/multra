# Owner sitting, part 2 — the Windows machine

The whole sheet as it stood on 2026-12-27, before it was cut to open items: every answered item and the owner's words, verbatim.


Part 2 of [OWNER_SITTING](../plans/OWNER_SITTING.md); its rules, build and screen settings apply here. Triaged
2026-11-20 by [D602](../decisions/RECORD-D600-D799.md#d602): what stays here needs the owner's eyes on Windows.
Older looks were carved out to [OWNER_LOOKS_CARVED](OWNER_LOOKS_CARVED.md) (ROADMAP M1.30, M3.2.13, M14) (full steps:
`git log -p` on this file before D602); I.1, I.3, I.4, F2, D2 and E22 closed. Item names are unchanged
and never reused; an item that took in an older one says so.

**Order for one sitting** (gates and blockers first; OWNER_SITTING A2 passed 2026-11-21, D612): E32 → B48 →
I.5 → G1 → H1 → C12 (optional). Answered 2026-11-20 and moved to [PROGRESS](../PROGRESS.md): C14, C15,
E33, E34 (with F4), E35 (with C1, C7, E18; one defect kept in NEXT), E36 (with E5, E8) and B45 (with E13–15). Answered
2026-11-22: P51 and P52 (words in PROGRESS; their findings D620). Answered 2026-11-26 on package #152: F7, F9, F10 and F11, all passed (words in
PROGRESS). Answered 2026-11-27 on #155: F8 and F12 (a–e), all passed. OWNER_SITTING item 50 (lane-lock options in the editor), C16 (random streams) and C17 (dynamic assignment page) passed 2026-12-02.
**Package for the next sitting: #200** ([run](https://github.com/Warissakorn/multra/actions/runs/51968840091),
`8f55acc4` on `claude/funny-sagan-9gvs2d`; built 2026-12-26, both jobs passed;
artifact `multra-windows-x64`, kept until 2027-01-09): #199 plus D881 (the urban corridor runs on Windows; opening,
panning, zooming and editing cost less). Still open, in order:
[L2](#l--detectors-and-actuated-signals-m41-d853d861) (its timing sheet is found, D867) → I.5 → B48 → F15, and
[M1](#m--the-urban-corridor-example-d876d880).
**Previous: #199** ([run](https://github.com/Warissakorn/multra/actions/runs/51550744060), `01ba150e`; built 2026-12-24,
both jobs passed): #197 plus D871–D880. It cannot Run the urban corridor (*Owner, 2026-12-26*: "ไม่สามารถรันได้";
"เปิดไฟล์แล้วแล็คมาก ขณะยังไม่รัน แค่เลื่อนหน้าจอ และซูมเข้าออก"), fixed by D881. #198 (`5f6f83cd`) failed its tests on Windows (D880).
**Previous: #197** ([run](https://github.com/Warissakorn/multra/actions/runs/51497066425), `459d99db`; built 2026-12-24,
both jobs passed): #196 plus D870 (a second maximum green by time of day).
**Previous: #196** ([run](https://github.com/Warissakorn/multra/actions/runs/51485234164), `b6b2d8c7`; built 2026-12-24,
both jobs passed): #195 plus D868–D869 (a detector's delay, turns that also go in a second phase).
**Previous: #195** ([run](https://github.com/Warissakorn/multra/actions/runs/51307387787), `6fae7118`; built 2026-12-23,
both jobs passed): #194 plus D865–D866 (a steady run, lower rows, centred text; the controller dialog). *Owner, 2026-12-23*, asked for
those four: "ผ่านทั้ง 4 ข้อ".
**Previous: #194** ([run](https://github.com/Warissakorn/multra/actions/runs/51286131495), `5eed571d`; built 2026-12-23,
both jobs passed): #193 plus D862–D864 (the window, Properties, a review's faults).
**Previous: #193** ([run](https://github.com/Warissakorn/multra/actions/runs/51256059176), `231bc689`; built 2026-12-23,
both jobs passed): #192 plus D857–D861 (two rings with a barrier). Removing a phase in its actuated form crashes (D864).
**Previous: #192** ([run](https://github.com/Warissakorn/multra/actions/runs/51074071499), `7ad46b85`; built 2026-12-22,
both jobs passed): #191 plus D846–D856. L1 passed on it 2026-12-23.
**Previous: #191** ([run](https://github.com/Warissakorn/multra/actions/runs/50254435026),
`4cdb89b`; built 2026-12-18, both jobs passed): #190 plus D843–D845 (Help → About MULTRA with the licences, the incentive
conflict's message, `view.zoom`). No item waited on it: the About dialog is checked by `about-dialog-ui` in both languages.
**Previous: #190** ([run](https://github.com/Warissakorn/multra/actions/runs/50226149028), `88c3f76`): K item 11
(answered on #190, D842).
**Previous: #188** ([run](https://github.com/Warissakorn/multra/actions/runs/49999022481), `c14846e`): K item 12 passed.
**Before: #187** ([run](https://github.com/Warissakorn/multra/actions/runs/49970508163),
`3b69bd1` on `claude/vibrant-cerf-8nf4pu`; built 2026-12-17, both jobs passed, artifact `multra-windows-x64`): #185 plus
D824–D830 (vehicles with no route go round a loop, drawing at every pass, and change lanes by choice in it). On it,
section K items 11 and 12. #186 (`e3bec79`, D829 without D830): both jobs passed; replaced by #187. #185 (`7c01ef2`):
K item 11 not yet answered; carried to #187. #184 (`8c6ea40`, D822 only) and #183: not tested; replaced by #185. #182: replaced by #183.
#181: K items 8 and 10 passed.
#180: not tested; replaced by #181. #179: K item 9 answered (D812). #178: K item 7 answered (D808), item 8 not shown (re-asked).
#177: K item 7 not yet answered. #176: Route not passed (K item 6, owner's words there). #175: Route not passed (K item 5, owner's words there). #174: Route not passed (K item 4, owner's words there). #173: Route not passed (K item 3, owner's words there).
#172: D791 passed, Route not passed (K item 2,
owner's words there). #171: Route not passed (K item 1). #170: C18 passed, the owner's words: "C18 ผ่านทั้ง 3 ข้อ".

**Package #169** ([run](https://github.com/Warissakorn/multra/actions/runs/48229167375),
`3f28f0c` on `claude/vibrant-cerf-8nf4pu`; built 2026-12-09, both jobs passed, artifact `multra-windows-x64`): #168 plus
D783 (a fitted column fits its current cell's frame; Thai OK/Cancel in six dialogs). For OWNER_SITTING item 42, in
`macro-four-step`: (1) Edit Zone, *Trip-rate sets…* (import `example-4-1.json`) and the *Trip generation* page: is anything
cut or out of place? (2) *Deterrence sets…*, *Cost matrices…* and the *Trip distribution* page: the same? (3) *Mode choice
sets…* (import `hand.json`) → *Nests…*: add `foot` with `walk`, φ 0.5, then φ 1.5: is the message clear, and do the buttons stay?
(The sweep does not reach Nests.) (4) *Period factors…*, *Write OD matrices*, Run Macro: Thai buttons, and no button moves
on a message (D708)? (5) *Procedures…*: add a procedure, run it, turn a step off: do the table and Feedback stay apart?
*Session note (Linux, no verdict):* the dialog sweep opens all six set editors and Procedures again, 0 findings at 1, 1.5 and 2.
**On #169 (2026-12-09), the owner's words:** "item 42 ผ่านทั้ง 5 ข้อ".

**Package #168** ([run](https://github.com/Warissakorn/multra/actions/runs/47523384361),
`665bde0` on `claude/vibrant-cerf-8nf4pu`; built 2026-12-05, both jobs passed, artifact `multra-windows-x64`): #166 plus
D779 (a table cell's widgets in one module, no behaviour change) and D780 (the code-review fixes: F4 alone opens a
list, Esc on a typed list restores its item, a cell click closes the help popup). On it: (e) the table rules of #166
-- click, double click, lists, Esc/Enter, F4 -- unchanged? **On #168 (2026-12-09), the owner's words:** "ทดสอบ #168 ผ่านทั้งหมด". Check (7), D768 on #168: "แถบ Properties (D768) ผ่าน ไม่กระตุกแล้ว". #167 (`561c0e1`, D779 alone) was built and is superseded.
#166 (`2f8be9e`, run 47491440828) carried D775–D778 over #165 (`717d006`)
(checks (a)–(d) below). #165 added D774 (a selected cell draws its frame alone) to #164 (`d46bfef`).
#164 carried D772 (View → Objects on one press) and D773 (a group as
short as dragged, page tabs in view) over #163 (`d1dd372`); #163 replaced #162
(`33d8f98`, where the pointer alone still selected a cell: "การชี้ทำให้ตารางเข้าสู่สถานะเลือก", "แค่เลื่อนเมาส์ผ่าน ไม่ได้กด", D771)
and carries D768–D771. Found on #163: "ต้องการ 2 ครั้ง แท็ป Object ถึงแสดงขึ้นมา" -- fixed by D772; "ต้องการให้ปรับขนาดให้แคปเท่าไหร่ก็ได้ ตามความต้องการของผู้ใช้" and "ต้องการให้แถบนี้ อยู่ติดกับอีกแถบเลย ไม่ต้องเลื่อนลงมาเพื่อหา" -- D773; both in #164. On #164: "สถานะเลือกในตารางนี้ ขึ้นผิดตำแหน่ง ไม่ตรงช่อง" (OD grid) -- D774, in #165. Also on #164 (signal groups): "การคลิกที่ตารางนี้ เมื่อขึ้นสถานะการเลือก กรอบแสดงการเลือกก็ยังไม่ตรง" -- see #165 below. **On #165 (2026-12-05), the owner's words:** "เปิดมาแล้วคลิกทันที ไม่ตรง", "แต่พอปรับขนาดหน้าเล็กน้อยกลับตรง คลิกเปลี่ยนช่องที่เลือกแล้วก็ตรง", "ต้องการแก้ปัญหาที่ต้นเหตุ" -- D775; "เลื่อนเมาส์ผ่านตาราง (D771) ผ่าน"; "แก้ไขแบบ Excel (D770) ตรวจสอบ Dropdown และปุ่มเพิ่มลดทั้งหมดในตาราง" -- D778; "กรอบเซลล์ที่เลือก (D774) ตรวจสอบเพิ่ม บางตารางเมือคลิกเลือก เหมือนมีกรอกเลือกซ้อนกัน 2 อัน" -- D776; "ช่องในตาราง ต้องการความสูงเริ่มต้นที่สูงกว่านี้เล็กน้อย" -- D777; "View → Objects (D772): กดครั้งเดียว ผ่าน"; "ย่อแผงด้านล่าง (D773) ผ่าน"; "ขนาดแถบด้านล่าง (D769) พอดีผ่าน"; "การจัดแผง (D764/D766) ผ่าน"; "ลูกกลิ้งเมาส์บนแท็บ ไม่เปลี่ยน ผ่าน"; "เสาสัญญาณไฟ (D767) ผ่าน"; "12. หน้าต่าง Procedures (F14) ผ่าน". D775–D778 are in #166; on it: (a) open a table dialog and click a cell at once: is the frame on the cell? (b) one frame on a selected cell in every table? (c) are the taller rows right? (d) in Procedures and the macro run, does typing in a list replace its text, and do Alt+Down or F4 open a list? **On #166 (2026-12-05), the owner's words:** "กรอบตรงช่อง (D775) ผ่าน", "กรอบเดียว (D776) ผ่าน", "ความสูงแถว (D777) ผ่าน", "Dropdown (D778): ผ่าน". Items 1–5 below, then: (6) D770/D771, any table with fields (signal groups, Procedures, OD
grid): does moving the pointer over it, grid lines included, select nothing; does a click only select the cell, and do a double click, F2 or typing edit it, Enter keep and
Esc restore? (7) D768: does Properties stay still on a short panel? (8) D769: are the bottom tabs the right size?

**Package #161** (superseded by #162) carried #159's fixes, D762–D767. Five items, in order:

1. **D762, the wheel on tabs:** scroll over any tab bar (Node analysis, Properties, the group and page tabs): does the
   page stay?
2. **D765, table fields:** in the OD grid, a controller's signal groups, junction template roles and Node analysis,
   are the cells plain values under the pointer, an editor on a click (frame, arrow or step buttons), and is a typed
   value kept on leaving the cell? Is an empty cell still easy to find? (F13 is looked at in this new form.)
3. **D764/D766, the panels:** View → Reset, then Tables: is Network alone open, with small page and group tabs below
   the table? Call up Demand with "+" on the title row; drag the title row (both move), drag the Demand tab out
   (it floats alone), close one with ✕. Right-click the Connectors tab → Show beside (Links beside Connectors), then
   drop another tab on the right half; ✕ on the right side and Reset join them back. Are the tabs easy to hit and
   the Thai labels whole?
4. **F14** (D706): the Procedures dialog at 125 % and 150 %.
5. **D767, signal poles:** open E32 and Run: does each approach show one pole for all its heads?

Findings on #161 so far (2026-12-04): "แถบ Properties กระตุก" (video) -- D768; "แถบด้านล่างเล็ก ขยายอีกเล็กน้อย" -- D769;
"การชี้ที่ตารางในหน้าตั้งสัญญานไฟ ยังทำให้เข้าสถานะแก้ไขอยู่ ช่วยตรวจสอบตารางอื่นๆที่ผิดพลาดคล้ายกันอย่างละเอียด" and
"หน้า Procedure ตารางที่เป็น Dropdown ยังเข้าสถานะแก้ไขข้อมูล โดยการชี้อยู่" -- the state shown follows one click; the owner chose
"แบบ Excel (แนะนำ)", D770. Look again on the next package.

**Package #159** (superseded by #160; [run](https://github.com/Warissakorn/multra/actions/runs/47064815300),
`3ae9f38` on `claude/vibrant-cerf-8nf4pu`; built 2026-12-03, both jobs passed, artifact `multra-windows-x64`, kept to 2026-12-17) replaced
#157 and carries everything since: D707–D754. Five items, in order (the rest of #157's list below waits for the next
round):

1. **E32** (below), as described for #157 in item 1 below; D707's fix (Fill from model's preview headers) is in.
2. **[OWNER_SITTING item 58](../plans/OWNER_SITTING.md), the motorcycle lab** (D751–D753): *File → Open example → Motorcycle
   lab*, Run, and watch scenes 1–3 and the behaviour dialog's three new fields.
3. **Group docks (D709–D713):** the six task groups of object tables tabbed along the bottom. Drag a group out, float
   it, close all but one (does it keep its title?), then Reset.
4. **D708 (wheel focus):** scroll a dialog with a table of fields under the pointer (decision flows, the OD grid). Does
   the wheel scroll the dialog without focusing or changing a field?
5. **[J1, Properties after the panels](#j--panels-moved-out-of-the-window-d685d701):** select a Link, a Connector and
   nothing in turn: does every Properties section show and edit as before?

Findings on #159 so far (2026-12-03): the wheel switched tabs, "แท็ปนี้เปลี่ยนแท็ปให้ โดยการ scroll mouse ตรวจสอบทุกแท็ปในโปรแกรม"; fixed by D762, look again on the next package. Answered 2026-12-03 on #159: E32 passed ("E32 ผ่าน"); J1 passed ("แผง Properties (J1) ผ่าน ทุกส่วนของ Properties ยังแสดงและแก้ไขได้เหมือนเดิม"); item 4 (D708): "ลูกกลิ้งเมาส์ในไดอะล็อก แล้วค่าไม่เปลี่ยน แต่การชี้ที่ตารางแล้วเข้าสถานะแก้ไขข้อมูล ยังพบอยู่ เช่นในตาราง OD ตารางค่าสัญญาณไฟจราจร ช่วยตรวจสอบอย่างละเอียด" -- the wheel part passed, the hover state is fixed by D765 (Excel-style table fields), look again; signal poles: "สัญญาณไฟจราจรไม่การซ้อนกันหลายต้น", then "แก้เลย" -- one pole per stop line (D767), in #161; item 3: "กลุ่มแผงด้านล่าง (D709–D713) ลากกลุ่มหนึ่งออกมาให้ลอยไม่ได้ ลากออกมาทั้งแถบหลักที่มี 6 แถบ ไม่ได้ หรือปิดก็ไม่ได้" -- a tab now drags its group out (D763); the panels are redesigned on the owner's proposal (D764, built D766): look again.

**Package #157** (superseded by #159; its F13 and F14 look again on #159 in the next round):

1. **E32** (below), on the four files sent in chat on 2026-11-30 (D707), not `signalised-node-analysis`: its routing
   decisions make Fill from model refuse by design. They are the tests' fixture (`tests/node_model_demand_fixture.hpp`,
   a signalised four-leg with routes) as `node-analysis-micro-ui` prepares it: evaluation 30–90 s, StudyPeriod AM = run
   30–90 s. `e32-left`/`e32-right`: Fill from model (start 30, end 90, or the AM shortcut), Analyse, Run seeds, Micro side
   by side. `e32-manual-left`/`-right`: hand counts with T = 60 s; confirm the window 30–90 (31–91 must disable Confirm).
   The full pass once at 100 %, English, left-hand; the other eleven as a layout pass.
   Known on #157 and fixed after it (D707): Fill from model's preview headers are cut until Preview.
2. **[F14, the Procedures dialog](#f--dialogs) (D706):** Results → Procedure → the procedures button, at 125 % and 150 %. It now scrolls on a
   short screen with Confirm/Cancel always below. Is everything reachable and readable?
3. **[F13, fields in tables](#f--dialogs) (D683):** in decision flows, the OD grid, junction template roles, a controller and a parking lot,
   does each field fill its cell, and does a narrow column widen to its field?
4. **[J1, Properties after the panels](#j--panels-moved-out-of-the-window-d685d701) (D685–D701):** select a Link, a Connector and nothing in turn: does every Properties
   section show and edit as before?

---

## C — Run view (the 125 % screen)

18. **Consistency page** (listed 2026-11-14, D554, SUBAREA_CONSISTENCY §13). Open a project with a study area cut from
    Macro. In *Results → Cross-level → Consistency*, Run with seeds 42-46. Check four things: the table fits; Cancel
    stops; an edit marks the result stale; Export writes the CSV. Is the level's name clear in Thai, and is a table
    with no pass/fail colours what you want to read?
    *Session note (D784, no verdict):*
    - Open it with *File → Open example → Study area across levels*.
    - The CSV, stale and Cancel are tested by SC8–SC10 (`consistency-ui`), which run on Linux and Windows. They are
      proposed for the owner to close.
    - Geometry (Linux): 0 findings in English and Thai at scales 1 and 2.
    *Owner:* 2026-12-09, on the D784 batch: **"อนุมัติปิด Cancel, stale และ Export ตามที่เสนอ"**. Cancel, stale and Export are closed. Still open: the table fits on
    Windows; the Thai name; no pass/fail colours.
    *Owner:* 2026-12-10, on package #170: **"C18 ผ่านทั้ง 3 ข้อ". Passed; closed.**

12. **MSVC Release timing** (listed 2026-10-14, D163/D164). On P-cores, the M2.6 CLI run: the
   compile figure (≈116 ms before D163) and the wall time (before D164). Record both numbers; a
   session cannot measure this machine. *Owner:*
    Also (D597, D598): MSVC Release wall time of the Ratchada study and of
    `multra-engine-benchmark 48 900`, before and after; Linux callgrind showed −32.9 % Ir on the benchmark.

## E — Drawing and gestures (100/150/200 %)

32. **A9 Fill from model / Micro side by side** (listed 2026-10-31, D421/D422). On Windows at
    100/150/200 %, Thai and English, on both driving sides: open Nodes → Analysis… → Fill from
    model…, choose explicit times or StudyPeriod and HV types, inspect before/after/T/PHF and
    source SHA, Cancel then Confirm (one Undo). Check drawn turn/approach Clear keeps the row
    visible. Run seeds, wait, Analyse → Micro side by side: read distinct HCM/Micro labels,
    source/window/seeds, n/CI/unfinished, blank values and localized refusal text. Change inputs,
    Undo, cancel a batch, reopen, and Export/Copy: old comparisons must disappear and the CSV
    marker/quoted numbers must remain. For manual counts, select a Node and explicitly confirm its
    window; mismatched window/T disables Confirm, Cancel is unchanged, Manual counts labels and
    CSV countsSource are clear. Re-Analyse/reopen requires confirmation again and Save adds no
    field. Are tables, notes, scrollbars and fixed footers readable without clipping? *Owner:*

## F — Dialogs

F7–F12 passed on 2026-11-26 and 2026-11-27 (words in [PROGRESS](../PROGRESS.md)).

13. **Fields in tables** (D683). Closed by the owner on 2026-12-22 ("ปิด J1 F13 F14 ได้เลย"): the Excel-style
    table fields of D765 and D770 replaced this form, and their checks passed on #166 (all four "ผ่าน") and #168
    ("ทดสอบ #168 ผ่านทั้งหมด").

14. **The Procedures dialog** (D706). Closed by the owner on 2026-12-22 ("ปิด J1 F13 F14 ได้เลย"): passed on
    #165, "หน้าต่าง Procedures (F14) ผ่าน".

15. **Paste from Excel** (listed 2026-12-22, D852; package #192). With real Excel: copy an OD matrix with its zone
    names and paste it into the grid of an OD matrix; copy a speed curve of more points than the dialog has and paste it on
    the first point; then paste a value that cannot fit. Do the values land as in Excel, and is the message beside the cell
    seen and clear? Nothing waits on it. *Session note (Linux, no verdict):* `table-paste-ui` covers the rules with
    Excel's text format, not Excel itself. *Owner:*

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

## H — Desktop automation on Windows

1. **D335/D336 desktop automation** (listed 2026-10-25,
   [DESKTOP_AUTOMATION](../reference/DESKTOP_AUTOMATION.md)). On a newly packaged build, run its
   PowerShell workflow: control the visible editor, watch playback, patch and Undo a Link,
   save/reopen and capture a screenshot. Is a duplicate endpoint refused, and do Unicode file
   paths work? From a second Windows account, does a pipe of the same name give
   `UNTRUSTED_SERVER`? *Owner:*

## I — UTDF probe (M14 U0)

The junction, the steps and the answer table are on [UTDF_PROBE](../plans/UTDF_PROBE.md); write each answer there
(§6) verbatim and dated. I.1, I.3 and I.4 are answered (D602); the golden `u0-vistro.csv` is committed.

5. **First MULTRA-written file (UT10, D442, D443).** Import `tests/data/utdf/u2-u0-junction-geometric.csv` into
   Vistro: do geometry, volumes and timing match §1–§3 (as v3 did); are the empty `[Network]` cells accepted? *Owner:*

2. **Synchro import** (listed 2026-10-28; revised by D438). Can Synchro import UTDF? If so, import
   `u0-vistro.csv`. Does it take the lanes, pockets, volumes and timing as drawn? *Owner:* Optional.

## J — Panels moved out of the window (D685–D701)

1. **Properties and the object tabs on Windows** (D692–D701). Closed by the owner on 2026-12-22 ("ปิด J1 F13 F14 ได้เลย"):
   passed on #159, "แผง Properties (J1) ผ่าน ทุกส่วนของ Properties ยังแสดงและแก้ไขได้เหมือนเดิม".

## K — Route, Conflict areas, lane-change distance (D788–D807)

1. **Route gesture, preview and band; a refused conflict edit** (listed 2026-12-10, D788–D791; next package). Open your
   junction from the 2026-12-10 screenshots (or `four-leg-signalised`), Route tool (`R`):
   - Ctrl+right-click a Link sets the origin; a left click with no origin does nothing but the hint; each left click
     on a reachable Link saves one route. Does it feel right?
   - Over a Connector, and back upstream of the origin on its own Link, is no preview drawn?
   - On the 3-lane → 2-lane → 3-lane junction, does the yellow band cover only the lanes the vehicles use, stop where
     the route leaves the Link, and leave nothing missing?
   - Conflict areas tool (`A`): change the priority of the area that showed "INVALID_RANGE: conflictZones[0].major".
     Is the edit accepted, and is that message gone from Problems?
   - On the same junction, are the tiny conflict areas gone (D791: 0.5 m or shorter on both roads, as Vissim), and
     are the areas you need still there?

   Anything wrong or surprising? *Owner:* 2026-12-10, on package #171, five screenshots: "ตรวจบน 171 แล้วยังผิดพลาด
   1. ชี้แล้วยังแสดง preview 2. การคลิกซ้ายเฉยๆเพื่อสร้างต้นทาง ควรไม่เกิดอะไรขึ้นเลย 3. การแสดง Preview route
   ไม่ต่อเนื่องบน connector 4. การสร้าง Route ยังคงผิดพลาด". **Not passed; fixed in D792, recheck in item 2.**
2. **Route recheck after D792, and D791's tiny areas** (listed 2026-12-10; package #172). On the junction of your #171
   screenshots, Route tool (`R`):
   - A left click with no origin: does nothing happen at all?
   - Origin set, pointer on a Connector or upstream: only the green bar, no yellow band?
   - Route from the left Link through the diagonal Link to the right Link: does the band start on the diagonal only
     where your Connector joins it, and run without a light line across it at each Connector, also when you choose the
     route in the Routes table?
   - Conflict areas: the tiny pieces gone (0.5 m or shorter on both roads, as Vissim), the areas you need still there?

   Anything wrong or surprising? *Owner:* 2026-12-10, on package #172, two screenshots: "ยังมี Preview เมื่อใช้เครื่องมือ
   route ชี้ที่ Link อยู่ / ไม่สามารถสร้าง Route วนมาที่ link เดินได้ ตัวอย่างดังรูป / ขณะลาก Route ผ่าน Connector Preview
   Route หาย / ยังเห็นการสร้าง Route ย้อนศรอยู่ / การสร้าง route ของ link ที่ต่อจาก connector ควรแสดงเต็ม 2 ช่อง ... /
   CA ชิ้นจิ๋ว (ยาวไม่เกิน 0.5 m ทั้งสองถนน ตามกฎ Vissim) หายไปแล้ว". **D791 passed; Route not passed (D793, D794),
   recheck in item 3.**
3. **Route recheck after D793–D794** (listed 2026-12-10; package #173). On the junction of your #172 screenshots,
   Route tool (`R`):
   - Before the origin is set, pointing at a Link: no green bar?
   - Origin set, dragging over a Connector: does the last preview stay?
   - Your loop to the Link beside the origin Link: is it drawn round the loop, never against travel? If it must pass
     one Link twice, it is still refused (by design); say if you need that.
   - The Link after the 1-lane Connector: is the band on both lanes from where the Connector arrives?

   Anything wrong or surprising? *Owner:* 2026-12-10, on package #173, five screenshots: "ยังสร้าง route กลับมายัง
   link ที่เคยมี Route ไม่ได้ และเกิดเป็นการแสดง Preview ย้อนศร / สร้างโครงข่ายโดยไม่มี Route ไม่มสามารถรันได้". **Not
   passed; the route fixed in D795, recheck in item 4; laps without a route are a milestone (D796).**
4. **Route round a loop after D795** (listed 2026-12-10; package #174). On your racetrack from the #173 screenshots,
   Route tool (`R`):
   - Origin on the entry stem, pointer on the exit stem: is the route drawn round the loop and back down the long Link
     to the exit, with nothing drawn against travel between the two stems?
   - Left click: is it saved, with no message at the bottom?
   - Run it with a vehicle input on that route: do vehicles go round once and leave?

   Anything wrong or surprising? *Owner:* 2026-12-11, on package #174, four screenshots: "ในช่วงของ Route ที่ผ่าน 2 ช่อง
   ยังสร้าง Route แบบ 2 ช่อง ดังรูปที่ 1 / เมื่อลากวนกลับมายัง link ที่เคยลากผ่าน ไม่แสดง Preview ดังรูปที่ 2 / ไม่มีการแสดง
   Preview ที่ Connector ดังรูปที่ 3 / การแสดง Preview เมื่อผ่าน connector มีความผิดปกติ ไม่สวย". **Not passed; fixed in
   D797–D800, recheck in item 5.**
5. **Route recheck after D797–D800** (listed 2026-12-11; package #175). On the networks of your #174 screenshots,
   Route tool (`R`):
   - Image 1's shape: is the band on both lanes where the route has two, narrowing to one before the exit?
   - Image 2: after going round, hover the Link you passed before, below where the first pass came in: is the preview
     drawn, does it end at the pointer, and is a click saved?
   - Image 3: pointer on a Connector: does the band follow onto it with the red bar there, and a click saves nothing?
   - Image 4: where a Connector meets a Link, is the red-circled bump gone?
   - At a junction with a turn pocket beside the through lane, a through route's band now also covers the pocket lane up
     to the stop line (the same rule as image 1). Is that what you want?
   - The shipped behaviours never change lanes by choice, so vehicles stay in their lane in a default Run (D797).

   Anything wrong or surprising? *Owner:* 2026-12-11, on package #175, six screenshots, no text; asked what they show:
   "ร่องดำคั่นระหว่างช่อง (แนะนำ)" / "แถบเลยทางออก, โค้งขวาล่างไม่มีแถบ, วงซ้ายและบน การแสดง Route ผ่าน Connector
   เป็นหยักๆ ผิดพลาด". **Not passed; fixed in D801 (D802 explains one gap), recheck in item 6.**
6. **Route band recheck after D801–D802** (listed 2026-12-11; package #176). On your triangle from the #175 screenshots,
   Route tool (`R`):
   - Where the band covers two lanes: is there no dark seam between them?
   - On every curved Connector: is the band smooth, with no spikes?
   - Round the loop and off at the exit stem: does the band stop where the route leaves, and cover the curves?
   - Round the loop and back onto the bottom Link to the second stem: lane 2 of the last curve stays untinted, because
     vehicles must return to lane 1 before it (D802). Is that acceptable, or should they keep lane 2 there?

   Anything wrong or surprising? *Owner:* 2026-12-11, on package #176, three screenshots: "ส่วนในวงแดง รูปที่ 1
   ไม่จำป็นต้องมีก็ได้ ... ใช้เส้นกึ่งกลาง link และ connector มาต่อกันโดยจุดตัด ... และสร้างการแสดงโดย offset ขอบ link และ
   connector ดีหรือไม่ / จากรูปที่สอง ยังสร้าง Route แค่ช่องเดียวอยู่ / รูปที่ 3 ยังแสดงเส้นทางเกินทางออกอยู่" (full
   words in D803). **Not passed; the band redesigned as the owner proposed (D803), recheck in item 7.**
7. **Route band redrawn per object (D803)** (listed 2026-12-11; package #177). On your triangle and the junction of image 1,
   Route tool (`R`):
   - Is the band one smooth piece over every lane of each Link and Connector the route travels?
   - Does it start where the route comes onto a Link and stop where it leaves, with nothing past an exit?
   - Round the loop and back onto the bottom Link: are both passes covered, and the last curve too?

   Anything wrong or surprising?
   Answered on #178 (owner's words in D808): "รูปที่ 1 การวาด route ถูกต้อง", with two findings on another network
   (cars vanish at a lane's end; a Connector refused), diagnosed in D808.
8. **Lane-change distance (D806–D807)** (listed 2026-12-15; package #178). Asked first on `line-stop-lab`; the
   owner: "ข้อ 8 ไม่เห็นการเปลี่ยนแปลง จาก version ก่อนหน้า". The session's error: that lab's approaches are 220 m,
   so the window moved from 0 m to 20 m, which cannot be seen. Asked again on the same package: open
   `lane-change-lab` (Links of 1,000 m), run it and watch at 1× or 2×:
   - Do cars that must leave their lane keep it until about the last 200 m before its end, then change?
   - Does every lane keep moving, with no car left standing at the end of its lane?

   Does this look realistic? Anything wrong or surprising?

   Answered 2026-12-16 on #181: "ข้อ 8 ผ่าน".
9. **Your #178 network after D809–D810** (listed 2026-12-15; package #179). Open the network you sent:
   - Run it: do the cars change to the lane that goes on and drive on to link-23, with none vanishing at
     the end of link-9?
   - Route tool: drag route-67 on through connector-29 onto link-15. Does it go, and do the cars follow it?

   Anything wrong or surprising?

   Answered 2026-12-15 on #179: "สามารถลากผ่าน connector ตัวที่ลากไม่ได้รอบที่แล้ว ได้แล้ว แต่พอถึง connector ตัวในรูปที่ 2
   ไม่สามารถลากต่อได้" (D812). The drag through connector-29 went. The drag stopped at connector-38, which is item 10.
10. **The route back over link-5 (D812)** (listed 2026-12-15; package #180, now #181). In your network, drag route-67 on
   round the loop: link-1 → connector-13 → link-5 → connector-38 (the Connector in your picture 2) → link-35.
   - Does it go?
   - Run it with your routing decision on link-31: do the cars change lanes on link-5's second pass and leave
     by link-35?

   Anything wrong or surprising?

   Answered 2026-12-16 on #181: "ข้อ 10 ผ่าน".
11. **Passing on a long Link (route (i), D815–D817)** (listed 2026-12-16; package #182, now #183). Off in shipped
   data, so set it on one behaviour: open `lane-change-lab`, Behaviours, the car's behaviour, lane-changing page;
   tick `speedGainEagerness` = 1 and `acceptedDecelerationTrailingVehicle` = 1, and leave
   `discretionaryLaneChangeThreshold` and `kerbLaneBias` unticked. Run and watch the Overtaking and Three lanes
   movements at 1× or 2×:
   - Does a fast car behind a slower one move out, pass, and come back to the kerb lane a few seconds later?
   - Do cars stay on the kerb lane when nothing slower is ahead?

   Does this look realistic? Anything wrong or surprising? Your answer helps the decision on shipping the keys.

   On #188 (2026-12-17, with the session's file `k11-lane-change-lab-keys-on`, both keys set on the car's
   behaviour), the owner's words: "* รถวนรอบ และราวครึ่งหนึ่งออกทุกครั้งที่ผ่านทางออก ถูกต้อง * ถ้าข้างหน้าไม่มีรถช้า
   รถอยู่ช่องริมตามเดิม ถูกต้อง". The first line repeats item 12's question; the passing question (move out,
   pass, come back) and the realism verdict are not yet answered (re-asked). Answered the same day: "* รถเร็วที่ตามหลังรถช้า
   ออกไปแซง แล้วกลับเข้าช่องริมภายในไม่กี่วินาที ผ่าน"; on realism: "อยากทบทวนเรื่องความเร็วการเปลี่ยนเลน และองศาการเลี้ยว
   ที่ให้เปลี่ยนเลน" (lane-change duration and steering angle to be reviewed; keys stay off meanwhile). Reviewed: sources (D833), drawn overlaps measured, the owner chose "6.28 วิ (NHTSA) (แนะนำ)" and kept the 5 m/s floor ("คงไว้ (แนะนำ)"); D834 draws every lane change over 6.28 s. On the next package: does the slower, gentler lane change look realistic, and should the keys ship on? On #189 (2026-12-18): "การเปลี่ยนเลนดูสมจริงแล้ว ทดสอบโดยเปิดคีย์การแซงแล้ว" (D835); shipping the keys asked separately. Then "เปิดคีย์การแซง", "เปิดที่ default": D841 ships the keys in the default behaviour. On the next package, with no key set by hand: do fast cars pass slow ones and return to the kerb lane, as on #189? On #190 (2026-12-18): "เหมือนที่เห็นใน #189" (D842).
12. **Vehicles with no route round a loop (D829–D830)** (listed 2026-12-17; package #187). Draw an entry Link
   (one lane) onto a ring of two Links joined both ways by Connectors. From the end of the ring's second Link,
   draw one more Connector to an exit Link, so it leaves together with the one going round. Put a vehicle
   input on the entry Link with no route (an input on a ring Link is refused as an internal input). Run:
   - Do the cars go round, and do about half of those reaching the exit leave on each pass, the rest going
     round again?
   - Make the ring two lanes with the exit from the kerb lane only, and enter every car on the other lane
     (lane shares 0 and 1). Tick `speedGainEagerness` = 1 and `acceptedDecelerationTrailingVehicle` = 1 on
     the car's behaviour, as in item 11. Do cars move to the kerb lane, some only after a lap, and leave?
   - Where the entry joins the ring, who gives way? (The give-way at a merge is generated as for any merge;
     a priority rule you draw replaces it.)

   Does this look like Vissim? Anything wrong or surprising? Your answer closes D796.

   Answered 2026-12-17 on #187 (with the session's files `k12-loop-one-lane` and `k12-loop-two-lanes`):
   one lane, "รถวนรอบ และราวครึ่งหนึ่งออกทุกครั้งที่ผ่านทางออก ผ่าน"; at the merge, "รถในวงรอ แต่ไม่ได้ตั้ง conflict
   area มา และเมื่อตั้ง CA แล้วไม่สามารถ run ได้" (`CONFLICT_SINK_TOO_CLOSE`, fixed by D831, package #188); two
   lanes, "ผ่าน". On #188 with `k12-loop-one-lane-ca` (2026-12-17): "ผ่าน รถวนรอบ และราวครึ่งหนึ่งออกทุกครั้งที่ผ่านทางออก
   และรถที่อยู่ในวงรอ". Item 12 passed; D796 closed (D832).

## L — Detectors and actuated signals (M4.1, D853–D861)

1. **From a fixed plan to an actuated one** (listed 2026-12-22, D855, D856; package #192). *File → Open example →
   Four-leg signalised junction*, saved under a new name. B1 (two rings) extends this tool and this dialog, so what you want
   changed is cheapest to say now.
   - **Detector tool (`D`):** Ctrl+right-click each approach just before its stop line, once with *every lane*. Is the right
     phase already ticked? With the Select tool, drag a zone and one of its ends: easy to grab with your mouse?
   - **Signal controllers → the controller → Operation: Actuated by detectors.** Enter a minimum green and a passage time
     of your own for each phase (the program suggests none). Are the names, the order of the columns and the messages
     what a signal engineer expects?
   - **Run.** Do the status above Properties, the filled zones and the phase names at the stop lines let you follow why
     each green ends?
   - **Results → Micro → Signal phases,** then *Run seeds*. Are these the figures you would report, and is one missing?

   *Session note (Linux, no verdict):* `detector-ui` places, drags, switches, runs, undoes and reads the figures; the
   values equal the engine's. How it feels, and whether the words and figures are right, only you can say. *Owner:* 2026-12-23, on package #192, two
   screenshots (the open *Lane* list with "West exit · lane 1" lit and phase 2 East ticked; the Detectors tab with 12
   rows, three a leg): "เลือกเฟสได้ถูกต้อง ใช้ Select ลากตัวตรวจจับกับปลายได้ถนัด" / "การเลือกเลน ถูกต้องหรือไม่
   ช่วยตรวจสอบ" / "ชื่อช่อง ลำดับ และข้อความ ตรง สามารถเข้าใจได้" / "จบเพราะรถที่จอดรออยู่แต่ละรอบหมด" / "ไม่ขาด".

   *Session, on the lane question (Linux, the shipped project, no verdict):* Ctrl+right-click at three stations of each of
   the 28 Link lanes opened the dialog on that lane 84 times of 84, with that lane lit in the list and its own leg's phase
   ticked (none on a lane without a stop line). The 12 rows are the 12 lanes that have a stop line, each with its leg's
   phase. In an open list the lit row follows the pointer, so it is not the chosen lane until it is clicked. Where
   two Connectors cross, the click can take the other one (4 of 84); the preview shows which before the click.
   **Passed** 2026-12-23, after this answer: "L1 ผ่าน เริ่ม B1".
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
   *Owner:* 2026-12-31, on the agent's entry in package #209: "L2 ผ่าน ปิด M4 ได้เลย". **Passed**; M4 closed (D897).

## M — The urban corridor example (D876–D880)

1. **Is it plausible?** (listed 2026-12-24; package #200). *File → Open example → Urban corridor, eight junctions*: Run it
   fast. Do the layout, the turning lanes, the 6 m corners, the queues and the drivers at the eight junctions look like a
   town road to you? What is out of place? Nothing waits on it; it says what the example should show next.

   *Session note (Linux, no verdict):* over seeds 42–45 every vehicle finishes, and the mean delay is 71.4 s. Every number in
   it is an example. *Owner:*
