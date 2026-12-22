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
  maximum recall;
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
reduction); coordination and force-off; adaptive logic; external controllers; detector data as an output.

## 8. Slices

| Slice | Content | State |
|---|---|---|
| A1 | The engine: §2–§6 | **Implemented** (D853, [evidence](../evidence/signal-actuation.md)) |
| A2 | The authored objects: §10 | **Implemented** (D854, [evidence](../evidence/signal-actuation.md)) |
| A3 | The editor: a Detector tool and tab, the controller dialog, canvas marks, run view | Next |
| A4 | Outputs: green lengths, gap-outs, max-outs and skips per phase, by seed | After A3 |
| B1 | Two rings with a barrier, NEMA numbering as [JUNCTION_SIGNALS](JUNCTION_SIGNALS.md); the M4 gate's eight-phase plan | Its own contract |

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

An actuated green has no fixed length. HCM 7 Ch. 31 §2 estimates an average one; until that is implemented, each
reader **refuses** rather than guesses:

| Reader | Result |
|---|---|
| Meso network | Refused, `MESO_ACTUATED_SIGNAL`, when a head shows the controller |
| HCM Node analysis | Each such movement is not analysed, `NODE_ANALYSIS_ACTUATED` |
| NEMA check, and so UTDF export | `NEMA_ACTUATED`; the Node is left out or, when chosen, written unsignalised, as for any controller that fails the check |
| Coarse Node from its detail | No stages are derived, as for signals without a common cycle |
| Macro | Reads no signal; unchanged |

### 10.6 The editor until A3

The Signal controllers tab names such a controller as actuated. *Edit* on it says that it cannot be edited yet: the
fixed-time dialog would show a plan that does not run.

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
| ACT28 | Switch to fixed-time and back; *Edit* in the Signal controllers tab (ctest `demand-panel`) | The controller is equal to the first; the fixed-time dialog keeps the unused timing and does not open on an actuated controller |
| ACT29 | Fill a Node whose cut would pass or move a detector; reapply over one on a generated Connector (`junctionfill`, `junctioneditor`) | Refused with `JUNCTION_EDITED`; a zone ahead of an in-leg's cut is no obstacle |
