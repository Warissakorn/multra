# Turn on red for the kerb-side turn (D905)

Written 2027-01-02. **Implemented: engine, project file (schema 97) and editor.** The turn is the right turn in right-hand traffic and the
left turn in left-hand traffic. It was item M3.9 of the [ROADMAP](../ROADMAP.md), asked for by the
[Spring Hill rehearsal](../../studies/spring-hill-kedron/README.md) (D904), and started on the owner's word ("ทำต่อเลย", 2027-01-02).

## 1. Sources

| Rule used here | Source |
|---|---|
| A stop sign active **only while the signal group is red**; on a shared lane it stands on the turn's connector, so it holds turning vehicles only | PTV Vissim 2024 help, [Using stop signs for right turning vehicles even if red](https://cgi.ptvgroup.com/vision-help/VISSIM_2024_ENG/Content/5_Netzbearbeiten/StoppschilderundAbf_Rechtsabbiegen.htm) |
| The gap: HCM 2000 gives **6.9 s** as the critical headway of a minor right turn onto a four-lane road | Chu et al., *Enhancements to PASSER V*, FHWA/TX-08/0-5424-1, Table 5 ([PDF](https://rosap.ntl.bts.gov/view/dot/37845/dot_37845_DS1.pdf)) |
| **6.2 s** onto a two-lane road | The same HCM table, seen here only through secondary sources: check it against the HCM before citing it |
| Drivers turning on red accept **shorter** gaps than that | [TRID 1287193](https://trid.trb.org/View/1287193), abstract only: video of five approaches in the United States |

So the shipped gap is on the long side, and the simulated delay of the turn with it. No value is fitted to MULTRA or to Thailand (rule 4).

## 2. The head

A signal head may carry `turnOnRed`: the gap in seconds its kerb-side turn needs to go on red. 0, the default, is the behaviour before.
- **The turn is found, not listed:** every Connector path that leaves the head's lane past the head, or the head's own path, and turns
  45 to 135 degrees towards the kerb side. A redrawn Connector needs no new marking.
- Any other vehicle past that head waits for green as before. On a shared lane, one that goes straight on holds the turns behind it.
- It works for programs, fixed-time and actuated controllers, and beside `permittedGroup`. Amber is unchanged.
- No such turn: *Check runnability* says so (`TURN_ON_RED_NO_TURN`), and the run goes on. A gap outside 0 to 60 s is refused (`INVALID_TURN_ON_RED`).

## 3. The rule

While the head is red, a vehicle that will take the turn:
1. **Stops fully at the line**, by the engine's own Stop service ([STOP_DWELL](STOP_DWELL.md)): each vehicle of a queue makes its own stop.
2. **Goes when its way is clear**: at every place where the turn crosses another road's path, or joins a lane, no body stands, and no
   vehicle could be there within the gap time. Until it has left the line this is asked again every tick.

*Could be there* counts the vehicle's speed and its type's full acceleration, so a queue that has just been given green is already coming.
This is MULTRA's own, and stricter than the priority rules' constant speed. A vehicle that a red head will stop first is not coming; one
that cannot stop at it is, and so is every vehicle at amber or past its head.

This test stands in front of the junction's priorities and does not read them: the turn gives way whatever was drawn first.
Once past the line, the turn is ordinary traffic again, under the priority rules and conflict areas of its path.

## 4. What it does not do

- **Pedestrians:** MULTRA has none, and real turns on red also wait for them.
- **Passing without a stop** ("เลี้ยวซ้ายผ่านตลอด"): keep the head off the turn instead, by placing the heads on the Connectors that wait.
- **The far-side turn** from one one-way road to another.
- **The HCM Node analysis, the mesoscopic and macroscopic models and the UTDF export do not read it:** they count the turn as waiting for green.
- Vehicles that turned on red are not counted in any result table.

## 5. In a file

Optional number `turnOnRed` on a signal head, written only when it is not 0; such a file is schema 97, every other keeps its version and
bytes. An older file with the key is refused at its path, even null.

## 6. The editor

The signal head dialog has *Right (or Left) turn may go on red after stopping*, and with it *Gap needed*, which starts at the 6.2 s of
[`data/turn-on-red/default.json`](../../data/turn-on-red/default.json). The tables and Properties say "…, turn on red".

## 7. Acceptance rows

TOR1–TOR9 are in `turnonred`, TOR10 in ctest `ring-ui`.

| Row | Case | Asserts |
|---|---|---|
| TOR1 | One vehicle at a constant red; without the permission; straight on; at green | Stops, then goes; never; never; no stop |
| TOR2 | A queue of two turns, one straight on, one turn | Two stops and two starts; the last waits behind the third |
| TOR3 | Another vehicle near or far, standing past a green, held by a red, unable to stop at it, over the place | Only the far, the held and the gone one leave the way clear |
| TOR4 | Six vehicles in a row | Goes after them |
| TOR5 | The Spring Hill drawing, and the same read as left-hand traffic | Its four right turns; its four left turns |
| TOR6 | The compiled turns | Each has the places it meets; none without the permission |
| TOR7 | Spring Hill, seeds 42–43, with and without | Everyone finishes; at least two right turns gain over 3 s; whoever passes a red had stopped |
| TOR8 | Save, reopen, a schema-96 file with the key, faults, the data value | §2, §5 |
| TOR9 | Broken compiled turns | Refused, each at its path |
| TOR10 | The dialog and Undo | §6 |
