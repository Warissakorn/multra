# W99 behind a moving leader: D722's floor, measured (D723)

2026-12-02. Not validated; development evidence (rule 4). Linux, headless (Debug) build, `main` at `7691298`
(D722). A scratch variant, not committed; the code is unchanged.

## The question

NEXT (from [w99-discharge](w99-discharge.md), D656) left most of W99's remaining clamps open: they lie
behind a leader still creeping when it stops, and "capping behind a moving leader needs that leader's
braking, which `Leader` does not carry". D722 ([LINE_APPROACH §10](../reference/LINE_APPROACH.md#10-behind-a-slow-moving-vehicle-d722))
does not need it: it credits the leader as the hard cap does (MERGE_CLAMPS §2 B), stopping at the
maximum deceleration, and binds only where the law's own tick would leave a stop beyond the maximum.

## The variant measured

D722's moving branch of `standingVehicleFloor`, also for a W99 behaviour under `lineRest` (every W99
behaviour since D677), in any W99 mode, with the stop point at `gap − cc0 + vL²/(2·maxDeceleration)`.
The standing branch stays the prototype's (W99 already stops behind a vehicle at rest by LINE_QUEUE Q2,
D656).

## Runs

`multra-w99-discharge-sweep docs/evidence/w99-discharge-behaviour.json <project> data <out.csv>`: seeds
42–81 at dt 0.1, 0.25 and 0.5, as [w99-discharge](w99-discharge.md). Means over the 40 seeds.

| Project | dt (s) | Clamps per run, D722 → variant | Mean headway (s), D722 → variant | Startup lost time (s) |
|---|---|---|---|---|
| Four-leg | 0.1 | 8.40 → 5.08 | 1.9781 → 1.9781 | −0.4262 → −0.4262 |
| Four-leg | 0.25 | 8.30 → 5.10 | 1.9779 → 1.9779 | −0.3586 → −0.3586 |
| Four-leg | 0.5 | 8.15 → 5.60 | 1.9764 → 1.9764 | −0.2465 → −0.2465 |
| M2.6 | 0.1 | 33.77 → 18.10 | 2.4439 → 2.4439 | −1.0912 → −1.0913 |
| M2.6 | 0.25 | 32.20 → 17.93 | 2.4579 → 2.4579 | −1.0526 → −1.0527 |
| M2.6 | 0.5 | 30.20 → 18.38 | 2.4628 → 2.4629 | −0.9066 → −0.9067 |

- About 40 % fewer W99 clamps on the four-leg and 45 % fewer on M2.6; the discharge figures move in
  the fourth decimal at most. The prototype arm is unchanged (it is outside the variant).
- **W74 as well, tried and not proposed:** the same variant for W74 under `lineRest` moved the four-leg's
  W74 clamps only 10.53 → 10.35 per run (dt 0.1). Its clamps have another cause.
- **Not measured:** the shipped projects (all prototype, so outside the variant), the CLI pin (a bare
  prototype scenario), and what the remaining W99 clamps are.

## Proposal (for the owner)

Extend D722's rule to W99 behaviours (scope: W99 under `lineRest`), with rows forcing first, and
measure the remaining W99 clamps before any further step. W74 stays as it is.

## Re-measured with D724's trigger

D724 corrected D722's trigger (it fired behind fast leaders with no clamp to prevent). The same variant on the
corrected rule, seeds 42–81: four-leg 8.40 → 5.08 / 5.08 / 5.58 per run at dt 0.1 / 0.25 / 0.5; M2.6 33.77 →
18.12 / 18.07 / 18.25. Mean headways and startup lost time are now unchanged to four decimals at every dt. The
proposal stands.

## Outcome (D725)

The owner extended the rule to W99 ("ขยาย D722 ไปใช้กับ W99 ตามแนะนำ", 2026-12-02):
[LINE_APPROACH §11](../reference/LINE_APPROACH.md#11-w99-behind-a-slower-vehicle-d725). On the committed code the
sweep repeats the variant's figures exactly; the shipped `line-stop-lab` goes from 85 to 51 clamps at seeds 42–51.
