# PROGRESS archive — 2026-12-02

Whole entries moved from the live PROGRESS log, newest first.

## 2026-11-26 — `lineRest` always on, `lineSetback` 1 m by default (D677)

- **Owner:** asked whether to remove `lineRest` and `lineSetback`. The session recommended removing only the switch,
  because off brings back the standing gap and the 10–14 s crawl (LINE_STOP §1). Then: "ตามแนะนำ
  ไฟล์ที่บันทึกโดยปิด lineRest เปิดได้โดยไม่สนค่านั้น พร้อมแจ้งเตือน ตั้งค่าเริ่มต้น lineSetback ไว้อย่างเหมาะสม".
- **Done** ([LINE_SETBACK §9](../reference/LINE_SETBACK.md), [LINE_STOP §11](../reference/LINE_STOP.md)):
  - Run settings has no `lineRest` box.
  - A file's `clampRules.lineRest` is checked and ignored, never written. A file saved with it off opens with
    `EDIT_LINE_REST_IGNORED` in the message line (Thai and English).
  - `ClampRules::lineRest` stays engine-only, for rows and the M6 U record.
- **Default:** an absent `lineSetback` is 1 m (`kDefaultLineSetback`):
  - the source is SUMO's `jmStoplineGap` at signal stop lines, and the NGSIM look's median is 0.96 m;
  - at 1 m, the measured options show no red pass and delay within 0.4 %, except W74 on M2.6 (+4–6 %);
  - the dialog shows 1 with a note when unticked;
  - an explicit 0 rests at the line.
- **Rows:**
  - BA245, BA273 and BA274 amended;
  - rows that pin the at-the-line law (BA239, BA247, BA262, BA268 and the rest of `linestop`) set `lineSetback` 0;
  - `signal-ui` checks the missing box, the warning and that Save drops the value.
- **Verified (Linux only):** `check` passes, `ctest` 378/378; `multra-cli 42` byte-identical before and after. The owner's look is F12 e on the next package (rule 3).

## 2026-11-26 — The owner's F8 and F12 findings: cell editors, unused tables, kept values (D676)

- **Owner, on package #153** (`ae07ab7`), with two pictures of the CC1 table:
  - "เมื่อสร้างตารางใน Distribution และเพื่อมาใช้ Fixed ควรแสดงตารางด้วยสีที่จางลงเพื่อให้ผู้ใช้มองเห็นว่าตารางไม่ถูกใช้"
  - "การดับเบิลคลิก เพื่อเติมตัวเลขช่องที่ขึ้นมาให้แก้ไขตัวเลขไม่ตรงกับช่องตารางเดิม ตรวจสอบตารางอื่นๆในโปรแกรม ที่มีข้อผิดพลาดแบบเดียวกัน"
  - "พฤติกรรมเดิมของ W99 ในการไม่ติ้ก lineRest และ lineSetBack รถก็จอดห้างจากเส้นอยู่แล้ว … การตั้ง 2 ค่าที่จะทำให้การตั้งค่าซ้ำซ้อนหรือไม่"
  - "เมื่อติ้ก lineSetBack และตั้งค่า เป็น 1 … เอาติ้กออก … กลับมาจะติ้กใหม่พบว่าค่า 1 ที่ตั้งไว้ หายไป โปรแกรมควรคงค่านี้ไว้ … ตรวจสอบช่องอื่นๆทั้งหมดในโปรแกรมด้วย"
- **Fixed in the shell** (D676; no engine or file change):
  - Reproduced offscreen: the editor of a 99×23 cell was 91×24 at (4, 2). Every table without a delegate of its own
    now places it on the whole cell, so the fix reaches every table at once.
  - A disabled table is muted (grey cells and headers, no current-cell frame).
  - Seventeen places hid a value behind a tick box or a choice and dropped it on Confirm. Each now keeps it for the
    session and brings it back when ticked again. It is never written to the file.
  - The W99 fields show 0.35, not 0.34999999999999998.
- **Answered, no change:** with `lineRest` off, each model rests at its own standstill gap short of the line. For W99
  that is CC0, measured at a median of 1.40 m (LINE_STOP §1), which is why it looks like `lineRest` plus 1 m. The two
  are not the same: the off-mode gap is also the gap between queued cars, it applies at every kind of line, and
  for the prototype and W74 it comes with a 10–14 s crawl. `lineSetback` acts only under `lineRest`.
- **Rows** in `behaviour-library-ui`: the editor is on its cell; the CC1 curve is kept beside *Fixed*;
  `lineSetback` 1 survives untick and re-tick.
- **Verified (Linux only):** `check` passes, `ctest` 378/378; F8 and F12 stay open for a recheck on the next package (rule 3).
