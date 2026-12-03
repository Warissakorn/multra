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
