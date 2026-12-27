# Owner sitting — everything that waits on the owner, in one pass

The only list of owner items (D143, hard rule 3): [NEXT](../NEXT.md) points here. Items that need the owner's Windows
machine are in [part 2](OWNER_SITTING_WINDOWS.md), with the package to use and the order.

**Rules.**
- **Triage first.** Before adding an item, run the skill
  `.claude/skills/owner-check-triage`: what a session can observe is a self-check, not an item.
- **An item** says what to open, what to do, and its failure condition as a yes/no question. *Listed* is the date of the
  decision or merge that created it.
- **The owner's words** go on its *Owner:* line, verbatim and dated. The verdict is the owner's: a session writes only
  *Session note* lines.
- **Once answered,** move the whole item to the newest `docs/archive/OWNER_SITTING*` file, and its result to ROADMAP,
  PROGRESS or a decision row. Numbers are never reused.
- **Order** is by what waits: an item that holds up work comes before one that holds up nothing, however old either is (D884).

**Build for the sitting:** the package named in part 2, or `cmake --preset desktop`, `cmake --build --preset desktop`,
`multra-desktop`. Screen at 100 %, then 125/150/200 % where an item says so.

**Answered items**, every number up to 63 that is not below, are in
[the sheet of 2026-12-27](../archive/OWNER_SITTING-2026-12-27.md), each with the owner's words and its decision.

---

## A — Gates

3. **M5.7 rehearsal** (listed 2026-10-08). The PROBLEM §4 sentence on a real aerial image and the
   M2.6 template with real volumes (B4), Run seeds 42-51, Copy into the report. Record file,
   commit, table and the image size against the 32 MiB cap; labelled partial until M6. Did any
   step need a workaround, hand-edited JSON or outside help? *Owner:*

## B — Decisions in chat (one line each)

4. **The M2.6 template** (listed 2026-09-25). `data/projects/m2.6-study-template.traffic.json`
   has placeholder volumes, a guessed timing-to-approach mapping and no aerial image. Supply the
   real study's counts, timing sheet and image for M5.7 (A3)? *Owner:*

22. **Hosts for later sources** (listed 2026-10-22). The papers item 22 asked for are in (D297, D298). Only this is left:
   allow `lirias.kuleuven.be` (and `sciencedirect.com` if possible) under the environment's Network access → Allowed
   domains, for later sources? *Session note (2026-12-27):* `arxiv.org`, asked for with them, is allowed now. *Owner:*
26. **Hybrid meso–micro, and the user roles** (listed 2026-10-27, D378). Aimsun Next runs a Micro
   area inside a Meso network in one run; MULTRA's M12 cuts a subarea and runs each level
   separately. Book a simultaneous hybrid run (a new milestone after M12), or keep M12's cut only?
   Also: PROBLEM §1 now names two equal roles (study engineers and consultants; transport
   planners), with road and signal agencies doing the same work, as following from the equal
   weight. Correct that wording? *Owner:*
29. **Road-model review follow-up** (listed 2026-10-28, [D382](../decisions/RECORD-D200-D399.md#d382)). Each is a
   choice, recommended first: (a) generated Nodes resize to their arms' templates, needing a "derived
   polygon" mark apart from `generated`, or keep D382's refusal only; (b) one turn key across levels,
   Street segment id plus end, for coarse values and Node-analysis volumes (a schema step), or keep Link ids and
   remap on each edit; (c) keep `forwardOnStreetSegment` (D382) or store each Street segment direction explicitly, needed
   if a Street segment carries a pocket and an approach one way; (d) suppress approach and Node delay and LOS
   under `NODE_ANALYSIS_PARTIAL` for the approaches missing a turn, or keep showing them; (e) HCM
   storage traced upstream to the previous Node or pocket start, or the in-leg Link's length; (f)
   Node-analysis volumes read from the planned CountSet rather than stored on the Node. *Owner:*

48. **The object-table pilot** (listed 2026-11-12, D525, [contract](OBJECT_TABLE.md)). On Windows,
    open *Study periods*: double-click a name, start or end to edit it in place (Enter commits, one
    Undo step; a time that is not `HH:MM:SS` is refused); right-click a header to hide or show a
    column; type in the field above the table to filter rows. Should the other tabs move to this
    table (one per commit), or does the pilot need changes first?
    *Session note (an agent on the owner's PC, package #202, 2026-12-27, no verdict):* edit, refusal, hiding and filter behaved as
    described. Unlike Excel: Enter does not go down a row, a header click selects and does not sort, a copy takes the headers. *Owner:*
