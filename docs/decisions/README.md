# Decision index

Navigation only: the decisions and their reasoning are in the records. **Read one row, by its id:**

```bash
grep -hn 'id="d812"' docs/decisions/RECORD*.md
```

To find a decision on a subject, search the titles, one line each: D800 onward [below](#d800-onward), and at the top of each frozen
file ([D600–D799](RECORD-D600-D799.md#index), [D400–D599](RECORD-D400-D599.md#index), [D200–D399](RECORD-D200-D399.md#index),
[D1–D199](RECORD-D001-D199.md#index)). M14's are also in [M14](M14.md).

A row is history: check its date and what would make it wrong, then look for a later row that supersedes it. The current rule is
in the [reference docs](../reference/README.md). Example: D107 replaced D106's runtime path, and D114 replaced D107.

## By topic

| Topic, D600 onward | Decisions |
|---|---|
| Actuated signals, rings, permitted turns, Node analysis A8 | D853–D861, D864, D866–D875 |
| Amber, stopping at lines and behind vehicles, clamps | D649–D677, D721–D737 |
| Car-following models (W99), driver values | D637–D650, D608, D609 |
| Right-of-way: priority rules, visibility, diverges, impatience | D603, D604, D606, D607, D610–D620, D622–D624, D674, D675, D730–D732, D791 |
| Lane-change distance, overtaking by choice, how a change is drawn | D805–D807, D815–D820, D833–D842, D889 |
| Routes and the route band | D788, D792–D804, D808–D814 |
| Vehicles without a route, laps | D684, D796, D821–D832, D846, D847 |
| Motorcycles | D745–D763 |
| M6 runs and their sources | D720, D739–D744 |
| Levels (M9–M12) closing, Macro looks | D719, D784–D787 |
| Editor: panels and docks out of the window | D685–D718, D764, D766, D862, D863, D865 |
| Tables, cell editing, dialogs, geometry checks | D676, D680–D683, D702–D708, D765–D783, D848–D852 |
| Engine speed; large networks | D626, D627, D635, D738, D750, D753, D881, D882 |
| The urban corridor example, junction corners, platforms | D876–D881 |
| Process, owner sheets, checks | D601, D602, D612, D621, D625, D678, D679, D682, D781, D782, D883 |

| Topic, D1–D599 | Decisions |
|---|---|
| Desktop automation and AI control | D335, D336, D344–D350 |
| Product scope, stack, naming and owner gates; M6 and M9 runs | D1–D17, D34, D38, D49, D51–D53, D145, D175, D177, D178, D201, D259–D270, D278, D284–D290, D378, D505, D516, D527–D557 |
| Macro assignment (S2, M10.1) and four-step (M10.2) | D271–D277, D468–D485 |
| Meso engine (M11) | D158, D291–D293 |
| Formats, validation and diagnostics | D18a–D18d, D19a–D19d, D21, D54–D56, D355–D368, D558–D574 (the composed project schema) |
| Link/Connector geometry and lifecycle | D20–D23, D26, D55, D72–D80, D86, D106–D110, D114–D118 |
| Demand and routing | D25, D32, D33, D37, D42–D46, D71, D93, D94, D111–D113, D142, D153–D158, D160–D162, D228, D229, D233, D234, D501 |
| Signals, conflicts, Stop/Yield and queues | D35, D36, D40, D47, D48, D50, D57–D69, D147 (supersedes D36 for projects), D227, D230–D232, D237–D241, D246–D251, D253–D258, D436–D443 |
| Following, commitment and lane changes | D69, D71, D87–D95, D98, D101, D102, D105, D108, D120–D127, D129, D135–D138, D165, D166, D176–D189, D202–D204, D206–D241, D246–D258, D444–D459 |
| UI, gestures, display and results | D24, D30, D39, D40, D60–D65, D81, D83, D84, D96, D97, D100, D102–D104, D116, D128, D130–D134, D139, D141, D144, D146, D148–D151, D190, D192–D200, D205, D242–D245, D259–D265, D268, D270, D432–D435, D460–D467, D497–D500, D503, D504, D507–D509, D509a, D509b, D509c, D509d, D513 |
| Performance, checks and documentation | D27–D29, D31, D70, D82, D85, D91, D99, D140, D143, D152, D159, D163, D164, D279–D283, D486–D489, D493–D496, D502, D506, D510–D512, D514, D515, D517–D526 |

## D800 onward

Newest first; add a line at the top with each row.

- [D905](RECORD.md#d905) — Turn on red: a head lets its kerb-side turn go after a stop, into a gap; schema 97
- [D904](RECORD.md#d904) — The Spring Hill junction drawn by a program: what M5.7 then shows, and does not
- [D903](RECORD.md#d903) — Public data for the M5.7 rehearsal: US 31 × Kedron, Spring Hill
- [D902](RECORD.md#d902) — M2.6 ships with its Node, warm-up and cool-down
- [D901](RECORD.md#d901) — The report table: `--report` and *Copy report table*, one function, a batch only
- [D900](RECORD.md#d900) — A Node turn is timed from the approach's start, a leg's queue counted at its stop lines
- [D899](RECORD.md#d899) — M5 is next; the junction-table contract: a Node's letter depends on its polygon, options measured
- [D898](RECORD.md#d898) — a check of package #210: D896 holds; the class stays in view beside its override, a dialog that widened
- [D897](RECORD.md#d897) — the owner passes the timing-sheet gate: M4 closed, M4.3 carved out
- [D896](RECORD.md#d896) — the L2 entry on package #209: Esc on a changed controller asks, lists in cells, groups chosen from the View menu
- [D895](RECORD.md#d895) — a check of package #208: tooltip width, the row chosen after Undo, keys after a toolbar click, narrowed dialogs
- [D894](RECORD.md#d894) — Edit on an automatic conflict area opens its dialog instead of authoring it; a check of package #207
- [D893](RECORD.md#d893) — an edit dialog confirmed as it opened changes nothing; a check of package #206
- [D892](RECORD.md#d892) — a Connector leaving before its Link's end and the lane past the split hold each other; M2.6's left turns change
- [D891](RECORD.md#d891) — a check of package #205: Delete on several rows asks, paste onto an empty name, dialogs that keep what was typed
- [D890](RECORD.md#d890) — the object tables move to the metadata-driven one; Enter goes down a row; a Link drag keeps deleting a Connector off the road
- [D889](RECORD.md#d889) — a drawn lane change ends after 6.28 s also when the vehicle slows or stops
- [D888](RECORD.md#d888) — a second check of package #202: a deleted Connector is named, the Objects button, grey menu rows
- [D887](RECORD.md#d887) — what an agent's check of package #202 found on Windows: dialogs, panels and new detectors
- [D886](RECORD.md#d886) — wheel steps that arrive together are drawn once; a zoom step costs less
- [D885](RECORD.md#d885) — each contract is one set of current rules; its slices are merged and archived
- [D884](RECORD.md#d884) — rules dropped or eased: file size, D-numbers, PROGRESS, one owner list
- [D883](RECORD.md#d883) — the docs arranged for the session that reads them; NEXT's size is checked
- [D882](RECORD.md#d882) — a run and an edit in about half the time, the same results
- [D881](RECORD.md#d881) — a file made on another platform runs; opening, editing and drawing a large network cost less
- [D880](RECORD.md#d880) — a road cut at a bend leaves no sliver; the corridor's file is the same on every platform
- [D879](RECORD.md#d879) — a junction template's kerb corner radius, schema 96
- [D878](RECORD.md#d878) — the urban corridor example ships; a head on a second Connector lane counts in its Node
- [D877](RECORD.md#d877) — the urban corridor example: coordinated and actuated signals, origin-to-destination demand
- [D876](RECORD.md#d876) — the urban corridor example: design agreed, roads and eight junctions built
- [D875](RECORD.md#d875) — A8.4, average phases in the panel; the eight-phase example beside its run
- [D874](RECORD.md#d874) — A8.3, permitted and protected-permitted turns under an actuated controller
- [D873](RECORD.md#d873) — A8.2, the Node run on the average plan of an actuated controller
- [D872](RECORD.md#d872) — A8's choices; A8.1, average phase durations
- [D871](RECORD.md#d871) — proposed: HCM Node analysis of actuated control (M13 A8)
- [D870](RECORD.md#d870) — a second maximum green by time of day, schema 95
- [D869](RECORD.md#d869) — a turn may also go in its through phase, waiting for a gap, schema 94
- [D868](RECORD.md#d868) — a detector's delay, schema 93
- [D867](RECORD.md#d867) — the M4 gate uses a published timing sheet
- [D866](RECORD.md#d866) — heads follow their phase through both controller forms; the timing bars scroll
- [D865](RECORD.md#d865) — a run moves nothing, text in the middle of its box, lower rows
- [D864](RECORD.md#d864) — seven faults of M4.1's code, and a crash on removing a phase
- [D863](RECORD.md#d863) — Properties as folding headings for the selected object; the signal status its own panel; the UI review's eight findings
- [D862](RECORD.md#d862) — a run keeps the window's size; a bottom panel drags shorter too; UI review
- [D861](RECORD.md#d861) — M4.1 slice B1.4: an eight-phase example project
- [D860](RECORD.md#d860) — M4.1 slice B1.3: two rings in the editor
- [D859](RECORD.md#d859) — M4.1 slice B1.2: two rings in the project file, schema 92
- [D858](RECORD.md#d858) — M4.1 slice B1.1: two rings with a barrier in the engine
- [D857](RECORD.md#d857) — M4.1 slice B1: contract for two rings with a barrier
- [D856](RECORD.md#d856) — M4.1 slice A4: what each actuated phase did, by run and by seed
- [D855](RECORD.md#d855) — M4.1 slice A3: detectors and actuated controllers in the editor
- [D854](RECORD.md#d854) — M4.1 slice A2: authored detectors and actuated Signal Controllers, schema 91
- [D853](RECORD.md#d853) — M4.1 slice A1: detectors and single-ring actuated control in the engine
- [D852](RECORD.md#d852) — Ctrl+V from Excel into tables whose cells are edited, all or nothing
- [D851](RECORD.md#d851) — One question before a cascading delete; each demand tab deletes its own
- [D850](RECORD.md#d850) — One function shows every object table's rows
- [D849](RECORD.md#d849) — One set of rules for every table: select, open, delete, remove
- [D848](RECORD.md#d848) — README GIFs recorded again, larger and clearer
- [D847](RECORD.md#d847) — Five review findings on lap measurement fixed
- [D846](RECORD.md#d846) — Stop lines, sections, queues and discharge measure every lap
- [D845](RECORD.md#d845) — README driving-behaviour GIFs and the `view.zoom` automation command
- [D844](RECORD.md#d844) — Licences in every build and under Help → About MULTRA
- [D843](RECORD.md#d843) — The incentive conflict has a message in both locales
- [D842](RECORD.md#d842) — K item 11 on #190: passing with the shipped default matches #189
- [D841](RECORD.md#d841) — The shipped default behaviour carries LC2013's overtaking incentive
- [D840](RECORD.md#d840) — A change sees a car still on any Connector feeding its target lane; BA328 passes
- [D839](RECORD.md#d839) — A53's cap on roads with signal approaches is 5 % (owner); M2.6 clamps still fail BA328
- [D838](RECORD.md#d838) — Observed returns on signalised arterials: 1.02 % and 5.36 % (NGSIM)
- [D837](RECORD.md#d837) — D836's evidence corrected after review
- [D836](RECORD.md#d836) — No cited rule fixes BA328; the keys stay off
- [D835](RECORD.md#d835) — K item 11: the drawn lane change looks realistic (owner, #189)
- [D834](RECORD.md#d834) — A drawn lane change lasts 6.28 s (NHTSA); the 5 m/s floor stays
- [D833](RECORD.md#d833) — Sources for lane-change time and angle gathered; no value adopted
- [D832](RECORD.md#d832) — D796 closes on the owner's pass: routeless vehicles circle a loop
- [D831](RECORD.md#d831) — A conflict zone past a lap route's jump needs no room before the route's end
- [D830](RECORD.md#d830) — Routeless vehicles change lanes by choice inside a loop
- [D829](RECORD.md#d829) — The compile builds lap routes for routeless inputs that loop
- [D828](RECORD.md#d828) — Lap routes: lane changes between full routes on every lap
- [D827](RECORD.md#d827) — Lap routes: conflict zones met once per pass; the priority-line counter counts each lap
- [D826](RECORD.md#d826) — Lap routes: a priority rule's line met once per pass
- [D825](RECORD.md#d825) — Lap routes: signal heads and speed decisions met once per pass
- [D824](RECORD.md#d824) — D796 slice 3, core: lap routes and routing choices that land elsewhere
- [D823](RECORD.md#d823) — D796 slice 2: routeless vehicles change lanes by choice
- [D822](RECORD.md#d822) — D796 slice 1: a routeless vehicle takes the first Connector reached
- [D821](RECORD.md#d821) — D796 reading: Vissim takes the first Connector reached
- [D820](RECORD.md#d820) — A53's cap applies everywhere; route (i) implemented and off; D796 starts
- [D819](RECORD.md#d819) — BA328 diagnosed (kerb-keeping onto signal queues); two LC2013 mapping errors corrected (BA329–BA330)
- [D818](RECORD.md#d818) — LC2013 keys stay off in shipped data; BA328 diagnosis next
- [D817](RECORD.md#d817) — LC2013 incentive implemented; A53 passes on the lab, fails on four-leg and M2.6
- [D816](RECORD.md#d816) — the overtaking-incentive contract, schema 90, rows BA321–BA328
- [D815](RECORD.md#d815) — route (i) follows SUMO LC2013's speed-gain and keep-right rules (sources)
- [D814](RECORD.md#d814) — a routing decision may follow a route that passes one lane twice (BA320)
- [D813](RECORD.md#d813) — D812 verified: shipped projects identical against a separate build
- [D812](RECORD.md#d812) — a route may change lanes on a Link it passes twice (owner, #179)
- [D811](RECORD.md#d811) — D809–D810 verified: shipped projects identical against a separate build
- [D810](RECORD.md#d810) — A route may change lanes on several Links in a row
- [D809](RECORD.md#d809) — A routing decision follows a route whose lanes join part way along
- [D808](RECORD.md#d808) — Two route findings on #178 diagnosed: a decision dropped for want of a from-origin lane; two successive joined chains refused
- [D807](RECORD.md#d807) — A swap partner beside a car waiting at its dead end drives on (fixes the D806 line-stop-lab lock)
- [D806](RECORD.md#d806) — Mandatory lane changes open 200 m before a stub's dead end (lane-change distance, slice 1)
- [D805](RECORD.md#d805) — Overtaking on a long route measured; no lane-change distance (G6); Vissim, SUMO and Aimsun sources
- [D804](RECORD.md#d804) — Route band pieces name their object; the canvas drops a hidden level's pieces after outlining
- [D803](RECORD.md#d803) — The route band is the carriageway of each object the route travels, between where it enters and leaves it
- [D802](RECORD.md#d802) — On a route back onto a Link it passed, a lane both passes would use is drawn only where vehicles can use it
- [D801](RECORD.md#d801) — The route band has no seam between lanes, no spikes on curved Connectors, and is not turned inside out on a loop
- [D800](RECORD.md#d800) — No tint pokes out where a Connector meets a Link
