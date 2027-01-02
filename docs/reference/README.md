# Reference and contracts

Current behaviour, numerical contracts and file semantics, grouped by subject. **Start at the bold row of your group; open
another only when its line names your case.** A contract's opening lines say what is implemented. Status and gates are in
[ROADMAP](../ROADMAP.md), plans in [plans/](../plans/README.md). No result is validated (rule 4), so the rows do not repeat it.

Groups: [Engine](#engine-and-car-following) · [Lines and clamps](#stopping-at-lines-and-the-remaining-clamps) ·
[Lane changes](#lane-changes-overtaking-and-lateral-position) · [Right-of-way](#right-of-way) · [Signals](#signals) ·
[Editor](#network-drawing-and-the-editor) · [Junctions](#nodes-street-segments-and-junction-templates) ·
[Node analysis](#node-analysis-hcm-7) · [Demand](#demand-routing-and-parking) · [Levels](#levels-macro-meso-and-the-study-area) ·
[Results](#results-and-measurement) · [Validation](#validation-runs-m6) · [Files](#project-files-and-data) ·
[Working notes](#working-notes)

## Engine and car-following

| Contract | Open it for |
|---|---|
| **[SIMULATION](SIMULATION.md)** | The tick, its order, the prototype model, and what each result means |
| [W74](W74.md) · [W99](W99.md) | The Wiedemann models: equations, parameters, traits, model switch |
| [DRIVING_BEHAVIOUR](DRIVING_BEHAVIOUR.md) | The behaviour library and its assignment by vehicle class and road |
| [BEHAVIOUR_PARAMETERS](BEHAVIOUR_PARAMETERS.md) | Which values a user can set, which should become settable, which stay fixed |
| [PERCEPTION](PERCEPTION.md) | Look-ahead, look-back, vehicles observed, reaction time |
| [START_UP](START_UP.md) | Moving off at green: acceleration by speed, lack of attention |
| [SPEED_CONTROL](SPEED_CONTROL.md) · [SPEED_DECISIONS](SPEED_DECISIONS.md) | Curve speed on Connectors · speed limits and reduced-speed areas |
| [SPEED_DISTRIBUTION](SPEED_DISTRIBUTION.md) · [DRIVER_FACTOR](DRIVER_FACTOR.md) | Desired-speed curve of a vehicle type · spread between drivers |
| [INPUT_STREAMS](INPUT_STREAMS.md) | Random numbers: one stream per input, or the shared one |
| [BEHAVIOUR_LAB](BEHAVIOUR_LAB.md) | The lab window: circuit routes, live retune |

## Stopping at lines, and the remaining clamps

| Contract | Open it for |
|---|---|
| **[LINE_STOP](LINE_STOP.md)** | The stop law at every holding line, for every model |
| [LINE_QUEUE](LINE_QUEUE.md) · [PROTOTYPE_QUEUE](PROTOTYPE_QUEUE.md) | The same law behind a standing vehicle: W74 and W99 · the prototype |
| [REACTION_STOP](REACTION_STOP.md) | The stop laws when `reactionTime` is set |
| [LINE_SETBACK](LINE_SETBACK.md) | How far short of the line a vehicle rests (`lineSetback`) |
| [STOP_PROFILE](STOP_PROFILE.md) | A softer approach: options measured, none adopted |
| [LINE_APPROACH](LINE_APPROACH.md) | Braking floors toward lines and behind slower leaders |
| [COMMITMENT](COMMITMENT.md) · [GIVE_WAY_STOP](GIVE_WAY_STOP.md) | Going on or stopping at a give-way line · a stop that is still feasible there |
| [MERGE_CLAMPS](MERGE_CLAMPS.md) · [JOIN_ANTICIPATION](JOIN_ANTICIPATION.md) | Safety clamps at merges by cause · the switch for anticipating a join (off) |

## Lane changes, overtaking and lateral position

| Contract | Open it for |
|---|---|
| **[M3_8_CONTRACT](M3_8_CONTRACT.md)** | Mandatory lane changes, cooperation, the routing-decision window |
| [LANE_CHANGE_DISTANCE](LANE_CHANGE_DISTANCE.md) · [LANE_CHANGE_DURATION](LANE_CHANGE_DURATION.md) | Where a mandatory change may start · how long a change takes |
| [MERGE_DECELERATION](MERGE_DECELERATION.md) · [GAP_SEEKING](GAP_SEEKING.md) | Braking accepted for a mandatory change · making or finding a gap |
| [LANE_LOCKS](LANE_LOCKS.md) · [DIFFUSION](DIFFUSION.md) | Lanes locked at dead ends (`entryLanes`, `missedExitAfter`) · removing a stuck vehicle |
| [OVERTAKING](OVERTAKING.md) · [OVERTAKING_INCENTIVE](OVERTAKING_INCENTIVE.md) | Keeping to the kerb lane · changing lanes by choice, after SUMO's LC2013 |
| [LANE_PREFERENCE](LANE_PREFERENCE.md) | Entry lanes by vehicle type (`kerbLanes`) |
| [ROUTELESS_CHANGES](ROUTELESS_CHANGES.md) · [ROUTE_JOINED_LANES](ROUTE_JOINED_LANES.md) | Vehicles without a route, laps · routes whose lanes join part way along |
| [LATERAL](LATERAL.md) · [LATERAL_LAB](LATERAL_LAB.md) | Position across the lane, in two dimensions · its test project |
| [MOTORCYCLES](MOTORCYCLES.md) · [MOTORCYCLE_LAB](MOTORCYCLE_LAB.md) | Filtering and lane sharing · its test project |
| [WEAVING_FIXTURE](WEAVING_FIXTURE.md) | The weaving lab and its measures |

## Right-of-way

| Contract | Open it for |
|---|---|
| **[M3_CONTRACT](M3_CONTRACT.md)** | Conflict areas, waiting lines, Stop and Yield, admission |
| [PRIORITY_RULES](PRIORITY_RULES.md) · [RULE_LOOKBACK](RULE_LOOKBACK.md) | A stop line with conflict markers, as Vissim · how far upstream a rule looks |
| [STOP_LINES](STOP_LINES.md) · [MERGE_MOUTH](MERGE_MOUTH.md) | Derived waiting positions and the Stop line tool · merge areas over the real overlap |
| [VISIBILITY](VISIBILITY.md) · [YIELD_IMPATIENCE](YIELD_IMPATIENCE.md) | How far a yielding driver sees · accepting less after a wait |
| [STOP_DWELL](STOP_DWELL.md) | Rest time at a Stop |

## Signals

| Contract | Open it for |
|---|---|
| **[SIGNAL_ACTUATION](SIGNAL_ACTUATION.md)** | Detectors, actuated phases, maxima, delay, outputs per phase |
| [SIGNAL_RINGS](SIGNAL_RINGS.md) | Two rings with a barrier |
| [PERMITTED_TURNS](PERMITTED_TURNS.md) | A head with a second phase: turns that also wait for a gap |
| [TURN_ON_RED](TURN_ON_RED.md) | A kerb-side turn that goes on red after a full stop, into a gap |
| [JUNCTION_SIGNALS](JUNCTION_SIGNALS.md) | Signals from a junction template, NEMA numbers |
| [AMBER](AMBER.md) · [RED_RUNNING](RED_RUNNING.md) | Stop or go at amber · the share that runs red |

## Network drawing and the editor

| Contract | Open it for |
|---|---|
| **[NETWORK_EDITOR](NETWORK_EDITOR.md)** | Tools, Check and Run, save and recovery |
| [EDITOR_WORKFLOW](EDITOR_WORKFLOW.md) | Undo/Redo, selection, keyboard moves, rotation |
| [NETWORK_EDITOR_CONNECTORS](NETWORK_EDITOR_CONNECTORS.md) | Connector ranges, end handles, lane bundles |
| [CONNECTOR_FOUR_POINT_MOUTH](CONNECTOR_FOUR_POINT_MOUTH.md) | A Connector's axis, mouths and lane centres |
| [AUTHORING_EXTENSIONS](AUTHORING_EXTENSIONS.md) | Link geometry actions, shared markings |
| [MAP_BACKGROUND](MAP_BACKGROUND.md) | OSM tiles, UTM reference, caches |
| [VEHICLE_POSE](VEHICLE_POSE.md) | How a vehicle is drawn: rear axle, lane changes, colours |
| [UI_GEOMETRY](UI_GEOMETRY.md) | Checking dialog geometry on Linux; what the sweep reaches |
| [NETWORK_CAPACITY](NETWORK_CAPACITY.md) | Time to open, edit, draw and run from 8 to 128 junctions |
| [NETWORK_IMAGE](NETWORK_IMAGE.md) · [OBJECT_TABLE_CSV](OBJECT_TABLE_CSV.md) | Export of the drawing as PNG · of object tables as CSV |
| [DESKTOP_AUTOMATION](DESKTOP_AUTOMATION.md) | Driving the visible editor by JSON commands |

## Nodes, Street segments and junction templates

| Contract | Open it for |
|---|---|
| **[NODES](NODES.md)** | A polygon over a junction: membership, legs, turns, evaluation |
| [STREET_SEGMENTS](STREET_SEGMENTS.md) | Streets with cross-sections and their generated Links |
| [JUNCTION_TEMPLATES](JUNCTION_TEMPLATES.md) | Lanes, pockets, control and transitions generated on a Node |
| [JUNCTION_TEMPLATE_EDITOR](JUNCTION_TEMPLATE_EDITOR.md) · [JUNCTION_CORNERS](JUNCTION_CORNERS.md) | The template's dialogs and rebuild · its kerb corner radius |
| [READINESS](READINESS.md) | The Problems tab by level, *Fill defaults*, Node proposals |
| [UTDF_EXPORT](UTDF_EXPORT.md) | Files for Synchro and Vistro |

## Node analysis (HCM 7)

| Contract | Open it for |
|---|---|
| **[NODE_ANALYSIS](NODE_ANALYSIS.md)** | Lane groups, capacity, control delay, LOS, queue |
| [NODE_ANALYSIS_A3](NODE_ANALYSIS_A3.md) · [NODE_ANALYSIS_A8](NODE_ANALYSIS_A8.md) | Permitted and protected-permitted turns · actuated control |
| [NODE_ANALYSIS_EDITOR](NODE_ANALYSIS_EDITOR.md) · [NODE_ANALYSIS_MODEL](NODE_ANALYSIS_MODEL.md) | The input form and results · Fill from model, Micro side by side |

## Demand, routing and parking

| Contract | Open it for |
|---|---|
| **[DEMAND_CATALOGS](DEMAND_CATALOGS.md)** | Vehicle types, behaviours and compositions owned by a project |
| [DEMAND_TIME_TYPES](DEMAND_TIME_TYPES.md) · [STUDY_PERIODS](STUDY_PERIODS.md) | Compositions and turning by period and type · study clock, modes, PCU |
| [POSITIONED_ROUTING](POSITIONED_ROUTING.md) | Routing decisions at a station on a Link |
| [ZONES_AND_PARKING](ZONES_AND_PARKING.md) | Zones, OD matrices, parking lots |
| [DYNAMIC_ASSIGNMENT](DYNAMIC_ASSIGNMENT.md) | Route shares from run to run (Micro) |

## Levels: Macro, Meso and the study area

| Contract | Open it for |
|---|---|
| **[MACRO_NETWORK](MACRO_NETWORK.md)** | The Macro graph, link types, static assignment |
| [TRIP_GENERATION](TRIP_GENERATION.md) · [TRIP_DISTRIBUTION](TRIP_DISTRIBUTION.md) | Four-step: trip ends · gravity model |
| [MODE_CHOICE](MODE_CHOICE.md) · [NESTED_LOGIT](NESTED_LOGIT.md) · [MODE_CHOICE_LOGSUM](MODE_CHOICE_LOGSUM.md) | Four-step: logit split and OD by period · nests · logsum as distribution cost |
| [PROCEDURE_SEQUENCE](PROCEDURE_SEQUENCE.md) · [PROCEDURE_FEEDBACK](PROCEDURE_FEEDBACK.md) | Stored sequences of steps · congested costs fed back |
| **[MESO_NETWORK](MESO_NETWORK.md)** | The Meso graph and link-transmission loading |
| [MESO_ASSIGNMENT](MESO_ASSIGNMENT.md) · [MESO_STREET_SEGMENT_DEMAND](MESO_STREET_SEGMENT_DEMAND.md) | Meso dynamic assignment · OD between Street segments |
| **[STUDY_AREA](STUDY_AREA.md)** | The study area, its run-time cut, stale marking |
| [SUBAREA_CONSISTENCY](SUBAREA_CONSISTENCY.md) | One cut run at every level, and the consistency report |

## Results and measurement

| Contract | Open it for |
|---|---|
| **[BATCH](BATCH.md)** | Seeds, means, 95 % CI, scenario comparison |
| [NODE_REPORT](NODE_REPORT.md) | Where a Node's delay and queue are measured, and the report table (M5.1; the owner chooses first) |
| [TRAVEL_TIME_SECTIONS](TRAVEL_TIME_SECTIONS.md) · [LOS](LOS.md) | Section delay · the letter put on it |
| [DISCHARGE](DISCHARGE.md) · [PRIORITY_LINES](PRIORITY_LINES.md) | Queue discharge and startup · counts and follow-up at a waiting line |

## Validation runs (M6)

| Contract | Open it for |
|---|---|
| **[M6_S1_RUN](M6_S1_RUN.md)** · [M6_S2_RUN](M6_S2_RUN.md) · [M6_U_RUN](M6_U_RUN.md) | Saturation flow · signal delay · minor-movement capacity |
| [FCTL_REFERENCE](FCTL_REFERENCE.md) | The analytic queue S2-c is compared with |
| [M6_SWEEP](M6_SWEEP.md) | The pre-registered sensitivity sweep; it decides nothing |

## Project files and data

| Contract | Open it for |
|---|---|
| **[PROJECT_SCHEMA](PROJECT_SCHEMA.md)** | Which codec owns which field, and the version that added it |
| [PROJECT_SCHEMA_DEMAND](PROJECT_SCHEMA_DEMAND.md) · [PROJECT_SCHEMA_FEATURES](PROJECT_SCHEMA_FEATURES.md) | Its demand rows · its zone, study, map and Macro rows |
| [MIGRATION](MIGRATION.md) | The TypeScript baselines and exact replay |

## Working notes

| Note | Open it for |
|---|---|
| [ENGINEERING_NOTES](ENGINEERING_NOTES.md) | Measurements, recipes and the do-not-retry list |
| [BOOKS](BOOKS.md) | The owner's textbooks: attaching, citing, which chapter serves what |

Return to [the task reading map](../README.md#read-by-task).
