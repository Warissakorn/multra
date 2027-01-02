# src/model

The authoring model and its compilation into the engine's `Scenario`: the drawn network in
`network/`, demand and signal control in `demand/` ([its map](demand/README.md)). Loading and saving
live in `src/project/`; the commands that edit the model in `src/commands/`.

## Dependencies

May read `src/core/`, `src/analysis/`, `src/macro/` and `src/meso/` headers and no other module;
no Qt or JSON (`multra-check-architecture`), and no file I/O: the codecs are in `src/project/`. Derived data (runtime sections, Connector
paths, Node membership, conflicts) is computed on every read and never stored.

## network/

| File | Holds | Contract |
|---|---|---|
| `network.hpp` | The network value types (Links, lanes, Connectors, heads, sections) and the functions on them, implemented in `geometry.cpp`, `connector_geometry.cpp`, `connector_equation.cpp` (arc length by Gauss-Legendre), `connector_paths.cpp`, `road_boundaries.cpp`, `markings.cpp`, `head_slots.cpp`, `sections.cpp`, `lane_family.cpp`, `routing.cpp` (routes name Links and Connectors, never lanes or paths), `validate.cpp`, and `compile.cpp`: `buildScenario` and `compileScenario` | [SIMULATION](../../docs/reference/SIMULATION.md), [NETWORK_EDITOR_CONNECTORS](../../docs/reference/NETWORK_EDITOR_CONNECTORS.md), [LANE_PREFERENCE](../../docs/reference/LANE_PREFERENCE.md) |
| `detectors.*` | Authored detectors compiled into engine zones, one per runtime section (D854); a zone's outline and which are occupied (D855) | [SIGNAL_ACTUATION §10.2](../../docs/reference/SIGNAL_ACTUATION.md) |
| `turn_on_red.*` | `kerbTurns`, the turns a head's `turnOnRed` lets go, and `appendTurnsOnRed`, their compiled paths and the places they meet others (D905) | [TURN_ON_RED](../../docs/reference/TURN_ON_RED.md) §2 |
| `network_internal.hpp` | What the files of `network/` share and no other module calls: the equation's second derivative, `connectorLaneShift`, `routeAmbiguityIssues`, `joinedLeadIn`. Include it only from `network/*.cpp` (D715) | [NETWORK_EDITOR_CONNECTORS](../../docs/reference/NETWORK_EDITOR_CONNECTORS.md) |
| `path_owner.hpp` | `connectorMayOwnPath`: whether a path id can be a Connector's, by the id alone (D881) | [NETWORK_CAPACITY](../../docs/reference/NETWORK_CAPACITY.md) |
| `connector_lane_mapping.*` | Lane-range topology shared by width derivation and runtime paths; never reads geometry | [CONNECTOR_FOUR_POINT_MOUTH](../../docs/reference/CONNECTOR_FOUR_POINT_MOUTH.md) |
| `connector_surface.*` | The Connector's four-point mouth and painted lane surfaces; `ConnectorSurfaceCache` for one immutable calculation, destroyed before any edit | [CONNECTOR_FOUR_POINT_MOUTH](../../docs/reference/CONNECTOR_FOUR_POINT_MOUTH.md) |
| `connector_attachment.*` | The 0.01 m lane-attachment measurement shared by validation and shell diagnostics | [NETWORK_EDITOR_CONNECTORS](../../docs/reference/NETWORK_EDITOR_CONNECTORS.md) |
| `control.hpp` | Authored right-of-way controls as values | [M3_CONTRACT §1](../../docs/reference/M3_CONTRACT.md) |
| `right_of_way.*` | What those controls mean: structural issues (reject the edit) apart from runtime issues; automatic conflicts (`automatic_conflicts.cpp`), merge groups (`merge_groups.cpp`), coverage (`conflict_coverage.cpp`), crossings and groups | [M3_CONTRACT §2](../../docs/reference/M3_CONTRACT.md) |
| `priority_markers.*` | A Vissim priority rule (a waiting line with conflict markers, no area): its structural issues and its compile, one core `PriorityRule` per marker | [PRIORITY_RULES](../../docs/reference/PRIORITY_RULES.md) |
| `conflict_surface.*` | Conflict geometry on the same painted lane rails as display and paths; stations in authored metres | [M3_CONTRACT](../../docs/reference/M3_CONTRACT.md) |
| `conflict_display.*` | Conflict and mouth polygons and their station spans for display (`conflict_polygons.cpp`, `conflict_bands.cpp`, `conflict_mouth_bands.cpp`) | [M3_CONTRACT](../../docs/reference/M3_CONTRACT.md) |
| `conflict_polygon_math.*` | The inverse bilinear cross-section map shared by overlap and mouth measurement | [M3_CONTRACT](../../docs/reference/M3_CONTRACT.md) |
| `diagnostics.*` | Draft issues (reject an edit) apart from runtime issues (cannot run yet); an empty network is a legal draft | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `display.*` | Display types and vehicle colours by type | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md) |
| `rotation.*` | Rotating a selection: what carries geometry and the centre it turns about | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `routeless.*` | Vehicles with no route, as Vissim runs them: follow the lane, equal shares at splits | [SIMULATION](../../docs/reference/SIMULATION.md) |
| `routeless_laps.*` | A routeless input whose walk comes round: lap routes and draws at every pass (D829) | [ROUTELESS_CHANGES](../../docs/reference/ROUTELESS_CHANGES.md) |
| `travel_time.*` | What an authored travel-time section means, and its checks | [TRAVEL_TIME_SECTIONS](../../docs/reference/TRAVEL_TIME_SECTIONS.md) |
| `polygon.*` | Plane polygon tests shared by zones and Nodes | [NODES §2](../../docs/reference/NODES.md) |
| `node_values.hpp` | Shared Point and Node/coarse value types; optional junction recipe and independent compass overrides | [JUNCTION_TEMPLATES §4](../../docs/reference/JUNCTION_TEMPLATES.md) |
| `junction_templates.*` | Junction/transition templates, directional alignments, partial site recipes and pure validation | [JUNCTION_TEMPLATES §3–§4](../../docs/reference/JUNCTION_TEMPLATES.md) |
| `nodes.*` | What an authored Node means: id checks; legs, turns and control are derived | [NODES §2](../../docs/reference/NODES.md) |
| `node_measurement.*` | Where a Node leg is measured: the start of its approach and its stop lines | [NODE_REPORT §6](../../docs/reference/NODE_REPORT.md) |
| `node_membership.*` | A Node's legs, turns and conflicts, derived from the Micro detail inside its polygon on every read; refusals, never exceptions | [NODES §3](../../docs/reference/NODES.md) |
| `node_suggestions.*` | *Suggest nodes*: one generated polygon per uncovered cluster of conflicts | [NODES §6](../../docs/reference/NODES.md) |
| `node_analysis.hpp` | The analytical inputs a Micro detail does not give (schema 58): per Node, approach and turn | [NODE_ANALYSIS §4](../../docs/reference/NODE_ANALYSIS.md) |
| `node_analysis_source.hpp` | Captured model-demand provenance values for Node analysis (schema 64), without a live binding | [NODE_ANALYSIS_MODEL](../../docs/reference/NODE_ANALYSIS_MODEL.md) |
| `node_detail.*` | F4's plan for a coarse Node's Micro detail | [READINESS §13](../../docs/reference/READINESS.md) |
| `approach_layout.*` | Derived approach lanes, pockets/movements and shared compass labelling, also used by required T phase selection | [JUNCTION_TEMPLATES §6](../../docs/reference/JUNCTION_TEMPLATES.md) |
| `coarse_nodes.*` | What a Node without Micro detail reads from the Street segments around it | [STREET_SEGMENTS §6](../../docs/reference/STREET_SEGMENTS.md), [NODES §5](../../docs/reference/NODES.md) |
| `street_segments.*` | Authored Street segments, direction and generated detached-pocket association through unique continuity, stopping at Nodes | [STREET_SEGMENTS §3](../../docs/reference/STREET_SEGMENTS.md), [JUNCTION_TEMPLATE_EDITOR §3](../../docs/reference/JUNCTION_TEMPLATE_EDITOR.md#3-pure-comparison-and-private-plans) |
| `street_segment_crossings.*` | *Find crossings*: where Street segments on one level cross or touch | [STREET_SEGMENTS §5](../../docs/reference/STREET_SEGMENTS.md) |
| `study_area.*` | The part of the network a Micro run over a study area keeps | [STUDY_AREA §4](../../docs/reference/STUDY_AREA.md) |

## Tests

Most `multra-tests` groups: `tests/network_lifecycle_tests.cpp`, `tests/connector_*_tests.cpp`,
`tests/conflict_*_tests.cpp`, `tests/right_of_way_*_tests.cpp`, `tests/node_*_tests.cpp`,
`tests/road_*_tests.cpp`, `tests/study_area_tests.cpp`.
