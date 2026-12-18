# W74's remaining clamps and LINE_APPROACH §10–§12 for W74 (D733)

Written 2026-12-02 after D732, on the owner's "ทำต่อตามแนะนำ". No code: one prototype was measured and
reverted. Not validated; development evidence.

## What is left (W74 amber fixture, M2.6, seeds 42–81, dt 0.1, D732's code)

90 clamps in 40 runs, every one in W74's mode 3 at the clamp:

| Leader | Count | Follower | Beyond W74's `ax` |
|---|---|---|---|
| Standing or creeping (< 0.1 m/s), 32 on the same route, 34 on another | 66 | 0.09–3.1 m/s (median 0.10) | 5–217 mm (median 6) |
| Moving, slower than the follower | 23 | 0.13–8.4 m/s (median 3.1) | 9–545 mm (median 44) |
| Moving, faster | 1 | — | — |

In 65 of the 66, a stop at the type's maximum braking fits the gap left; behind the 24 moving leaders, in 2. The
typical case is a queue restarting: the leader has just moved off (0.07 m/s, accelerating), the follower
follows a few millimetres beyond `ax` and its move passes the cap.

These are the cases LINE_APPROACH §10–§12 brake instead of clamping, for the prototype law and (§11,
D725) for W99. W74 was left out because D723 measured the same variant moving W74's four-leg clamps only
10.53 → 10.35 per run. That was before D727 showed W74's clamps then were amber holds (10.53 → 0.33 with
the key), so the measurement said nothing about the floor.

## §10–§12 for W74 under `lineRest`, measured (reverted prototype)

The prototype widened §11's scope from `w99 && lineRest` to `(w99 || w74) && lineRest`, nothing else.
`multra-w74-discharge-sweep` with the amber fixture, seeds 42–81:

| Project | dt | Clamps per run, today → with the floor | Mean headway (s) | Startup lost time (s) |
|---|---|---|---|---|
| Four-leg | 0.1 / 0.25 / 0.5 | 0.33 / 0.25 / 0.82 → 0.03 / 0.03 / 0.23 | 3.2289 / 3.2795 / 3.2797, unchanged | unchanged |
| M2.6 | 0.1 / 0.25 / 0.5 | 2.25 / 1.27 / 3.85 → 0.23 / 0.47 / 1.02 | 3.8750 → 3.8749 (dt 0.1) | −2.5007 → −2.4999 (dt 0.1) |

Every shipped project (seeds 42–51, `line-stop-lab`'s W74 behaviours included), the `multra-cli 42` pin
and the weaving sweep: byte-identical.

## Question for the owner

Apply LINE_APPROACH §10–§12 to W74 under `lineRest`, as §11 does for W99? BA283's W74 case (W74 still
clamps) would reverse, and a W74 row as BA282's would be added, forcing first.

*Session's recommendation:* yes. It is the same rule the prototype law and W99 already have. It cuts
W74's clamps by about 90 % on both projects, moves no headway or startup figure beyond the fourth decimal,
and changes no shipped project.
