# PROGRESS — MULTRA

Newest entry at the top: what changed and why. The rules are in [AGENTS](../AGENTS.md#working-rules)
(next work in [`NEXT.md`](NEXT.md); about ten entries, older ones whole to [`archive/`](archive/README.md)).

---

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
  B1.3, the editor (D860), and B1.4, an example (D861), are in:** "ตามแนะนำ เริ่ม B1.1", "เริ่ม B1.2", "ตามแนะนำ เขียน B1.3", "เริ่ม B1.4". Package #193 holds them; its window growth and stuck panel are fixed, Properties has folding headings and the signal status its own panel ([D862, D863](evidence/ui-review-2026-12-23.md)). On #195 the owner passed the steady signal status, the compact UI, the centred text and the controller dialog's heads (D865, D866): "ผ่านทั้ง 4 ข้อ". A published timing sheet for the M4 gate (D867) and, from it, a detector's delay at schema 93 (D868) are in; so are protected-permitted turns, schema 94 (D869, "ทำเลี้ยวแบบรอช่องว่างเลย"), and a second maximum by time of day, schema 95 (D870). HCM Node analysis on average phase durations (A8.1, A8.2, D872, D873). The owner closed three older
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

## 2026-12-02 — The owner's Windows looks at item 50, C16 and C17 pass; M9 closes (D719); S1 and weaving answered (D720); the weaving clamp traced and fixed (D721–D722), reviewed and corrected (D724); extended to W99 (D725); W99's remaining clamps traced (D726); amber keys added (D727); the final millimetres (D728) and its cap (D729); the join clamps traced (D730), RULE_LOOKBACK reopened and built (D731–D732); W74's clamps traced and braked (D733–D734); the coarse steps traced and braked (D735–D736); W74's last clamps a known limit (D737); the leader search by rear (D738); M6 re-run (D739), its figures the verdicts (D740); independent data searched (D741); S1-g shown (D742–D743)

- **Owner:** "item 50 ผ่าน", with pictures of the routing decision dialog's "Each movement enters on the lanes that
  serve it" checkbox (option A, `entryLanes`, D580) and the behaviour editor's `missedExitAfter` field on Lane changes
  (option B, unticked, D581). OWNER_SITTING item 50 is closed and leaves the sheet.
- **Not raised by the owner, noted only:** the behaviour editor shows every key with six decimals and no unit
  (`missedExitAfter` is in seconds). No change made.
- **Owner:** "C16 ผ่าน" — Run settings → Random streams (`shared` and `perInput`, a new project's and a shipped
  project's default, the Compare page's refusal line; D510). C16 leaves the Windows sheet.
- **Owner, on C17:** "รัน meso ไม่ได้", with the line `MACRO_LINK_TYPE_MISSING: network.links[0].linkType and 11 more`
  on a 12-Link four-leg. The refusal is by design (MESO_ASSIGNMENT, MACRO_NETWORK §4: no default link type), but the
  sheet sent the owner to "a project with a routing decision", and no shipped project has link types. The M11.5
  fixture is now saved as `c17-meso-two-route.traffic.json` and sent in chat; headless, it runs at Micro (8
  iterations) and at Meso (6). C17's text names the file.
- **Owner:** "C17 ผ่าน" — the Dynamic assignment page on that file at Micro and Meso (D552, DYNAMIC_ASSIGNMENT §17).
  C17 leaves the Windows sheet.
- **Owner:** "ปิด M9". Before recording, the gate rows were re-run: `dynassign`, `dynassignrun`, `dynassignloop`,
  `mesoassign`, `dynassignplaced` 5/5 pass (Linux, headless). M9 closes (D719); the not-yet-validated marker stays.
- **Owner:** "เอาตามแนะนำ" to two questions (D720): M6 S1's gate is S1-a alone; weaving's next step is the seed-48
  clamp at ×1.0, failure-first.
- **Weaving clamp traced (D721), no code.** Seed 48 no longer clamps; over seeds 42–81 at ×0.6–×1.2, 3 clamps in
  320 runs remain. Each is a follower in `braking` mode that reaches the standstill gap while still closing on a leader
  creeping at 0.1–3 m/s; the floor behind a leader acts only when it stands. The fix changes the following law, so it
  waits for the owner ([evidence](evidence/weaving-moving-leader-clamps.md)).
- **Owner:** "เอาตามแนะนำ" (option (a)). **D722:** behind a slow-moving vehicle, where the law's own tick would leave a
  stop beyond the maximum, the follower brakes to the leader's worst-case stop point instead (LINE_APPROACH §10, rows
  BA278–BA279, forcing first). Weaving clamps 3 → 0 over 320 runs; Ratchada 2 → 1 at seeds 42–51; `multra-cli 42`
  and 11 of 12 shipped projects byte-identical; `ctest` 261/261 (Linux, headless); `multra-tests` under the sanitizer
  1864/1864, no sanitizer report.
- **W99 measured with D722's floor (D723), no code.** The open W99 question said a cap behind a moving leader needs the
  leader's braking; D722 credits the leader as the hard cap does instead. As a scratch variant: W99 clamps per run
  8.40 → 5.08 (four-leg) and 33.77 → 18.10 (M2.6), headways unchanged to four decimals. W74 barely moves (10.53 → 10.35),
  so it is not proposed. Waits for the owner.
- **Owner:** "ทบทวน D722". **D724:** D722's trigger treated the leader as stopping dead, so on M2.6 it braked 5
  vehicles at up to 8 m/s² for 19 ticks behind leaders at 3–13 m/s with no clamp to prevent. The summaries stayed
  identical, which D722 had called byte-identical; a per-tick state hash showed it. Now the floor mirrors the cap one
  tick at a time (rows BA280, BA281, forcing first): every shipped project and the pin byte-identical, no bind at all
  in M2.6, the four-leg, the weaving lab or the study at seeds 42–51; Ratchada 2 → 1; weaving 3 → 1 (D722's 3 → 0 came
  from the early braking). D723's W99 variant re-measured: unchanged in effect. `ctest` 261/261.
  Also found on the way: a harness of mine compared two builds of the same code once (the "after" was linked before a
  rebuild); caught when the instrumented build disagreed, and every number above is from rebuilt binaries.
- **Owner:** "ขยาย D722 ไปใช้กับ W99 ตามแนะนำ". **D725:** §10's moving branch also for W99 under `lineRest`, at CC0
  (LINE_APPROACH §11, rows BA282–BA283, forcing first). W99 clamps per run 8.40 → 5.08 (four-leg), 33.77 → 18.12 (M2.6),
  headways unchanged; `line-stop-lab` 85 → 51 at seeds 42–51; every other shipped project and the pin byte-identical;
  `ctest` 261/261. D724's sanitizer run: 1866/1866, no report; D725's: 1868/1868, no report.
- **Owner:** "วิเคราะห์ W99 clamp ที่เหลือต่อ". **D726, no code:** 96 % (four-leg) and 93 % (M2.6) of W99's clamps are at an
  amber line: the W99 fixture has no `amberDeceleration`, so amber is held as red (D147). With the key, clamps per run
  5.08 → 0.25 and 18.12 → 1.20. `line-stop-lab` too: 50 of 51. What is left: a creeping leader within millimetres of CC0
  (§10's 0.01 m guard), and joins from another route. Questions for the owner ([evidence](evidence/w99-remaining-clamps.md)).
- **Owner:** "เอาตามแนะนำ". **D727:** new W99 and W74 discharge fixtures with `amberDeceleration` 3.0 (the pinned files
  stay), and `line-stop-lab`'s three test behaviours carry it (builder and file; the lab's test checks it). Clamps per run:
  W99 four-leg 5.08 → 0.25, M2.6 18.12 → 1.20, W74 four-leg 10.53 → 0.33; the lab 51 → 1 in 10 runs. `ctest` 261/261.
- **D728 (question 3):** when §10 fires and its floor still passes this tick's cap (the 0.01 m guard), the follower lands
  at the cap within the maximum (LINE_APPROACH §12, row BA284, forcing first). Against D727: every shipped project and the
  pin byte-identical except `line-stop-lab` 1 → 0 clamps; weaving identical; W99 amber sweeps at dt 0.1: four-leg
  0.25 → 0.00, M2.6 1.20 → 0.65; headways unchanged; `ctest` 261/261; sanitizer `multra-tests` 1869/1869 with no report (D727–D728).
- **D729 ("ทำต่อตามแนะนำ"):** the 14 creeping M2.6 cases traced: the landing passed the cap by 1e-18 to 2e-5 m (the
  mirror's credit and rounding). §12 now lands one nanometre inside the engine's own cap (row BA285, forcing first:
  55 of 120). Against D728: projects, pin and weaving identical but one `line-stop-lab` mean at the 15th digit; W99 M2.6
  0.65 / 1.20 / 1.73 → 0.33 / 0.42 / 1.40 per run, four-leg dt 0.5 0.25 → 0.20; headways unchanged; 1870/1870, `ctest` 261/261, sanitizer clean.
- **D730 ("ทำต่อตามแนะนำ"), no code:** the 12 M2.6 join clamps traced. In 10 the minor crossed with the major inside
  the rule's 3 s gap, because the rule reads only its 21 m conflict connector. A one-segment look-back (vehicles routed
  onto the conflict) measured 13 → 1, but `signalised-node-analysis` delay 34.9 → 42.4 s; reverted. Questions for the
  owner ([evidence](evidence/w99-join-clamps.md)).
- **Owner:** "เอาตามแนะนำ" (D731). D730 had missed RULE_LOOKBACK (D674–D675, a look-back kept out for +3.3 % cost).
  Vissim sets no distance and stops at red; D730's node-analysis change was G1's (past red). G1R-1 (one segment, stops at
  red): W99 M2.6 13 → 1, node analysis byte-identical, Release callgrind +0.91 % / +1.18 %. Contract only (§8); the
  build waits on the owner, since it reverses D675.
- **Owner:** "เอาตามแนะนำ". **D732:** G1R-1 built (`src/core/rule_lookback.*`), rows PR18–PR23 forcing first; PR17's
  front-at-the-start case now holds from the segment before. Output identical to the prototype; the pin, weaving and
  every project but M2.6 and Ratchada byte-identical; M2.6 clamps W99 13 → 1, W74 141 → 90, project behaviours 10 → 1;
  callgrind +1.28 % (M2.6), +0.60 % (node analysis); 1875/1875, sanitizer clean, `ctest` 261/261 once D732 was recorded.
- **D733 ("ทำต่อตามแนะนำ"), no code:** `ctest` 261/261 re-run. W74's 90 M2.6 clamps traced: 66 behind a restarting
  queue a few millimetres beyond `ax`. §10–§12 for W74 under `lineRest` measured (reverted): four-leg 0.33 → 0.03, M2.6
  2.25 → 0.23 per run at dt 0.1, headways unchanged, every project byte-identical. Question for the owner
  ([evidence](evidence/w74-moving-floor.md)).
- **Owner:** "เอาตามแนะนำ". **D734:** §10–§12 apply to W74 under `lineRest` (row BA286, forcing first; BA283 keeps the
  `lineRest`-off cases). Every project, the pin and weaving byte-identical; the W74 sweeps identical to D733's
  prototype (four-leg 0.33 → 0.03, M2.6 2.25 → 0.23 per run at dt 0.1); `ctest` 261/261; sanitizer 1876/1876, clean.
- **D735 ("ทำต่อตามแนะนำ"), no code:** the dt 0.5 clamps traced. W99 (0.82 per run on M2.6): queue restarts behind a
  faster leader, outside §10's speed gate; W74 (1.02): joins. §10 without the gate (reverted): W99 M2.6 0.82 → 0.05, four-leg
  0.20 → 0.03, W74 identical, every project but Ratchada byte-identical. Question for the owner
  ([evidence](evidence/coarse-dt-clamps.md)).
- **Owner:** "เอาตามแนะนำ". **D736:** §10's speed gate dropped (row BA287, forcing first). Every project, the pin, weaving
  and the W99/W74 sweeps identical to D735's prototype (W99 dt 0.5 M2.6 0.82 → 0.05 per run); `ctest` 261/261; sanitizer
  1877/1877, clean.
- **Owner:** "ทำต่อ". **D737, no code:** W74's 9 dt 0.1 clamps on M2.6 traced (a stale probe binary first showed pre-D732
  clamps; rebuilt): 6 J2 late catch-ups after a gap of 3.7–10 s, 1 diverge, 1 creep at a join, 1 cut-in; none within the maximum.
  A known limit (MERGE_CLAMPS §5).
- **Owner:** "ทำงานถัดไป". **D738:** NEXT's speed lever. On a tick where a segment holds more than 16 spans, the leader
  search bisects each bucket by rear; other ticks keep the scan. Callgrind: study −8.95 %, M2.6 +0.42 %, benchmark
  +0.48 % (D627's bar +0.5 %; variants of the same search swung ±0.3 % by code layout, one to +0.54 %, so the dispatch
  moved from the inline search to phase 1's call); a threshold of 4 cost the benchmark +6.15 %. Event hashes identical on every project and
  the study, also with the sorted path on every tick. Three rows compare it with the scan; the rounded-tie row was added
  after disabling the tie rule passed the first. `ctest` 261/261; sanitizer 1880/1880, clean.
- **Owner:** "ทำ M6 ต่อ". **D739, no code:** every M6 run re-run unchanged on `e048cf2` (16 runs, seeds 42–81, nothing
  tuned): S1-a 1,944 → 1,895 veh/h (pass); S2-c 3/3; S2-b 1 → 3 and S2-a 0 → 3 of 4; U-c 0 → 2 of 5, U-a 0 of 5 (follow-up
  13.7 → 6.5 s: the Stop follower now stands at its line). Asked as OWNER_SITTING item 55 whether these replace the
  first runs as M6's verdicts ([evidence](evidence/m6-rerun.md)).
- **Owner:** "เอาตามแนะนำ" on item 55. **D740:** the re-run's figures are M6's verdicts; the first runs stay as
  history. The gate stays open on U and S2 at `x` 0.85.
- **Owner:** "หา ข้อมูลอิสระ: ได้หรือไม่", then "ตามแนะนำ". **D741, no code:** NGSIM is open and downloaded, but Peachtree's
  file is one period without a matching signal time base, so no figure of the session's own; a published one from the same
  data ([AbdelRahim11], 1,773 veh/h through-only) is OWNER_SITTING item 56; inD needs the owner's application
  ([evidence](evidence/m6-ngsim-sources.md)).
- **Owner:** "ตามแนะนำ" on item 56: (a). **D742:** S1-g is [AbdelRahim11], shown; contract M6_S1_RUN §8 and row MS12 first,
  then the reduction. **D743:** run on `dff706d`: 1,876.4 veh/h against 1,773 (+5.8 %, a miss, shown); lost time 0.35 against
  1.79 s, mostly the front-against-rear crossing. Every other S1 figure equals D739's ([evidence](evidence/m6-s1g-run.md)).
  `m6s1` 11/11 (sanitizer clean), `ctest -R m6|doc` 15/15.

## 2026-12-01 — Each task group of object tables is its own dock (D709)

- **Owner:** "ต้องการแยกแถบนี้แต่ละหัวข้อให้เป็น panel ของตัวเอง เนื่องจากกดเปลี่ยนหัวข้อแล้วขนาด panel เปลี่ยน", with a
  picture of the group combo (Network, Control, Demand, Measurement, Results, Problems).
- **Cause:** choosing a group or page applied a workspace preset: Tables re-sized the dock to ten and a half rows, and
  Results hid the canvas, palette and Properties.
- **Now:** `ObjectDocks` (`object_docks.*`) makes six docks, each with its own page strip; Reset tabs them along the
  bottom with Network on Links in front. Changing group or page applies no preset. A dock's contents scroll when the
  area is shorter than they need (Results needs 348 px at 1024 × 768), so no group grows the area. While tabbed, a
  dock has no title row (the tab names it, and drags it out); floating or alone it has one. Jumps open and raise
  the page's dock; Ctrl+Shift+O opens or closes the six together; View → Objects and problems lists them.
- **Found on the way:** Qt keeps a dock behind another tab "visible" but moved outside the window, so the panel-size
  restore (D431), the Tables sizing (D490) and three tests now count only docks inside the window. The Tables sizing
  asks again for what a pass falls short by, since the group tab row sits inside the area but outside the dock.
- **Asked whether to split each table into its own dock too:** advised against for now (22 docks along one edge);
  each group dock already keeps its size.
- **Also (D710, small, from the owner's code review):** Qt keeps a dock behind another tab "visible", so Results
  rebuilt its tables at every run update behind another group, and the automatic conflict areas were derived behind
  Control's tab (against D68). Both now follow `ObjectDocks::isShown`, the dock in front by Qt's `visibilityChanged`;
  bringing a dock forward refreshes its page. `object-groups-ui` checks both, each failing without its fix.
- **Also (D711, small):** with five groups closed, the sixth lost its title row (Qt still counts closed docks as
  tabbed), so it had no name or close button. Only open docks count now; `object-groups-ui` checks it.
- **Also (D712, from the owner's codebase-design review):** whether a dock is on show is answered once, by
  `dockInFront` (Qt's `visibilityChanged`, recorded by `trackInFront`), instead of four ways. `ObjectDocks` has its own
  test, `object-docks` (0.5 s, a bare window); it found two more bugs, fixed: a dock floated out from behind its tab
  counted as hidden, and the dock left docked beside a floating one had no title row or tab. `check` passes, `ctest`
  386/386, `check_no_pch.py` 713 units 0 failed (Linux only).
- **Also (D713, small):** `ObjectDocks` asks less of its callers: `dock(group)` instead of matching two lists by
  index, `bindOpenAction` for Ctrl+Shift+O, `dockOf` and `anyOpen` private, `EditorWindow::addObjectPage` removed.
  The review's "`host`/`add` pairing hazard" was re-checked and is not one (`add` places by its own key).
- **Verified (Linux only):** `object-groups-ui` rewritten: raising any group or page changes neither the panel's
  height nor the canvas at 1360 × 860 and 1024 × 768. `check` passes, `ctest` 385/385, `check_no_pch.py` 712 units 0 failed.

## 2026-11-30 — The dialog sweep reaches all but 8 actions and the panel buttons (D702–D706, small)

- **Owner:** chose "UI_GEOMETRY sweep" from the session's list of NEXT's items.
- **Now:** the sweep shows a table's tab before selecting its first row, and triggers an authoring Edit once more. The
  Conflict areas table had looked empty because its automatic areas are computed only while it is shown.
- **Measured:** 226 actions, 126 dialog views per scale (124), 0 findings; not reached 32 (34). Without the second
  trigger: 124 dialogs and no conflict dialog.
- **Verified (Linux only):** `ui-dialog-sweep-1x`, `-1.5x` and `-2x` pass. `check` passes, `ctest` 385/385, `check_no_pch.py` 712 units 0 failed.
- **Also (D703, small):** the sweep also opens `signalised-node-analysis` and `t-junction-priority`, measured as the only
  shipped projects that reach more. 464 actions, 260 dialog views per scale, 0 findings, 20 not reached (32); seven
  dialogs checked for the first time.
- **Also (D704, small):** with a table's row kept, the sweep also chooses a row of each other table on that tab and a
  canvas Link, so a zone's connectors are listed and editable. 478 actions, 270 views, 0 findings, 17 not reached;
  the zone connector dialog is checked. `check` passes, `ctest` 385/385 (Linux only).
- **Also (D705, small):** the sweep builds its own fixture at run time from `macro-four-step` (speed decision, reduced
  speed area, OD matrix with a mode, two Nodes, a Street segment). 640 actions, 366 views, 0 findings, 8 not reached;
  the Coarse, Mode and Street segment zone connector dialogs are checked. `check` passes, `ctest` 385/385 (Linux only).
- **Also (D706, small):** the sweep presses the panel buttons that open dialogs (six Macro set editors, the manual
  analysis window). It found the Procedures dialog's steps table over its Feedback box at scales 1.5 and 2; the dialog
  now scrolls with its buttons in the footer. 426 views, 49 distinct dialogs, 0 findings. `check` passes, `ctest` 385/385, `check_no_pch.py` 711 units 0 failed (Linux only).
- **Windows sheet:** package #157 (`d748b45`) carries F13 for fields in tables, F14 for Procedures and J1 for
  Properties and the object tabs.
- **Owner, on package #157:** a screenshot of Fill from model refused on `signalised-node-analysis`
  (NODE_MODEL_RUNTIME_DEMAND) with the preview headers cut. The refusal is by design: that project's routing decisions
  are runtime demand; the session's E32 steps had named it in error, and the sheet now uses the tests' fixture.
- **Also (D707, small):** new check G5 (a column header shows its whole text) and `fitHeaderWidths`. It found 54 more
  cut headers per scale in five dialogs, and `junction-recipe-ui` a seventh (the junction leg's lane table); all seven
  fixed, 0 findings at 1, 1.5 and 2; forcing row UG8. `check` passes, `ctest` 385/385, `check_no_pch.py` 711 units 0 failed (Linux only).
  PR #237 sizes the UG8 fixture from the active header font and asserts the Stretch minimum separately.

- **Owner, on package #157:** "B46 ผ่าน"; "item 42 Macro dialogs ปุ่มไม่อยู่ที่เดิมเมื่อมีข้อความแจ้งเตือน"; "ตารางเข้าสถานะแก้ไขเอง
  ขณะที่ชี้เฉยๆ เป็นหลายจุดในโปรแกรม ช่วยตรวจสอบจุดที่ผิดพลาดแบบเดียวกันทั้งหมด", with pictures of the Procedures dialog.
- **Also (D708, small):** the wheel no longer focuses a field (it made a table's cell current, read as editing; 9 dialogs
  reproduced). A message line keeps room for two lines (buttons moved in 9 dialogs). New sweep checks W1 and M1; 0 findings
  at 1, 1.25, 1.5 and 2. `check` passes, `ctest` 385/385, `check_no_pch.py` 711 units 0 failed (Linux only).
  PR #237 applies the same reservation to the Macro run definitions and Vehicle Colors dialogs after M1 found
  their buttons moving on Windows CI.
- **Also (D714, small, 2026-12-01):** Results tabs that export their own CSV implement `ResultsCsvSource`; the window
  asks the tab on show instead of comparing it with seven pages. Behaviour unchanged. New test `results-csv-source-ui`.
- **Also (D715, small, 2026-12-01):** `network.hpp` keeps only what other modules call: three functions called
  nowhere deleted, two made file-local, four moved to `network_internal.hpp`. No behaviour change.

- **Also (D716, owner: "ทำข้อ 3 ใน design review แรกต่อ"):** the single run becomes `SingleRun` (`single_run.*`, no Qt):
  start, `step`, `advance`, and what Results, automation and Export read. The four step-and-observe copies are gone;
  `RunSession` keeps the timer and identity. Batch and comparison stay on the window. New test `single-run` (no window)
  requires the report to equal `runSeed`'s, bit for bit; dropping either observe call fails it. `check` passes,
  `ctest` 386/386, `check_no_pch.py` 712 units 0 failed, `multra-cli 42` unchanged (Linux only).
- **Also (D717, owner: "ทำข้อ 3 ขั้นถัดไปต่อ (batch และ comparison)"):** the batch and comparison jobs become
  `SeedBatches` (`seed_batches.*`, no Qt): worker, generation, both results, their markings and CSV; the window passes
  `post` and keeps the widgets. New test `seed-batches` (no window) checks runs, cancel, replacement and both CSVs against
  the CLI's; dropping the generation check or cancel's reset fails it. `check` passes, `ctest` 387/387,
  `check_no_pch.py` 713 units 0 failed, `multra-cli 42` unchanged (Linux only).
- **Also (D718, owner: "ทำข้อ 4 ใน design review แรกต่อ"):** the canvas's 48 `std::function` hooks become 46 in one
  `CanvasHooks` struct (`canvas_hooks.hpp`), grouped by task; three route commits tried in turn become one
  `routeCommitted`. `canvas.hpp` 485 to 433 lines. No behaviour change: `check` passes, `ctest` 385/385, `check_no_pch.py` 711 units 0 failed (Linux only).
## 2026-11-29 — The demand tabs, the head dialog and the network tables leave `EditorWindow` (D696–D701)

- **Owner:** "ทำขั้นถัดไป" after D695.
- **Now:** `RoutesPanel` (`routes_panel.*`) is the Routes object tab: its rows, Add/Edit/Delete and the route dialog. The
  window keeps the shared delete confirmation and what a row means elsewhere (the Inputs row, the highlighted route,
  the canvas selection), behind two hooks. `routeTable_` and `editRoute` leave the window.
- **New coverage:** `object-tab-panel` drives the route dialog with no window (append, remove last, OK, Cancel), the
  row report and Delete. Dropping the canvas ids fails it.
- **Verified (Linux only):** `check` passes, `ctest` 384/384, `check_no_pch.py` 705 units 0 failed. A mutation (no canvas ids) fails `object-tab-panel`.
- **Also (D697, small):** the Inputs tab moved to `InputsPanel`, with the vehicle input dialog (`inputs_panel_dialog.cpp`).
  The window keeps the shared delete, the Routes/Inputs row exclusion and the toolbar's preview, catalog and library.
  The dialog is now tested with no window, including counts it refuses; dropping the counts parse fails it.
  `check` passes, `ctest` 384/384, `check_no_pch.py` 706 units 0 failed (Linux only).
- **Also (D698, small):** the Routing decisions tab moved to `DecisionsPanel`, with its dialog (`decisions_panel_dialog.cpp`).
  It is tested with no window for the first time; dropping the unequal-counts rule fails it. `check` passes, `ctest`
  384/384, `check_no_pch.py` 707 units 0 failed (Linux only).
- **Also (D699, small):** the Signal controllers tab moved to `ControllersPanel`, with the controller and legacy program
  dialogs. The head dialog's "new controller" now asks the panel. Every demand tab is a panel, and their tests are a new
  suite, `demand-panel`. Opening a legacy program with the controller dialog fails it. `check` passes, `ctest` 385/385
  (one new suite), `check_no_pch.py` 709 units 0 failed (Linux only).
- **Also (D700, small):** the Signal head dialog moved to `SignalHeadEditor`. The heads table stays on the window with the
  Links and Connectors tables, which share its canvas selection sync. The first mutation (drop the kept group) passed,
  because the kept group was also the list's first; the test now edits to group 2 and catches it. `check` passes,
  `ctest` 385/385, `check_no_pch.py` 710 units 0 failed (Linux only).
- **Also (D701, small):** the Links, Connectors and Signal heads tables moved together to `NetworkTables`, with the canvas
  selection sync they share. Mutating the no-echo guard passed: the signal blockers over the refresh hold the same rule.
  Removing both fails `object-tab-panel`. Both are kept; whether to drop one is noted in NEXT. `check` passes, `ctest`
  385/385, `check_no_pch.py` 711 units 0 failed (Linux only).

## 2026-11-28 — The Background image page leaves `EditorWindow` (D691)

- **Owner:** "ทำต่อ" after D690.
- **Now:** `BackgroundPanel` (`background_panel.*`) is the page. The window supplies the file dialog and the fit after
  an import. Five fields and two methods leave the window, and with them the Properties builder's last helpers.
- **New coverage:** the dialog is now a hook, so an import is tested for the first time. A real PNG is stored and
  decodes to its size, and a text file is refused.
- **Tests split** at the 500-line rule: `object-tab-panel` holds the tabs and `properties-panel` holds the three pages.
  Both share `tests/panel_test_support.hpp`. Dropping Apply's opacity fails `properties-panel`.
- **Verified (Linux only):** `check` passes, `ctest` 384/384 (one new suite), `check_no_pch.py` 701 units 0 failed.
- **Also (D692, small):** No., Name and the summary line moved to `SelectionSummary`, and four window members went. The
  new test failed once on its own fixture (link-1 is already named "West approach", so the rename was a no-op). A forced
  first-object read fails it.
- **Also (D693, small):** the Network and appearance section moved to `AppearancePanel`. The window loses three combos and
  two methods, and keeps the display catalog and the language behind two hooks. Swapping the side mapping fails
  `properties-panel`.
  The first full `check` after it timed out once in `ui-dialog-sweep-1.5x`. Six runs alone and the next full run passed.
  This is not explained yet and is noted in NEXT.
- **Also (D694, small):** the timeout was chased and did not recur in about 30 runs, 24 of them under load. Its log stopped
  between Fill defaults and Add route. The sweep now has a 120 s watchdog that names the action or dialog it stopped
  in, and `MULTRA_UI_SWEEP_TRACE=1` traces each action. A forced stall proves the watchdog fires.
- **Also (D695, small):** the road behaviour type moved to `RoadBehaviourPanel`. That was the last Properties section on the
  window, which loses two widgets and three methods. It is tested over external and project-owned catalogs, and
  dropping the owned-catalog rule fails it.

## 2026-11-28 — The Link Properties page leaves `EditorWindow`; the pages share `PropertiesHooks` (D689)

- **Owner:** "ทำต่อเลย" after D688.
- **Now:** `LinkPanel` (`link_panel.*`) is the Link page. `PropertiesHooks` (`properties_page.*`) is the five hooks
  and the form, heading and button that the Link and Connector pages share. The Link type rows and the drawing-lanes
  preview stay the window's, through `LinkPanelHooks`.
- **Window:** seven members go. The drawing, the creation dialog and the Default cross-section use `laneCount()`,
  `defaultWidth()` and `setDrawingLanes()`.
- **Caught while moving:** the page reported its first lanes from its constructor. The window's handler then read the
  page pointer before it was set, so the template label would fall back to one lane. The window now applies the first
  values once the page exists.
- **Tests:** `object-tab-panel` drives the Link page with no window. Breaking the one-width rule fails it.
- **Also (D690):** the Link type and posted-speed rows moved into `LinkPanel`, and `editor_link_types.cpp` is gone. They are
  tested over two selected Links, including a speed that is not a number. `check` passes, `ctest` is 383/383 and
  `check_no_pch.py` reports 0 failed (Linux).
- **Verified (Linux only):** `check` passes, `ctest` 383/383, `check_no_pch.py` 700 units 0 failed. Windows appearance is
  the owner's look.

## 2026-11-28 — The Connector Properties page leaves `EditorWindow` (D688)

- **Owner:** "ทำต่อ" twice after the whole-program codebase-design reading, which found `EditorWindow` the shallowest
  module.
- **Why:** the Properties page's eleven fields were window members, so testing any of it built the whole window.
- **Now:** `ConnectorPanel` (`connector_panel.*`) is built over `ObjectTabContext` plus six hooks (since D689, `PropertiesHooks` and a hint). The
  window loses twelve members and five methods and keeps one pointer. Object names, actions, text keys and behaviour
  are unchanged. The widths check moved from the window's `label()` into the page.
- **Tests:** `object-tab-panel` drives the page with no window, including a refused duplicate and an untouched
  station kept exactly. Breaking that rule fails it.
- **Verified (Linux only):** `check` passes, `ctest` 383/383, `check_no_pch.py` 698 units 0 failed. Windows appearance is
  the owner's look; the sanitizer runs on the push.

## 2026-11-28 — `demand_paths` deepened to one `RoutelessDemand` module (D684)

- **Owner:** asked for a codebase-design reading of routing, then "ทำตามแนะนำ".
- **Why:**
  - `demand_paths.hpp` offered three ways to do each of its two jobs (check and expand the routeless demand);
  - `RoutelessWalks` exposed its caches as public fields, and only a comment required them to be over the same document;
  - `runDiagnostics` used the fresh overloads, so it walked the network twice.
- **Now:** `RoutelessDemand(network, definition)` with `issues()` and `expand()`. The caches are private, and a
  temporary definition does not compile. The model's `routelessChains` was already deep and is unchanged.
- **Callers:** `run.cpp` (diagnostics now walks once), `definition.cpp`, `diagnostics.cpp`, `meso_input.cpp`, and ten
  test call sites.
- **Verified (Linux only):** `check` passes, `ctest` 382/382, `multra-cli 42` byte-identical. No timing is claimed for the single walk; the sanitizer runs on the push.
- **Also (D685, small):** the whole-program codebase-design reading found `EditorWindow` the shallowest module and
  `ObjectTabContext` (D521) a one-adapter seam. `tests/fake_object_tab_context.hpp` is its second adapter, and
  `object-tab-panel` tests the Queue counters tab over it with no window. No product code changed.
- **Also (D686, small):** the Travel-time sections tab's dialog, commit and Delete moved to `object-tab-panel`; the window
  suite keeps the tool, drawing, run, translation and Save. A forced break of the control type fails the new test.
- **Also (D687, small):** the Reduced-speed areas dialog, enable rules and refusals moved to `object-tab-panel` (two
  refusals newly covered: two selected Links, no lane); the window suite keeps selection, shading, translation and Save.

## 2026-11-27 — Dialog geometry checked on Linux: UI_GEOMETRY U1 and U2, and a crash it found (D680–D681)

- **Owner:** "UI_GEOMETRY U1, U2".
- **U1:** four checks run in every `requireFitsScreen` call (22 places in 12 UI suites). A cell editor must cover
  its cell, a widget must not be clipped by its parent, siblings must not overlap, and text must show whole.
- **U2:** `ui-dialog-sweep` at 1×, 1.5× and 2× opens every editor action's dialog, then the Add/Edit dialogs inside
  it. It runs in English and Thai, and each dialog is checked as opened and again with every box ticked.
- **Forcing:**
  - UG1–UG5 make each check fire on a dialog built to break it.
  - Removing D676's delegate makes the sweep report the owner's F8 geometry exactly: editor at 4,2, 91×24, on a
    99×23 cell.
- **Measured:** 0 findings in 111 U1 checks and in 104 dialog views per scale. One false-positive kind was removed:
  a label's mnemonic `&`.
- **A crash found (D681):**
  - In an active dialog, *Add lane* in the junction lane override recursed through the table focus rule until the
    stack overflowed. The rule dates from 2026-11-02.
  - The tests had clicked in an inactive window, which receives no focus events. U1's layout pass made the dialog
    active, and `junction-recipe-ui` segfaulted.
  - The rule now uses the cell widget's own cell and cannot re-enter itself.
- **Also changed:** G1 runs only in the sweep, since opening an editor moves a table's current cell under a test
  still driving the dialog.
- **Not reached:** about 40 dialogs that need a selected object. That is the next extension, listed in NEXT.
- **Verified (Linux only):** `check` passes, `ctest` 382/382.
- **Then UI_GEOMETRY §5's next extension and the D679 leftovers (D683; the owner: "เริ่มจาก UI_GEOMETRY §5 กับบั๊กเล็ก D679 เลย"):**
  - the sweep selects a Link, a Connector, two Links and each table's first rows before triggering actions, and undoes
    an action that edits: 222 actions and 124 dialog views per scale (104 before);
  - G1 now checks widgets set on cells too. It found 376 per scale in 6 dialogs, the D679 combo among them. A field in a
    table now fills its cell, and a field's minimum width widens its column. 0 findings at 1×, 1.5× and 2×; UG6 forces it;
  - a decision's position clamped by a shorter Link is kept and comes back on a longer one;
  - recovery and Compare now say when a file's `lineRest` off is not used.
  - Follow-up from PR #233's Windows CI: a field in a Stretch column that Thai headers squeezed (the controller's
    group name, 35 px field on a 23 px cell) now raises the header's minimum section size. UG7 forces it on Linux.
  - **Verified (Linux only):** `check` passes, `ctest` 382/382. Not run locally: the sanitizer tree (not built here;
    `early (sanitizer)` runs on the push). 34 actions are still not reached (UI_GEOMETRY §5).
- **Then the tree was trimmed (D682, the owner's "R1-R5 ตามแนะนำ"; recorded small, as its own rule now says):**
  - 26 files and 3.0 MB left the tree: images and raw evidence, each recoverable with `git show 82f5e8d0:<path>`;
  - the measuring patches moved to `docs/archive/patches/`;
  - NEXT went from 25,991 to about 5,900 characters.
  - Correction: only 12 images were unreferenced, not the 72 first stated. That count matched file names only,
    and most images are named by their folder.
