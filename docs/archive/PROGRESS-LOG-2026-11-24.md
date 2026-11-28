# PROGRESS archive — 2026-11-24

Whole entries moved from the live PROGRESS log, newest first.

## 2026-11-26 — A set-back at signal heads: `lineSetback`, and a lab for the checks (D670–D671)

- **Owner:** "ตามแนะนำ" (H1 + C1 of [LINE_SETBACK](../reference/LINE_SETBACK.md)).
- **Engine:** a behaviour's optional `lineSetback` (m, [0, 10]) moves the line law's target that far short of a signal
  head under `lineRest` (`setBackHead`). Give-way, Stop, zone and gate lines, the cap, the amber decision and the
  observers keep the real line.
- **File:** schema 88 when an owned behaviour carries it; refused below; absent means 0. The *Driving behaviours*
  dialog has the field on its junction page for every model.
- **Rows** BA273–BA277 (`linesetback`, a new file). Two mutations each fail a row: no set-back (BA273), and a set-back
  at give-way lines too (BA275).
- **Not changed:** M0 and every shipped project (no file carries the key). The exact-line clamps on
  `signalised-node-analysis` are partly diagnosed: a turner passes its give-way line and enters 0 m ahead of a
  straight car. Why is still open.
- **Verified (Linux only):** `multra-cli 42` byte-identical; `check` passes (378 of 378).
- **The line-stop lab** (D671, the owner's request for W74 and W99 test profiles): `data/projects/line-stop-lab.traffic.json`
  on the examples menu. It is the four-leg with `w74-lab`, `w74-sumo` and `w99-lab` ready, and every type on `w99-lab`.
  Built by `tools/line_stop_lab_network.hpp`.
- **Owner:** [F12](../plans/OWNER_SITTING_WINDOWS.md) on the next package, in the lab.

## 2026-11-26 — A set-back at holding lines: sources and the contract (D668–D669)

- **Owner:** "ให้การหยุดแบบ lineRest หยุดห่างจากเส้นหยุด ด้วยระยะที่เหมาะสม ดีหรือไม่", then "ตามแนะนำ" twice (sources, then
  a contract for a key with default 0).
- **Sources** ([evidence](../evidence/line-setback-sources.md), D668): Vissim 0.5 m before signal heads, SUMO
  `jmStoplineGap` 1 m (0 at minor lines). Both are program defaults without a field source. NGSIM, on an unverified
  stop-bar stand-in, gives a median of 0.96 m.
- **Contract** ([LINE_SETBACK](../reference/LINE_SETBACK.md), D669), measured with a reverted
  [patch](patches/line-setback-options.patch):
  - at signal heads, 0.5–1 m passes no red and changes delay by under 0.4 % (W74 on M2.6 +4–6 %);
  - startup lost time rises about 0.1 s per 0.5 m;
  - at give-way lines it costs 2–22 % of delay.
  - Recommendation: a behaviour key at signal heads only, default 0.
- **Found:** on `signalised-node-analysis`, a front resting exactly at a connector's start clamps 4.7 per run
  (prototype, +7 s delay). It is gone at 0.01 m short; a separate defect, not yet diagnosed.
- **Verified (Linux only):** `multra-cli 42` byte-identical with the patch and after the revert; `check-docs` passes.

## 2026-11-26 — The owner's Windows checks F7, F9, F10 and F11 pass on package #152

- **Owner, on package #152** (`a18a229`, D643–D665):
  - **F7:** "ข้อความ error ลงท้ายด้วย "· cc0" และเคอร์เซอร์ยังอยู่ที่ช่อง cc0" (D643's fix holds).
  - **F9:** "ผ่าน".
  - **F10:** "ผ่านทั้งหมด" (W99 queues at rest, with and without `reactionTime` 0.5 s).
  - **F11:** "ผ่านทั้งหมด" (the prototype's first car eases into its stop at a red line).
- **Left in F:** F8, the CC1 table, on the same package. Removed from the
  [Windows sheet](../plans/OWNER_SITTING_WINDOWS.md); its order line is now `… I.5 → F8 → G1 …`.
- **Also asked:** whether `lineRest` should stop a set distance short of the line. Sources first ("ตามแนะนำ", D668,
  [evidence](../evidence/line-setback-sources.md)): Vissim 0.5 m, SUMO `jmStoplineGap` 1 m, both program defaults
  without a field source. On NGSIM, using an unverified stop-bar stand-in, first cars rest a median 0.96 m short.
  Recommendation: a key with default 0. No code.
- **Docs** cut NEXT to open items (27,890 → 24,163 characters; history in
  [archive/NEXT-state-2026-11-26](NEXT-state-2026-11-26.md)).

## 2026-11-26 — The approach to a car at rest, measured on NGSIM Lankershim (D666)

- **Owner:** "ทำเรื่องการชะลอเข้าหาแถวรถต่อ หาแหล่งอ้างอิงก่อน", then "ตามแนะนำ" (measure).
- **Sources** ([queue-approach-sources](../evidence/queue-approach-sources.md)): CAMP's last-second braking (DOT HS 809 574),
  Rittger's simulator, and Treiber et al. None measures the onset toward a standing queue.
- **Measured** ([evidence](../evidence/queue-approach-ngsim.md)): NGSIM Lankershim, 1.6 million rows. Required deceleration at
  onset:
  - the first episode toward a car at rest has a median of 1.42 m/s²;
  - the last braking phase has a median of 1.88;
  - toward a line it is 2.07.

  Today's law starts at 2.0 and B3 at about 0.77, which is earlier than 84 % of the first onsets.
- **No code.** The owner kept today's law toward vehicles at rest ("ตามแนะนำ", D667). B is closed with B3P. The staged
  approach, the higher final braking and the last step to rest are known deviations.
- **Verified (Linux only):** `check-docs` passes. The scripts are committed beside the evidence; the data is not.

## 2026-11-25 — The prototype eases into its stop at a line: B3P (D665)

- **Owner:** "ตามแนะนำ" (B3P).
- **Engine** ([STOP_PROFILE §10](../reference/STOP_PROFILE.md)): under `lineRest`, a prototype's law toward a holding line
  is the lower of today's and IDM's (T = 0, the type's a and b), no harder than the exact stop. `LineTarget` tells
  the law whether the target is a vehicle at rest; toward one, and for W74 and W99, nothing changes.
- **Measured:** B3L's prototype rows to the digit. Four-leg hard braking 1,027 → 903, delay 47.74 → 47.76 s; M2.6
  hard braking 3,814 → 3,360. W99's rows are B0's.
- **Rows** BA268–BA272 (`stopprofile`, a new file). Each of five mutations fails a row.
- **BA259 amended:** at dt 0.5 a third car behind the eased head car spends 2.5 s below 1 m/s (bound 2 → 2.5 s). At
  dt 0.25 the bound is tightened to 1 s.
- **Verified (Linux only):** `check` passes; `multra-cli 42` byte-identical.
- **Package #152** (`a18a229`) for the owner's [F11](../plans/OWNER_SITTING_WINDOWS.md) (and F10).

## 2026-11-25 — B3's delay traced: all of it is the approach to standing cars (D664)

- **Owner:** "ตามแนะนำ" (B3, after STOP_PROFILE §5's trace).
- **Trace** ([evidence](../evidence/stop-profile-options.md#the-trace-of-the-prototypes-delay-d664)): B3 toward lines only
  keeps the prototype's delay (four-leg 47.74 → 47.76 s), so all of the +9.5 s is the approach to a vehicle at rest.
  - Most of B3's gain is there too: toward lines only, step jerk 296 → 299 and hard braking 1,027 → 903.
  - W74 and W99 gain nothing toward lines only. Their jerk > 10 m/s³ rises by up to 56 %.
- **No code.** The trade-off changed, so the owner chooses again (STOP_PROFILE §9). The recommendation is B3P,
  B3 toward lines for the prototype only.
- **Verified (Linux only):** `multra-cli 42` byte-identical after the patch's revert; `check-docs` passes.

## 2026-11-25 — B, a softer stop profile: the contract and its measured options (D663)

- **Owner:** "อนุญาตให้ดาวน์โหลด PDF ได้", then "เขียนสัญญา B จากแหล่งที่อ่านแล้ว".
- **Sources read** ([stop-profile-sources](../evidence/stop-profile-sources.md)):
  - Kesting & Treiber (2008): IDM's equations and its braking strategy;
  - Zhou et al. (2025), restating Treiber & Kesting: braking eases to zero at rest.
  - Akçelik & Biggs (1987) and Deligianni (2017) are still unread.
- **Contract** ([STOP_PROFILE](../reference/STOP_PROFILE.md)): IDM-shaped line laws, bounded by today's so the stop
  still ends exactly at the target.
  - B2–B4 remove the onset step (four-leg step jerk: prototype 296 → 23–25, W74 625 → 175–389, W99 266 → 56–154).
  - The prototype's delay rises by 9–12 s, which is not traced.
  - No option removes the last step to rest.
  - SUMO 1.18 measured: Krauss is today's profile; IDM rests 0.11 m short.
  - **Recommendation:** B3 (T = 0, no new value) after a trace of the delay. The owner chooses (§6).
- **Verified (Linux only):** no engine change; `multra-cli 42` byte-identical after the patch's revert;
  `check-docs` passes.

## 2026-11-25 — Prototype queues rest behind a standing car: P17 (D662)

- **Owner:** "ทำ P17 ต่อเลย". Package #150 (`a5abe16`, D652–D661) was queued with owner item F10.
- **Engine** ([PROTOTYPE_QUEUE §7](../reference/PROTOTYPE_QUEUE.md)): under `lineRest` the queue law covers the
  prototype. A prototype at rest starts once its gap admits `speedThreshold`.
  - On D661 the attempt's `lab` d217 clamps are gone.
  - Without a delay: four-leg crawl 17.0 → 1.3 s, 0 clamps, jerk 23 → 296, hard braking 417 → 1,027.
  - With R9 at 0.5 s: 0.5 / 3.1 clamps per run, against 12.1 / 51.2 with the switch off.
  - At 1 s: delay +28 s.
- **Forcings settled** (each still asserts its purpose):
  - the archived M3.2.7c congested variant runs with `lineRest` off;
  - BA248 gains a fourth major car;
  - BA107 averages seeds 42–46.

  BA197's served floor is 350 (357, from the start rule).
- **Rows** BA257–BA260, and BA241 amended. Each of four mutations fails a row.
- **Verified (Linux only):** `check` passes, `ctest` 376/376; `multra-cli 42` byte-identical.

## 2026-11-25 — Delayed vehicles rest at lines and in queues: R9 implemented (D661)

- **Owner:** asked whether creep, stop and creep again is how people drive (no cited source either way; Vissim
  and SUMO rest a queue at its standstill distance), then "เลือก R9 ทำเลย".
- **Engine** ([REACTION_STOP §7](../reference/REACTION_STOP.md)): for a behaviour with `lineRest` and a reaction delay,
  `holdDelayedStart` runs before the FIFO and `applyDelayedLineStop` after it, in `src/core/line_stop.cpp`.
- **Against the measurement:** R9 reproduced to the digit.
  - At 0.5 s, W74 clamps 9 / 44 per run (four-leg / M2.6), against 755 / 3,277 before.
  - W99 clamps 8 / 29, against 391 / 1,506.
  - The prototype passes red 0 times, against 128–453.
  - Runs without a delay are unchanged.
- **Rows** BA262–BA265 and BA267 (`linestop`). Each of six mutations fails a row. BA263 found that a delayed stop can
  end a few centimetres short, and then holds there, since that short a start does not fit the delay.
- **Verified (Linux only):** `check` passes, `ctest` 376/376; `multra-cli 42` byte-identical.

## 2026-11-25 — A delayed vehicle rests: R9 measured (D660)

- **Owner:** asked whether R7's crawl is creep-then-stop or endless, then "หากฎให้รถที่มี delay หยุดนิ่งได้ก่อน".
- **Answer** ([evidence](../evidence/reaction-stop-options.md)): it is creep, stop, creep again (median 6 stops per
  vehicle), W74's own, and the same with no delay and the switch off.
- **Traced:** R6's clamps were a residue at rest at `s0` behind a leader creeping by micrometres, and at 1 s a start
  from rest carried on by the delay.
- **R9** (REACTION_STOP §6): the laws reapplied after the delay, a hold within 10⁻⁶ m of `s0`, and a start from rest
  only when the gap fits `a·τ²/2 + (a·τ)²/(2·maxDeceleration)`. No value is added.
  - At 0.5 s: W74 9 / 44 clamps per run (off 23 / 91), and W99 8 / 29 (off 555 / 2,410).
  - Queues rest (median 1 stop per vehicle), with 0 red passes.
  - Costs: the SUMO preset at about the switch off, jerk above R7's, and the prototype's delay +12 s at 1 s.
  - **The owner chooses.**
- **Verified:** `multra-cli 42` byte-identical after the revert; `check` passes; docs only committed.

## 2026-11-25 — The stop laws under a reaction delay: contract and options (D659)

- **Owner:** "ตามแนะนำ": contract the reaction delay for every model first (PROTOTYPE_QUEUE §6).
- **Found** ([evidence](../evidence/reaction-stop-options.md); a temporary [patch](patches/reaction-stop-options.patch),
  reverted). The line and queue laws are delayed with the decision. At `reactionTime` 0.5 s:
  - **W74 clamps** 755 / 3,277 per run (four-leg / M2.6), against 23 / 91 with `lineRest` off, mostly behind a
    vehicle at rest;
  - **the prototype passes red lines** 128–453 times per run through M4.2's `committed` rule, not counted as red
    running, and its delay falls by a third;
  - **W99 clamps** under a delay with or without the line rules.
- **Options R0–R7.** R7 is recommended: for a delayed vehicle, the line law is applied again after the delay, and
  behind a standing car its model follows, delayed.
  - 0 red passes;
  - W74 5–8 / 33–48 clamps per run, below the switch off;
  - the cost is the crawl again for delayed vehicles behind standing cars.
- **Contract** [REACTION_STOP](../reference/REACTION_STOP.md): rows BA262–BA266. **The owner chooses.**
- **Verified:** `multra-cli 42` byte-identical after the revert; `check` passes; docs only committed.

## 2026-11-25 — P17 attempted, not committed; the reaction delay is a gap (D658)

- **Owner:** "P17".
- **Correction:** D657's "P17" was measured with P6's late law (the probe's branch ran for `ZZ_P ≥ 6`). It is now
  P17L, and P7, P14, P16 and P18 are relabelled the same way.
  - P17 as written: crawl 1.3 s at the median, clamps ≤ 0.8 per run at dt 0.1–0.5, jerk 8–13×, and moving hard
    braking 2.1–2.5×.
- **Jerk traced:** it is the stop law's bang-bang profile behind a car at rest, not the hand-back. That is B.
- **Attempt** ([patch](patches/prototype-queue-attempt.patch)):
  - Rows BA257–BA260 passed, and each of four mutations failed one. `multra-cli 42` was byte-identical.
  - **The full `check` failed five groups:**
    - `lab` d217 clamps with `reactionTime` 0.5 s;
    - three scene forcings were lost to the law itself;
    - BA197 served 372 → 357, from the start rule.
  - Reverted.
- **Found:** the reaction delay reaches D656 too. On the four-leg at `reactionTime` 0.5 s, W74 clamps 755 per run
  with `lineRest` on, against 23 off. No shipped project sets it.
- **Contract** [PROTOTYPE_QUEUE §6](../reference/PROTOTYPE_QUEUE.md): choices for the owner. The recommendation is to
  contract the reaction delay for every model first.
- **Verified:** `multra-cli 42` byte-identical after the revert; `check` passes; docs only committed.

## 2026-11-25 — The prototype's crawl: the contract and its measured options (D657)

- **Owner:** "เรื่องการคืบของ prototype (เขียนสัญญาก่อน)".
- **Cause found:**
  - The prototype's desired gap `s0 + k·√v` closes as `k²/t`, so it never rests.
  - LINE_QUEUE's law alone clamps, because every clamp is a restart from an exact rest at `s0` (√v's slope is
    unbounded at 0).
- **Measured** ([evidence](../evidence/prototype-queue-options.md); a temporary [patch](patches/prototype-queue-options.patch),
  reverted). Six projects, options P0–P18, seeds 42–51, and dt 0.25 / 0.5 on the four-leg and M2.6:
  - **P17** (the stop law behind a car at rest, plus a start rule at the desired gap for `speedThreshold`) is the
    only option clean at every dt. Crawl medians are 2.5–4.7 s against 11–26 s, with 0–0.5 clamps per run.
  - Its costs are 13–22× the jerk ticks, hard braking +29–33 %, T-junction delay +0.45 s, headway +0.2 s at dt 0.5,
    and a second meaning for `speedThreshold`.
  - The start rule at `a·dt` (P2) is clean at dt 0.1 only: at dt 0.5, headway is +0.7 s and delay +11 s.
- **Contract** [PROTOTYPE_QUEUE](../reference/PROTOTYPE_QUEUE.md):
  - P17 if the prototype's queues are to rest, else P0, with W74/W99 recommended for realism;
  - trace the jerk before code;
  - rows BA257–BA261.
  - **The owner chooses.**
- **Verified:** `multra-cli 42` byte-identical after the revert; `check` passes; docs only committed.

## 2026-11-25 — W74 and W99 queues come to rest behind a standing car (D656)

- **Owner:** "เลือก Q2 ตามแนะนำ ทำเลย".
- **Trace first:** M2.6's extra W74 "hard braking" under Q2 was vehicles at rest publishing W74's −8 m/s²
  request. Moving vehicles brake hard less often (801 → 728, 746 → 592 per run).
- **Engine** ([LINE_QUEUE §6](../reference/LINE_QUEUE.md)): under `lineRest`, a W74 or W99 vehicle behind a vehicle
  at exactly 0 m/s stops with LINE_STOP's law at its rear less the standstill gap. The model sees no leader, and
  at its target the vehicle waits until the leader moves. The prototype is unchanged, and so is M0.
- **Rows:**
  - BA252–BA255 in `linestop`: a queue at rest without a crawl; a moving leader unchanged; the hold; the
    prototype's scope.
  - BA241's W99 row amended.
  - Four mutations each fail a row.
- **Measured:**
  - The code reproduces D655's Q2 on six projects to the digit.
  - [BA231](../evidence/w99-discharge.md#after-d656): W99 clamps 42 → 8 per run at dt 0.1, headway unchanged.
  - [BA27](../evidence/w74-discharge.md#after-d656): W74 headway 3.229 → 3.256 s.
- **Verified (Linux only):**
  - `multra-cli 42` is byte-identical, and so are the prototype sweep rows.
  - Each sweep, run twice, gives identical output.
  - `check` passes.

## 2026-11-25 — Queues behind a standing car: the contract and its measured options (D655)

- **Owner:** F9 on package #149: followers crawl without end. They asked whether a stop at a line and behind a
  car should be alike, chose A then B, then "เริ่มเขียนสัญญา A เลย".
- **Measured** ([evidence](../evidence/line-queue-options.md); a temporary [patch](patches/line-queue-options.patch),
  reverted). Six projects × four behaviours × options Q0–Q5, seeds 42–51:
  - **Today:** median crawl is 17 s (prototype) and 30–36 s (W74).
  - **Q2, for W74 and W99** (the line's stop law behind a vehicle at rest, plus a hold at the target):
    - median crawl about 3 s;
    - W99 clamps −80 to −99 % (the weaving lab 2,987 → 31 per run);
    - lower delay;
    - costs: more jerk ticks, and on M2.6 more W74 hard-braking ticks, not yet traced.
  - **The prototype has no clean option.** Q2 clamps 303–1,100 per run, and D546's lever still 49–208.
- **Contract** [LINE_QUEUE](../reference/LINE_QUEUE.md):
  - Q2 recommended for W74 and W99; the prototype keeps today's law, and its crawl becomes its own question.
  - Rows BA252–BA256.
  - **The owner chooses.**
- **Verified:** `multra-cli 42` byte-identical after the revert; `check` passes; docs only committed.

## 2026-11-24 — W99 stops at CC0 behind a standing car (D654)

- **Owner:** "ทำขั้นต่อไป" (NEXT's W99 §4 slice), plan approved.
- **Probe (seed 42, four-leg):** the clamps were arrivals behind standing cars, at 0.03–0.14 m/s with millimetres
  left:
  - *closing* aims 0.1 m past CC0;
  - *following* creeps at +CC7;
  - D652's floor skipped them.
- **Rule (W99 §4):**
  - Behind a standing obstacle, a moving driver asks no more than the exact stop at CC0 at the type's
    comfortable deceleration (`lineStopAcceleration`).
  - The exact `−v²/(2·room)` applies when the stop falls inside the tick.
  - It aims 1 nm short of CC0 against rounding.
  - It is not gated by `lineRest`.
- **Rows:**
  - BA249 in `w99run`: 33 arrivals over dt × room × speed, no clamp, rest within `CC7·dt²` of CC0.
  - BA250 and BA251 in `w99`: not binding far away or behind a moving leader; hand-checked numbers.
  - BA238's dt row now uses a moving leader.
  - Five mutations each fail a row.
- **Measured** ([evidence](../evidence/w99-discharge.md#after-d654)):
  - BA231's W99 clamps: 345 / 222 / 145 → 42 / 25 / 32 per run.
  - Four-leg 337.5 → 39.2, M2.6 1,258.9 → 150.2.
  - Headway is unchanged.
  - About 22 of the 48 left at seed 42 are behind leaders still moving when they stop. The leader's braking is
    unknown, so this stays open.
- **Verified (Linux only):**
  - `multra-cli 42` is byte-identical, and so are the prototype and W74 sweeps.
  - Each sweep, run twice, gives identical output.
  - `check` passes.
- **Package #149** (`f5653f8`): for the owner's [F9](../plans/OWNER_SITTING_WINDOWS.md) (lineRest, queues at the
  line, a W99 queue), with F7 and F8.

## 2026-11-24 — A front at the line has not passed it; BA27/BA231 and the SUMO look re-run (D653)

- **Owner:** "ทำต่อไป ตามแนะนำ" (re-run the sweeps under D652, then the SUMO comparison).
- **Found:**
  - With D652, the sweeps' available cycles fell (prototype 1,316 → 998).
  - The discharge, stop-line and priority-line observers counted a front exactly at a line as passed. So a
    queue head resting there under LINE_STOP was counted as crossing during red and dropped from its cycle.
  - D652's "startup lost time +1.6 to +2.0 s, toward HCM" was this artefact. It is withdrawn in RECORD,
    LINE_STOP §8 and the evidence.
- **Fix:** `pastLine` (`src/eval/line_passage.hpp`) is used by all three observers:
  - a front at a line has not passed it;
  - a line at a route's start is passed on insertion;
  - an arrival is past every line.
- **Rows:** BA246–BA248 (`linepassage`), all three failing under the old rule. PL1–PL9's independent counter
  takes the same rule.
- **Re-measured:**
  - [W99](../evidence/w99-discharge.md#after-d652-and-d653) and [W74](../evidence/w74-discharge.md#after-d652-and-d653-2026-11-24)
    sweeps.
  - With the switch on, the prototype's and W99's headway are flat across dt. W99 no longer falls.
  - Startup lost time is −0.6 s (prototype) and −1.7 s (W74), lower than with the switch off.
  - [Four-leg and M2.6](../evidence/line-stop-options.md#after-d653): clamps and delay are unchanged to the digit.
- **SUMO:** the [M0 scene under project rules](../evidence/m0-plausibility.md#under-project-rules-d652-d653):
  - no clamps, no red passes;
  - start-up lost time 0.74 s, between SUMO Krauss 0.69 s and IDM 0.44 s;
  - the amber rule without the line rule passed on red 6 times in 10 runs.
- **Verified (Linux only):**
  - `multra-cli 42` is byte-identical.
  - The switch-off sweeps with the old rule reproduce D650's per-cycle CSVs byte for byte.
  - Each sweep, run twice, gives identical output.
  - `check` passes.

## 2026-11-24 — Stopping at the line: L3F implemented (D652)

- **Owner:** "เลือก L3F ทำเลย".
- **Engine:**
  - `src/core/line_stop.*`: with `DriverBehaviour::lineRest` (the switch, and `amberDeceleration` or the w74/w99
    model), the model follows vehicles and the nearest holding line has its own law (comfortable braking to the
    line), plus D258's floor for W74/W99.
  - At the line: `stopAtLine`, or rest, in place of a clamp.
  - Dead ends stay leaders. As lines they cut the weaving lab's served count from 389 to 341.
- **File and editor:** `clampRules.lineRest` (absent on, false at schema 87), refused below 87; Run settings'
  sixth checkbox.
- **Rows:** BA239–BA245 (`linestop`) and the checkbox in `signal_ui_tests`. Older-mechanics rows run with the
  switch off:
  - `stopfloor` and `mergeclamps`;
  - the W74/W99 composition rows and the M6 U fixture;
  - red running's output row BA145. Its runs were cars creeping at the line when red began.

  Diverge A68 and visibility VS5 move to the new behaviour.
- **Measured** ([evidence](../evidence/line-stop-options.md#after-d652)): the T-junction and the priority lab equal
  D651's L3F byte for byte; on the four-leg the prototype's startup lost time is +1.98 s (was −0.11) with 0
  clamps. (That startup figure is withdrawn: a measurement artefact, D653.)
- **Verified (Linux only):** `multra-cli 42` byte-identical; `check` passes (375/375); the build without the PCH compiles 692 units, 0 failed. Package #147 (`c193433`) recorded for F7/F8.

## 2026-11-24 — Stopping at the line: the contract and its measured options (D651)

- **Owner:** reviewed line stops, M0 and other programs, then: "ถ้าต้องการให้โปรแกรมสมจริง มีประสิทธิภาพที่สุด"; "ทำตามแผนเขียนสัญญา".
- **Measured** ([evidence](../evidence/line-stop-options.md); a temporary [patch](patches/line-stop-options.patch), reverted):
  - five projects × prototype, W74 fixture, W74 SUMO preset, W99 × L0 / L1 / L1F / L3 / L3F, seeds 42–51;
  - L3 rests every model at every line type (0 m), cuts crawls from 10–14 s to about 0.5 s and moves startup lost
    time to +1.4 to +2.1 s (withdrawn by D653: a measurement artefact), at +1.1 % instructions;
  - L1 leaves W74 1 m short and clamps 225 per run on M2.6;
  - a first run counted rounding residues at the line as clamps, so the finish (D596's, GIVE_WAY_STOP §2) is part
    of every option.
- **Contract** [LINE_STOP](../reference/LINE_STOP.md): L3F recommended as `clampRules.lineRest`, scoped like D257 so
  M0 keeps its bytes (an unscoped rule moves bare M0, 1 → 5 clamps); rows BA239–BA245; W99's arrival clamps left to
  a W99 §4 slice. **The owner chooses.**
- **Verified:** `multra-cli 42` byte-identical after the revert; `check` passes; docs only committed.

## 2026-11-24 — W99's standstill creep waits until it fits (D650)

- **Owner:** reviewed creep in SUMO, Vissim and W74, then stopping at lines; "เริ่มเลย" to the creep's hold.
- **Rule (W99 §4):** a stopped driver is held while `g − CC0 ≤ CC7 · dt²`, the most one creep can move (a tick of
  +CC7, then too-close braking). `w99Acceleration` and `follow` take the run's `timeStep`, read by W99 only;
  `deadEndGoverns` passes it on. Every caller is updated.
- **Rows:** BA238 in `w99` (held at `CC0 + CC7·dt²` exactly, +CC7 just above; D649's 10⁻⁹ m residue held; moving
  unaffected by dt) and `w99run` (a queued car at rest is never clamped in 600 ticks; from 3 m back it closes to
  within `CC7·dt²` of CC0). Mutations bite: D649's `g ≤ CC0` and half the bound.
- **Re-run** ([evidence](../evidence/w99-discharge.md#after-d650)): W99 clamps 7,870 / 3,056 / 1,512 → 331 / 324 / 330
  per run, each a car's one arrival (the soft closing approach, NEXT's line contract). Headway unchanged.
- **Verified (Linux only):** `multra-cli 42` summary and events byte-identical; the W74 sweep byte-identical;
  `check` passes (374/374); the build without the PCH compiles 691 units, 0 failed.

## 2026-11-24 — W99 BA231: queue-discharge timestep record (D649)

- **Owner:** "ทำต่อ"; the plan approved (NEXT's BA231).
- **Tool:** BA27's sweep loop moved to `tools/discharge_sweep.hpp`; `multra-w99-discharge-sweep` runs prototype and
  `w99` (`W99_ORIGINAL`, fixed cc1, fixture values) on the four-leg project at dt 0.1/0.25/0.5, seeds 42–81. The W74
  sweep's per-cycle CSV is byte-identical before and after the move; the W99 sweep repeats byte for byte and its
  prototype arm equals `multra-cli --discharge` in all 123 cycles of seed 42.
- **Result** ([evidence](../evidence/w99-discharge.md)): W99 headway 1.959 / 1.942 / 1.901 s, falling with dt (every seed
  at 0.5), where the prototype's rises (2.052 → 2.127 s). W99 clamps 7,870 / 3,056 / 1,512 per run: almost all are
  standing cars clamped every tick, because §4's creep asks +cc7 at a gap 10⁻⁹–10⁻⁷ m above cc0 that D105's `g ≤ cc0`
  misses. Recorded, not fixed; no engine change; nothing bounded or calibrated.
- **Verified (Linux only, Release `perf` tree, GCC 13.3):** the sweeps above; `check` passes (374/374); the build without the PCH compiles 691 units, 0 failed.

## 2026-11-24 — CC1 curve slice 3: the dialog (D648)

- **Owner:** "ทำ CC1 เซสชันถัดไปเลย"; the plan approved.
- **Dialog:** a *CC1* choice (*Fixed* / *Distribution (per driver)*, en and th); switching to W99 starts in
  Distribution with an empty table and `cc1` greyed; a curved behaviour opens with its points, a fixed one in
  Fixed. The table (`cc1` s, share %) has Add/Remove as the desired-speed table. Confirm names an empty table, a
  non-number cell or the validator's point and selects its row; Fixed is unchanged. D646's decline is gone.
- **Rows:** `behaviour-library-ui` checks the default, the refusals ("cc1Curve", "cc1Curve[1].share"), a saved
  three-point curve at schema 86, Distribution → Fixed, a fixed behaviour opening in Fixed and the Thai item.
  Mutations bite: Fixed as the default, the curve not saved, the decline restored.
- **Verified (Linux only, desktop preset, GCC 13.3):** `check` passes, `ctest` 374/374; the build without the PCH
  compiles every unit. F8 lists the owner's Windows look.

## 2026-11-24 — CC1 curve slice 2: draw, rule and composition (D647)

- **Owner:** "ทำ CC1 เซสชันถัดไปเลย"; the plan approved.
- **Draw:** `w99Cc1Share = u(16)` per driver at generation when a w99 behaviour has a curve
  (`ScenarioIndex::w99Cc1Curve`, `PendingVehicle::w99Cc1Share`); a checkpoint key only when present.
- **Rule:** SPEED_DISTRIBUTION §3's inverse is now `cumulativeInverse`, shared by `speedAt` (unchanged to the bit)
  and `w99Cc1At`.
- **Composition:** `w99DriverParameters` gives `follow`, `desiredGap` and `stopLineReach` the driver's CC1;
  the four `stopLineReach` callers pass the vehicle's share; retune compares curve presence. D646's Run refusal
  is removed; the dialog's decline stays until BA237.
- **Rows:** `tests/w99_cc1_run_tests.cpp` (group `w99cc1run`, BA234–BA236, 6 tests); `w99cc1codec`'s refusal case
  now runs a curved behaviour. Mutations bite: index 15, the share always drawn, CC1 not replaced, `desiredGap`
  ignoring the share, the refusal kept ([evidence](../evidence/w99-cc1-draw.md)).
- **Verified (Linux only, desktop preset, GCC 13.3):** `check` passes, `ctest` 374/374; the build without the PCH
  compiles every unit; `multra-cli 42` summary and events byte-identical.
