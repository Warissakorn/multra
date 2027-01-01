# Detectors and actuated signal control (M4.1, D853)

Written 2026-12-22. Until M4.1 every Signal Controller is fixed-time (M2.7b, D48): one cycle, and green at
fixed seconds of it. An actuated controller ends or extends a green from the vehicles on its detectors, and
skips a phase nobody waits for.

This contract covers **one ring**: one phase at a time. The engine (A1) and the authored objects (A2, schema 91)
are implemented (§8): a project file can hold an actuated controller, and the CLI and the editor run it. The
editor cannot create or change one yet. Rule 4 applies: the rules follow published definitions, and no result
of them is validated.

## 1. Sources and terms

The terms are the HCM's (*Highway Capacity Manual, 7th ed.*, 2022; [BOOKS](BOOKS.md) §2 for the copy). PDF
pages are the copy's.

| Term | Rule used here | Source |
|---|---|---|
| Call | A request for service to the controller | Ch. 9 glossary |
| Presence detection | An actuation lasts from a vehicle's arrival in the zone until it leaves | Ch. 9 glossary |
| Passage time | The longest one actuation can extend the green while green is shown | Ch. 19, PDF p. 1449 |
| Gap out | The phase ends for lack of calls within the passage time | Ch. 9 glossary |
| Maximum green | The longest green *in the presence of conflicting demand* | Ch. 19, PDF p. 1450 |
| Minimum green | The least green shown once a phase is activated | Ch. 19, PDF p. 1450 |
| Phase recall | Minimum: a continuous call, served for the minimum and extendable. Maximum: a continuous call, shown for its maximum | Ch. 19, PDF p. 1452 |

The HCM leaves the controller functions to NTCIP 1202, which was **not read** for this contract. Where the HCM
is silent, §4 marks the rule as MULTRA's own.

## 2. The objects in the engine

`src/core/signal_actuation_types.hpp`; all of them empty in a scenario without actuated control.

- **`Detector`** `{id, segmentId, from, to}`: a presence zone in metres along one compiled segment, so on one
  lane. Every vehicle type is detected.
- **`ActuatedPhase`** `{id, minGreen, maxGreen, passage, amber, allRed, recall, detectorIds, lockCalls}`, in
  seconds on the time grid. A signal head shows a phase by naming its `id` in `programId`, as it names a
  signal program; the two share one set of ids. A detector may serve several phases.
- **`ActuatedController`** `{id, phases}`. The order of `phases` is the order of service.

No value is a default from this contract. The HCM's typical ranges (minimum 4–15 s, for example) are for the
person entering a site's timing sheet.

## 3. Where it runs in the tick

1. Heads show their colours for the whole tick from the state at its start, as before.
2. After every move of the tick is resolved and before it is published, a phase is **present** when a vehicle
   was in one of its zones at any moment of the tick: the span from the rear at the start to the front at the
   end overlaps the zone. A fast vehicle cannot jump a short zone, at any time step. Touching an edge is not
   presence.
3. Each controller advances (§4) at the end of the tick. The next tick runs under the new colours, and a
   change is a `SignalEvent` at that time.

So a colour never depends on a move made under it, or on the order of vehicles. No random number is drawn.

The zone is looked for on the vehicle's route: on every pass of a lap or circuit, and on a joined route's
feeding segments, where only its rear can be. A vehicle changing lanes counts on its new lane from the change.
Presence has the tick's resolution: a gap-out can come up to one time step later than the exact time.

## 4. The rules

**Calls.** A phase that is not green has a call when a vehicle is present on its detectors, when its recall is
minimum or maximum, or, with `lockCalls`, when it had one before. Being served clears it.

**Green** lasts at least `minGreen`. It rests in green while no other phase has a call. With one, it ends at the
first of:
- **gap-out:** `passage` seconds since the last presence, or since green began when there was none. Never under
  maximum recall, nor in a step that saw a vehicle: a passage of 0 s ends the green one step after the zone clears (D864);
- **max-out:** `maxGreen` seconds since the other call was first seen *in this green*. When that call goes away
  (unlocked), the maximum starts again.

**Next.** At the end of green the next phase is the first after it, in order, that has a call. It is not chosen
again during the clearance.

**Clearance.** `amber`, then `allRed`, then the next phase is green. Either may be 0.

**Rules that are MULTRA's own**, where the HCM is silent:
- a max-out with vehicles still extending leaves a call for that phase, when it locks calls. Otherwise a vehicle
  caught between a set-back detector and the line would wait with no call;
- a call is locked from the start of amber, so a vehicle that crosses the detector on amber and drives on leaves
  a call behind. A phase over a stop-line detector can turn `lockCalls` off;
- a run starts with the first phase green and every other red.

## 5. What reads it

- **Following, amber, red running, priority rules, conflict areas** read a head's colour and need no change. Red
  running (RED_RUNNING §3) counts from the end of amber; a phase red since the run began counts as red for ever,
  as a program that is always red.
- **Outside the engine** `headColorNow(state, head)` gives a head's colour; `signalColorAt` cannot. The canvas
  uses it.
- **Checkpoint:** an `actuated` array, only with such a controller.
- **Arrival phases** (`--phase-bins`) need one common cycle, so they report none.
- **Retuning** (Behaviour Lab) requires the same controllers and detectors.

## 6. Acceptance rows (`signalactuation`)

Times are worked by hand from §4, with amber 3 s and all-red 1 s.

| Row | Case | Asserts |
|---|---|---|
| ACT1 | No call elsewhere, with and without vehicles on the green phase | Green rests; no change |
| ACT2 | A waiting call, the green phase empty | Green ends at its minimum, 5.0 s |
| ACT3 | Presence until 7.3 s, passage 2 s; then one more actuation at 9.2 s | Amber at 9.3 s; at 11.2 s |
| ACT4 | Presence throughout, another call at 30.0 s, maximum 20 s | Amber at 50.0 s; the phase returns after the other |
| ACT5 | Three phases, the second without a call | It is skipped, and served later in order |
| ACT6 | A call that leaves before its green, locked and not | Served; not served |
| ACT7 | Minimum recall on both phases, no vehicle | They alternate at their minima |
| ACT8 | Maximum recall on both phases | Equal at every tick to the fixed-time program, 120 s |
| ACT9 | Amber and all-red 0 | Red and the next green on one tick |
| ACT10 | A vehicle standing at a red line | Served at 9.0 s and drives off |
| ACT11 | Two vehicles at 10 m/s on two lanes of one phase | A headway 0.2 s under HCM Eq. 31-10's maximum allowable headway holds green; 0.2 s over does not |
| ACT12 | 7.5 m a tick over a 0.1 m zone; a rear on the segment behind | Both are presence; a rear exactly at the zone's end is not |
| ACT13 | The same run twice, and resumed from a copied state | Identical vehicles, controller and checkpoint |
| ACT14 | Red running's clock | From the end of amber; infinite before the first green |
| ACT15 | Each fault of §2 | Refused at its path. A phase with no detector and no recall is `UNCALLED_SIGNAL_PHASE` |

A scenario without actuated control must stay byte-identical (M0's `multra-cli 42`, D369).

## 7. Out of this slice

Dual rings, barriers and simultaneous gap-out; pedestrian calls; overlaps; volume-density (added initial, gap
reduction); coordination and force-off; adaptive logic; external controllers; detector data as an output (§12 reports
phases, not detectors).

## 8. Slices

| Slice | Content | State |
|---|---|---|
| A1 | The engine: §2–§6 | **Implemented** (D853, [evidence](../evidence/signal-actuation.md)) |
| A2 | The authored objects: §10 | **Implemented** (D854, [evidence](../evidence/signal-actuation.md)) |
| A3 | The editor: §11 | **Implemented** (D855, [evidence](../evidence/signal-actuation.md)) |
| A4 | Outputs: green lengths, gap-outs, max-outs and skips per phase, by seed: §12 | **Implemented** (D856, [evidence](../evidence/signal-actuation.md)) |
| D1 | Detector delay: §13 | **Implemented** (D868) |
| B1 | Two rings with a barrier, NEMA numbering as [JUNCTION_SIGNALS](JUNCTION_SIGNALS.md); the M4 gate's eight-phase plan | **Implemented** (D858–D861, [SIGNAL_RINGS](SIGNAL_RINGS.md)) |

## 9. Owner choices, answered 2026-12-22

The owner took the recommendation on all three ("ตามแนะนำ เริ่ม A2"):

1. A detector lies on **one lane**, as a signal head does. A tool click can later place one on every lane (A3).
2. Being actuated is **a choice on the existing Signal Controller**. Its signal groups are the phases, so heads keep
   their assignment.
3. `lockCalls` is **on** for a new phase.

## 10. The authored objects (A2, schema 91)

### 10.1 What is stored

**A detector** is `NetworkDetector` in `network.detectors`: `id`, `name`, `position`, `length`, and either `lane`
(a Link's lane) or `connectorId` (a Connector's lane path, as a head names one). `position` is the upstream edge, in
metres along that lane or path; the zone ends at `position + length`. `length` is above 0 and the zone lies on the
lane, with 1 µm allowed for rounding.

**An actuated controller** is a `SignalController` with `actuated: true`. Each of its groups then needs an
`actuation` object: `minGreen`, `maxGreen`, `passage`, `allRed`, `recall` (`none`, `minimum`, `maximum`),
`lockCalls` and `detectorIds`. The group's own `amber` is the phase's amber, and the order of `groups` is the order
of service. `recall` and `lockCalls` may be absent: `none` and `true`.

The fixed plan (`cycle`, `offset`, `greenStart`, `greenEnd`) stays in the file and is neither used nor checked while
the controller is actuated. Likewise a fixed-time controller keeps an `actuation` it does not use. Switching either
way loses nothing; the plan switched to is checked then.

A file with a detector, an actuated controller or an `actuation` is written at schema 91. Any of the three in an
older file is refused at its path, even null (`EDIT_UNSUPPORTED_FIELD`). Other files keep their version and bytes.

### 10.2 Compiling

Each phase becomes an `ActuatedPhase` with the program id its heads already name (`controller#number`); the
controller gives no `SignalProgram`. A Link lane is cut into runtime sections where Connectors join or leave its
body, so a zone across a cut becomes one engine detector per section: the first keeps the id, the rest are
`id/part-2`, and so on. Every phase that names the detector names all of its parts.

### 10.3 What is checked, and when

| Fault | Code | Refuses |
|---|---|---|
| Blank or repeated detector id; unknown lane or path; zone off the lane | As for a signal head | The edit |
| No `actuation` on a group; a time off the grid, `minGreen` under one step, `maxGreen` under `minGreen` | `INVALID_SIGNAL_TIMING` | The edit |
| A phase naming an unknown detector, or one twice | `UNKNOWN_DETECTOR`, `DUPLICATE_ID` | The edit |
| A phase with no detector and no recall | `UNCALLED_SIGNAL_PHASE` | Run; Problems names it |

The last one must not refuse an edit: deleting a Link takes its detectors along.

### 10.4 What each edit does to a detector

| Edit | Detector |
|---|---|
| Delete it, its Link or its Connector | Goes, and leaves every phase that named it; one Undo returns all |
| Remove its lane; change its Connector's lane counts; reverse its Link | Refused, as for a head |
| Split the Link, add a turn pocket | A zone wholly on one side stays on its own ground; one that meets the replaced span refuses the edit (`EDIT_SPLIT_CONTROL`) |
| Duplicate the Link or Connector | Copied with a new id. No phase names the copy: signal control is not copied |
| Fill, restore or replace a junction template | Refused where it would move or delete the detector, as for a counter |
| Run a study area | Kept when its Link or Connector is; otherwise it leaves its phases. An actuated controller no kept head shows is left out |

### 10.5 Readers that need a fixed green

An actuated green has no fixed length. HCM 7 Ch. 31 §2 estimates an average one, which the Node analysis uses. Every
other reader **refuses** rather than guesses:

| Reader | Result |
|---|---|
| Meso network | Refused, `MESO_ACTUATED_SIGNAL`, when a head shows the controller |
| HCM Node analysis | On the average plan of [NODE_ANALYSIS_A8](NODE_ANALYSIS_A8.md); what it cannot take yet is refused there, by code |
| NEMA check, and so UTDF export | `NEMA_ACTUATED`; the Node is left out or, when chosen, written unsignalised, as for any controller that fails the check |
| Coarse Node from its detail | No stages are derived, as for signals without a common cycle |
| Macro | Reads no signal; unchanged |

### 10.6 The editor

See §11.

### 10.7 Acceptance rows (`actuatedproject`)

| Row | Case | Asserts |
|---|---|---|
| ACT16 | Save and reopen, on a lane and on a Connector | Equal document at schema 91; a project without one keeps its version |
| ACT17 | Each of the three keys in a schema 90 file, also null | Refused at its path |
| ACT18 | Each fault of §10.3 | Its code at its path |
| ACT19 | Compile | One controller, phases in group order with the group's numbers, no program for them; the heads name them |
| ACT20 | A zone across a section cut | Two adjoining parts of the same total length, both named; compiling again changes nothing |
| ACT21 | Delete the detector, its Link, its Connector | §10.4; Run then refuses a phase left uncalled; one Undo restores the document |
| ACT22 | Remove the lane, change the Connector's range, reverse the Link | Refused |
| ACT23 | Split upstream of, downstream of and across a zone, on a curve | Same place on the ground; refused across |
| ACT24 | Duplicate a Link | A copy at the same station that no phase names |
| ACT25 | Study area without the detector; without the controller's heads | It leaves its phase; the controller is left out. Heads on kept Connectors stay |
| ACT26 | Meso, Node analysis, NEMA, coarse | §10.5 |
| ACT27 | An actuated project run from its file | A side-street vehicle is served, then the main phase returns and rests |
| ACT28 | Switch to fixed-time and back | The controller is equal to the first |
| ACT29 | Fill a Node whose cut would pass or move a detector; reapply over one on a generated Connector (`junctionfill`, `junctioneditor`) | Refused with `JUNCTION_EDITED`; a zone ahead of an in-leg's cut is no obstacle |

## 11. The editor (A3)

The owner accepted the mockup and its three recommendations ("ตามแนะนำ เขียนโค้ด A3 เลย"): blank times for what the
fixed plan cannot say, the lane's own phase ticked for a new detector, and *every lane* offered but off.

### 11.1 Detectors

- **Tool** (`D`). The zone under the pointer is previewed; Ctrl + right-click opens the dialog on it. It runs from the
  pointer **downstream**, 2 m long at first and then as long as the last one entered. That 2 m is a size to place
  with, not a recommended detector length. Near the lane's end the zone backs up to fit.
- **Select tool.** Dragging a zone slides it along its own lane; dragging one of the two ends of the only selected zone
  sets its length. Each is one Undo step. Rotate and Duplicate treat a detector as they do a signal head; a copy
  is named by no phase.
- **Tab and dialog.** Lane, upstream edge and length, with the distance to the next stop line on that lane shown. The
  phases are ticked in the same dialog. A new detector ticks the phases of the heads on its lane at or after it, or
  on the Connector paths that leave the lane. It does not look further: **a detector on an upstream Link starts with
  no phase.** Changing the lane renews the ticks until the user changes one.
- **Every lane of the Link** makes one detector a lane, each at the same distance from its lane's end, in one
  Undo step: each calls its own lane's phase, or, once the user has changed a tick, all call the ticked phases (D887).
- **From the toolbar** a new detector ends at its lane's stop line, or at the lane's end where there is none (D887).
- A phase of a fixed-time controller can be ticked too. The choice is stored as an `actuation` without times and waits
  for the switch.

### 11.2 The controller dialog

*Operation* chooses fixed time or actuated. The actuated form is one row a phase, in the order of service.

| Field, on switching from fixed time | Value |
|---|---|
| Maximum green | The group's green in the plan |
| Amber | The group's amber |
| All-red | From the end of the amber to the next green in the cycle. Blank when groups overlap or there is one group |
| Minimum green, passage time | **Blank.** The plan does not say them; nothing is suggested |

*Confirm* waits until each blank is entered, and names them. A phase with no detector and no recall is a warning: it
saves, and Run refuses it (§10.3). A row's detector times stay with it when its number changes on fixed time (D864). When groups of the plan are green together, the dialog says that one ring serves
them one after the other. Saving on fixed time with unfinished phases keeps only their detectors.

### 11.3 During a run

With an actuated controller in the run, a status stands in its own panel above Properties (D863), each line of a fixed height
with its whole sentence as the tooltip (D865): the phase and interval; minimum, passage and
maximum as elapsed of limit; when the green ends and what follows; and for each phase its call and how many of its
detectors are occupied. The maximum counts only while another phase waits (§3). On the canvas an occupied zone is
filled, and each phase of the **chosen** controller is named beside its stop line, by its number
alone when the names would cover each other at this zoom.

A zone shows as occupied when a vehicle is over it **at the tick shown**. The engine counts presence over the whole tick
(§2), so a fast vehicle can extend a green without the zone ever being drawn filled. All of it is read from the state
and writes nothing.

### 11.4 Acceptance rows

ACT30–ACT34 are in `actuatedproject`, ACT35–ACT39 in ctest `detector-ui`.

| Row | Case | Asserts |
|---|---|---|
| ACT30 | Seeds from a four-group plan, one wrapping round the cycle; from overlapping groups; from one group | Hand-computed maximum and all-red; no all-red where the plan has none |
| ACT31 | Phases at a detector: before and past a stop line; heads on Connector paths | The heads' phases; none past the line |
| ACT32 | Choosing a detector's phases, on an actuated and on a fixed controller | Exactly those; the fixed plan still runs, and taking the choice back leaves the controller as it was |
| ACT33 | Duplicate a detector by itself | On the lane under it, unnamed; backed up at the end; refused off the road |
| ACT34 | Occupancy at each of 3,000 ticks, one zone cut in two; the outline | Equal to positions worked out from the vehicles; authored ids only |
| ACT35 | The detector dialog | Ticks as §11.1; every lane off by default, one step; Cancel and a refused zone write nothing |
| ACT36 | The controller dialog, fixed to actuated and back | Seeds as §11.2; blanks hold *Confirm*; no loss either way; order of rows |
| ACT37 | The tool | Preview; a plain right-click authors nothing; Ctrl + right-click places from the pointer |
| ACT38 | Drag an end, drag the zone, Undo; row and canvas selection | One step each; one selection |
| ACT39 | A run | Timers, next phase and occupancy equal the state; hidden for fixed time |

## 12. Outputs (A4)

### 12.1 What is counted

One row a phase of each actuated controller in the run, from `SignalPhaseAccumulator` (`src/eval/signal_phases.*`).

| Figure | Definition |
|---|---|
| Greens | Greens that **ended** in the evaluation period `[warmup, end]`, each at its whole length, also when it began before the period |
| Mean, shortest, longest green | Of those greens, in seconds. Empty without one |
| Gap-outs, max-outs | How each of them ended (§4). Both at once is a gap-out. Under maximum recall every end is a max-out. The two sum to the greens |
| Skipped | Times the phase was passed over, having no call, when another phase's green ended in the period |
| Green share | Time the phase was green inside the period, divided by the period so far. A green still running **is** in it |

A phase that rests in green may end no green at all: its greens are 0 and its share is high. Read the two together.
With a cool-down the period still closes at `end`; a green that ends in the cool-down is not counted.

The accumulator reads states only. The engine adds one thing for it: `ActuatedState::maxedOut`, how the last green
ended, because without amber and all-red the next green starts in the same tick and the timers are gone. Nothing in the
engine reads it. It is in the checkpoint.

These are simulated greens, not HCM 7 Ch. 31's estimate of an average green, and they are not validated (rule 4).

### 12.2 Files

| Output | Where |
|---|---|
| Single run | JSON `signalPhases.rows`; a CSV block `controller,phase,greens,...,green_percent` |
| Seeds ([BATCH](BATCH.md)) | JSON `signalPhases.rows`, each figure as `{n, mean, sd, halfWidth95}`, and each seed's rows in `perSeed`; two CSV blocks, over the seeds and `seed,controller,phase,...` |

The mean green over seeds is the mean of the seeds' means, as every batch figure is; `n` leaves out a seed where the
phase ended no green. A scenario comparison does not compare phases. Without an actuated controller nothing is
written and every file keeps its bytes.

### 12.3 The editor

*Results → Micro → Signal phases* shows the rows of the single run, also while it runs, or of the batch. The tab is
there only when the project has an actuated controller.

### 12.4 Acceptance rows

ACT40–ACT42 are in `signalactuation`, ACT43 in `actuatedproject`, ACT44 in ctest `detector-ui`.

| Row | Case | Asserts |
|---|---|---|
| ACT40 | Three phases, one never called, one held to its maximum, over 60 s | Every figure worked by hand from §4 |
| ACT41 | A period that opens and closes inside greens; one in which none ends; one not yet begun | Whole lengths by end; shares cut to the period; empty means |
| ACT42 | No amber or all-red; maximum recall | The right reason for each end |
| ACT43 | A project's run and three seeds | Equal to the greens read from the heads' colour events; JSON, CSV and per-seed rows; none of it on fixed time |
| ACT44 | The Results tab in a run, a batch and a fixed-time project | The rows; no tab |

## 13. Detector delay (D868, schema 93)

The timing sheet of the M4 gate ([l2-timing-sheet](../evidence/l2-timing-sheet.md)) has it, and MULTRA had no setting for it.

**Definition.** "Delay requires a vehicle to remain within the detection zone for a preset period of time before the call is
placed in the traffic signal controller"; it is set for each detector (Maryland State Highway Administration, *Traffic Signal
Timing Guidelines and Training Manual*, interim edition, p. 5-6,
[PDF](https://transops.s3.amazonaws.com/uploaded_files/MDSHA%20Signal%20Timing%20Manual.pdf) p. 57). Its use is a turn that may
go without its phase: the call is not made when the vehicle has left in time. The page's typical values are the agency's own;
the editor suggests none.

**Rules.** `delay` is a time in seconds on the time grid, 0 or more, of one detector; 0 is the behaviour before D868.
- A phase that is not green is called by a zone once the zone has been occupied for `delay` without a break, counted from the
  end of the first tick with a vehicle in it. From then on §4 holds: with `lockCalls` the call stays.
- A break of one whole tick starts the clock again. A zone cannot tell vehicles apart, as a loop cannot: a second one that
  enters before the first has left continues the time.

MULTRA's own, where the source is silent:
- **the delay holds back calls only.** While its phase is green, presence extends the green at once;
- the clock runs whatever the colour, so a vehicle left in the zone at the end of green calls when its whole stay reaches the
  delay. A max-out keeps its call (§4) with no delay;
- a zone cut into parts (§10.2) has one clock.

**In a file:** optional number `delay` on a detector, written only when it is not 0; such a file is schema 93, every other keeps
its version and bytes. An older file with the key is refused at its path, even null. Splitting and duplicating keep it.
**In the editor:** *Delay (s)* in the detector dialog, and a column of the Detectors tab. In a run the zone is drawn filled when
occupied; the phase's call shows only after the delay. **Checkpoint:** `detectorSince`, only when a detector has a delay.

| Row (`detectordelay`) | Case | Asserts |
|---|---|---|
| ACT45 | A vehicle standing from the first tick; delay 0, 3 and 7 s; minimum 5 s | Amber at 5.0, 5.0 and 7.1 s; the called phase green at 11.1 s |
| ACT46 | One vehicle that drives over the zone in about 1.5 s; two with a break between them | No call at 2 s, a call at 0 and 1 s |
| ACT47 | The same delay on the green phase's own detector | The green ends when it does without |
| ACT48 | A zone cut in two, 6 s over the whole and under 4 s over each part; delay 5 s | A call; none when each part has its own clock |
| ACT49 | Resumed from a copied state; a delay off the grid, below 0, not a number | Identical; refused at its path; no new state without a delay |
| ACT50 | Save, reopen, schema 91 and 92 files with the key, compile, duplicate | §13 above |

## 14. A second maximum green by time of day (D870, schema 95)

The last thing on the M4 gate's timing sheet ([l2-timing-sheet](../evidence/l2-timing-sheet.md)) that MULTRA had no setting for.

**Definition.** The maximum green "can be varied by time-of-day programming", with a MAX II and a MAX III beside the first; the
function MAX2 ENABLE sets MAX II "as the maximum green interval for a specific phase" (the manual of
[PERMITTED_TURNS §1](PERMITTED_TURNS.md), pp. 6-14 and 8-2). MULTRA has one second maximum.

**Rules.**
- A phase may have `secondMaxGreen`, in seconds on the time grid and at least its minimum green. Not set, it keeps its one maximum.
- A controller has the times of day at which the second holds, `secondMaxTimes`: `[from, to)` in seconds since midnight, every
  day. The run's clock is `clockStart` ([STUDY_PERIODS §4](STUDY_PERIODS.md)), **midnight unless it is set**.
- MULTRA's own: the maximum in effect is read in each step. A change therefore holds for the green that is running: a green
  already past the new maximum ends at once. The timer (§4) does not start again.

**In a file:** the two keys, each written only when set; such a file is schema 95, every other keeps its version and bytes. An
older file with either is refused at its path, even null.
**In the editor:** the controller dialog has *Second maximum at*, as "06:00-08:00, 16:00-18:00"; a span over midnight becomes its
two parts. With times there is a column for the second maximum; the names keep their width, and the table scrolls. Told, and allowed: times without a value in any phase, and times
the run never reaches. The drawn plan shows the first maximum. In a run, *Maximum* counts to the one in effect.

ACT51–ACT54 are in `secondmaximum`, ACT55 in ctest `ring-ui`.

| Row | Case | Asserts |
|---|---|---|
| ACT51 | Two phases always occupied, 10 s and 25 s; inside, outside, at the end of a span, over midnight | The green lengths by hand |
| ACT52 | A span that begins, and one that ends, in a running green | 25 s; ended at once |
| ACT53 | The eight-phase example at 7:00 with spans 6–8 and 16–18; faults | The compiled maxima; refused at their paths |
| ACT54 | Save, reopen, schema 92 and 94 files with a key | §14 above |
| ACT55 | The text of times, the column, what is told, renumbering | §14 above |
