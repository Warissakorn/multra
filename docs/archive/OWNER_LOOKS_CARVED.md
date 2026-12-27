# Owner looks carved out of the sitting

> **Moved 2026-12-27 (D884).** The open looks are in
> [OWNER_SITTING_WINDOWS](../plans/OWNER_SITTING_WINDOWS.md#older-looks), the one list; this is the text they came from.

Owner looks unanswered for more than 14 days, carved out of [OWNER_SITTING](../plans/OWNER_SITTING.md) under the
2026-10-09 review's R4 (b): D201 (2026-10-16) and [D602](../decisions/RECORD-D600-D799.md#d602) (2026-11-20). They stay
open and close nothing; [ROADMAP](../ROADMAP.md) points here from M1, M3.2 and M14. Full steps are in the
sheets' history (`git log -p` on OWNER_SITTING.md and OWNER_SITTING_WINDOWS.md). When the owner answers one,
record the words and date here, then move the result to its ROADMAP/PROGRESS line.

## M1.29 — Owner looks carved out of the sitting (D201)

**Open, owner.** Carved 2026-10-16 from [OWNER_SITTING](../plans/OWNER_SITTING.md) under R4 (b), each
unanswered for more than 14 days; the full steps are in that sheet's history (`git log -p` on it).
(1) D83/D84 controls and gestures: chevrons, one Thai/English baseline, 24 px fields, plain left
click never authors, and is Ctrl+right too slow for heavy route/counter work? (2) PRs #73–#75
interaction cleanup on curved and overlapping roads. (3) M1.19/M1.20 Connectors: none deleted by a
Link drag unexpectedly, half a lane width as the "off the Link" distance, lanes meeting middle on
middle. **Gate:** the owner's yes on each, at 100/150/200 % on Windows. Merged code is not a passed look.

## M1.30 — Owner looks carved out of the sitting (D602)

**Open, owner.** Carved 2026-11-20 from [OWNER_SITTING_WINDOWS](../plans/OWNER_SITTING_WINDOWS.md) under R4 (b),
each unanswered for more than 14 days; the full steps are in that sheet's history (`git log -p` on it,
before D602). (1) C8/C9 zones, OD table and parking lot (D161/D162). (2) C10/C11 Behaviour Lab and its
review fixes (D165–D174). (3) C13 vehicle library and colours at high DPI (D333/D334). (4) E2 canvas grid
at 125 %; E6 Ctrl+A wireframe (D100). (5) E9 positioned routing (D119): is the one-timestep recognition
boundary acceptable for a study? (6) E10 wheel and hover in panels (D151). (7) E11 OSM background on a
packaged build (D150). (8) E16 grouped Objects navigation (D194); E17 Properties presentation (D195),
with its two open findings; E19 canvas HUD (D197); E20 run casings and signal shapes (D199); E21 lane
markings at overview zoom (D200); E23 tool pointers (D306). (9) F1 volume from turning counts (D142);
F3 behaviour library (D128). (10) G2 network PNG (D367). (11) H2 AI control on Windows (D344–D350).
**Gate:** the owner's yes on each, at 100/150/200 % on Windows. Merged code is not a passed look.

## M3.2.10 — Owner looks carved out of the sitting (D201)

**Open, owner.** Carved 2026-10-16 from [OWNER_SITTING](../plans/OWNER_SITTING.md) under R4 (b), each
unanswered for more than 14 days. (1) D90 cooperative braking on the M2.6 East approach: do
lane-2/3 left-turners slip into lane 1 with the vehicle behind slowing, not stopping dead? (2) D93
downstream decision on the four-leg West pocket: changes toward the turn with no LANE_UNSERVED (CLI
on Windows 118 : 41 : 0)? (3) D86/D72 conflict areas follow a dragged Link and go, with Yield and
line, when it is dragged clear; Ctrl+Z restores them. (4) D80 four-point mouths at 45–179°, 1–3
lanes, kerb/median lanes added or dropped; fixed lane-index pairing holds. **Gate:** the owner's yes
on each. M3.2 closed without it (D625).

## M3.2.13 — Owner looks carved out of the sitting (D602)

**Open, owner.** Carved 2026-11-20 from OWNER_SITTING_WINDOWS under R4 (b) (full steps: `git log -p`
on it, before D602). (1) C3 rear-axle turning, phases 1–3, and the D102 lane-change display. (2) D3
edited Connector lane centres (D114): do vehicles, heads, waiting bars and coverage follow? (3) D4
overlap display (D115/D117/D118) on oblique, mid-Link and curved mouths. (4) Added 2026-11-23 by D625: M3.2.4e
merge admission over the mouth ([MERGE_MOUTH](../reference/MERGE_MOUTH.md), MM1–MM7) and M3.2.12 derived stop
lines with the Stop line tool ([STOP_LINES](../reference/STOP_LINES.md), SL1–SL8) on Windows, never given a verdict of
their own. **Gate:** the owner's yes on each. M3.2 closed without it (D625).
---

## M14

**Owner looks carved out (D602, 2026-11-20, R4 (b)).** E24 Street segments workflow (D385), E25 posted
speed (D390), E26 J3b Fill defaults, E27 J4 template signals, E28 J5/J6 transitions and overlap preview,
E29 J6 surfaces, E30 J4T protected T and polygon fitting, E31 J7 Node analysis: each at 100/150/200 %
on Windows, Thai and English; full steps in `git log -p` on OWNER_SITTING_WINDOWS before D602. They
stay open and close nothing; the junction slices' approvals stand.
