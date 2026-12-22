# Detectors and actuated signal control (M4.1, D853)

Written 2026-12-22. Until M4.1 every Signal Controller is fixed-time (M2.7b, D48): one cycle, and green at
fixed seconds of it. An actuated controller ends or extends a green from the vehicles on its detectors, and
skips a phase nobody waits for.

This contract covers **one ring**: one phase at a time. Slice A1, the engine, is implemented (§8). It has no
editor and no file format yet, so no project can use it. Rule 4 applies: the rules follow published
definitions, and no result of them is validated.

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
| A2 | The authored objects: detectors on Links and Connectors, actuated timing on a Signal Controller, schema step, commands (delete, split, reverse, lane edits), compile, CLI run | Waits on §9 |
| A3 | The editor: a Detector tool and tab, the controller dialog, canvas marks, run view | After A2 |
| A4 | Outputs: green lengths, gap-outs, max-outs and skips per phase, by seed | After A2 |
| B1 | Two rings with a barrier, NEMA numbering as [JUNCTION_SIGNALS](JUNCTION_SIGNALS.md); the M4 gate's eight-phase plan | Its own contract |

A2 must also settle every reader of `signalPrograms`: Macro and Meso green shares, the HCM Node analysis and UTDF
export each need a fixed green. Until the HCM's actuated phase duration (Ch. 31 §2) is implemented, they refuse an
actuated controller rather than guess one.

## 9. Owner choices before A2

1. **Where a detector lies.** (a) One lane, as a signal head does; a tool click can place one on every lane of the
   approach (recommended: the engine and lane-by-lane timing sheets both need the lane). (b) Across a whole Link.
2. **How a controller becomes actuated.** (a) A choice on the existing Signal Controller, whose signal groups are
   the phases, so heads keep their assignment (recommended). (b) A separate object.
3. **`lockCalls` on a new phase.** (a) On (recommended: no vehicle is left without a call). (b) Off.
