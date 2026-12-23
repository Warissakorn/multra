# Two rings with a barrier (M4.1 slice B1, D857–D861)

Written 2026-12-23. **The engine (B1.1, D858), the project file (B1.2, D859) the editor (B1.3, D860) and an example
project (B1.4, D861) are implemented; the M4 gate waits for the owner's exercise (§8).** It extends
[SIGNAL_ACTUATION](SIGNAL_ACTUATION.md) from one phase at a time to two rings timing side by side, for the M4 gate's
eight-phase, two-ring, two-barrier plan. Everything there holds unless §3 changes it. Rule 4 applies: no result is
validated.

## 1. Sources and terms

*Highway Capacity Manual, 7th ed.* (2022), PDF pages of the copy ([BOOKS](BOOKS.md) §2). NTCIP 1202, to which the HCM
leaves the controller functions, was **not read**.

| Term | Rule used here | Source |
|---|---|---|
| Ring | Conflicting phases timed one after the other: ring 1 is phases 1–4, ring 2 is 5–8 | Ch. 19, PDF p. 1408, Exhibit 19-2 |
| Barrier | After 2 and 6, and after 4 and 8: a point both rings end a phase at together | Ch. 19, PDF p. 1408 |
| Concurrency group | 1 or 2 may time with 5 or 6; 3 or 4 with 7 or 8 | Ch. 19, PDF p. 1408 |
| Order in a pair | 1–2 may run as 2–1 (a lagging turn), and so for each pair | Ch. 19, PDF p. 1408 |
| Dual entry | At a barrier, a ring without a call shows its first phase marked dual entry | Ch. 19, PDF pp. 1452–1453 |
| Simultaneous gap-out | Both rings must be ready to end at the same time. When it is off, the first to be ready stays ready and waits in green | Ch. 19, PDF p. 1453 |

**One HCM sentence is not followed literally.** It says a phase that has gapped out while the other has not "will reset
its extension timer and restart". Read as a clock restarted at each expiry, two empty phases with different clocks may
never be ready in the same tick, and would then end only at their maximum. Here a phase is ready **for as long as**
`passage` has gone by since its last presence, and a new vehicle makes it not ready.

## 2. The objects

- An actuated controller has **one ring**, as today, or **two rings**. With two, a phase's number (1–8, each at most
  once) gives its ring and its side of the barrier. Phases may be missing: 2, 4, 6 and 8 alone are a plan.
- The order of two phases of one pair in the list is the order they are served, so *2 before 1* is a lagging turn.
- Each phase gains `dualEntry` and `simultaneousGapOut`. One ring has no barrier and ignores both.
- Numbering against the approaches is [JUNCTION_SIGNALS](JUNCTION_SIGNALS.md)'s. In left-hand traffic the turn across
  opposing traffic (1, 3, 5, 7) is the **right** turn.

## 3. The rules

Calls, presence, minimum, passage, recall, locking and clearance are SIGNAL_ACTUATION §3–§4, per ring.

**Conflicting call.** For a green phase: a call on another phase of its own ring, or on any phase across the barrier.
A call on the other ring's phases of the same side is not one. The maximum runs from the first conflicting call.

**Inside a side.** A ring whose green is done (its minimum, then gap-out or max-out) goes on to its next called phase of
that side by itself; the other ring is not asked.

**Crossing.** When a phase across the barrier has a call and a ring has no called phase left on this side, that ring
stays in green until every ring is *ready*. A ring is ready when its green is done, or when it shows nothing. With
simultaneous gap-out the test is made afresh each tick; without it, once ready is ready. A max-out stays. All rings
then start amber in the same tick.
- So a green may outlast its maximum while the other ring finishes.
- Each ring has its own amber and all-red. The other side opens when **both** are over; the shorter waits in red.

**Entry.** The phase of each ring is chosen in the tick the greens end: its first called phase on the new side, else its
first with dual entry, else none, and the ring stays red.

**Rules that are MULTRA's own**, where the HCM is silent:
- a ring standing red starts a phase of the open side as soon as that phase has a call, unless a crossing has begun;
- with no call across the barrier, a ring may go **back** to an earlier phase of its pair (2 to 1) while the other
  ring stays green. With one, the barrier comes first;
- a green that was committed (ready, without simultaneous gap-out) and ends with a vehicle inside its passage time keeps
  its call, as a max-out does. Its end is counted by how it was committed;
- a run starts with the first phase of each ring on the side of 1, 2, 5 and 6 (or on the other side when it has none);
- entry is chosen at the end of green, not of the clearance. A prototype that chose later hung when an unlocked call
  went away during the amber.

One ring is the same rules with one side: today's results must come out byte-identical.

## 4. What reads it

| Reader | With two rings |
|---|---|
| Heads, amber, red running, conflict areas | Unchanged: they read a head's colour |
| Checkpoint | `side`, `crossing` and one state a ring in `rings`. One-ring checkpoints keep their bytes |
| Outputs (SIGNAL_ACTUATION §12) | The same figures; two phases can be green at once, so shares add up to more than 100 %. A phase counts as skipped each time its ring passes it: listed between two it serves on a side, left over on a side at the barrier, or listed before the one entered on the other side (all of them when none is) |
| Run status in the editor | §4.2 |
| Meso, Node analysis, NEMA, UTDF | Refuse, as for one ring (§10.5 there) |

### 4.1 In the project file (B1.2, schema 92)

- **`rings`** on a Signal Controller: 1 or 2; absent is one. **`dualEntry`** and **`simultaneousGapOut`** in a group's
  `actuation`: booleans; absent is off and on, the HCM's defaults (Exhibit 19-12). §8's choice 2 is what the editor
  proposes for a new plan (B1.3), not what a file without the key means.
- Each is written only when it is not that default. Such a file is written at 92; every other file keeps its version and
  bytes. An older file with one is refused at its path, even null (`EDIT_UNSUPPORTED_FIELD`).
- One ring, or fixed time, keeps the settings it does not use, so changing over and back loses nothing.
- An actuated controller of two rings refuses a number above 8 (`INVALID_SIGNAL_RING` at the group's `number`); any
  controller refuses a count other than 1 or 2 (at `rings`). A number used twice is `DUPLICATE_SIGNAL_GROUP`, as before.
- Two heads whose movements cross, on phases that may run together, are **not refused**: the editor names them (§4.2).

### 4.2 The editor (B1.3)

The owner accepted the mockup and its two recommendations ("ตามแนะนำ เขียน B1.3"): numbers are edited in the table, a
number in use swaps, and crossing traffic is told, not refused.

**The controller dialog** offers *Rings* when the controller is actuated. With two:
- rows stand in number order, so *Move up* and *Move down* are gone. A file that lists a ring the other way (2 before 1, a
  lagging turn) keeps its order. To serve a turn last otherwise, give it the higher number of its pair;
- changing a number to one in use swaps the two phases. **Signal heads and detectors follow their phase**, in the same
  Undo step. This holds for one ring too, where a changed number was refused before if a head showed it,
  and when the dialog is confirmed on fixed time. A number whose own phase was removed is refused for another phase while
  heads still show it (`EDIT_SIGNAL_GROUP_TAKEN`, D864);
- *Add phase* gives the first free number. Rows that a paste adds are put in number order after it. Going from one ring to two proposes dual entry on 2, 4, 6 and 8 (§8, choice 2),
  unless the plan already has it on some phase. A changed number brings its own proposal, unless the tick was changed by
  hand (D861);
- the plan is drawn as two rings with every phase at its maximum green. The ring that would end first waits in green, as §3
  has it. Under it: which phases the chosen one may be green with.

**Told, and allowed:** a ring without a phase; and each pair of phases that may be green together though traffic behind
their heads crosses or merges into one lane (`crossingPhases`). A turn that waits for a gap is a wanted one, so it cannot be
an error. The check looks at the head's lane and the Connectors that leave it, **not at a lane beyond them**, and
not at whether a priority is set. *Check runnability* lists the same pairs (`SIGNAL_PHASES_CROSS`).

**During a run** each ring has its phase, timers and reason; a line says what both enter across the barrier, and which
phase enters by dual entry alone. The phases are two rows of cells with the barrier between. On the canvas, phases that
share a stop line stand in a stack beside it.

## 5. Acceptance rows

Hand-worked from §3 with minimum 5 s, passage 2 s, maximum 20 s, amber 3 s, all-red 1 s, dual entry on 2, 4, 6, 8. RNG1–RNG11
are in the core, the rest with their slice.

| Row | Case | Asserts |
|---|---|---|
| RNG1 | Every ACT1–ACT15 case; an actuated project of today | Byte-identical, checkpoint included |
| RNG2 | 1 and 5 green, calls on 2 and 6; presence on 1 until 7.3 s, none on 5 | 5 ends at 5.0 s and 6 is green at 9.0 s; 1 ends at 9.3 s and 2 is green at 13.3 s |
| RNG3 | 2 and 6 green, call on 4; presence on 6 until 12.0 s and on 2 from 13.0 to 13.5 s | Simultaneous: both amber at 15.5 s. Off: at 14.0 s |
| RNG4 | Presence throughout on both; maximum 10 s on 2 and 20 s on 6 | Both amber 20 s after the call |
| RNG5 | Amber and all-red 3 + 1 s on 2, 4 + 2 s on 6; both end at 14.0 s | 4 and 8 green at 20.0 s together |
| RNG6 | Call on 4 only; 8 with and without dual entry; then a call on 8 | 8 green with 4; red, then green on the tick after its call |
| RNG7 | Listed 2 before 1; both phases of a pair marked dual entry | Served in the listed order; the first is entered |
| RNG8 | 2 and 6 resting, call on 1; the same with a call on 4 | 6 stays green and 1 follows 2; or the barrier first |
| RNG9 | An unlocked call that leaves during the amber | The chosen side is entered; no hang |
| RNG10 | Maximum recall on all eight phases | Equal at every tick to the fixed eight-phase program |
| RNG11 | Random plans and presences, fixed seeds | Never two phases lit that one ring or the barrier keeps apart; no call waits longer than twice the sum of every phase's maximum and clearance |
| RNG12 | Save, reopen, a schema 91 file with each key, each fault, compile and run | Equal document at schema 92; refused at its path; ring and side from the number; two phases lit at once |
| RNG13 | The controller dialog, the drawn plan, the run status and Problems, on the four-leg example with eight phases; crossing and merging pairs | §4.2: seeds, swap, heads follow, one Undo step; cells equal the run's colours at every tick; a held green names what it waits for; a sound plan has no crossing |
| RNG14 | Outputs of two rings: RNG8's second case, with and without clearance; a ring that enters nothing | Greens, shares and skips worked by hand (in with B1.2) |
| RNG15 | `four-leg-eight-phase`, the four-leg example with eight phases; the same plan made in the dialog from the fixed one | The file is its builder's; seeds 42–44 serve each phase with no safety clamp; no refusal or advisory the fixed project lacks, no crossing pair; from the fixed plan, four signal heads are left to change |

A throwaway prototype of §3 gave RNG2, RNG3, RNG5, RNG6 and RNG8 their times, and over 80 random plans of 400 s no conflict
and no call left waiting for good. It checks the rules, not the engine; it is not in the repository.

## 6. Out of this slice

Protected-permitted turns: a head shows one phase, so a turn runs in its own phase only. Overlaps, pedestrian calls,
detector delay, a second maximum, coordination and force-off, volume-density, conditional reservice, more than two rings.

## 7. Slices

| Slice | Content | State |
|---|---|---|
| B1.1 | The engine: §3, RNG1–RNG11 | **Implemented** (D858, [evidence](../evidence/signal-actuation.md)) |
| B1.2 | The project: schema 92, compile, checks, RNG12: §4.1 | **Implemented** (D859, [evidence](../evidence/signal-actuation.md)) |
| B1.3 | The editor, mockup first: §4.2, RNG13 | **Implemented** (D860, [evidence](../evidence/signal-actuation.md)) |
| B1.4 | The eight-phase example, RNG15 | **Implemented** (D861, [evidence](../evidence/signal-actuation.md)) |
| Gate | M4: the owner builds a plan from a real timing sheet in under 8 minutes ([L2](../plans/OWNER_SITTING_WINDOWS.md#l--detectors-and-actuated-signals-m41-d853d861)) | Waits for the owner (sheet: D867) |

## 8. Owner choices

Answered 2026-12-23: "ตามแนะนำ เริ่ม B1.1" takes the recommendation on 1 and 2. **3 is answered by D867.**

1. **How two rings are entered.** (a) By phase number: 1–8 fix the ring and the barrier, as a timing sheet lists them
   and as the NEMA check already reads them. (b) Free *ring* and *side* columns for any numbering. Recommended: **a**.
2. **Dual entry of a new two-ring plan.** (a) On for 2, 4, 6 and 8, off for 1, 3, 5 and 7, as in HCM Exhibit 30-28 (PDF
   p. 2842). (b) Off for all, the HCM's default (Exhibit 19-12, PDF p. 1432): a through with no vehicle stays red while the
   opposing one is green. Recommended: **a**. Either way each phase can be changed, and the sheet's value wins.
   Simultaneous gap-out starts on, the HCM's default and its example alike.
3. **The timing sheet of the M4 gate.** The gate asks for a real one. A published one is used:
   [l2-timing-sheet](../evidence/l2-timing-sheet.md) (D867).
