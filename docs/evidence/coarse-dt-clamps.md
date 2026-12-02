# The clamps left at the coarser time steps (D735)

Written 2026-12-02 after D734, on the owner's "ทำต่อตามแนะนำ" (trace the dt 0.5 clamps). No code: one prototype
was measured and reverted. Not validated; development evidence.

## What they are (M2.6, amber fixtures, seeds 42–81, dt 0.5, D734's code)

**W99: 33 clamps in 40 runs (0.82 per run).** 30 lie behind a leader *faster* than the follower, mostly a
queue restarting: in 28 the follower is below 1.2 m/s (median 0.29 m/s), the gap beyond CC0 has a median of
0.13 m (up to 5.2 m), the leader accelerates at up to 1.8 m/s² (median 0.49). In 28 a stop at the maximum fits. Over a 0.5 s tick the follower's acceleration carries it past the hard cap, which
credits the leader only one tick of maximum braking. §10 does not look: it returns when the follower is not
faster than the leader (`speed <= body.speed`). The other 3 are behind a creeping leader.

**W74: 41 clamps (1.02 per run).** 39 are behind a leader on another route, the follower at 3.2–13.6 m/s
(median 7.1), the leader having just entered at a join: in 6 a stop at the maximum fits. These are joins at a tick of 0.5 s (a car moves
4–5 m per tick), MERGE_CLAMPS's ground, not the floor's.

## §10 without its speed gate, measured (reverted prototype)

The prototype dropped `if (speed <= body.speed) return false;` from §10, so §10's own trigger ("the law's move
passes this tick's cap, or the next tick cannot fit") decides alone, for every scope (the prototype law, W99,
W74). Sweeps with the amber fixtures, seeds 42–81, clamps per run at dt 0.1 / 0.25 / 0.5:

| Run | Today | Without the gate | Headway and startup lost time |
|---|---|---|---|
| W99, M2.6 | 0.03 / 0.25 / 0.82 | 0.03 / 0.12 / 0.05 | unchanged to four decimals |
| W99, four-leg | 0.00 / 0.05 / 0.20 | 0.00 / 0.00 / 0.03 | unchanged |
| W74, both projects | — | identical | identical |

`multra-cli`, seeds 42–51: every shipped project, the pin and the weaving sweep byte-identical except
Ratchada–Lat Phrao (the prototype law): delay 649.508 (±16.224) → 649.543 s, completed 6450.8 → 6450.7, clamps
unchanged.

## Question for the owner

Drop §10's speed gate, so a certain clamp behind a moving vehicle is braked instead whatever the leader's speed?
The rest of §10 (its trigger, the stop point, §12's landing) stays as it is. A row would add BA278-style cases
behind a faster, accelerating leader at dt 0.5, forcing first.

*Session's recommendation:* yes. §10's trigger already fires only where a clamp is certain; the gate only hid
the coarse-step restarts. W99's clamps at dt 0.5 drop about 95 %, nothing at dt 0.1 moves, and the one project
that changes moves well inside its interval. W74's dt 0.5 joins stay a known limit of a coarse step.
