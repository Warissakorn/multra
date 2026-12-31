# History, keyboard editing and rotation

The Network Editor offers the same workflow in English and Thai. These controls extend the
existing authoring commands; they do not change the project format or simulation model.

## Selection and editing feedback

Hover, selection and active tool previews use the shared palette accent (D81/D84), with
different stroke/tint treatment; road display-type colour and markings remain visible. Geometry points are small square
grips, shown only for a single object in Select. Rectangular lane tabs sit directly against
both edges at the start, middle and end; drag a tab outward/inward to add/remove lanes. Tabs
have no count labels. Lane markings are 0.10 m wide, with 3 m dashes and gaps that scale with
zoom. Each stroke of a double marking has the same width.

A plain click on empty space clears selection, Properties and table-owned highlights. Shift
or Ctrl with an empty click preserves the selection; dragging a box adds its objects. Change
of tool clears the previous selection and cancels unfinished gestures. Table selection in an
authoring tool can still show properties, but exposes no geometry/lane grips. Ctrl+Tab cycling and
canvas Delete operate in Select (conflict areas also support Ctrl+Tab in their own tool).

Escape first cancels an unfinished gesture/draft; when idle, it clears selection. With no draft
open, empty-space clicks in any authoring tool clear selection without showing an error. Enter
commits and Escape cancels a multi-click draft. While a Link, Connector or StreetSegment is drawn,
the canvas previews the road it would create (lanes, width, markings) in place of the draft line;
a StreetSegment drawn with the Default choice uses a two-way template from the Properties lane defaults (D433).
Plain right/middle drag remains pan; Ctrl+right-click or Ctrl+right-drag creates or changes
in every tool, and a plain left click never authors outside Routes (D116) and Measure/Calibrate,
except that once a multi-click draft (Zone, Node, Queue counter, Section, two-click Connector) has
its first point, plain left clicks place the rest (D306). Shift-click toggles, Ctrl-click adds an unselected object, and
Ctrl-drag of a selected object copies it, retaining the D30 convention; the copy commits on release,
and Link/group, independently attached Connector and Signal head copies all go through History.

## Examples and an empty drawing

**File → Open example** lists the shipped projects from `data/examples.json`, with each one's
purpose as its tool tip (D498). An example opens as an untitled copy: Save asks for a destination
and never writes into the installed data. Names and purposes are stored in English and Thai with
the list, so a new example needs no code. While the drawing has no Link, the run status line
points at the Link tool and at this menu. *Signalised junction with LOS and HCM analysis* (D500)
is the one to open for the two letters: **Analyse** fills the Node (HCM) level's table, and
**Run seeds** gives the travel-time sections their LOS.

**File → Open recent** lists the last eight projects opened or saved, newest first (D504); the
file name is shown and the path is the tool tip. A file that is gone is listed disabled, *Clear
list* empties it. The list is the person's (`recent-files.json` in the application's local data
folder), never part of a project; an example and a recovery draft do not enter it.

**Check runnability** adds one advisory row to Problems for each place where two roads cross
with no conflict area (D499): vehicles pass through each other there in a run. Selecting the row
selects one of the two roads. It is an advisory and never blocks Run; the run view's general
line stays.

## History

Use **View → History** or **Ctrl+Shift+H**. The dock lists reachable states from oldest
to newest, including undone states. The current state is bold and labelled; the saved state
has its own marker. Undo/Redo buttons name the operation they will perform.

Select a row and press **Enter**, or double-click it, to restore that state. Browsing with arrow
keys does not change the document. Restoration clears an existing simulation snapshot and
refreshes the canvas, properties, tables and diagnostics. Returning to the saved state clears
the unsaved asterisk. Undo/Redo history retains up to 100 edits; its oldest state may therefore
be later than the original document. Expired states cannot be restored.

Editing after undo creates a new branch and discards the previous redo future. Revision IDs
are not reused. Failed/no-op edits preserve history. Save marks the current state without
clearing history; New/Open/recovery begin a fresh history. The history is not saved in the file.

`History` keeps bounded before/after snapshots. `History::states` exposes only revision, name and
save-point metadata, so the dock duplicates no document snapshot. `restore` navigates the existing
Undo/Redo stacks, rejects an expired revision before any mutation and keeps the next-revision
counter monotonic.

## Keyboard moves and cancellation

In **Select (S)** with the canvas focused, arrow keys move selected Links/Connectors by the grid
interval with Snap on, or by one metre with Snap off (the default, D428). **Shift** multiplies the step by ten.
Up means increasing world Y; Right means increasing X. Each key step is one undoable edit, the same group-translation command a mouse drag submits.
Text/spin fields keep their normal arrow-key behavior. Ctrl/Alt/Meta arrows do not move objects.

The existing group-move rules apply: internal Connectors move with both parent Links; other
Connectors retain their own positions unless selected explicitly. Moving a road away from an
attachment can remove that Connector and its dependent objects in the same undoable edit.
Heads ride their parent roads; head-only selections cannot be nudged independently.

Arrows cannot move objects during a mouse gesture. Escape, tool/selection/level changes and
loss of canvas focus cancel active drags, copies and Ctrl-right creation; a late mouse release
cannot commit the cancelled operation. Multi-click drawing/connection drafts remain available
when simply moving focus between controls between clicks.

Level filtering drops hidden selections and disables their editing controls. Explicit table,
inspector or diagnostic selection reveals a hidden object by switching the filter to all
levels through a canvas callback that keeps the shell's filter synchronized. Invalid or deleted
object IDs are not accepted as selection targets.

## Rotate a selection

In **Select (S)**, hold **Alt** and left-drag a selected road to rotate the whole selection.
Alt-dragging an unselected road first selects it. The pivot is the centre of the world-axis
bounds of the affected road surfaces, including internal Connectors. Signal heads do not
change that centre. The canvas shows the pivot, angle and accent outlines before committing.
Keep the pointer away from the pivot: a press or release within eight screen pixels of it
has no stable angle and does not rotate anything. A click or small pointer jitter also does
not rotate. Drag angles ignore the metre grid; hold **Shift** for **15-degree** increments.

Use **Rotate selection** on the toolbar or **Ctrl+Shift+R** to enter an exact angle from
−360 to +360 degrees, to two decimal places. Positive angles turn counter-clockwise in world
coordinates; negative angles turn clockwise. The dialog uses the same selection and pivot as
the gesture. Zero and complete turns leave the document, saved state and redo history intact.
This control also works when a window manager reserves the Alt-drag chord.

Selected Links and explicitly selected Connectors rotate once. A Connector also rotates when
both parent Links are selected; its authored stations, curve points, lane blend, lane widths
and markings are retained. Heads ride their parent roads at their existing stations. A
head-only selection cannot rotate independently. Unrelated selected heads stay on their roads.

Other Connectors keep their world positions under M1.20. After rotation, affected attachments
are re-read; an endpoint still on its parent carriageway snaps to its lane middle. A Connector
that leaves either parent road is removed together with its dependent routes, inputs and
heads. The accent outline previews the rigid transform before this attachment check. **One
Undo restores the entire edit**, including any removed dependants; Redo restores its result.
Rotation clears a compiled run only on a successful change. Save/reopen retains the geometry.
Escape, focus loss, tool/selection/level changes or document replacement cancel the drag;
a later release cannot commit it. Existing copy, move and vertex gestures keep their chords.

`src/model/network/rotation.cpp` supplies the affected object set, the surface-bounds pivot and the
point transform that the preview and the command share; the gesture and the dialog both submit
`rotateObjects` through History. Internal Connectors keep their authored references under the rigid
rotation; only affected partial attachments are re-read, and detached Connectors use the existing
deletion cascade. No preview geometry is stored, and the schema does not change.

## Draw a route and a vehicle input

Routes use an explicit trace gesture (D116, owner request; D788 sets its buttons):

| Gesture | Effect |
|---|---|
| `R`, then `Ctrl`+right-click a Link | Sets the origin at the clicked station (D788), as `V` places an input; a left click with no origin does nothing (D792); the tool hint names the gesture |
| Move over connected Links | Previews the actual path; passing a branch remembers that choice. Over a Connector, or on a Link the route cannot reach (including upstream of the origin on its own Link), no preview is drawn, not even the origin Link's band: the green origin bar alone shows, and the outline turns red (D788, D792). Upstream of where the route's Connector arrives on a later Link is refused the same way (D793). Over a Connector the band follows the pointer onto it, with the red bar there; a left click there does nothing, because a destination is a Link (D799) |
| Move back onto an earlier route object | Trims the preview back to that object |
| Left-click a destination Link | Saves the complete preview as one undoable edit |
| Left-click further destinations | The origin stays picked (D507): each click saves one more route from the same start, in the same routing decision |
| `Backspace` | Removes the last object from the trace; on the bare origin, ends it |
| `Esc`, tool/level change or focus loss | Cancels without storing anything; after a destination, ends the kept origin |
| `V`, then `Ctrl`+right-click a Link | Opens a vehicle input on that Link, with or without a route |
| Right-click a stored route or input | Edit, delete, or show in its table |

A click back on the kept origin's line (within 10 px of its station) does nothing, and a
destination the origin's decision already reaches by the same roads is refused
(`EDIT_ROUTE_DUPLICATE`). Undo removes one destination at a time; Undo and Open do not keep an origin.
D788 removed the earlier `Ctrl`+right press-move-release gesture and its `Enter` commit.
D792: a lane the route's vehicles change into on a later Link is tinted from where the first change onto it is
offered, never from that Link's start. A route chosen in the Routes table outlines its selected objects as one
road, so no object's end edge shows through the band where a Link meets a Connector. D794: vehicles may move onto every lane of a later Link
that leads to the route, so the band covers them from where the Connector arrives.
D795: a route may pass one Link twice when the passes share no stretch (round a loop and back onto
the Link before where it first came in); a Connector behind the vehicle is never offered, and a Link
passed twice is not a destination.
D798 replaces that last rule: a route may end on a Link it passed before, before where its first
pass came in; its sections stop before the first one it already holds. D800: the band is inset from
the outer edges of the lanes it covers too, so no tint pokes out where a Connector meets a Link.
D797: a lane vehicles may move onto by choice and must leave before the exit is drawn to where it ends.
D803 replaces D797–D802's lane-by-lane band: the band is the carriageway of each object the route travels, between
where it enters and leaves that object, so it has no seams, no spikes and nothing past an exit.
An unreachable or equally ambiguous path is rejected. Pass over the desired intermediate
branch to disambiguate it; the gesture does not guess a turn. Hover never mutates the document.
Double-click adds no second commit. Other authoring tools retain D84's Ctrl+right gesture.

Route start/end, vehicle inputs and signal heads share three-pixel cosmetic crossbars (D508: route
ends no longer widen; D509a: no Base casing either, even on a bar that follows the pointer) with
wider hit regions. Bars intersect the road normal with the actual lane rails; the editor-only
`road_crossbar.*` supplies those intersections and the cosmetic stroke and hit geometry to all three,
and Run snapshots keep head bars by ID, so the program recolours the bar at the same authored stop. Route ends use
canvas-only tones (D509: green `#5BE39A`, red `#FF6B6B`, at least 2.4:1 on every shipped road
colour), not the semantic text inks. A route's static yellow surface tint (D509, D509b–D509d: 50 %, a
preview 35 %; not the accent, which means selection and hover) covers the stretch of each Link and Connector the route travels, every lane of it (D803: `routeStretches`, replacing D789's compiled lanes), from the
origin bar to the destination bar, each object inset 0.6 m from its own outer edges (at most a quarter of
the narrowest lane). Only the selected route is tinted: the Routes table's row, the route an
Inputs row feeds, or the route just created; deselecting it removes the tint; past the destination bar it is not drawn, although vehicles still drive on to the
road's end. It has no straight rubber band, moving dashes or repeated arrows. Before a route
starts, a green bar shows where a `Ctrl`+right-click would put the origin on the
hovered Link; with a draft, hovering a reachable Link shows the red bar and the tint's end at the
pointer. A plain
destination click places the end crossbar at the projected pointer station;
hovering within the same road moves that crossbar and re-cuts the tint, without rebuilding the route.
The click is re-read even when Qt coalesces its last move. The marker persists as
`definition.routeDestinations[routeId] = { objectId, station }` (schema 30), with Link
stations on the reference polyline and Connector stations on its bundle centreline.
It is editor presentation only: runtime routes and their full compiled tint still
extend to their existing object boundaries. Older routes keep boundary markers. A `Ctrl`+right
origin within 10 px of its Link's start routes the whole Link, as before; elsewhere it opens
(or, within 10 px, joins) the Link's routing decision at that station. Backspace drops the preview destination; Escape/tool/level/focus
changes cancel it. Save/Open and Undo retain the committed point. Route deletion
removes it; removing its road or changing the destination road drops it; reversing a Link mirrors its
station; splitting remaps it to the appropriate child, refusing the 0.2 m cut gap.
Shortening past a marker is rejected atomically. Only the selected stored route is tinted.
Inputs mark the served entry lanes (separate bars across non-contiguous positive lane shares),
with a localized rate unit; interval inputs show their number of periods instead of a misleading
instantaneous scalar. Inputs on a hidden level are hidden. Signal bars cover only their controlled
lane. In Edit they are neutral, with a blue selection halo; Run colours the same snapshot bars
from the real signal program. Reset restores the authored bars. Marker stations are saved; cosmetic paint state is not.

### Route pipeline

From the pointer to the run, in order (D797–D800):

1. **Pointer.** `objectAt` picks the hovered Link or Connector. `routeCandidate` trims the trace
   back to that object, or extends it with `routeChainTo`: a breadth-first search over
   `continuations`, which knows stations, passes and the 20-object limit, and refuses a tie.
   `routeLaneChains` checks that a lane can drive the result, `againstTravel` refuses a station
   behind the vehicle or over an earlier pass, and the red bar is placed (`updateRouteEnd`).
2. **Band (D803).** `routeStretches` gives each object's stretch: a Link from where the route
   enters it (origin station, or the arriving Connector's station) to where it leaves (the next
   Connector's station, or the red bar); a Connector whole, or to the red bar; a later pass stops
   before an earlier one. `routeBandOutlines` turns each stretch into that object's carriageway
   between its stations, inset from its own edges, and `bandPath` unites them.
3. **Click.** `demandPress` → `commitRouteDraft` → `EditorWindow::commitDrawnRoute`: `putRoute`,
   the destination marker, and a placed routing decision when the origin has a station.
4. **Run.** `compileDocument` → `buildScenario`, per route: `routeLaneFamily`,
   `expandRouteSegments`, the joined lead-in, the forced and chosen lane changes, then inputs split
   by lane and station routing. Core runs `validateScenario`, then `runSimulation`.

## Workspace and screen space

The application opens maximized. The command bar uses one row on wide windows and two rows
below 1180 logical pixels in Compact (1260 in Comfortable, 1340 in Large), keeping playback
and language controls reachable. File, Edit, View,
Simulation, Help and Language menus retain full command names and keyboard shortcuts.
The Simulation bar reads Run/Pause (F5), Step (F6) | Seed, speed | Reset; Reset and Drawing
tools' Delete selected sit last behind a separator (D193).

The Network Objects palette groups the tools as Geometry (Select, Link, Connector, Split),
Control (Signal heads, Conflict areas), Demand (Routes, Vehicle inputs, Zones), Measurement
(Queue counters, Travel-time sections) and Tools (Measure, Calibrate); every tool keeps its
chord. The arrow above the tree (also View → icons only) hides the names; tooltips and
accessible names keep name and chord. Named rows use short tool names with a separate chord
column. Icons-only uses thin category separators and gives the released width to the canvas.
The view is session-only; Reset chooses names at 1440 logical pixels and above, icons below (D503).
A manual choice remains through task switches and window resizing (D432, amending D193).

- **The network view is a dock too (D431).** Its title bar is the validation-marker line: drag it
  to another side, or double-click it (or use View → Float network view) to float it onto another
  screen. It cannot close and keeps its status and message lines. A window resize goes to it.
- **Ctrl+Shift+F** (View → Focus on network) hides the other docks and restores the previous layout
  on the next press, including hidden and floating panels. Opening a panel also leaves focus mode.
- **Each task group of object tables is its own dock (D709, superseding the one Objects panel and its group
  combo):** Network (Links, Connectors, Link types, Street segments, Cross-sections), Control (Signal heads, Signal
  control, Conflict areas), Demand (Routes, Vehicle inputs, Routing decisions, speed decisions and areas, Zones, OD
  matrices, Study periods, Modes), Measurement (Queue counters, Travel-time sections, Nodes), Results and Problems.
  D764 (owner): one group is open after Reset (Network); the "+" on a group's title row, View → Objects and
  problems, or a jump to a page (a tool, Show in table, a failed check or run, D194) calls another up, stacked with
  the open ones. The group tabs and each group's page tabs sit below the table, small, like Excel's sheet tabs.
  The first group opened gets four and a half rows (D887). A group can be dragged as short as wanted: its table gives way and the page tabs stay in view (D773).
  Every group has its own title row (name, "+", float, close): dragging it moves the whole stack, dragging a group
  tab moves that group alone (D763). A page tab's menu "Show beside", or dropping the tab on the right half, shows
  it on the group's right side (Links beside Connectors); "Move back" or the right side's close returns it. Two
  groups side by side: drag one's tab to the other's edge. Switching group or page resizes nothing.
- **View → Workspace → Drawing / Tables / Results** changes the session layout. Drawing is the
  opening layout, with the palette and Properties beside the canvas and Objects hidden. Tables
  opens a bounded Objects area while keeping a readable network preview. Results hides the side panels and gives
  the full dock area to results (a floating network view can remain visible). Navigating to a page no longer changes
  the workspace (D709). No document, selection or run state is changed.
- **View → Reset panel layout** restores dock positions and the Drawing layout, with the group docks tabbed along
  the bottom, the sides joined, and Network (Links) alone open for the next time they open (D764).
- **Ctrl+I**, **Ctrl+Shift+O**, **Ctrl+Shift+H** and **Ctrl+Shift+T** toggle Properties, the open group docks together (D709; reopening brings back the same ones, D764),
  History and the Network Objects palette respectively.
- **Properties is one scroll about the selected object alone, under headings that fold (D863).** Its first line says what is
  selected; a heading shows its section's main value at the right and stays as it was left while the program runs.
  - *Link:* lanes, speed and road type, driving behaviour, geometry, split and opposite, edges and display. *Connector:*
    attachments, lanes and shape, driving behaviour, display. *Signal head* and *detector:* place and signal, with a button
    to their dialog.
  - *Nothing selected:* the lanes of the next drawn Link, the network's driving side with the level and display type a new
    Link gets, and the background image. The Connector tool shows the form for a new one; Calibrate opens the image's section.
  - drivingSide applies at once; level and display type wait for their Apply button. Labels share one column and wrap; a
    narrow panel puts every field under its label (D195). A label is the author's word; the project file's key is its tooltip.
- **A run with an actuated controller opens the signal status in its own panel above Properties** and closes it when the run
  is cleared. Closed by hand it stays closed until *View* opens it. Results and focus hide it; opened there from *View* it stays until
  the layout changes (D864). Neither changes the window's size or the canvas's width.
- Above the canvas stand two lines of one row each: what the model's limits are, with what a run protects, and the run's
  figures. A line too long ends in "…" and is whole in its tooltip, so a run moves nothing on the canvas (D863).
- In code, `PropertiesSection` (`properties_section.*`) is a heading and its rows. `SelectionSummary` (D692), `AppearancePanel`
  (D693), `RoadBehaviourPanel`, `LinkPanel`, `ConnectorPanel`, `BackgroundPanel` (D688–D691) and `PlacedObjectPanel` own the
  sections, over `ObjectTabContext` and `PropertiesHooks`; `EditorWindow::showProperties` shows the ones the selection has.
  They show the selection's last object, and `properties-panel` tests them with no window.
- Signal-head table actions appear on the Signal heads tab. Run settings and runnability
  checks are always available in the Simulation menu. **F1** opens gesture/keyboard help.

**View → UI density → Compact / Comfortable / Large** is session-only and shared with the Lab.
Rows and controls use 24 / 28 / 32 logical pixels; label fonts use 11 / 12 / 13 px, numbers
12 / 13 / 14 px and body text 13 / 14 / 15 px. Canvas zoom and stored model values are independent.
The ten-digit unsigned seed has a 104 px field. Initial object columns fit their contents up to
320 px; user-resized widths survive selection, language and data refreshes. Long values retain
normal table scrolling/tooltips. Demand-period columns fit the numeric editor's minimum width.

Every table reads like a spreadsheet (D490): every cell line is drawn, rows do not alternate, a
row header numbers rows from 1 and its corner selects all, and the current cell is framed. In every
table (D849) a click or drag selects cells, not rows, over cells that hold fields too; **Shift** and
**Ctrl** extend the selection, and a row header or column header click selects that row or column.
A row with any selected cell counts as selected, so a cell block in an object table selects its
rows' objects. **Ctrl+C** in a focused table copies the selection as Excel's
tab-separated text: one cell copies its value alone; a larger selection copies its bounding block
with the column headers first, unselected cells empty, hidden rows and columns left out, and row
labels first when the table names its rows. A cell holding a tab, line break or quote is quoted.
**Ctrl+A** in a focused multi-selection table selects every cell; elsewhere it keeps toggling the
wireframe view.

A field set on a cell (a value, choice or number inside a table: the OD grid, signal groups, procedure
steps) reads as the cell's plain value and is edited as Excel edits a cell (D765, D770, D771): the pointer
changes nothing (it neither opens nor selects), a click selects the cell, and a double click, **F2** or typing opens it (typing
replaces the value). **Enter** keeps the value and **Esc** restores it, both back to the selected cell;
Tab moves the selection without opening a field; **Space** turns a selected tick (D887). **Alt+Down** or **F4** alone opens a list cell's list (D780), and
closing the list goes back to the selected cell (D896); a list you can
also type in is edited as text (D778). A selected cell has one frame: the block outline where the table selects
blocks, else the current-cell frame (D776).

**Ctrl+V** pastes into a table whose cells are edited (D852, `table_paste`), from Excel or from another table
here. The block goes in from the top left selected cell; one value fills every selected cell. It is all or
nothing: a value that does not fit (out of the field's range, not in the list, a decimal comma) leaves the table
as it was, selects the cell at fault and says why beside it. `1,800` is 1800, `TRUE`/`FALSE` set a tick, and an
empty value leaves its cell alone. The table's own column and row headers in the copy are left out. In a cell
that is not edited a figure is passed over and any other text must match, so values cannot land beside another
row's name. Rows past the end are added where the dialog has an Add button for them (curves, periods, signal
groups, phases, stages, factors, runs, nests, attributes). In Study periods a paste is one Undo step; in a dialog, Cancel drops it.

What a selection acts on is the same in every table (D849, `row_table`). An action on one object (Edit, Up,
Down, Export) needs exactly one selected row; **Delete** and **Remove** act on every selected row, an object
table's Delete as one Undo step; each is dimmed while it has nothing to act on. In a table of objects a
double click or **Enter** opens the row and the **Delete** key deletes, asking first where the button asks and always for two rows or more (D891);
rows added, edited or deleted elsewhere keep the rest selected. In a table whose cells are edited, rows go
by its Remove button, and the row that takes their place is selected.

Compactness (D490): a fitted column is never narrower than its header in the header's own font
(English headers are tracked capitals). The Objects group picker keeps its current language's
width, so it never covers the first tab. The Tables layout gives the Objects panel ten and a half
rows of the current density, as far as the preview floor allows. Results notes fold to one line
that opens with their not-validated statement (Safety clamps' too since D634); the whole note is the tooltip, and a click, Space
or Enter opens or folds it. Stacked Results tables give the queue table only its rows' height;
side by side they split 4:3, so the approach names keep 140 px beside the numbered rows.
The toolbar row directly above the panels ends in the panels' own separator band (4 px and its
two 1 px edges, midlight), outside the toolbar's 32 px contents (D491); when the toolbars stack
below the break width, only the lower row has it.

Results shows one level's tabs at a time (D497). The picker at the head of the Results toolbar
chooses Micro (Movements and queues, Queue discharge, Safety clamps, Parking lots, Nodes), Meso
(Meso links), Macro (Trip generation, Trip distribution, Mode choice, Macro links, Procedure, the
study chain's order) or Node (HCM) (Node analysis). Parking lots and Nodes are left out of the
strip while the project has no lot or no Node, and a level with one tab shows no strip. A command
that opens a tab (Run Macro, Run Meso, Analyse nodes, Run seeds) picks its level. The choice is
session-only and nothing is stored. A batch replaces the single run's tables and their frame, so
its tables start directly under its note. At a 1024 × 768 window every level's strip fits
without scroll buttons or elided labels in Thai and English, with every tab of the level shown
(D634, `results-tabs-ui`; Linux offscreen, the Windows look is the owner's).

Results stacks movement and queue tables below 1250 logical pixels of content width. Macro,
Meso and seed-batch commands appear in their own Results tabs; Export/Copy stays common.
The unvalidated marker and complete simulation figures remain visible in focus mode.
Wrapped labels retain height-for-width and a natural hint capped to the current page;
fields reserve their font minimum, so narrow forms wrap and wide forms rejoin their rows.
Explanatory text wraps automatically; intentional paragraph breaks remain.
A wheel never changes a spin-box or closed combo value, even with focus or inside a
later-created dialog. Above a field in a scrollable panel it scrolls that panel instead;
keyboard/arrows and combo choices still edit, an open combo list still scrolls, and
the canvas wheel still zooms. Tooltips use a plain-text popup no wider than 360 logical
pixels, clamped to their owner window and screen. Thai and long unbroken names wrap;
content taller than the window is readable by scrolling the tooltip.
Escape/click/deactivation dismisses it, and so does any scroll of a panel, list or canvas
that encloses the field it describes, since the field has then moved away from it.

Layout examples from the Linux offscreen Qt platform:
[English, 1360×860](../images/workspace-en.png),
[Thai, 1024×768](../images/workspace-th.png), and
[Thai focus mode](../images/workspace-focus.png).

The first plain Route click on a Link also places an opt-in recognition line at its
projected station. Start on the same line to add a Route to its decision. Select-drag
moves the line; [POSITIONED_ROUTING](POSITIONED_ROUTING.md) defines grouping, validation,
passage-time choice and the numerical boundary. Legacy Ctrl+right/Enter remains unchanged.

## Safe form and document refreshes (D432)

Input, routing-decision, speed-decision, signal head/program/controller, run-settings and study-period
forms validate and commit before accepting. A rejected submission keeps the form and staged
values open with a localized explanation. Untouched numeric fields retain stored precision;
opening and confirming a form is not an edit. Study periods expose start/end day as well as clock
time, preserve second-day/fractional values untouched, and infer the next day for an overnight
clock interval on the same chosen day. The stored two-day limit still applies.

A language change preserves pending Properties text, numbers and choices. Empty comma-separated
lane-width entries are invalid for both the hint and Apply. Object names allow 200 Unicode scalar
characters, including Thai. Clicking a table cell editor selects its own row before Remove.
Selecting an input replaces an earlier route-table highlight with that input's route.

New/Open/recovery invalidates list and diagnostics views by document generation, even when the
new document reuses revision numbers and row counts. Export and automation CSV/screenshot writes
refuse the active project and recovery destinations through the common path guard.

Only the active object/Results page contributes its vertical minimum, so a hidden stacked table
does not make another task taller. `editor_interaction` owns application-wide field-wheel
protection and bounded plain-text tooltips; `ReflowLabel` gives form hints a stable height for
their width.

Fit reserves screen-pixel space for labels. Placement after redraw, pan and resize keeps visible
labels within the viewport and clear of HUD/map overlays; selected labels retain priority within
that usable space. See [CANVAS_STYLE](../plans/CANVAS_STYLE.md) and
[the remediation evidence](../evidence/ui-audit-fixes.md).
