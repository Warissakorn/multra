# PROGRESS — MULTRA

Newest entry at the top: a few lines a day, linking what holds the detail. The rules are in [AGENTS](../AGENTS.md#recording-work); older entries are in the
[archive](archive/README.md), and next work in [NEXT](NEXT.md).

---

## 2027-01-02

- **M5.1's junction table is in** (owner: "ตามแนะนำทั้งหมด เริ่มเขียนโค้ดเลย"; D900–D902, [NODE_REPORT §6](reference/NODE_REPORT.md#6-as-built)). A Node's
  delay starts at the approach's start and its queue at the stop lines, so M2.6's West approach is D in both polygons (C or D before).
  `--report` and *Copy report table* give one table per Node, and M2.6 ships with its Node.
- **Data for M5.7 found** (owner: "หาข้อมูลมาใช้ได้หรือไม่"; D903): one junction with counts, timing sheet and aerial image, all public, in
  [studies/spring-hill-kedron](../studies/spring-hill-kedron/README.md). Drawn by a program over the image at the owner's word ("ไม่ต้องวาดเองได้หรือไม่", D904) and run: 27.1 ± 1.5 s, C, in the PM peak.
- **Turn on red** (owner: "ทำต่อเลย"; D905, [TURN_ON_RED](reference/TURN_ON_RED.md)): a signal head may let its kerb-side turn go after a full stop, into a gap
  from the HCM; schema 97. At Spring Hill the right turns fall from 16–59 s to 8–37 s and the junction to 24.6 ± 1.4 s.

## 2027-01-01

- **The owner chose M5** ("เริ่ม M5 ตามแนะนำ"). The contract of what is left of M5.1 is written with its options measured (D899,
  [NODE_REPORT](reference/NODE_REPORT.md)): on M2.6 one approach gets LOS C or D from the same run by how the Node is drawn. No code changed.

## 2026-12-31

- **An agent on the owner's PC checked package #210 (D898):** every fix of D896 holds there, lists in cells opened 60 times of 60 by double click, and the CLI numbers are the
  same. Two small things it noticed are put right after #210.
- **An agent on the owner's PC entered the L2 timing sheet in package #209** in 3 min 58 s, equal to the sheet, and it ran without error; Linux gives the
  same numbers. **The owner passed L2, and M4 is closed (D897);** adaptive and external control go on as M4.3. What got in its way is fixed (D896); the double click is the one not reproduced here.

## 2026-12-30

- **An agent on the owner's PC checked package #208 (D895):** D894's fixes hold and the CLI numbers are the same. Its tooltip was wrapped to the last
  one's width; that, the row chosen after Undo, keys after a toolbar click and narrowed dialogs are fixed. The cut first letter did not appear again.

## 2026-12-29

- **An agent on the owner's PC checked package #207 (D894):** D893's fixes hold, the CLI numbers are the same, and a corridor run reached 600 s with no
  error. **Opening an automatic conflict area no longer makes it give way;** its dialog opens first. A Link's end under a detector can be dragged.

## 2026-12-28

- **An agent on the owner's PC checked package #206 (D893):** its CLI numbers equal Linux's, tables, paste and zoom (34 ms median) passed; the
  Objects area's height and an input's lost vehicle type are fixed. **Edit dialogs confirmed unchanged now change nothing;** a conflict area's could
  have changed a run.
- **An agent on the owner's PC checked package #205 (D891):** tables, zoom (25–42 ms median), panel buttons at 20× (26 of 26) and the earlier fixes passed;
  six screen faults are fixed. **On the owner's yes a left turner no longer runs through a waiting
  car** where a Connector leaves before its Link's end (D892): M2.6's left turns are delayed 5–7 s more, no other example changes.

## 2026-12-27

- **The object tables share one behaviour (D890):** edit in the cell, Enter down, filter, hidden columns ([OBJECT_TABLE](plans/OBJECT_TABLE.md)).
  Owner: "ย้ายตาราง คงการลบ Connector ตามแนะนำ", "ย้าย 3 ตารางที่เหลือต่อเลย แล้วสร้างแพ็กเกจ Windows".
- **A vehicle that stops in mid lane change is drawn into its lane (D889);** results unchanged. Owner: "ให้ภาพรถเลื่อนเข้าช่องจนจบ ตามแนะนำ".
- **A second check of package #202 (D888):** tables, paste, CSV, automation and map passed, results equal to Linux; a Link drag that deletes a Connector
  now says so, and four screen faults are fixed. Vehicles drawn over each other were a display choice (D889).
- **An agent on the owner's PC checked package #202 (D887):** results equal to Linux, a wheel step answered in 25–77 ms; the six screen faults it
  found, five of them in the way of L2, are fixed.
- **Zooming a large network no longer falls behind the wheel (D886),** same picture ([NETWORK_CAPACITY](reference/NETWORK_CAPACITY.md)).
- **Seven contracts and ROADMAP's M2–M3 cut to current rules and results (D885),** originals whole in the archive. Owner: "ตามแนะนำ เริ่มรอบสองเลย".
- **Rules and docs cut to what is used (D884).** Owner: "ทบทวนกฎต่างๆ ที่เกินความจำเป็น", "ทบทวนเอกสารอื่นๆที่เขียนเกินความจำเป็นด้วย",
  "ตามแนะนำ เริ่มรอบแรกเลย". [READINESS](reference/READINESS.md) is the pilot of a contract without its slice history.
- **The docs arranged for the session that reads them (D883).** Owner: "ต้องการปรับเอกสารทั้งหมดให้เหมาะกับ repo มากที่สุด".
- **A run and an edit in about half the time (D882),** byte-identical ([NETWORK_CAPACITY](reference/NETWORK_CAPACITY.md)).

## 2026-12-24 to 2026-12-26

- **An example of eight junctions** (D876–D878), with 6 m corners (D879, [JUNCTION_CORNERS](reference/JUNCTION_CORNERS.md)).
- **Windows built and ran it differently in the last bit** (D880, D881): lengths are compared to a micrometre, and a test loads the committed file.
- **Owner on #199:** "เปิดไฟล์แล้วแล็คมาก ขณะยังไม่รัน แค่เลื่อนหน้าจอ และซูมเข้าออก", "ไม่สามารถรันได้". Opening, drawing and editing
  made faster (D881).

## 2026-12-22 to 2026-12-24

- **M4.1, detectors and actuated signals:** engine to outputs (D853–D856, [SIGNAL_ACTUATION](reference/SIGNAL_ACTUATION.md)), then two rings
  (D857–D861, [SIGNAL_RINGS](reference/SIGNAL_RINGS.md)) and what followed the owner's looks (D862–D875). Owner: "L1 ผ่าน เริ่ม B1".

Earlier: motorcycles, routes, tables and M10/M12's close (D745–D852) in the
[log of 2026-12-27](archive/PROGRESS-LOG-2026-12-27.md).
