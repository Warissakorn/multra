# Lane-change distance and overtaking on a long route: probe and sources — 2026-12-11

**Not validated.** Development evidence on the unvalidated prototype. Asked by the owner after D804:
"ถ้า route มีความยาวมาก และมีช่วงที่รถสามารถแซงคันหน้าได้ รถจะสามารถใช้ช่องขวาเพื่อแซงได้หรือไม่".
Nothing here changes code or shipped data.

## 1. Probe (`lane-change-distance-probe.cpp`)

A 3-lane Link of 1,500 m. Either only lane 0 reaches the route's exit (lanes 1 and 2 lead to
another Link), or a 3-lane Connector carries every lane on (control). Default catalogs from
`data/`, seed 1, vehicles placed with `placeVehicle`:

- (C) one car on lane 2 at 10 m, alone;
- (B) a car held at 8 m/s on lane 0 at 300 m, a car wanting 20 m/s on lane 0 at 100 m.

Built against `build/desktop` libraries (see the file's header); `DISC=1` sets D95's pair to the
lab values (threshold 0.5 m/s², accepted trailing deceleration 1 m/s², as LATERAL_LAB and
MOTORCYCLE_LAB use).

| Case | Shipped behaviour (D95 off) | `DISC=1` |
|---|---|---|
| Every lane reaches the exit | (B) never passes | (B) moves to lane 1 at 296 m, passes at 440 m |
| Exit from lane 0 only | (B) never passes | (B) never passes in 1,500 m |
| (C) on a lane that must leave | lane 2 → 1 → 0 by 12.7 m (0.2 s), 1.5 km before the exit | same |

Why, from the code:
- D95 is off in shipped data (D102, D201: it reopens only by route (i) in M3.4; A53 fails at about
  5 % returns against a 1 % cap, [m3.2.8c-discretionary](m3.2.8c-discretionary.md)).
- A choice onto a lane that ends before the exit exists only for a *joined* stub (D797,
  `appendChoicesOntoStubs`); lanes of the route's first Link that lead elsewhere get none.
- A mandatory span covers the whole stretch two lanes share (`appendLaneChanges`), and the core tries
  it on every tick it is safe (`src/core/lanes.cpp`, mandatory loop): there is no distance before the
  exit at which the change starts. This is G6 of
  [realism-gaps-vissim-sumo-aimsun](realism-gaps-vissim-sumo-aimsun.md), queued in ROADMAP M3.4.

## 2. Sources (read 2026-12-11)

**PTV Vissim 2022, Attributes of connectors**
(https://cgi.ptvgroup.com/vision-help/VISSIM_2022_ENG/Content/5_Netzbearbeiten/Strassennetz_Verb_str_Attr.htm):
- Lane change distance: "Distance before reaching the connector, from which those vehicles whose
  route or path leads via this connector attempt to select the lane that enables them to reach the
  connector without changing lanes." "Standard value: 200 m, minimum value 10 m. The value must be
  >= emergency stop + 5 m." It may be a distribution instead of a fixed value.
- Per lane: "the value ... is multiplied by the number of lane changes which a vehicle requires to
  reach the connector" (example: 200 m per lane, from lane 3 to lane 1, "400 m before the connector").
- Emergency stop: default and minimum 5 m, plus 5 m per further lane change; a vehicle that has not
  reached its lane there "stops and waits for a sufficiently large gap".

**PTV Vissim 2021, Editing the driving behavior parameter Lane change behavior**
(https://cgi.ptvgroup.com/vision-help/VISSIM_2021_ENG/Content/4_BasisdatenSim/FahrverhaltensparameterFahrstreifenwechsel_bearb.htm):
- "Free lane selection: Vehicles may overtake on each lane." Slow-lane and fast-lane rules are the
  other choices. Advanced merging is "selected by default ... in newly created networks"; with it
  "more vehicles can change lanes earlier". No default for the lane change rule is stated there.

**SUMO, Definition of Vehicles, Vehicle Types, and Routes, Lane-Changing Models**
(https://sumo.dlr.de/docs/Definition_of_Vehicles%2C_Vehicle_Types%2C_and_Routes.html#lane-changing_models), LC2013 the default model:
- `lcStrategic` default 1.0 ("Higher values result in earlier lane-changing"; 0 sets the lookahead
  to 0, −1 disables strategic changing); `lcStrategicLookahead` default 3000.0 (units not stated);
  `lcLookaheadLeft` default 2.0.
- `lcSpeedGain` default 1.0 ("A value of 0 disables lane changing for speed gain"); `lcKeepRight`
  default 1.0; `lcSpeedGainLookahead` default 0 s (LC2013).

**Aimsun Next, Modelling vehicle movement, Lane Changing Model**
(https://docs.aimsun.com/next/latest/UsersManual/MicrosimulationModellingVehicleMovement.html):
- Three zones bounded by a Look-Ahead (start of zone 2) and a Critical Look-Ahead (start of zone 3),
  in metres or seconds; zone 1 is governed by traffic conditions and overtaking, zone 3 is the urgent
  one. No default look-ahead value is stated on the pages read. Overtaking Speed Threshold default
  90 %, Lane Recovery Speed Threshold default 95 % of desired speed.

Not found: a state DOT protocol restating Vissim's 200 m (TxDOT's microsimulation chapter asks for an
"appropriate LCD" without a number); Aimsun's look-ahead defaults.
