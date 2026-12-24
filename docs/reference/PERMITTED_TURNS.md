# Turns that also wait for a gap: protected-permitted control (D869)

Written 2026-12-24. **Implemented: engine, project file (schema 94) and editor.** It extends
[SIGNAL_ACTUATION](SIGNAL_ACTUATION.md) and [SIGNAL_RINGS](SIGNAL_RINGS.md): until D869 a signal head showed one phase, so a
turn ran in its own phase only. It holds for fixed-time controllers too. Rule 4 applies: no result is validated.

## 1. Sources

| Rule used here | Source |
|---|---|
| **Protected-permitted:** the turn has the right of way during its own phase, and may also be completed "permissively" while the adjacent through movement has its circular green | *HCM 7*, Ch. 19, "Operational Modes" ([BOOKS](BOOKS.md) §2) |
| **Permitted:** the turning driver yields to the conflicting streams first | The same place |
| The right of way holds only while the arrow is green | Maryland State Highway Administration, *Traffic Signal Timing Guidelines and Training Manual*, interim edition, p. 4-5 ([PDF](https://transops.s3.amazonaws.com/uploaded_files/MDSHA%20Signal%20Timing%20Manual.pdf)) |
| **One head, two signal groups:** green when at least one is green; when the first shows red, the head shows the second | PTV Vissim 2024 help, [Attributes of signal heads](https://cgi.ptvgroup.com/vision-help/VISSIM_2024_ENG/Content/5_Netzbearbeiten/Signalgeber_Attr.htm), "Or signal group" |

## 2. The head

A signal head of a controller may have a **second phase** of the same controller, `permittedGroup`. For a turn it is the phase
of the through movement beside it. Not set, the default, is the behaviour before.
- The head is **green** when either phase is, else **amber** when either is, else red. So nothing shows between the two when
  one starts before the other's green or amber has ended.
- Red running and amber rules read the head's colour; its red counts from the later of the two.
- The second phase only shows. The turn's detectors call its own phase, and a [detector delay](SIGNAL_ACTUATION.md) keeps a
  turn that leaves in time from calling it. The second phase is not called or extended by the turn.
- A second phase of another controller, equal to the first, or beside a legacy program is refused
  (`INVALID_PERMITTED_GROUP`); one the controller does not have is `UNKNOWN_SIGNAL_GROUP`.

## 3. Giving way

The signal does not make the turn yield: **the conflict area does**, in every phase, as [M3_CONTRACT](M3_CONTRACT.md) §5 has
it (a green only takes away its own hold). The gap time and headway are the area's.
- **In its own phase the turn has the right of way**, and the road it crosses is at red. Yet a queue standing at that red
  counts when its stop line is within the area's headway, and would shut the turn's phase altogether; a vehicle still driving up
  to it counts as a gap too short. So at an area where a turn past a two-phase head gives way, a vehicle
  is **not anticipated when a red head will stop it before the area**.
- It still counts when it is past the head, when its head is green or amber, and when it cannot stop at the red (the test the
  head itself uses). Occupying the area always blocks. MULTRA's own: a body overlapping from the next lane (D202) still
  counts, and so does everything at areas without such a turn. Other projects therefore run as before.
- A vehicle past the stop line waits at the area's line inside the junction, and completes its turn when the opposing road
  gets its red. The other road's green waits for it only where an area is drawn between the two.

**The trap.** A permitted turn is dangerous beside an opposing lagging phase: its driver sees amber and expects the opposing
road to stop too (the Maryland manual, p. 4-14, "yellow trap"). MULTRA's drivers read the traffic, not that expectation: a run does
**not** show this danger, and nothing warns of it.

## 4. Told, and made

`unyieldedCrossings` lists every place where traffic past a two-phase head crosses traffic of another road past a head of the
same controller, both may be green together, and no area makes the turn yield. Green together: the same phase; two rings, one
side of the barrier; fixed time, greens that overlap in the plan. Of two permitted turns that cross, either may yield. Merges
are not listed: they have a priority without an area.
- `yieldPermittedTurn` makes the missing areas, the turn yielding, with the installed gap time and headway. It leaves an
  area that exists, whatever its priority.
- *Check runnability* tells what is left (`PERMITTED_TURN_CROSSES`), and does not stop a run.
- As in SIGNAL_RINGS §4.2 it looks at the head's lane or path and the Connectors that leave it, not at a lane beyond them.

**Readers of one green** (mesoscopic green shares, HCM Node analysis of a fixed plan, NEMA and UTDF export) find two phases for the turn and
say they cannot read it. None guesses. Under an actuated controller the Node analysis reads it ([NODE_ANALYSIS_A8 §5.1](NODE_ANALYSIS_A8.md)).

## 5. In a file

Optional whole number `permittedGroup` on a signal head, written only when set; such a file is schema 94, every other keeps its
version and bytes. An older file with the key is refused at its path, even null. Renumbering a controller's phases moves it
like `groupNumber`, and a number taken by another phase is refused (D864).

## 6. The editor

The signal head dialog has *Also goes in*: the other phases of the controller. With one chosen, *Give way where its traffic
meets that phase's traffic* is offered, ticked: confirming makes the areas of §4 in the same Undo step. Taking the second
phase off leaves the areas. The tables and Properties say "…, also phase 6".

## 7. Acceptance rows

PMT1–PMT9 are in `permittedturns`, PMT10 in ctest `ring-ui`.

| Row | Case | Asserts |
|---|---|---|
| PMT1 | Two fixed plans; the second green starts after the first's red, inside its amber, inside its green | Every colour change by hand; no amber between the two in the last |
| PMT2 | Red counted | From the later of the two |
| PMT3 | An opposing vehicle 5.8 s away before a red, amber or green; one that cannot stop; one past its head, driving or standing; no second phase | Only the first does not hold the turn |
| PMT4 | A turn in its own phase while a vehicle stands at its red, within the headway | Enters at once; never without the rule |
| PMT5 | The eight-phase example's West right turn | Two crossings found, made once, told when the priority is turned, refused inputs |
| PMT6 | One ring; both roads in one phase; fixed time | Only phases green together count |
| PMT7 | The example, all four right turns also in their through phase, 900 s and seeds 42–44 | Two bodies never in one area; turns served in the through phase; no safety clamp; less delay than protected only |
| PMT8 | Save, reopen, a schema-93 file with the key, faults | §2 and §5 |
| PMT9 | Renumbering; readers | Follows, or refused; two phases found for the four turns |
| PMT10 | The dialog, one Undo, Problems | §6 |

## 8. Not in this slice

Flashing yellow arrow, a turn that calls the through phase, re-service, a warning of the trap, pedestrians, and the HCM's
capacity of a protected-permitted turn with actuated control (Ch. 31).
