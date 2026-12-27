# PROGRESS — MULTRA

Newest entry at the top: what changed and why. The rules are in [AGENTS](../AGENTS.md#recording-work); older entries are in the
[archive](archive/README.md), and next work in [NEXT](NEXT.md).

---

## 2026-12-27 — The documentation revised for the sessions that read it (D883)

- **Owner:** "ต้องการปรับเอกสารทั้งหมดให้เหมาะกับ repo มากที่สุด".
- **Read every session, or first:** AGENTS is a sequence of steps, then rules and the conventions the code does not show. NEXT holds open
  items only, and `multra-check-docs` now fails past 10,000 characters: D682's limit was a request, and NEXT had grown to 15,600.
- **Reached by task:** the reading map names one contract first per task. The contract index is grouped, and each line says when to open the
  file; 59 contracts were in no row of the map before.
- **Corrected against the code:** 21 contracts open with their status. Six had said that nothing was built, or that W99 or motorcycles did not
  run. README, ARCHITECTURE, PROBLEM and VISSIM_PARITY had the same kind of line.
- **Moved whole to the archive:** answered owner items, older packages, the milestones' slice histories, three finished plans, nine old entries of
  this log. D600–D799 are frozen in their own file (D486).
- **Unchanged:** decisions, the owner's words, evidence, specifications, every gate.

## 2026-12-24 to 2026-12-27 — The urban corridor, and large networks (D876–D882)

- **An example of eight junctions** (D876–D878) with coordinated and actuated signals, an OD matrix and 6 m corners (D879,
  [JUNCTION_CORNERS](reference/JUNCTION_CORNERS.md)).
- **Platforms differ in the last bit:** the builder failed on Windows in #198 (D880), and the shipped file would not Run there in #199
  (D881). Generated lengths are now compared to a micrometre, and a test loads the committed file.
- **Owner on #199:** "เปิดไฟล์แล้วแล็คมาก ขณะยังไม่รัน แค่เลื่อนหน้าจอ และซูมเข้าออก", "ไม่สามารถรันได้". Opening, drawing and
  editing were made faster (D881), then a run and an edit again (D882), with byte-identical results
  ([NETWORK_CAPACITY](reference/NETWORK_CAPACITY.md)).

## 2026-12-22 — M4.1 starts: detectors and actuated signal control, engine to outputs (D853–D856)

- **Owner:** asked what to develop next. The session recommended M4.1 and the owner said "เริ่ม M4.1".
- **Contract first:** [SIGNAL_ACTUATION](reference/SIGNAL_ACTUATION.md), one ring, with the terms from the owner's
  HCM 7 copy. Where the HCM is silent the contract says so; NTCIP 1202 was not read.
- **Slice A1, the engine:** detector zones on compiled segments, and phases with minimum and maximum green, passage
  time, recall and locked calls. Rows ACT1–ACT15 were written failing first (13 of 15 on a stub).
  - ACT8 found a real fault: with a recall from time 0 the first maximum ran one tick long.
  - Two of four mutations survived at first; ACT4 and ACT6 each gained a case and now catch them.
- **Slice A2, the authored objects (D854).** The owner took all three recommendations: "ตามแนะนำ เริ่ม A2".
  - Schema 91: `network.detectors`, and `actuated` with each group's `actuation` on a Signal Controller. The fixed
    plan stays beside it, so switching either way loses nothing.
  - Deleting, splitting, reversing, copying and lane edits follow the rules of SIGNAL_ACTUATION §10.4. A phase left
    without a detector stops Run, not the edit.
  - Meso, Node analysis, NEMA and UTDF refuse an actuated controller: none guesses a green.
  - **An older fault found and fixed:** a study-area run dropped every signal head standing on a Connector, so
    junctions built from a template ran without signals. Earlier study-area results over such a Node need a rerun.
  - The editor runs such a project but cannot make one yet; that is slice A3.
- **Slice A3, the editor (D855).** Mockup first; the owner accepted it: "ตามแนะนำ เขียนโค้ด A3 เลย". Detector tool, tab and
  grips; fixed time or actuated in the controller dialog; phase, timers and occupied zones during a run.
  - Minimum green and passage time stay blank until entered: the fixed plan does not say them.
- **Slice A4, the outputs (D856).** Greens, gap-outs, max-outs, skips and green share per phase, by run and by seed.
- **Windows package #192** passed on both systems and the owner passed L1 ("L1 ผ่าน เริ่ม B1"); B1's contract is
  [SIGNAL_RINGS](reference/SIGNAL_RINGS.md) (D857). **B1.1, the engine (D858), B1.2, schema 92 (D859),
  B1.3, the editor (D860), and B1.4, an example (D861), are in:** "ตามแนะนำ เริ่ม B1.1", "เริ่ม B1.2", "ตามแนะนำ เขียน B1.3", "เริ่ม B1.4". Package #193 holds them; its window growth and stuck panel are fixed, Properties has folding headings and the signal status its own panel ([D862, D863](evidence/ui-review-2026-12-23.md)). On #195 the owner passed the steady signal status, the compact UI, the centred text and the controller dialog's heads (D865, D866): "ผ่านทั้ง 4 ข้อ". A published timing sheet for the M4 gate (D867) and, from it, a detector's delay at schema 93 (D868) are in; so are protected-permitted turns, schema 94 (D869, "ทำเลี้ยวแบบรอช่องว่างเลย"), and a second maximum by time of day, schema 95 (D870). HCM Node analysis on average phase durations (A8, D872–D875). The owner closed three older
  sheet items already passed or replaced: "ปิด J1 F13 F14 ได้เลย".
- **`types.hpp` split** as NEXT asked of the first slice that edits `SimState`: the run's state is `state_types.hpp`
  (498 → 385 lines). `types.hpp` includes it, so rebuild time is not improved and was not measured.
- **Corrected:** NEXT and ROADMAP still listed M11.5's S1 as open. It and placed decisions are in since D550–D551
  (MESO_ASSIGNMENT §9, §11); M11 waits only on its benchmark.
- `ctest` 410/410 on Linux; shipped projects unchanged; +0.24 % step cost (A1). [Evidence](evidence/signal-actuation.md).

## 2026-12-03 — S1-g's lost-time reading corrected (D744); the M3.8.0 motorcycles contract, slice 1's interface slices 1–3 and slice 4 started (D745–D852)

- **Owner:** asked for an outsider's review (`/scrutinize`) of the M6 evidence, then "แก้เลย".
- **Found:** [m6-s1g-run](evidence/m6-s1g-run.md) put S1-g's lost-time gap (0.35 against 1.79 s) mostly on the
  front-against-rear crossing, citing rank 1's ≈2 s. By rear, rank 1's delay cancels between `h[1]` and `h[2]`, and
  only rank 3's rear time stays.
- **Bounded instead** (line speeds from the run, a 4.5 m car):
  - lost time by rear is 0.72–0.95 s, still 47–60 % below 1.79 s, so the larger part is behaviour;
  - `s` by rear is 1,876–1,895 veh/h (+5.8 to +6.9 %), so the shown gap can only widen.
- **Also:**
  - [m6-rerun](evidence/m6-rerun.md)'s reading of S2's rise near `x` 1 is marked not bisected (the start-up ranks
    changed too);
  - the 8.1 km/h is cited to its file.
- **Unchanged:** no figure, verdict, code or contract.
- **Owner:** asked how motorcycles behave (as small cars: one per lane, centred, the car's laws), then "เริ่ม M3.8".
  **D745:** [MOTORCYCLES](reference/MOTORCYCLES.md), docs only:
  - one rule: a filtering rider sets a lateral target beside a slow leader where its body fits clear by `dLat`, and
    returns inside its lane when nothing is left to pass;
  - lane sharing and forming at the line then follow from LATERAL §6–§7;
  - behaviour keys `filterBelowSpeed` and `filterStartGap`, which need the lateral keys; rows BA288–BA296; no value;
  - choices (keys on the behaviour, the side order, going ahead of M3.7.1) are OWNER_SITTING item 57.
  - SIMULATION's stale "motorcycles are not offered" is corrected: the type ships as data (D333).
- **Owner:** asked whether riders stay in the lane's centre (yes, every vehicle does today) and how SUMO does it
  (sublane `latAlignment` per type, default centre; no filtering rule). Then "ตามแนะนำ" on item 57 (4). **D746:**
  `desiredLateralPosition` (`kerb`, `centre`, `offside`, `any`) added to MOTORCYCLES §4–§6, rows BA297–BA299. Item 57
  (1)–(3) stay open until confirmed.
- **Owner:** "ตามแนะนำ" (item 57 (1)–(3)) with `/codebase-design`. **D747:** item 57 closed; slice 1's interface in
  [MOTORCYCLES §11](reference/MOTORCYCLES.md#11-slice-1s-interface-d747): the keys inside `LateralParameters`, a core
  `lane_sharing` module, a project JSON module, a `Kind::lateralPosition` row. Reading the dialog found it would drop
  the keys on any edit (`keepShared` resets `lateral`), so the carry-through is in the slice and in BA289.
- **Owner:** "ทำต่อเลย". **D748:** slice 1 implemented: the three keys at schema 89 (`lane_sharing` in core,
  `behaviour_lane_sharing` in project, a `Kind::lateralPosition` schema row), the dialog carries them through an edit.
  BA289 written failing first (6 of 8 on stubs; the dialog case without the carry-through), then 8 of 8 and the dialog
  case pass; BA288 kept (`multra-cli 42` unchanged). [Evidence](evidence/lane-sharing-codec.md).
- **Owner:** "ทำต่อเลย". **D749:** slice 2 implemented: §4 in the tick (`laneSharingTargets`), with a target that
  lasts one tick, so the lane-change readers of `lateralTarget` are unchanged. BA290–BA299 were written failing first
  (7 of 10 on a stub), then all pass; three mutations are caught. BA288 kept. Off-path Ir +0.0016 %. Switched on, the
  six-vehicle BA290 scene costs +50 %, over §8's 10 % bar; the decision is open. [Evidence](evidence/lane-sharing-target.md).
- **Owner:** "ตามแนะนำ". **D750:** the cost is accepted for now (read as option 1, said so) and measured again on
  slice 3's lab.
- **D751:** slice 3 implemented, read as the same "ตามแนะนำ":
  - [MOTORCYCLE_LAB](reference/MOTORCYCLE_LAB.md): a shipped lab of three scenes (a two-lane signal queue, a 4.5 m
    lane, kerb riding), the one project with §6 keys, all lab placeholders;
  - the behaviour dialog's three fields, refusing on the validator's issue;
  - BA300–BA303 failing first, then passing; BA288 names the lab as its one exception.
- **D752:** the lab's clamps (39 and 31 at seed 42) led to two changes in §4, BA304–BA305:
  - D208's lane-based test is skipped for a §4 target;
  - §4's clear test reads the swept band.

  Left: 15–74 and 6–17 clamps per 900 s seed in scenes 1–2. They come from LATERAL §6's speed-widened band, not
  filtering (0–4 without the keys), and are stated in MOTORCYCLE_LAB §4. No overlap, no removal.
- **The lab's cost** is +55.9 % (`stepSimulation` Ir), still over the bar, so sharing the bodies is its own slice
  (D750). OWNER_SITTING item 58 is the Windows look. [Evidence](evidence/motorcycle-lab.md).
- **D753** (`/codebase-design`, plan approved): one build of the bodies for §4 and `moveLaterally` measured at
  −0.13 % (a first cut +8.6 %) and not kept, since each pass still scans every vehicle. The seam `moveSideways`
  ships; event hashes identical.
- **D754** ("ทำงานถัดไป"): slice 4 started. Minh, Sano and Matsumoto (2005) read in full: rider-with-rider spacing
  only, no preset. OWNER_SITTING item 59 asks where values come from. [Evidence](evidence/motorcycle-sources.md).
- **Owner:** "ตามแนะนำ" (item 59 (a)). **D755:** Wong, Lee and Chen (2016) read; the 5th percentiles of riders'
  lateral spacing, 0.36 m below 20 km/h and 0.60 m at 40–60 km/h, are proposed as LATERAL §6's clearances (item 60).
  Nothing ships without `maxLateralSpeed` and the filtering keys.
- **Owner:** "ตามแนะนำ" (item 60 (a)). **D756:** the clearances are taken, flagged uncertain. Agrawal et al. (2026)
  read for `maxLateralSpeed`: no maximum, so item 61 proposes 0.6 m/s, the upper end of the stream's lateral speeds.
- **Owner:** "ตามแนะนำ" (item 61 (a)). **D757:** the cited rider preset `rider-lateral-cited.json` (three lateral keys
  on SUMO's `w74` defaults), not loaded, with a test. The lab with these values: all arrive, no overlap; fewer riders
  share a lane (−31 % / −12 %) and clamps rise (+25 % / +28 %).
- **Owner:** "หาต่อ". **D758:** Minh et al. (2007) read: riders' reaction time 0.79 s and a start-to-act distance of
  about 14 m. The filtering speed's paper (Promraksa et al. 2022) refuses the session's client; item 62.
- **Owner:** "ตามแนะนำ" (item 62 (a)). **D759:** the rider preset gains `reactionTime` 0.79 s; the owner is to attach
  Promraksa et al.'s PDF.
- **Owner:** attached the PDF. **D760:** read in full; item 63 proposes `filterBelowSpeed` 30 km/h (its definition)
  and `filterStartGap` 14 m. Package #159 built (both jobs passed).
- **Owner:** "ตามแนะนำ" (item 63 (a)). **D761:** both filtering keys are in the rider preset, so a rider from it filters.
- **Owner (#159):** "แท็ปนี้เปลี่ยนแท็ปให้ โดยการ scroll mouse ตรวจสอบทุกแท็ปในโปรแกรม". **D762:** the wheel no longer switches tabs anywhere (D708's rule covers tab bars).
- **Owner (#159):** "E32 ผ่าน"; J1 and item 58 passed; "กลุ่มแผงด้านล่าง (D709–D713) ลากกลุ่มหนึ่งออกมาให้ลอยไม่ได้ ลากออกมาทั้งแถบหลักที่มี 6 แถบ ไม่ได้ หรือปิดก็ไม่ได้". **D763:** a tab drags its group out; dragging all six and closing need a title
  row (¾ row of Tables) or a merged strip, asked. Hover-edit in tables (OD, signals) still seen: the Excel-style tables, next.
- **Owner:** proposed Excel-like panels and a split inside a group; "ตกลง". **D764:** one group at a time, small
  tabs below, a title row on every group, Links beside Lanes in one panel. Next: Excel-style tables, then this.
- **D765:** every field on a table cell (OD grid, signal tables, about 35 tables) reads as a value until clicked;
  the pointer changes nothing. One style rule; tests on a fixture, the OD grid and a signal group.
- **D766:** D764 built: Network alone after Reset, "+" calls a group up stacked, small tabs below, a title row on
  every group, Links beside Connectors by a tab's menu or a drop. Tables still nine rows.
- **Package #160** built (`f7fd291`, both jobs passed) for the owner's look at D762–D766.
- **D767:** signal heads on one stop line share one pole (owner: "แก้เลย"); E32 shows four poles, one per approach. Package #161 (`46c6000`, both jobs passed) for the owner's look at D762–D767.
- **Owner on #161:** Properties flickered (D768: the summary measures without its scroll bar); bottom tabs a little
  larger (D769); a click opened a table field, "แบบ Excel (แนะนำ)" (D770: click selects, double click/F2/typing edits). Package #162 (`33d8f98`, both jobs passed).
- **D771:** on #162 the pointer alone still selected a cell ("แค่เลื่อนเมาส์ผ่าน ไม่ได้กด"): the view focused a cell's field on a mouse move; stopped. Package #163 (`d1dd372`, both jobs passed).
- **D772:** View → Objects needed two presses ("ต้องการ 2 ครั้ง"); its tick was stale at startup; a press now turns the groups over. **D773:** a group shrinks as far as dragged, page tabs in view. Package #164 (`d46bfef`, both jobs passed). **D774:** a selected cell draws its frame alone (the OD grid's inner box). Package #165 ([run](https://github.com/Warissakorn/multra/actions/runs/47367428383), `717d006`, both jobs passed).
- **D775–D778 (owner on #165):** the selection outline lives in the viewport, so it can no longer stand a row header's width left of the cell ("เปิดมาแล้วคลิกทันที ไม่ตรง"); one frame on a selected cell; rows 4 px taller; typed lists edit as text, Alt+Down/F4 open a list. Full suite 393/393. Package #166 ([run](https://github.com/Warissakorn/multra/actions/runs/47491440828), `2f8be9e`, both jobs passed). Owner on #166: all four "ผ่าน".
- **D779 (owner: "ทำเลย"):** a table cell's widgets in one module, `cell_fields` -- one cell lookup, the overtaken focus rule and D683 widening moved in, the cell-field style rules beside them; no behaviour change, suite unchanged.
- **D780 (owner: "แก้ทั้งหมดเลย"):** the seven code-review findings on D775–D779 fixed (F4 alone opens a list; no n² raise or cell scan in a large grid; typed-list Esc restores the item; a cell click closes the help popup; the outline follows selection mode and viewport; compact-ui row floor). Suite 393/393. Package #168 ([run](https://github.com/Warissakorn/multra/actions/runs/47523384361), `665bde0`, both jobs passed). Owner on #168: "ทดสอบ #168 ผ่านทั้งหมด". D768 on #168: "แถบ Properties (D768) ผ่าน ไม่กระตุกแล้ว".
- **D781:** the skill `.claude/skills/owner-check-triage` sorts what is asked of the owner (only the owner and work waits / only the owner and nothing waits / a session can observe it) before it reaches the sheet.
- **D782:** the owner-check skill follows D602: a listed item closes only in a batch the owner approves; an item that gates a milestone is always owner-only. NEXT's owner order brought up to date.
- **D783:** before item 42, the dialog sweep reaches the six Macro set editors again (0 of 7 panel buttons since D764). Their ID cells are no longer cut (the current-cell frame now fits a fitted column), and L1 keeps Qt's English OK/Cancel out of Thai dialogs. Package #169 (`3f28f0c`, run 48229167375) built with both jobs passing; it carries item 42's five checks. Owner on #169: "item 42 ผ่านทั้ง 5 ข้อ".
- **D784:** C18 prepared. The Consistency page has no geometry finding in English or Thai at scales 1 and 2. A shipped example, *Study area across levels*, opens with a study area fed from Macro. Its builder now holds the study-area corridor for the tests too. Owner on the batch: "อนุมัติปิด Cancel, stale และ Export ตามที่เสนอ"; three parts of C18 remain (the fit on Windows, the Thai name, no pass/fail colours). Package #170 (`6d08fd6`, run 48257843989) built with both jobs passing. Owner on #170: "C18 ผ่านทั้ง 3 ข้อ".
- **D785:** M12 closes by the owner's ruling ("ปิด M12"). The gate rows were re-run before recording, 6/6 pass, and the look passed (C18). The not-yet-validated marker stays.
- **D786:** MA15's capacities c = (2, 4, 3) read from the printed Figure 5.1 in the owner's PDF (p. 130); Tables 5.1 and 5.4 match the evidence. Macro rows 13/13. Item 21's benchmark question stays the owner's.
- **D787:** M10 closes by the owner's ruling ("ตามแนะนำ"), with item 21. The gate rows were re-run before recording, 46/46 pass. The not-yet-validated marker stays.
- **D788–D790:** the owner reviewed Route, Conflict areas, Vehicle input and Link connector with screenshots. Route: Ctrl+right-click sets the origin, left clicks add destinations, and no preview shows over a Connector or upstream (D788). The route band now comes from one module, `routeLaneBand`, which draws only the lanes the compiled routes use (D789; owner: "ตาม simulation"). A conflict area starting on a mid-Link section cut compiled out of range and refused every edit; reproduced and fixed (D790). Tiny areas: the vehicle-band filter was not built, because motorcycles ride at lane edges (M3.8); it goes back to the owner. Package #171 (`3b50e45`, run 48482138715) built with both jobs passing.
- **D791:** asked how Vissim handles tiny areas, the owner took the recommendation ("ตามแนะนำ") after a `/scrutinize`: an overlap 0.5 m or shorter on both paths is not offered automatically nor by Add crossing areas (Vissim 2021 help); authored ones stay with an advisory; the 5 m rule is not adopted. The full suite, junction templates and shipped examples included, is unchanged.
- **D792:** on #171 the owner found Route still wrong ("ตรวจบน 171 แล้วยังผิดพลาด", four points). Fixed: no band, only the origin bar, until a reachable destination is hovered; a left click that adds nothing is silent; a lane joined on a later Link is tinted only from where the route arrives (the first lane-change span onto it); a chosen route's objects are outlined as one road, so no end edge crosses the band. New `route-band-ui` test on the screenshot's junction; the seam check failed without the fix. Package #172 (`8dc5095`, run 48503804071) built with both jobs passing.
- **D793:** on #172 the owner passed D791's tiny conflict areas ("CA ชิ้นจิ๋ว ... หายไปแล้ว") and found Route still wrong (five points). Fixed: no green bar before the origin is set; passing over a Connector keeps the last preview; a destination upstream of where the route's Connector arrives on a later Link is refused (the "ย้อนศร" the owner saw). A loop ending on the other direction of a two-way road was not reproduced with separate Links; a loop through one Link twice is refused by design and goes back to the owner.
- **D794:** the owner chose to fix the simulation: vehicles may change onto every lane of a later Link that leads to the route (joined chains kept beyond D459, with D95 discretionary spans), and the band shows both lanes. Four-leg routes 24→32; no outcome changed, since default behaviours have no discretionary threshold. Package #173 (`06500d2`) built, both jobs passed; K item 3 waits on the owner.
- **D795–D796:** on #173 the owner found a route could not come back onto a Link it had used and was previewed against travel, and a loop with no routes would not run. Fixed (D795): the route search knows stations, so a Connector behind the vehicle is never offered and a Link may be passed twice over different stretches. The owner chose laps for routeless vehicles like Vissim (D796); that needs core to choose ways out while running, a separate milestone, with Vissim's behaviour not yet cited. Package #174 (`482d04e`) built, both jobs passed; K item 4 waits on the owner.
- **D797–D800:** on #174 the owner found the route kept one lane where it has two, no preview going back onto a Link already passed, none on a Connector, and a bump in the band at a Connector. Fixed: vehicles may use a lane that ends before the exit and change back, when their behaviour changes lanes by choice (D797; the shipped catalogue does not); a route may end on a Link it passed before, before where it first came in (D798); the band follows the pointer onto a Connector (D799); the band is inset at the Connector mouth (D800). EDITOR_WORKFLOW gains the route pipeline, pointer to run. Package #175 (`6977f7b`) built, both jobs passed; K item 5 waits on the owner.
- **D801–D802:** on #175 the owner found a seam between the band's lanes, spikes on curved Connectors, and on the triangle a band past the exit with a bare curve. One cause: D800's mitred inset, which also turned the band inside out on that loop. Fixed with overlapping lanes and a round erosion (D801). The lane family was checked on the triangle and is right; lane 2 of the curve back onto a Link already passed stays untinted because vehicles must leave it there (D802). Package #176 (`23192f4`) built, both jobs passed; K item 6 waits on the owner.
- **D803:** on #176 the owner proposed drawing the route from the objects' centrelines joined along the route, offset from their edges. Reviewed and done: the band is each object's carriageway between where the route enters and leaves it (`routeStretches`), no longer the compiled lanes, so seams, spikes and past-exit tint cannot arise. The owner asked next for the simulation's lane use to match the band (NEXT). Package #177 (run 48736015276, `3cf56b0`) built; K item 7 waits on the owner.
- **D804:** the owner's design review of D803: band pieces now carry their object id and the canvas drops hidden-level pieces after outlining, so joints see their real neighbours. A probe found 18 of 61 bundled routes whose band covers a lane the simulation does not use, all another movement's turn pocket; the owner chose that vehicles may use it and must leave it before the stop line.
- **D805:** on a long 3-lane route, a probe shows no overtaking with shipped behaviour (D95 off, D201), none onto a lane that leads elsewhere even with D95 on, and a car that must leave its lane doing so within 13 m, 1.5 km before the exit: there is no lane-change distance (G6). Vissim's (200 m standard), SUMO's and Aimsun's equivalents are cited in [lane-change-distance](evidence/lane-change-distance.md).
- **D806:** lane-change distance slice 1 ([LANE_CHANGE_DISTANCE](reference/LANE_CHANGE_DISTANCE.md), BA306–BA309): mandatory spans open 200 m before a stub's dead end. Results move a little in seven shipped projects; line-stop-lab locks in seeds 12, 31 and 51 of 1–60 (none before), a car at its dead end beside a lane-2 car that never moves. Waits on the owner.
- **D807:** the D806 lock fixed: once a car stands at its dead end, a swap partner already beside its target place drives on instead of being held there ([LANE_CHANGE_DISTANCE](reference/LANE_CHANGE_DISTANCE.md) §4, BA310–BA311). line-stop-lab seeds 1–60: 503.2 completed, no overloaded seed; the six other shipped projects unchanged from D806. Package [#178](https://github.com/Warissakorn/multra/actions/runs/49445625583) (`b10ade3`), both jobs passed.
- **D808:** two route findings on #178 diagnosed on the owner's file: a routing decision dropped because no lane runs from its Link to the end without a change (cars run to a lane's end and leave), and a route needing changes on two successive Links refused in the Route tool.
- **D809–D810:** both fixed ([ROUTE_JOINED_LANES](reference/ROUTE_JOINED_LANES.md), BA312–BA316): an entry decision uses the route's joined chains, and a route may change lanes on several Links in a row. D811: full ctest 399/399; every shipped project identical against a separate build of the commit before. Package [#179](https://github.com/Warissakorn/multra/actions/runs/49491395101) (`2750138`), both jobs passed.
- **D812:** the owner's #179 drag refused at connector-38 is fixed: a Link the route passes twice is two places for lane chains and lane-change spans ([ROUTE_JOINED_LANES](reference/ROUTE_JOINED_LANES.md) §5, BA317–BA319). On the owner's file all 256 cars leave by connector-38. D813: full ctest 399/399; every shipped project identical against a separate build of the commit before. Package [#180](https://github.com/Warissakorn/multra/actions/runs/49526981922) (`14f8cc7`): both jobs passed. D814 (from /scrutinize): a routing decision may also follow a route that passes one lane twice (BA320); shipped projects identical. Package [#181](https://github.com/Warissakorn/multra/actions/runs/49691604725) (`3153155`): both jobs passed.
- **Owner on #181:** "* ข้อ 8 ผ่าน * ข้อ 10 ผ่าน เริ่ม route (i) ได้เลย"; the model: "SUMO LC2013 (แนะนำ)". **D815–D817:** route (i) after LC2013 ([OVERTAKING_INCENTIVE](reference/OVERTAKING_INCENTIVE.md), [evidence](evidence/lc2013-speed-gain.md)): desires that build over time, keep-to-kerb, remain time and `stayOnBest`, four keys at schema 90, off in shipped data. BA321–BA327 pass (BA322–BA327 shown failing first); shipped projects identical against `44a2d4a`. BA328 fails: returns within 10 s are 0.85 % on the lab, 3.90 % on four-leg and 4.03 % on M2.6 (6 clamps), against D95's 4.09 %, 42.22 % and 14.95 %. Package [#182](https://github.com/Warissakorn/multra/actions/runs/49715222596) (`b5e7080`), both jobs passed. D818: the owner, "Keep keys off", then "หาสาเหตุ BA328 (แนะนำ)". D819: the returns are kerb-keeping onto signal queues; two LC2013 mapping errors corrected (BA329–BA330); four-leg 3.71 %, M2.6 3.65 % (11 clamps), lab 0.85 %; shipped projects identical. Package [#183](https://github.com/Warissakorn/multra/actions/runs/49727709985) (`bf00c09`), both jobs passed. D820: asked about A53's cap on signal approaches, the owner, "ช่วยแนะนำ", then "ตามแนะนำ เริ่ม D796 ได้เลย": the cap stays everywhere, the keys off, and D796 starts. D821: the PTV help read for D796 ([evidence](evidence/vissim-routeless.md)): a routeless vehicle "always drive[s] on the next connector with the criterion All", the first one it reaches, not D42's equal share; the rule for laps goes to the owner. The owner: "ตาม Vissim", "เปลี่ยนช่องได้", "แบ่งเท่ากัน (แนะนำ)". D822: slice 1, the free walk takes the first Connector reached (ties equal); shipped projects identical against `75555b6`. D823: slice 2, routeless lane changes by choice ([ROUTELESS_CHANGES](reference/ROUTELESS_CHANGES.md)), built only with a behaviour's change keys; ties drawn on the change; RC1–RC4; shipped identical. Packages [#184](https://github.com/Warissakorn/multra/actions/runs/49744592799) (`8c6ea40`) and [#185](https://github.com/Warissakorn/multra/actions/runs/49750314671) (`7c01ef2`), both jobs passed. **D824:** slice 3's plan held a lap three times in one route, which core refused (`UNSUPPORTED_ROUTE_CYCLE`); owner: "ยกทีละส่วน". Core now runs a lap route nothing on whose sections is read once, and a routing choice may land at another station (`toAt`, laps, [ROUTELESS_CHANGES](reference/ROUTELESS_CHANGES.md) §3); signals, rules, zones and lane changes are lifted one at a time next. Rows `laprouting`; shipped projects identical against `75555b6`. **D825:** signal heads and speed decisions are met on every pass (every lap), shown failing first; shipped projects identical. **D826:** a priority rule's line likewise (full ctest 402/402; shipped identical). **D827:** conflict zones likewise, and the priority-line counter counts each lap (402/402; shipped identical). **D828:** lane changes between full lap routes; stubs, parking, the lateral switch and circuits stay refused on lap routes (402/402; shipped identical). **D829:** the compile builds lap routes for a routeless input that loops, with a draw at every pass (`routelesslap` L4–L7). **D830:** changes by choice inside a loop; a tie on the change draws by tick (L8). Record package [#186](https://github.com/Warissakorn/multra/actions/runs/49969335912) (`e3bec79`) and [#187](https://github.com/Warissakorn/multra/actions/runs/49970508163) (`3b69bd1`), both jobs passed. Owner on #187, K item 12: "รถวนรอบ และราวครึ่งหนึ่งออกทุกครั้งที่ผ่านทางออก ผ่าน", "รถในวงรอ แต่ไม่ได้ตั้ง conflict area มา และเมื่อตั้ง CA แล้วไม่สามารถ run ได้", two lanes "ผ่าน". **D831:** a conflict zone past a lap route's jump needs no room before the route's end (L9). Record package [#188](https://github.com/Warissakorn/multra/actions/runs/49999022481) (`c14846e`), both jobs passed. **D832:** owner on #188, "ผ่าน รถวนรอบ และราวครึ่งหนึ่งออกทุกครั้งที่ผ่านทางออก และรถที่อยู่ในวงรอ"; D796 closes. K item 11 on #188: "* รถวนรอบ และราวครึ่งหนึ่งออกทุกครั้งที่ผ่านทางออก ถูกต้อง * ถ้าข้างหน้าไม่มีรถช้า รถอยู่ช่องริมตามเดิม ถูกต้อง"; then "* รถเร็วที่ตามหลังรถช้า ออกไปแซง แล้วกลับเข้าช่องริมภายในไม่กี่วินาที ผ่าน" and "อยากทบทวนเรื่องความเร็วการเปลี่ยนเลน และองศาการเลี้ยวที่ให้เปลี่ยนเลน", then "หาแหล่งอ้างอิงก่อน". **D833:** sources gathered (NHTSA 2004 single lane change mean 6.28 s; [evidence](evidence/lane-change-time-sources.md)); the choice waits on the owner. Drawn overlaps measured; the owner: "6.28 วิ (NHTSA) (แนะนำ)", floor "คงไว้ (แนะนำ)". **D834:** a drawn lane change lasts 6.28 s. Package [#189](https://github.com/Warissakorn/multra/actions/runs/50034748638) (`13f6988`), both jobs passed. **D835:** owner on #189, "การเปลี่ยนเลนดูสมจริงแล้ว ทดสอบโดยเปิดคีย์การแซงแล้ว"; shipping the keys is asked with BA328 still failing; the owner: "ปิดไว้ก่อน แก้ BA328". **D836:** no cited rule fixes BA328 (SUMO lookahead worse, literature mixed, uncited probes 2.7 % at best); keys off, next step the owner's. **D837:** after review, the faithful lookahead probe gives 6.50 % and 6.77 %; A53's cap is unsourced too. The owner: "หาข้อมูลจริงก่อน". **D838:** NGSIM arterials with signals, 3 s hold: Lankershim 1.02 %, Peachtree 5.36 %; MULTRA's 3.7 % lies between. The owner: "ตั้ง 5 เปอร์เซ็นต์". **D839:** cap 5 % on signal approaches; BA328's returns pass, M2.6's 11 clamps (1 without the keys) do not. The owner: "หาสาเหตุ clamp". **D840:** 9 were cars on a feeding Connector the trailing check did not see; feeders of every lane are now seen (BA331, SUMO), M2.6 1 clamp as without the keys, BA328 passes; shipped identical, 403/403. The owner: "เปิดคีย์การแซง", "เปิดที่ default". **D841:** the shipped default behaviour carries `speedGainEagerness` 1 and the trailing key 1; routeless change routes count under their input's movement; eight shipped projects change (delay down 0.3–2.7 s, no new clamp, movements unchanged), six identical; 403/403. Package [#190](https://github.com/Warissakorn/multra/actions/runs/50226149028) (`88c3f76`), both jobs passed. **D842:** owner on #190, K item 11: "เหมือนที่เห็นใน #189". **D843:** reviewing before the pull request to `main`, the incentive conflict gets its English and Thai message. **D844:** asked to check the licences and put them in the build and the Help menu: Qt's third-party licence texts and the SUMO attribution added, `cmake --install` carries the licence files, and Help → About MULTRA shows the version, LICENSE and the notices. **D845:** the README shows five driving-behaviour GIFs recorded by `tools/readme_gif.py` through the new `view.zoom` command. **D848:** the five recorded again, larger and closer, so each shows its behaviour from start to finish; the lane drop now loses a lane and has traffic to merge into. Package [#191](https://github.com/Warissakorn/multra/actions/runs/50254435026) (`4cdb89b`), both jobs passed.
- **Owner:** `/codebase-design`, then "แก้การนับรถวนรอบ". **D846:** stop lines, sections, queue counters and discharge measured a lap route on its first pass only (9 passages reported as 1); all now read `LinePlaces` in `src/eval/line_passage.*`, one place per pass, and a lap's jump is not driven. Rows in `tests/lap_measurement_tests.cpp`, failing first; the 13 shipped projects with a Micro run byte-identical at two seeds. **D847:** five review findings on it fixed (a discharged car leaving the ring, a repeat after full ranks, landings at a tick's start, a line at the jump, a section ended on a way out). **Then the tables:** the owner asked for one pattern where there should be one; **D849:** every table selects blocks, opens, deletes and removes by `src/shell/row_table.*`; `row-table-ui` added. **D850:** 16 panels and `ObjectTable` show their rows by its `showRows`. **D851:** one `confirm` before a cascading delete. **D852:** Ctrl+V from Excel into edited tables (`table_paste`).

