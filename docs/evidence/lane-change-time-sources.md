# Lane-change time and angle: sources — 2026-12-17

Gathered for K item 11 (owner on #188: "อยากทบทวนเรื่องความเร็วการเปลี่ยนเลน และองศาการเลี้ยวที่ให้เปลี่ยนเลน"), D833.
No value is adopted here; the owner chooses (D178).

## What MULTRA does today

- Shipped data has the lateral switch off: the engine moves a changer to its new lane in one tick.
- The display slides the car over `L = 3 · max(v, 5 m/s)` metres with a quintic blend
  ([VEHICLE_POSE](../reference/VEHICLE_POSE.md), "Continuous lane-change guide"). The 3 s and the 5 m/s
  floor are display assumptions from D102, with no source.
- No angle is a parameter: the drawn heading follows the blended path. The path's steepest slope across a
  3.5 m lane is `atan(1.875 · 3.5 / L)` (the quintic's peak slope is 1.875 times its mean).
- With the lateral switch on ([LANE_CHANGE_DURATION](../reference/LANE_CHANGE_DURATION.md)), a change lasts
  `w / maxLateralSpeed`; no value is shipped.

## Sources

- **Lee, Olsen and Wierwille (2004)**, *A Comprehensive Examination of Naturalistic Lane-Changes*, NHTSA
  DOT HS 809 702 ([ROSA P](https://rosap.ntl.bts.gov/view/dot/4191)). The report covers 8,667 lane changes
  over 23,949 miles. Duration runs from the vehicle's leave (begin) synch to its settled (end) synch, in
  tenths of a second.
  - The mean of all lane changes is 9.07 s. The 83 % that were single lane changes have a mean of
    **6.28 s**.
  - Its Table 1.2 collects earlier sources:
    - Worrall and Bullen (1970): median 3.2 s, range 2.3–4.1 s, "underestimated due to resolution".
    - Finnegan and Green (1990): median 6.3 s.
    - Tijerina et al. (1997): mean 5.0 s on city streets and 5.8 s on highways.
    - Hetrick (1997): mode 6.0 s.
    - Hanowski et al. (2000a): mean 4.8 s from the lane-line crossing, about 6.0 s with the head added.
  - Steering wheel angle (Tables 4.9–4.10, about 8° mean at the start) is a wheel angle at t0, noisy, and
    "not a sensitive measure". It gives no vehicle heading, so it cannot set the drawn angle.
- **SUMO** ([vehicle types](https://sumo.dlr.de/docs/Definition_of_Vehicles%2C_Vehicle_Types%2C_and_Routes.html),
  [sublane model](https://sumo.dlr.de/docs/Simulation/SublaneModel.html)): `maxSpeedLat` defaults to 1.0 m/s,
  about 3.5 s across a 3.5 m lane. `--lanechange.duration` sets a constant-lateral-speed change time. These
  are model defaults, not measurements.

## The drawn path's steepest angle across a 3.5 m lane (computed)

| Speed | Today (3 s, floor 5 m/s) | 6.28 s, floor 5 m/s | 6.28 s, no floor |
|---|---|---|---|
| 7 km/h | 15 m, 23.6° | 31 m, 11.8° | 13 m, 27.6° |
| 18 km/h | 15 m, 23.6° | 31 m, 11.8° | 31 m, 11.8° |
| 30 km/h | 25 m, 14.7° | 52 m, 7.2° | 52 m, 7.2° |
| 50 km/h | 42 m, 8.9° | 87 m, 4.3° | 87 m, 4.3° |
| 80 km/h | 67 m, 5.6° | 139 m, 2.7° | 139 m, 2.7° |
| 100 km/h | 83 m, 4.5° | 175 m, 2.2° | 175 m, 2.2° |

The angle is the guide's (the front's path). The body's heading lags it slightly, because the rear axle rolls
on the guide.

## Review of the display-only option (same day)

- Lee et al. define a lane change from "the point that the vehicle first moved laterally" to "settled in the
  destination lane" (p. ii), the span the display's blend covers. The data were collected on interstate and
  highway routes, so 6.28 s is a highway figure; Tijerina et al. give 5.0 s on city streets.
- The engine still moves a changer to its new lane in one tick, and the scalar station stays authoritative
  ([VEHICLE_POSE](../reference/VEHICLE_POSE.md)). A longer display blend widens the stretch over which the
  drawn car lags the engine's lane: the gap that [LANE_CHANGE_DURATION](../reference/LANE_CHANGE_DURATION.md)
  §1 names. No drawn-overlap measurement has been made yet.
- In `k11-lane-change-lab-keys-on` (seeds 42–46: 4,005 changes, 989 by a vehicle that had changed before),
  the next change came within 3 s in 147 cases and within 6.28 s in 240 cases. The median gap was 17.1 s and
  the 10th percentile 1.3 s. At 6.28 s, about a quarter of follow-up changes would start before the earlier
  blend ends, so they would be drawn as composed blends that never settle in the middle lane.
