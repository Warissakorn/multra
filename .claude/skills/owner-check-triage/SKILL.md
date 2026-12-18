---
name: owner-check-triage
description: Triage every check, test or decision asked of the owner before it reaches them. Use when adding an item to OWNER_SITTING or its Windows sheet, writing a package's check list, reviewing what waits on the owner, or about to ask the owner to look at, test or choose something.
---

# Owner-check triage

The owner's sitting is the project's scarcest resource. An item earns a place on it only when the owner alone can
give it. The test is relentless: for each item, name what it gives that no session can produce, and what work
waits on it. Write the report in Thai; write repository docs in English.

The rules of the sheets stay where they are: [OWNER_SITTING](../../../docs/plans/OWNER_SITTING.md) (words verbatim,
no verdict by a session, carve-out after 14 days) and [DEV_PIPELINE](../../../docs/plans/DEV_PIPELINE.md) step 7
(at most five items a round, what Linux cannot see first).

## Steps

1. **Gather.** Every open item in OWNER_SITTING, OWNER_SITTING_WINDOWS and NEXT's owner lines, plus the one you
   are about to add. Done when each has its id, what it asks, and its listed date.
2. **Find the stale.** Search the owner's recorded words (the sheets, PROGRESS) for each item. Stale: the owner
   already passed it, or a later check the owner passed covered the same thing. List each with the words that
   show it. A stale item leaves the sheet only on the owner's yes: a session closes no look.
3. **Classify** each live item into exactly one class below, with one line of evidence: what it unblocks (a named
   D-row, gate, slice or milestone) or "nothing". First search NEXT and ROADMAP for the item's id: an item that
   gates a milestone is A, whatever it asks.
4. **Replace every C with a self-check:** the test that asserts it, the UI_GEOMETRY sweep at 1, 1.5 and 2, an
   offscreen screenshot you read yourself, a measurement. Run it now, or name the slice where it runs.
5. **Report** the groups to the owner, A first with what each one unblocks, and recommend the one to answer
   first. Listed items to close (stale, or C with its self-check run) go as one batch the owner approves or
   rejects, as D602 did; the owner's words close them. Propose the sheet and NEXT edits; apply them after the
   owner agrees. Done when every gathered item sits in one group or in the stale list.

## Classes

**A — owner only, work waits.** Keep; ask now; say what waits.
- A choice of direction between options (a contract's options, a booking, a schema step).
- Data, a source or a book the owner holds: no value enters without a citation (D178).
- A verdict reserved to the owner: plausibility ("สมจริง"), a milestone gate, accepting a design or pilot.
- Access only the owner can grant (a host, an account, a data application).

**B — owner only, nothing waits.** Keep; batch into the next sitting; carry on with the work.
- The owner's machine or programs: MSVC timings, Excel, Vistro, Synchro, a second Windows account.
- How it feels on real hardware: mouse, wheel, flicker, Windows fonts and DPI.

**C — a session can observe it.** Not yet listed: write the self-check instead of listing it. Already listed:
self-check it, then propose closing it in the step 5 batch; it stays listed until the owner agrees.
- Geometry: clipping, overlap, a moving button, a column too narrow.
- Behaviour that reproduces offscreen, or a value a test can assert.

## Calibration

- A symptom the owner reported and no session reproduced stays with the owner until the cause is found and a test
  fails on it. D775 is the case: the outline sat a row header's width off the cell on Windows only, and offscreen
  probes measured it aligned until a test removed the viewport's move and resize events.
- A C item may still earn one line in a package's list when Windows rendering could differ, inside the five.
- Behaviour realism is always A: the session measures and shows; the owner judges.
