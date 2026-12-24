# Evidence

Measurement records behind decisions and acceptance rows. Each `.md` note summarises its
measurement, names the command that reproduces it and cites its raw data. **Read the note, not
the raw `.json`/`.jsonl`/`.csv` files** (≈1.5 MB); open raw data only to re-check a number.
Tests read the `m3.2.7-*` files, and `src/` cites the `vehicle-pose-original-*` files: do not move
or edit evidence in place. A new measurement gets a new note.

| Note | What it measured | Decisions |
|---|---|---|
| [b11-seed-mixing.md](b11-seed-mixing.md) | B11 — seed mixing (D159), 2026-10-14 | D159, D88 |
| [behaviour-editor.md](behaviour-editor.md) | M3.3.2c behaviour library editor evidence — 2026-10-07 | D128 |
| [behaviour-library.md](behaviour-library.md) | M3.3.2a behaviour library and codec evidence — 2026-10-07 | D126 |
| [behaviour-selection.md](behaviour-selection.md) | M3.3.2b front-segment behaviour selection evidence — 2026-10-07 | D127 |
| [book-copies-check.md](book-copies-check.md) | The owner's book copies against MULTRA's citations: Sheffi's empty pages, HCM 7 against the M6.0 sheet and the LOS pack, a two-route equilibrium — 2026-10-23 | — |
| [ortuzar-ch4-trip-generation.md](ortuzar-ch4-trip-generation.md) | Ortúzar and Willumsen Ch. 4 read for TRIP_GENERATION G0: methods, Eq. (4.14) balancing, Example 4.1 as the fixture, Example 4.5 not one — 2026-11-06 | D469 |
| [ortuzar-ch5-trip-distribution.md](ortuzar-ch5-trip-distribution.md) | Ortúzar and Willumsen Ch. 5 read for TRIP_DISTRIBUTION D0: Examples 5.3 and 5.4 replayed by three row-first Furness passes, a row-sum misprint, no book tolerance, intrazonal and constraint practice — 2026-11-06 | D472 |
| [ortuzar-ch6-7-mode-choice.md](ortuzar-ch6-7-mode-choice.md) | Ortúzar and Willumsen §5.4.4 and Ch. 6–7 read for MODE_CHOICE M0: Examples 6.2 and 6.3 replayed (every row of the λ₁ table), MNL and the NL condition, no default for occupancy or period shares — 2026-11-06 | D477 |
| [connector-equation.md](connector-equation.md) | Direct Connector equation — D107, 2026-10-04 | D107, D106, D80 |
| [connector-lane-centres.md](connector-lane-centres.md) | Connector runtime lane-centre verification — 2026-10-04 (D106) | D106 |
| [discharge-controls.md](discharge-controls.md) | M3.3.1b1 local evidence — 2026-10-06 | — |
| [discharge-identity.md](discharge-identity.md) | M3.3.1b2b2 rank scope and source-sink identity evidence — 2026-10-07 | D125 |
| [discharge-measurement.md](discharge-measurement.md) | M3.3.1a local measurement evidence — 2026-10-06 | — |
| [discharge-passage.md](discharge-passage.md) | M3.3.1b2b1 proven passage evidence — 2026-10-07 | — |
| [discharge-provenance.md](discharge-provenance.md) | M3.3.1b2a local evidence — 2026-10-06 | — |
| [branching-leaders.md](branching-leaders.md) | D623: a body inside a split occupies the sibling branch; A64 passes, shipped-project changes per seed set, callgrind before/after — 2026-11-22 | D623 |
| [diverge-acceptance.md](diverge-acceptance.md) | M3.2 diverge acceptance rows A62–A66: order, FIFO behind a blocked branch and replay pass; footprints overlap inside the split when a branch queue reaches it (A64 fails) — 2026-11-22 | D622, D109 |
| [m0-plausibility.md](m0-plausibility.md) | M0 plausibility: `crossing.json` seeds 42–51 against SUMO 1.18 Krauss/IDM; scripts and SUMO inputs `m0-plausibility-*` — 2026-10-27 | D369, D147 |
| [m3.2.7-sweep.md](m3.2.7-sweep.md) | M3.2.7b — T-junction diagnostic sweep | — |
| [m3.2.8a-clamps.md](m3.2.8a-clamps.md) | M3.2.8a — the five near-standing minor-road clamps (D105) | D105, D80, D69 |
| [m3.2.8a-commitment.md](m3.2.8a-commitment.md) | M3.2.8a — commitment at a waiting line | D69 |
| [m3.2.8b-mandatory.md](m3.2.8b-mandatory.md) | M3.2.8b — mandatory lane changing, with minimal cooperation | D90, D71 |
| [m3.2.8c-arrival-phases.md](m3.2.8c-arrival-phases.md) | M3.2.8c step 4: the right-turn rise was a five-seed sample, not a mechanism | — |
| [m3.2.8c-cooperative-braking.md](m3.2.8c-cooperative-braking.md) | M3.2.8c — cooperative braking with look-ahead (D90) | D90, D89, D71 |
| [lc2013-speed-gain.md](lc2013-speed-gain.md) | Route (i): SUMO LC2013's speed-gain and keep-right rules, quoted with lines, and their mapping to MULTRA | D815 |
| [vissim-routeless.md](vissim-routeless.md) | D796: PTV Vissim 2025 help on vehicles without a route, quoted with page paths — 2026-12-16 | D821 |
| [m3.2.8c-discretionary.md](m3.2.8c-discretionary.md) | M3.2.8c — discretionary lane changes (D95) and the hold (D101): A53 evidence | D95, D101 |
| [m3.2.8c-east-approach.md](m3.2.8c-east-approach.md) | M3.2.8c step 5: the East-approach rise is the left-turn dead-end waits | — |
| [m3.2.8c-pocket-discharge.md](m3.2.8c-pocket-discharge.md) | M3.2.8c step 3: the right-turn rise is red time, not missed greens | D88 |
| [m3.2.8c-right-turn-stages.md](m3.2.8c-right-turn-stages.md) | M3.2.8c step 2: where the South/North right-turn delay grows | D88 |
| [m3.2.8c-right-turns.md](m3.2.8c-right-turns.md) | M3.2.8c step 1 — where lane changes happen, and the right-turn rise | D88 |
| [m3.2.8c-wait-causes.md](m3.2.8c-wait-causes.md) | M3.2.8c — why the remaining dead-end waits wait (D92) | D92, D90 |
| [m4.2-amber.md](m4.2-amber.md) | M4.2 amber stop-or-go — gate evidence (D147, 2026-10-09) | D147, D88 |
| [m5.9-cooldown.md](m5.9-cooldown.md) | M5.9 cool-down on `four-leg-signalised` (D146, 2026-10-09) | D146 |
| [m6-benchmark-options.md](m6-benchmark-options.md) | M6 benchmark option sheet (M6.0, 2026-10-10) | D143, D34 |
| [m6-s1-first-run.md](m6-s1-first-run.md) | M6 kind S1, the first comparable run: seeds 42–81 on the one-lane approach; S1-a 1,944 veh/h passes (1,900 ±5 %), S1-f misses (2,083), S1-d 3 of 8 ranks; summary and metadata `m6-s1-first-run-*.json` — 2026-11-12 | D535, D516 |
| [m6-s1-diagnostic.md](m6-s1-diagnostic.md) | M6 S1 diagnostic: the engine's 1.852 s saturation headway split as Akçelik & Besley Eq. 9 at Go; `L_hj` 7.95 m (paper 6.9), `t_x` 1.195 s (1.17), `v_S` 43.5 km/h (45.1); D536's standing rule measured nothing (the queue creeps); summary and metadata `m6-s1-diagnostic-*.json` — 2026-11-12 | D537, D536, D530 |
| [m6-s2c-first-run.md](m6-s2c-first-run.md) | M6 S2-c: paired signal/no-signal section delay on one lane against van Leeuwaarden's FCTL `h · E D`; 11.83, 14.13 and 19.79 s against 10.98, 13.49 and 19.57 s, all within ±15 %; summary, per-seed CSV and metadata `m6-s2c-first-run-*` — 2026-11-12 | D538, D529, D516 |
| [m6-s2ab-first-run.md](m6-s2ab-first-run.md) | M6 S2-b and S2-a: paired section delay on a 2,001 m approach (90/40/3 s) against HCM 7 `d1 + d2`; passes only at `x` = 0.5 (−7.4 %), misses from 0.7 to 1.05 (−16 % to −53 %), the gap in the random-overflow term; summary, per-seed CSV and metadata `m6-s2ab-first-run-*` — 2026-11-12 | D539, D516 |
| [m6-s2-arrivals.md](m6-s2-arrivals.md) | M6 S2 arrival diagnostic: no-signal arrivals at the 2,000 m line are bunched (count IDC ≈ 1.2, headway CV ≈ 1.5), near-Poisson at 100 m; the S2-b/S2-a gap is not a smoothing artefact; summary, per-seed CSV and metadata `m6-s2-arrivals*` — 2026-11-13 | D540 |
| [m6-sweep-phase2.md](m6-sweep-phase2.md) | M6 sweep phase 2: D (standstill gap behind a standing target) halves U's `t_f` to 6.91 s (DE 5.82; HCM 3.3), U-c would pass at low `v_c`, U-a still misses; on S1 it gives 6.5 m spacing but 1,910 veh/h (later start); E alone changes nothing; nothing adopted; summary and metadata `m6-sweep-*-{D,E,DE}-*` — 2026-11-13 | D546 |
| [m6-sweep-phase1.md](m6-sweep-phase1.md) | M6 sweep phase 1: B (`standstillDistance` 0.95 m) gives S1 2,030 veh/h (S1-f would pass, S1-a would miss) and C (`followingTime` 1.0 s) 2,110; both raise S2 capacity, so the S2-b/a misses grow; U's `t_f` falls only 0.7–0.8 s; nothing adopted; summary and metadata `m6-sweep-*` — 2026-11-13 | D545 |
| [m6-calibration-options.md](m6-calibration-options.md) | M6 calibration options A–E with estimated effects, and the owner's choice: no calibration on M6, plus a pre-registered sweep — 2026-11-13 | D544 |
| [m6-u-split.md](m6-u-split.md) | M6 kind U follow-up split: of the 13.7 s Stop follow-up, the move-up to the line takes 10.7–12.2 s (the last 0.5 m alone 3.75 s), the service 0.1 s and the release 1.6 s, almost never blocked by the gap rule; summary and metadata `m6-u-split-*` — 2026-11-13 | D543 |
| [m6-rerun.md](m6-rerun.md) | M6 re-run on the current engine (`e048cf2`), every tool unchanged: S1-a 1,895 veh/h (pass), S1-d 7 of 8; S2-c 3 of 3; S2-b and S2-a 3 of 4 (miss `x` 0.85); U-c 2 of 5, U-a 0 of 5, follow-up 13.7 → 6.5 s (the follower now stands at its line); the sweep re-run (D now equals base); nothing tuned; summary, metadata and per-seed files `m6-rerun-*` — 2026-12-02 | D739 |
| [m6-ngsim-sources.md](m6-ngsim-sources.md) | Independent data for M6: NGSIM open and downloaded, but Peachtree is one period with no matching signal time base and Lankershim lacks its signal package; [AbdelRahim11] publishes 2.03 s / 1,773 veh/h on Peachtree's through-only lanes (ranks 4 to last); inD needs the owner's application; no open Thai data — 2026-12-02 | D741 |
| [motorcycle-sources.md](motorcycle-sources.md) | M3.8 values: Minh, Sano and Matsumoto (2005) (rider-with-rider spacing only); Wong, Lee and Chen (2016) (spacing to the vehicle beside; P5 0.36 / 0.60 m read from the bars); Agrawal et al. (2026) (lateral speed spreads, size); the cited rider preset and a lab probe; Minh et al. (2007) (reaction time, threshold distance); Promraksa et al. (2022) (filtering speed and clearance) — 2026-12-03 | D754–D761 |
| [m6-s1g-run.md](m6-s1g-run.md) | M6 S1-g, shown: ranks 4–12 give 1,876.4 veh/h against [AbdelRahim11]'s 1,773 (+5.8 %); start-up lost time 0.35 s against 1.79 s, by rear at most 0.95 s, so mostly behaviour (reading corrected, D744); summary and metadata `m6-s1g-*` — 2026-12-02 | D743, D744 |
| [m6-u-first-run.md](m6-u-first-run.md) | M6 kind U first run: the Stop-controlled rank-2 minor left turn carries 228.5 … 81.6 veh/h at `v_c` 200 … 1,000 (HCM 846 … 298); U-a and U-c miss at every level; the engine's follow-up headway is 13.7 s (HCM 3.3 s); summary, metadata and per-seed rows `m6-u-first-run-*` — 2026-11-13 | D542 |
| [m6-s2-green.md](m6-s2-green.md) | M6 S2 effective green: the engine carries 913 veh/h per 90/40/3 s approach (HCM 844), effective green 42.3 s, lost time 0.73 s (HCM 3 s); at its own green and capacity HCM `d1 + d2` lies within ±15 % of its delay at every S2-b/S2-a level; summary and metadata `m6-s2-green-*` — 2026-11-13 | D541 |
| [meso-benchmark-options.md](meso-benchmark-options.md) | Meso benchmark option sheet (M11.6a, 2026-10-22): published options for the Meso gate, no engine numbers | D302 |
| [macro-sheffi-benchmark.md](macro-sheffi-benchmark.md) | MA15 — Sheffi (1985) Table 5.4 as the Macro benchmark, 2026-10-22 | D294, D272 |
| [macro-run-procedures.md](macro-run-procedures.md) | How Visum and Aimsun organise a Macro run (web search), 2026-10-19 | D276 |
| [tampere-node-model.md](tampere-node-model.md) | M11.3 node model — Tampère et al. (2011) read against MESO_NETWORK §5, 2026-10-22 | D297, D292 |
| [utdf-real-exports.md](utdf-real-exports.md) | Real Synchro 10.1 and Vistro 2026 UTDF exports against the U0 assumptions (field names only) — 2026-11-03 | D386 |
| [yperman-ltm.md](yperman-ltm.md) | M11.3c link model — Yperman (2007) read against MESO_NETWORK §4–§6; Example 4.5 and §7.1 reproduced, 2026-10-22 | D298, D297 |
| [meso-signals.md](meso-signals.md) | M11.3d signals — averaged green from Tampère §5.2, Yperman §5.2.1 and HCM Eq. 19-1, 2026-10-22 | D299, D298 |
| [source-first-step.md](source-first-step.md) | Source first-step clearance — D108, M3.2.8a.1a | D108, D107 |
| [perception-motion.md](perception-motion.md) | M3.5 slice 2: look-ahead and multi-anticipation evidence — 2026-10-15 | D182 |
| [perception-discharge.md](perception-discharge.md) | M3.5 slice 5 — BA38 reaction-time discharge, raw-input manifests, paired seed/lane evidence — 2026-10-15 | D185, D184 |
| [perception-delay.md](perception-delay.md) | M3.5 slice 4 — reaction-time FIFO, safety, replay and performance — 2026-10-15 | D184, D179 |
| [perception-lane.md](perception-lane.md) | M3.5 slice 3: look-back, rear TTC and perceived lane-change evidence — 2026-10-15 | D183 |
| [windows-ui-red.md](windows-ui-red.md) | Main's Windows-only UI reds: rounding at the lane threshold, unbreakable Thai label word — 2026-10-16; a scrolled page wider than its panel a top button, a wrapped text's minimum, and Thai without libthai — 2026-10-18 | D195, D200, D205, D242, D243, D244, D245 |
| [lateral-perf.md](lateral-perf.md) | Switched-on engine round: lateral cost back inside LATERAL §11 — 2026-10-16 | D206, D209 |
| [lane-sharing-codec.md](lane-sharing-codec.md) | M3.8 slice 1: the three lane-sharing keys at schema 89, BA289 forcing first (codec and dialog), BA288 kept — 2026-12-03 | D748 |
| [lane-sharing-target.md](lane-sharing-target.md) | M3.8 slice 2: §4 in the tick, BA290–BA299 forcing first, three mutations caught, BA288 kept; the switched-on cost +50 % in a six-vehicle scene — 2026-12-03 | D749 |
| [motorcycle-lab.md](motorcycle-lab.md) | M3.8 slice 3: the motorcycle lab and the dialog's fields, BA300–BA305 forcing first; §4 amended (D752) from the lab's clamps; the clamps left are LATERAL §6's; the lab's cost +55.9 % — 2026-12-03 | D751, D752 |
| [lane-change-gap.md](lane-change-gap.md) | Mid-change gap loss: waiting at the line — 2026-10-16 | D208 |
| [straddler-leaders.md](straddler-leaders.md) | A straddler follows the other lane's leaders — 2026-10-16 | D210 |
| [lateral-run-audit.md](lateral-run-audit.md) | Lateral behaviour in product runs, switched on: invariants hold; a stuck straddler, waiting-changer clamps, swap lock — 2026-10-23 | D204, D208, D210 |
| [m26-long-waits.md](m26-long-waits.md) | The long m2.6 lane-change waits are signal-queue congestion that exists switched off too; lateral adds the crossing time and a modest tail — 2026-11-04 | D444–D448 |
| [lateral-start-filter.md](lateral-start-filter.md) | The start's target-lane filter reads the lane before a join at the window's end, as the target and the crossing do; product runs unchanged — 2026-11-04 | D448 |
| [weaving-lab.md](weaving-lab.md) | The weaving lab, off and on: lock-free through ×0.4; above it the weave end locks for good (BA183, open); two-entry weaves do not compile — 2026-11-04 | D449 |
| [weaving-lock.md](weaving-lock.md) | The weave-end lock (D450), its switched-on form, a change under way hiding the pair (D451) and the courtesy cycle (D452). Off: lock-free through ×0.8. On: through ×0.5, then 0–2 seeds of 10 per scene (D452). Product runs unchanged but for the lane-change lab — 2026-11-04 | D450, D451, D452 |
| [weaving-held-change.md](weaving-held-change.md) | A change under way that may not land claims nothing (D453). Switched on: one locked seed per scene at most at ×0.6–1.0, and the 237 s wait is gone. Off: identical. Product runs unchanged but for the lane-change lab on — 2026-11-04 | D453 |
| [weaving-yield-cap.md](weaving-yield-cap.md) | The yielding partner brakes up to `maxDecelerationCooperativeBraking` once the front one closes in (D454). On: one lock left from ×0.5 to ×1.0. Off ×1.0: 0/2/1. Product runs unchanged but for the lane-change lab on (−0.00005 s) — 2026-11-04 | D454 |
| [gap-seeking-follower.md](gap-seeking-follower.md) | Gap seeking slice 1: a follower opens a gap for a refused stub anywhere in its span, its swap partner excepted (D455). Lab delay on at ×0.8 roughly halves; locks at ×1.0 0/1/0 off and on; clamps on at ×1.0 7 → 23; product runs within 0.7 % — 2026-11-04 | D455 |
| [dead-end-second-obstacle.md](dead-end-second-obstacle.md) | A stub vehicle's dead end is a second obstacle, so a nearer leader no longer hides it (D456). Lab on at ×1.0: clamps 23 → 0; product runs within 0.1 % — 2026-11-04 | D456 |
| [lateral-lab.md](lateral-lab.md) | The lateral lab, seeds 42–51: four scenes switched on, no clamp, nothing unfinished; kerb-lane time share 45–49 % without the bias and 68–80 % with it — 2026-11-04 | D457 |
| [gap-seeking-changer.md](gap-seeking-changer.md) | Gap seeking slice 2: switched on, a refused changer falls back behind its blocker (D458). Lab on at ×1.0: delay 137/98/41 → 87/44/35 s and every vehicle served; switched off unchanged — 2026-11-04 | D458 |
| [w99-remaining-clamps.md](w99-remaining-clamps.md) | What W99's remaining clamps are: 93–96 % are amber holds from fixtures without `amberDeceleration` (also `line-stop-lab`); with the key, 0.25 and 1.2 per run; questions for the owner — 2026-12-02 | D726 |
| [w99-join-clamps.md](w99-join-clamps.md) | W99's join clamps on M2.6: the give-way rule reads only its 21 m conflict connector, shorter than its 3 s gap covers; a one-segment look-back measured (13 → 1); corrected by D731 (RULE_LOOKBACK §8) — 2026-12-02 | D730 |
| [w74-moving-floor.md](w74-moving-floor.md) | W74's 90 remaining M2.6 clamps (66 behind a restarting queue); LINE_APPROACH §10–§12 for W74 measured: clamps −90 %, headways unchanged, every project byte-identical; question for the owner — 2026-12-02 | D733 |
| [coarse-dt-clamps.md](coarse-dt-clamps.md) | The clamps at dt 0.5: W99 restarts behind a faster leader (§10's speed gate), W74 joins; §10 without the gate measured (W99 0.82 → 0.05 per run); question for the owner — 2026-12-02 | D735 |
| [w99-moving-leader-floor.md](w99-moving-leader-floor.md) | W99 behind a moving leader: D722's floor as a scratch variant, four-leg and M2.6 clamps −40 % and −45 %, headways unchanged to the fourth decimal; a proposal — 2026-12-02 | D723 |
| [weaving-moving-leader-clamps.md](weaving-moving-leader-clamps.md) | Weaving lab clamps: seed 48 no longer clamps; 3 in 320 runs remain, a follower braking into a slow-moving leader; options for the owner — 2026-12-02 | D721 |
| [weaving-two-entries.md](weaving-two-entries.md) | Two-entry weaves run: joined chains on a downstream Link, with a lead-in and a rear check over the feeding segments (D459); product runs byte-identical — 2026-11-04 | D459 |
| [lateral-refused-step-back.md](lateral-refused-step-back.md) | A body over the line whose move is blocked in 2D steps back (BA53 revised); product runs unchanged — 2026-11-04 | D447 |
| [lateral-swap-lock.md](lateral-swap-lock.md) | Audit Finding 3 fixed: a swapping pair's rear one yields while too close to accept the front one; lab changes over 8 s 36 → 27 — 2026-11-04 | D446 |
| [lateral-covered-sections.md](lateral-covered-sections.md) | Audit Finding 2 fixed: a covered lane is searched only on the section level with the front; m2.6 clamps switched on fall to the switched-off count — 2026-11-04 | D445 |
| [lateral-crossing-window.md](lateral-crossing-window.md) | Audit Finding 1 fixed: the start and the crossing share the target lane at the window end; a body stays in its lane on a side it cannot cross — 2026-11-03 | D444 |
| [ui-audit-fixes.md](ui-audit-fixes.md) | All 34 owner-requested UI/data/sizing fixes, regressions and reproduction — 2026-11-02 | D432 |
| [dialog-fit.md](dialog-fit.md) | Dialog heights against short screens; the behaviour editor needed 1378 px — 2026-10-23 | D318 |
| [curve-speed.md](curve-speed.md) | M3.6 slice 1: curve speed — 2026-10-17 | D211, D212, D213, D226 |
| [kerb-bias.md](kerb-bias.md) | M3.4 keep to the kerb lane, slice 1 — 2026-10-17 | D213, D215 |
| [lane-change-distance.md](lane-change-distance.md) | Overtaking on a long 3-lane route and where a lane that must leave is left (probe), and Vissim/SUMO/Aimsun sources for a lane-change distance — 2026-12-11 | D805 |
| [behaviour-key-exposure.md](behaviour-key-exposure.md) | Behaviour-key exposure: every level-4 key editable — 2026-10-17 | D217 |
| [commitment-deceleration.md](commitment-deceleration.md) | B-2: commitment deceleration at give-way lines — 2026-10-17 | D218, D219 |
| [merge-deceleration.md](merge-deceleration.md) | B-3: accepted deceleration for mandatory lane changes — 2026-10-17 | D220, D221 |
| [speed-decisions.md](speed-decisions.md) | B-6 slice 1: desired-speed decisions — 2026-10-17 | D222, D223, D227 |
| [give-way-stop.md](give-way-stop.md) | A feasible stop at a give-way line (M3.2.8a.1 slice) — 2026-10-18 | D239, D240 |
| [join-anticipation.md](join-anticipation.md) | M3.2.8a.1b: anticipation across a join, eight prototype variants measured; the off-by-default switch implemented — 2026-10-19 | D253, D255 |
| [line-approach.md](line-approach.md) | M3.2.8a.1c: stopping cleanly at a line and behind a hard stop, eleven prototype variants measured; the switch implemented — 2026-10-19 | D256, D258 |
| [line-approach-other-programs.md](line-approach-other-programs.md) | Approaching and stopping at a give-way line in Vissim, SUMO and Aimsun against MULTRA: visibility, stop dwell, impatience; choices V/D/I for the owner — 2026-11-20 | D596 |
| [realism-gaps-vissim-sumo-aimsun.md](realism-gaps-vissim-sumo-aimsun.md) | What Vissim, SUMO and Aimsun model that MULTRA lacks, ordered for M0 first: start-up delay at green (M0's lost time 0.89 s against HCM 2.0 s), speed-dependent acceleration, stuck vehicles, lane-change cooperation — 2026-11-20 | D607 |
| [merge-clamps.md](merge-clamps.md) | M3.2.8a.1: M2.6's 41 clamps traced and seven options measured with temporary prototypes — 2026-10-18 | D249, D251, D252 |
| [red-running.md](red-running.md) | B-9: red-light running share — 2026-10-18; M2.6's added clamps traced; the owner's answers measured | D237, D238, D241, D247 |
| [driver-factor-spread.md](driver-factor-spread.md) | B-4: driver-factor spread — 2026-10-18 | D235, D236 |
| [lane-preference.md](lane-preference.md) | B-7: lane preference by vehicle type — 2026-10-17 | D233, D234 |
| [stop-dwell.md](stop-dwell.md) | B-8: Stop dwell time — 2026-10-17 | D230, D231 |
| [give-way-line-clamps.md](give-way-line-clamps.md) | Give-way line clamps traced: a slow move-off meets a closing gap — 2026-10-17 | D232, D69, D105 |
| [speed-distribution.md](speed-distribution.md) | B-5: desired-speed distribution curve — 2026-10-17 | D228, D229 |
| [reduced-speed-areas.md](reduced-speed-areas.md) | B-6 slice 2: reduced-speed areas — 2026-10-17 | D224, D225 |
| [lane-swap.md](lane-swap.md) | Swapping pair at shared dead ends: the rear one yields — 2026-10-16 | D207 |
| [lane-change-duration.md](lane-change-duration.md) | M3.4 slice 1: lane-change duration evidence — 2026-10-16 | D204, D206 |
| [lane-change-time-sources.md](lane-change-time-sources.md) | Lane-change time and angle: sources (NHTSA 2004, SUMO) for the owner's K item 11 review — 2026-12-17 | D833 |
| [lateral-display.md](lateral-display.md) | M3.7 slice 4: lateral display evidence — 2026-10-16 | D180, D203 |
| [lateral-zones.md](lateral-zones.md) | M3.7 slice 3b: zone occupancy by span evidence — 2026-10-16 | D188, D202 |
| [lateral-motion.md](lateral-motion.md) | M3.7 slice 3a: lateral motion, admission and crossing evidence — 2026-10-15 | D180, D189 |
| [lateral-spans.md](lateral-spans.md) | M3.7 slice 2: lateral spans and predicates evidence — 2026-10-15 | D180, D188 |
| [lateral-codec.md](lateral-codec.md) | M3.7 slice 1: lateral codec and cross-section compile evidence — 2026-10-15 | D180, D187 |
| [perception-codec.md](perception-codec.md) | M3.5 slice 1: perception codec evidence — 2026-10-15 | D179, D181 |
| [w74-clamps.md](w74-clamps.md) | M3.3.3a: where the extra W74 safety clamps come from — 2026-10-08 | — |
| [w74-codec.md](w74-codec.md) | M3.3.3a W74 schema-25 codec evidence — 2026-10-08 | D135, D136 |
| [w74-composition.md](w74-composition.md) | M3.3.3a W74 composition evidence — 2026-10-08 | D137, D138 |
| [vissim-branching-review.md](vissim-branching-review.md) | Vissim's manual on branching conflict areas: red-red, original order, gap attributes Merge/Crossing only, visibility with no printed default — 2026-11-23 | D624, D623 |
| [w74-discharge.md](w74-discharge.md) | M3.3.3a BA27: W74 queue-discharge timestep sensitivity — 2026-10-08 | — |
| [w74-preset.md](w74-preset.md) | M3.3.3a: a cited, uncalibrated `w74` preset and its discharge and clamps — 2026-10-15 | D176 |
| [w74-pure-function.md](w74-pure-function.md) | M3.3.3a W74 pure-function evidence — 2026-10-08 | D135 |
| [w74-traits.md](w74-traits.md) | M3.3.3a W74 driver-trait evidence — 2026-10-08 | D136, D137 |
| [signal-actuation.md](signal-actuation.md) | M4.1 slice A1: rows ACT1–ACT15 forced first, HCM Eq. 31-10 as a check, four mutations caught, shipped projects unchanged, +0.24 %; slice A2: rows ACT16–ACT29, a study-area fault found and fixed; slice A3: rows ACT30–ACT39, six mutations; slice A4: rows ACT40–ACT44, five mutations — 2026-12-22 | D853, D854, D855, D856 |
| [ui-review-2026-12-23.md](ui-review-2026-12-23.md) | A run that grew the window and a panel that could not be made shorter: cause, fix, tests; the UI review's eight findings, fixed, and Properties as folding headings — 2026-12-23 | D862, D863 |
| [l2-timing-sheet.md](l2-timing-sheet.md) | A real eight-phase timing sheet for the M4 gate: source, values, what MULTRA has no setting for — 2026-12-23 | D867 |
| [node-analysis-actuated.md](node-analysis-actuated.md) | The eight-phase example by HCM 7 average phase durations beside its Micro run: delay and green share at three demands — 2026-12-24 | D875 |
| [w99-cc1-draw.md](w99-cc1-draw.md) | M3.3.3b W99 CC1 per-driver share u(16), the curve rule and composition (BA234–BA236) — 2026-11-24 | D647 |
| [w99-composition.md](w99-composition.md) | M3.3.3b W99 composed into the tick (BA226, BA230, BA232) — 2026-11-24 | D642 |
| [w99-traits.md](w99-traits.md) | M3.3.3b W99 driver trait `zW` (BA229) — 2026-11-24 | D641 |
| [windows-session-check-2026-10-02.md](windows-session-check-2026-10-02.md) | Windows session check of the owner's items — 2026-10-02 | — |
