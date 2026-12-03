# Motorcycle values: sources read (M3.8 slice 4, D754)

Contract: [MOTORCYCLES §7](../reference/MOTORCYCLES.md#7-values). Owner: "ทำงานถัดไป" (2026-12-03), NEXT's next item
after D753: cited values. Nothing here ships a value.

## Minh, Sano and Matsumoto (2005), read in full

Minh, C. C., Sano, K., Matsumoto, S. (2005). Characteristics of passing and paired riding maneuvers of motorcycle.
*Journal of the Eastern Asia Society for Transportation Studies* 6, 186–197. Free on J-STAGE (host allowed on the
session's environment for this read).

- **Sites (p. 189):** Hanoi, two sections, 4 h each on 20 and 22 April 2004, 80 samples per manoeuvre per site.
  Location 1, Cau Giay: an exclusive motorcycle lane of 3.75 m. Location 2, Kham Thien: a two-lane undivided street,
  lane width 5.54 m. Video at 10 frames/s, positions every 0.2 s (p. 189).
- **Only motorcycles with motorcycles:** passing is defined between two motorcycles (Figure 2, p. 190); nothing on
  riders beside cars.

| Figure (centre to centre) | Location 1 (exclusive lane) | Location 2 (undivided) | Where |
|---|---|---|---|
| Lateral distance while passing, mean (min–max, SD) | 1.93 m (1.51–2.47, 0.22) | 1.50 m (1.22–1.78, 0.12) | Table 2, p. 192 |
| Its regression on the passed speed `V` (km/h) | `L = 0.05 V + 0.44`, R² 0.38 | `L = 0.03 V + 0.38`, R² 0.49 | Eq. 3–4, p. 192 |
| Lateral distance riding in pairs, mean (min–max, SD) | 1.89 m (1.69–2.18, 0.11) | 1.10 m (0.93–1.58, 0.14) | Table 5, p. 195 |
| Its regression on the pair's mean speed | `L = 0.03 V + 1.03`, R² 0.46 | `L = 0.02 V + 0.37`, R² 0.46 | Eq. 9–10, p. 195 |
| Passed / passing speed, mean | 19.4 / 25.7 km/h | 17.4 / 28.8 km/h | Table 1, p. 191 |
| Pair's speed difference, mean (max) | 1.03 (3.09) km/h | 0.90 (2.80) km/h | Table 4, p. 195 |

**What it can and cannot give MULTRA:**
- **Not `lateralMinDistanceStanding` / `…At50` as they stand.** Those are body-edge clearances to any vehicle
  (LATERAL §6). The paper gives centre-to-centre spacing between two motorcycles, with no body width, and only at
  12.5–38.7 km/h (Table 1): nothing at rest, nothing at 50 km/h. Turning it into a clearance needs a width the paper
  does not give, and an extrapolation it does not support. The authors call R² below 0.5 a limit (p. 197).
- **Nothing for `filterBelowSpeed`, `filterStartGap` or `desiredLateralPosition`,** and nothing on riders beside cars,
  which is what §4 reads in a queue.
- **Usable as a check:** two riders abreast in a lane (MOTORCYCLE_LAB scene 2) could be compared with Table 5's
  1.10 m on an undivided street, once a body width is declared. Not done: the lab's values are placeholders.

## Other candidates (not read)

| Source | Status 2026-12-03 |
|---|---|
| Lee, T.-C., Polak, J. W., Bell, M. G. H.: a two-dimensional kinematic model of motorcyclists following in mixed traffic, and Lee's thesis behind it | Most relevant (riders beside cars, filtering). Listed on napier-repository.worktribe.com and napier.ac.uk; not allowed on the session's network |
| Lee, Polak, Bell, Wigan (2010), WCTR Lisbon, PCU values at the start of green | Abstract only at wctrs-society.com (not allowed) |
| Lee, Wong (2016), *Physica A* 461 | Subscribers only; a repository record at NYCU, full text unconfirmed |
| Powell (2000), *Transportation Research Part A* 34(7) | Subscribers only. Its title is "…incorporating an amended first order macroscopic approach", not the one §7 gave |

The owner decides where the values come from (OWNER_SITTING item 59).

## After item 59 (a) (D755)

Owner: "ตามแนะนำ" (item 59, option (a)). Hosts added to the session's environment: Napier's repository, Imperial's
Spiral, Nagaoka's repository and its file store.
- **Napier's repository** answers automated clients with a browser challenge; the session does not get round it, so
  Lee, Polak and Bell's papers there stay unread.
- **Spiral** has no record of Lee's 2007 thesis (searched by title and authors).
- **Read instead:** a thesis from Nagaoka (Sano's group, as Minh 2005), which led to Wong, Lee and Chen (2016), Lee's
  own group, on J-STAGE.

### Wong, Lee and Chen (2016), read in full

Wong, K. I., Lee, T.-C., Chen, Y.-Y. (2016). Traffic characteristics of mixed traffic flows in urban arterials.
*Asian Transport Studies* 4(2), 379–391.
- **Site (p. 382):** Zhongxiao East Road Section 4, Taipei; 150 m of a four-lane arterial between two signals; drone
  video, 13 clips, 120 min, trajectories at 1 s; 1,654 vehicles. Table 2 (p. 383) gives 3,004 motorcycles, 33.9 %.
- **`d_LF` (Figure 4, p. 383):** "the lateral spacing between the subject vehicle and the vehicle LF beside the
  subject vehicle", any vehicle type. The paper does not say edge or centre. The session reads it as body edge to
  body edge, because cars in adjacent lanes keep a mode of 1.75–2 m (p. 388), far below a lane's width centre to
  centre. That is an inference.
- **Figure 11 (p. 389), motorcycles, by the subject's speed:** printed statistics, and the 5th and 10th percentiles
  read by the session from the bars' pixels.
  - **Reading:** a 400 dpi render, bin [0.25 k, 0.25 k + 0.25) drawn centred at 0.25 k. Every band's tallest bin
    equals its printed mode interval, and the bars sum to 100–102 %, so a reading is good to about ±0.05 m.

| Speed | N | Mean | Median | SD | Mode interval | P5 (read) | P10 (read) |
|---|---|---|---|---|---|---|---|
| below 20 km/h | 3,926 | 1.68 | 1.47 | 1.06 | 0.75–1 | 0.36 | 0.55 |
| 20–40 km/h | 11,083 | 1.73 | 1.56 | 0.97 | 1–1.25 | 0.51 | 0.71 |
| 40–60 km/h | 5,168 | 1.91 | 1.79 | 0.96 | 1.5–1.75 | 0.60 | 0.82 |
| above 60 km/h | 435 | 2.02 | 1.97 | 0.94 | 2–2.25 | 0.67 | 0.93 |

- **Cars (the same figure):** mean 1.78 / 1.77 / 1.92 / 2.01 m, mode 1.75–2 m below 40 km/h (p. 388).
- **Also (p. 386):** riders do not keep to a lane's centre; most use lane 3 of 4 and avoid the bus-stop lane.
  That says nothing on a position inside a lane, so `desiredLateralPosition` has no source.
- **Not given:** a body width, a lateral speed, any filtering threshold.

### Thesis, Nagaoka (2020), the parts read

*Development of Microscopic Simulation Model for Heterogeneous Traffic at Roundabout*, doctoral dissertation, Nagaoka
University of Technology (Sano's group), 2020. Ho Chi Minh City roundabout, mean speed 3.61 m/s.
- **§3.5.5 (pp. 70–72), Figure 3.20:** a two-wheeler keeps a clear oval around it whose size grows with speed. Its lateral
  size is given as 1.5 m and independent of speed, measured from middle-front points. Not a clearance MULTRA can use.
- **§4.5.1 (p. 90):** the thesis's own repulsion model uses a two-wheeler of 1.9 m × 0.7 m ("Vehicle size: dx = 1.9m,
  dy = 0.7m"). That is a model input in that work, not a measurement.
- **Lateral speed:** only a turning-angle rate against speed at a roundabout (§3.5.2). A lateral speed from it would
  be the session's derivation.

### What a preset could be (OWNER_SITTING item 60)

- **LATERAL §6's clearances for a rider:** `lateralMinDistanceStanding` and `lateralMinDistanceAt50` are a minimum
  kept to any body, so the lower tail of Figure 11 fits them better than its mean or mode. P5: 0.36 m below 20 km/h
  and 0.60 m at 40–60 km/h.
  - **Fits filtering:** a 0.8 m body then needs 1.52 m between two queues. The source says riders "may filter
    through the lateral spaces between two cars" (p. 388). P10 (0.55 m) would need 1.9 m and forbid it between two
    1.8 m cars in 3.5 m lanes.
- **No source yet** for `maxLateralSpeed` (LATERAL §9 needs it with the two clearances), `filterBelowSpeed`,
  `filterStartGap` or `desiredLateralPosition`.

## After item 60 (a) (D756): looking for `maxLateralSpeed` and the filtering keys

Owner: "ตามแนะนำ" (item 60, option (a)): the clearances 0.36 / 0.60 m are taken, flagged uncertain; nothing ships
until `maxLateralSpeed` has a source. Searched again; two open arXiv papers read.

### Agrawal, Asaithambi, Kanagaraj, Treiber, Okhrin, Kumaraa (2026), read for lateral speed and size

*Beyond Lanes: Traffic flow dynamics in disordered conditions based on high-resolution trajectory data.* arXiv
2608.00602 (preprint submitted to Elsevier).
- **Site (p. 5):** Anna Salai, Saidapet, Chennai; a six-lane divided arterial, about 550 m; UAV swarm, 36 min on
  26 June 2023; positions at 0.04 s from bounding-box centres; about 5,891 vehicles, free flow to heavy congestion.
- **Two-wheelers' size (pp. 26, 29, Table 3):** median length 2.01 m, median width 0.73 m (mean 0.74 m).
- **Lateral speed:**
  - **At low density (p. 14, Figure 8c):** "lateral velocities span approximately −0.3 m/s to 0.6 m/s". This is the
    whole stream, more so where two-wheelers are many.
  - **In congestion (p. 28, Figure 18d):** two-wheelers' lateral speed has median near 0, standard deviation
    0.25 m/s, and "a 90th percentile value approaching 0.30 m/s". Cars' standard deviation is 0.09 m/s. The violin's
    tails reach about ±2 m/s, unexplained.
- **Not given:** a maximum or a high percentile of lateral speed, or any filtering threshold.

### Anagnostopoulos et al. (2022), arXiv 2210.14022, skimmed

A hybrid social-force model of cars and motorcycles from Athens drone video. Motorcycles "percolate forward by
filtering through the free space between the standing cars" (p. 6), but the model's parameters are its own (Table 1:
motorcycles as discs of r = 0.5 m) and nothing measures a lateral speed or a filtering threshold.

### What `maxLateralSpeed` could be (OWNER_SITTING item 61)

MULTRA's `maxLateralSpeed` caps a move sideways (LATERAL §6), so it wants an upper bound, not a typical speed.
- **0.6 m/s:** the upper end of the low-density span (Figure 8c). The closest to a bound, but it describes the whole
  stream, not riders alone.
- **0.30 m/s:** riders' P90 in congestion. A typical speed, not a bound. At 0.3 m/s a rider needs 3 s to move 0.9 m
  sideways.
- The filtering keys and `desiredLateralPosition` still have no source.
- **Also available:** the catalog's `motorcycle` type is 2.1 m × 0.8 m (`data/vehicle-types/motorcycle.json`), while
  this source measures 2.01 m × 0.73 m (medians). That is a separate change.

## After item 61 (a) (D757): the cited rider preset

Owner: "ตามแนะนำ" (item 61, option (a)). Preset:
[`rider-lateral-cited.json`](../../data/driver-behaviour/presets/rider-lateral-cited.json), SHA-256
`a254ba7ae19afd5b763d40e242d8af650d163024cb2c7fbf9cee6f33303604b1`. Uncalibrated, not validated, flagged uncertain;
not loaded into projects (D176): copy it into a project's library to use it.

| Keys | Value | Source |
|---|---|---|
| `lateralMinDistanceStanding` | 0.36 m | Wong, Lee and Chen (2016) Figure 11, P5 below 20 km/h, read from the bars (item 60) |
| `lateralMinDistanceAt50` | 0.60 m | The same, P5 at 40–60 km/h (item 60) |
| `maxLateralSpeed` | 0.6 m/s | Agrawal et al. (2026) Figure 8c, the upper end of the stream's lateral speeds at low density (item 61) |
| The `w74` keys | as `w74-sumo-defaults.json` | SUMO's defaults ([w74-preset](w74-preset.md)); a car's, not measured on riders |

- **Why `w74`:** a preset is a whole behaviour, and the only cited longitudinal values in `data/` are SUMO's
  (D176). The prototype's `default.json` values cite nothing (D178). No source read gives a rider's
  following parameters, so the longitudinal half is a car's, and is flagged as such.
- **Left out:** `filterBelowSpeed`, `filterStartGap`, `desiredLateralPosition` (no source). Without them a rider
  keeps LATERAL §6's clearances but does not filter (MOTORCYCLES §4).
- **Test:** `lateralcodec.the_cited_rider_preset_is_valid_and_not_in_the_auto_loaded_catalog`.

### The motorcycle lab with the cited lateral values (a probe, not shipped)

The lab's rider behaviour with its three LATERAL §9 placeholders (0.2 / 0.5 m, 1.0 m/s) replaced by the cited ones
(0.36 / 0.60 m, 0.6 m/s), filtering keys kept as the lab's placeholders. Each scene alone, 900 s, seeds 42–51 summed,
with BA301's counts. A scratch test, removed after the run; the lab's file is unchanged.

| Scene | Values | Departed = arrived | Clamps | Removed | Overlap | Rider-ticks | Sharing ticks | Kerb ticks |
|---|---|---|---|---|---|---|---|---|
| 1, queue | lab | 2,477 | 325 | 0 | no | 589,197 | 33,216 | 395,627 |
| 1, queue | cited | 2,477 | 406 | 0 | no | 594,227 | 22,913 | 390,079 |
| 2, wide lane | lab | 1,226 | 113 | 0 | no | 310,627 | 21,164 | 195,313 |
| 2, wide lane | cited | 1,226 | 145 | 0 | no | 314,202 | 18,620 | 179,854 |
| 3, kerb | lab | 1,226 | 0 | 0 | no | 421,125 | 0 | 258,245 |
| 3, kerb | cited | 1,226 | 0 | 0 | no | 421,062 | 0 | 258,915 |

- Every vehicle arrives, none is removed, no body overlaps. Riders beside a car in one lane drop by 31 % (scene 1)
  and 12 % (scene 2): wider clearances and a slower sideways rate leave fewer gaps a rider can take.
- Safety clamps rise by 25 % and 28 %. That is MOTORCYCLE_LAB §4's known limit (a body beside a rider enters its
  band as `dLat` grows with speed), now with a larger `dLat`. Not a validation of anything.

## Searching further (D758): the filtering keys and a rider's following

Owner: "หาต่อ" (2026-12-03), after D757. Hosts for Hindawi, Wiley and MDPI added to the session's environment; all
three answer automated clients with a bot challenge or "Access Denied", which the session does not get round.

### Minh, Sano and Nguyen (2007), read in full

Minh, C. C., Sano, K., Nguyen, C. Y. (2007). Acceleration and deceleration models of motorcycle at signalized
intersections. *JEASTS* 7, 2396–2411 (J-STAGE). Three signalised approaches in Hanoi and Ho Chi Minh City, video at
0.2 s, November 2004 and January 2005, non-congested; queues of 25–43 m (p. 2402).
- **Reaction time (§4.3, p. 2404, Figure 4):** lognormal, mean **0.79 s**, standard deviation 0.24 s, 100 riders;
  "smaller than those of passenger cars". MULTRA's `reactionTime` (PERCEPTION §5) is one value per behaviour, so the
  mean is the candidate.
- **Longitudinal threshold distance (§2.2 and Eq. 18, p. 2404):** the distance to the leader or stop line "at which a
  motorcyclist starts an action to change the speed", and in §4.2 "to decelerate or to change the direction".
  `S = 4.590 · V^0.530 / a^0.092 × 1.118^δp × 1.018^δg` (V in m/s, a the deceleration in m/s², δ for a pillion and a
  female rider). At the paper's own desired speed for a lone male rider, 8.585 m/s (Eq. 27), S is 14.3 m at
  a = 1 m/s² and 13.5 m at 2 m/s²; at 5 m/s, 10.8 / 10.1 m. That is the nearest to `filterStartGap` found, but it is
  the session's evaluation, and the paper's threshold starts any action, not filtering only.
- **Not mappable:** the acceleration models (Eq. 20, 25, 28) are GM-type stimulus–response forms, not W74's or the
  prototype's keys. Desired speed 8.585 m/s is a vehicle type's range in MULTRA, not a behaviour key. The paper sets
  aside "the zig-zag maneuverability of motorcycles in queues" (p. 2397).

### Rongviriyapanich, Rongviriyapanish and Sompakdee (2010), read in full

*Microscopic simulation for modeling effects of motorcycles on traffic operations at signalized intersection.* JEASTS
8, 1714–1721. Chan-Nontri intersection, Bangkok, 197 cycles. Each motorcycle in the queue adds about 0.21–0.25 s of
start-up lost time (Figure 2); saturation headway is unchanged (1.88 vs 1.89 s). Their simulator's rules are
assumptions, not measurements: riders "move in the waiting queue of other traffic at constant speed of 20 km/h", up
to three abreast (p. 1718). Not a `filterBelowSpeed`.

### Treiber and Chaudhari (2023), arXiv 2310.16816, skimmed

On pNEUMA's Athens data, "motorcyclists generally make use of the space between the lanes … to overtake the larger
vehicles" and accumulate behind the stop line (p. 7, Figures 2–4). The histogram has no printed values, and
"between the lanes" is not one of `desiredLateralPosition`'s values.

### Not read

- **Promraksa, Satiennam, Satiennam and Kronprasert (2022),** *Lane-filtering behavior of motorcycle riders at
  signalized urban intersections*, *Journal of Advanced Transportation*, doi 10.1155/2022/5662117. Open access; Khon
  Kaen, thirty riders on an instrumented motorcycle. Its search listing defines filtering as riding at 5–30 km/h
  between vehicles "less than 30 km/h", and reports lateral clearances by vehicle type. Wiley and Hindawi refuse the
  session's client, so no value from it is used. **The most direct source for `filterBelowSpeed` found.**
- **Wichitphongsa et al. (2025),** *Infrastructures* 10(4), 97: lane-filtering rates at 12 signals in Chiang Mai,
  modelled in Vissim. MDPI refuses the session's client.
- **Minh, Sano, Matsumoto (2012),** *Journal of Advanced Transportation*, doi 10.1002/atr.144: maneuvers in queues,
  with a threshold distance. Subscribers only.

### What could be taken (OWNER_SITTING item 62)

- `reactionTime` 0.79 s on the rider preset, from Minh et al. (2007).
- `filterStartGap` about 14 m from Eq. 18, flagged as the session's evaluation. MOTORCYCLES §9 needs it with
  `filterBelowSpeed` (BA289), which has no source read, so it cannot ship alone.

## After item 62 (a) (D759): the rider preset's reaction time

Owner: "ตามแนะนำ" (item 62, option (a)). `rider-lateral-cited.json` gains `reactionTime` 0.79 s, the mean of Minh,
Sano and Nguyen (2007) §4.3, flagged uncertain. New SHA-256
`208b7b01a08540851334984c72cca2864fbe88d78e4e28faf70abd17e0679bba` (D757's
`a254ba7a…` is superseded). PERCEPTION §5 quantises it to ticks: 8 at dt 0.1 s, 3 at 0.25 s, 2 at 0.5 s. The test
`lateralcodec.the_cited_rider_preset_is_valid_and_not_in_the_auto_loaded_catalog` checks the value. No run of the
preset is recorded: it is not loaded, and the motorcycle lab's rider is a prototype behaviour.

**Waiting on the owner:** Promraksa et al. (2022)'s PDF, for `filterBelowSpeed`.

## Promraksa et al. (2022), read in full (D760)

The owner attached the PDF (item 62 (a)). Promraksa, T., Satiennam, T., Satiennam, W., Kronprasert, N. (2022).
Lane-filtering behavior of motorcycle riders at signalized urban intersections. *Journal of Advanced Transportation*
2022, 5662117 (CC BY).
- **Site and method (pp. 3–4):** Khon Kaen University's three-leg signal, the eastbound approach: two 3 m lanes, 100 m
  from the stop bar (its longest queue). One instrumented Honda Wave 110 (W 709 mm × L 1,919 mm), a lidar beside the
  rider and a Hall-effect speed sensor, logged each second. Thirty student riders (half female, 20–23 years), one peak
  hour each; 11,701 filtering seconds over 14.4 km. Riders "may have been ridden slightly more carefully than usual"
  on an unfamiliar motorcycle (p. 10).
- **Definition (pp. 1–2):** filtering is riding "at a low speed (5–30 km/h) between two lanes of stationary or
  slow-moving vehicles (less than 30 km/h)" in the same direction; riding beside the kerb or parked vehicles is
  excluded. The 30 km/h follows Australian states' rules (p. 2). It is the authors' definition, used to select
  data, not a threshold they measured.
- **Filtering speed (Table 7, p. 9):** mean 13.0 km/h, SD 3.0, min 7.4 and max 19.9 (its "Average" row), 85th percentile
  17.4 km/h. Slightly faster beside moving vehicles (14.4) than stopped ones (13.0).
- **Lateral clearance (Table 6, p. 9),** edge of the motorcycle to the vehicle beside: per-second mean 64.3 cm overall;
  beside stopped vehicles 65.8 cm (min 14.4, SD 31.3), beside moving ones 85.6 cm (min 44.1, SD 20.9); beside cars
  71.0 cm, motorcycles 61.4 cm, trucks and buses 104.0 cm. 8.6 % of seconds are below 25 cm, 24.6 % below 50 cm.
- **Model (Table 8):** clearance (cm) rises 5.12 cm per km/h of the rider's speed and 6.9 cm beside a moving
  vehicle; 43.9 cm more beside a truck or bus. R² 0.70.
- **Not given:** where in a queue riders start filtering (a distance to the leader), a lateral speed, a lane position.

### What it gives MULTRA (OWNER_SITTING item 63)

- **`filterBelowSpeed`:** 30 km/h = 8.3333 m/s, the paper's bound on a "slow-moving" vehicle beside which riders
  filter. A definition with a legal origin, not a measured threshold.
- **`filterStartGap`:** still only Minh et al. (2007) Eq. 18's ~14 m (the session's evaluation, D758).
- **A check on D756's clearances, not a change:** filtering riders keep 65.8 cm on average beside stopped vehicles,
  with a quarter of seconds below 50 cm. The preset's 0.36 m standing clearance sits inside that spread.
- **Body size:** the test motorcycle is 0.709 × 1.919 m, close to Agrawal et al.'s 0.73 × 2.01 m medians; the
  catalog's 0.8 × 2.1 m is noted again, not changed.

### The motorcycle lab with cited filtering keys (a probe, not shipped)

The lab's rider with the preset's lateral keys (0.36 / 0.60 m, 0.6 m/s) in both rows; the second row also takes
`filterBelowSpeed` 8.3333 m/s and `filterStartGap` 14 m in place of the lab's 5 m/s and 30 m (the lab's
`desiredLateralPosition` kerb kept). Each scene alone, 900 s, seeds 42–51 summed; a scratch test, removed after.

| Scene | Filtering keys | Departed = arrived | Clamps | Removed | Overlap | Sharing ticks | Kerb ticks |
|---|---|---|---|---|---|---|---|
| 1, queue | lab (5 m/s, 30 m) | 2,477 | 406 | 0 | no | 22,913 | 390,079 |
| 1, queue | cited (8.33 m/s, 14 m) | 2,477 | 396 | 0 | no | 21,644 | 476,157 |
| 2, wide lane | lab | 1,226 | 145 | 0 | no | 18,620 | 179,854 |
| 2, wide lane | cited | 1,226 | 116 | 0 | no | 16,491 | 256,352 |
| 3, kerb | lab | 1,226 | 0 | 0 | no | 0 | 258,915 |
| 3, kerb | cited | 1,226 | 0 | 0 | no | 0 | 413,734 |

Every vehicle arrives, none removed, no overlap. A shorter start gap means riders seek later and settle at the kerb
longer; sharing beside a car drops 6 % and 11 %; clamps fall 2 % and 20 %.

## After item 63 (a) (D761): the rider preset filters

Owner: "ตามแนะนำ" (item 63, option (a)). `rider-lateral-cited.json` gains the two filtering keys, flagged uncertain.
New SHA-256 `2d818286a47216d6857da5e1781cfd6b44da884c25796cf401c669cbf8faa3aa` (D757's and D759's hashes are
superseded). Not loaded into projects (D176).

| Key | Value | Source |
|---|---|---|
| `lateralMinDistanceStanding` | 0.36 m | Wong, Lee and Chen (2016) Figure 11, P5 below 20 km/h (item 60) |
| `lateralMinDistanceAt50` | 0.60 m | The same, P5 at 40–60 km/h (item 60) |
| `maxLateralSpeed` | 0.6 m/s | Agrawal et al. (2026) Figure 8c (item 61) |
| `reactionTime` | 0.79 s | Minh, Sano and Nguyen (2007) §4.3, the mean (item 62) |
| `filterBelowSpeed` | 8.3333 m/s (30 km/h) | Promraksa et al. (2022), its definition of a slow vehicle beside a filtering rider (item 63) |
| `filterStartGap` | 14 m | Minh, Sano and Nguyen (2007) Eq. 18 at their desired speed, the session's evaluation (item 63) |
| The `w74` keys | SUMO's defaults | A car's ([w74-preset](w74-preset.md)) |

No `desiredLateralPosition`: no source gives a rider's position in a lane. The lab probe with the lateral and
filtering values is in D760's section. The test checks every value above.
