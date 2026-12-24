# Junction corners: a kerb radius for the template (D879)

A junction template drew each stop line where its lanes meet the crossing pavement, so two kerbs met square and the
kerb turn had to swing round a point. A lane 3.5 m wide then turned on about 1.75 m: `TIGHT_CONNECTOR_RADIUS`,
often with `WARN_SHORT_CONNECTOR`. A Node's recipe can now give the corner a radius. Not yet validated, as every result.

## 1. The value

`Node::junction.cornerRadius`, metres, finite and above 0; schema 96, refused before it even when null
(`EDIT_UNSUPPORTED_FIELD`). One value for all corners of the Node. **Absent, the default: as before, byte for byte.**
No number ships as a default (D178); it is the site's, as storage and taper are.

It is the radius of the **kerb**, which a plan gives. The lane's own path is wider by about half its width.

## 2. What Fill does

1. The stop lines are measured as before ([JUNCTION_TEMPLATES §5](JUNCTION_TEMPLATES.md#5-choosing-and-applying)),
   pockets included.
2. At each kerb turn (45° to 135° towards the kerb, the template's own `K`), an arc of radius R that turns the angle a
   leaves the two kerb lines R·tan(a/2) from where they meet. The in-leg ends, and the out-leg starts, at least that
   far from the corner. A leg already farther stays; none moves forward.
3. Pockets, Connectors, right-of-way and signals follow from those stop lines, so storage and taper keep their
   entered lengths. The Node's polygon grows by its existing rule.

A leg too short for it refuses: `JUNCTION_CORNER_RANGE` at `junction.cornerRadius`. Transition templates have no
corner and ignore the value.

## 3. Limits

- The Connector is MULTRA's usual smooth curve between the two ends, not the arc itself. The radius sets how much
  room it has.
- The kerb lines are taken straight at the stop lines. A leg that bends within the corner gets an approximate one.
- Every lane of a leg stops at one line, so a larger radius also lengthens the through and far turns, and with them
  the clearance time a signal needs. The timing is still the engineer's.
- There is no kerb island, no channelised turn and no radius per corner.
- The junction seam (`SEAM_JUNCTION_DIFFERS`) reports a drawing tighter than the recipe. A recipe made *smaller* after
  the fill is not reported; Apply again still redraws it.

## 4. Acceptance rows (`junctioncorners`)

| Row | Checks |
|---|---|
| JC1 | Four legs, both sides, with and without pockets: both stop lines of each corner R from it at 90°; no tight turn left; recipe lanes, storage and taper kept |
| JC2 | No radius: the key is not written and the version does not move |
| JC3 | Three legs, both sides, four stem directions: two corners, no seam |
| JC4 | A leg too short is refused at the value |
| JC5 | 6 → 10 m reports the seam, Apply again redraws, 10 → 6 m grows the legs back, Undo returns every byte |
| JC6 | Schema 96 round trip; 61 and 95 refuse the key, null too; 0, negative, text and null refuse at 96 |
| JC7 | The corner's distances and angle at 60°, 90° and 120° |
