# src/editor

The Qt network canvas (a native `QGraphicsView`) and everything it paints: the drawing, Run
vehicles, the background map and the HUD. The canvas reads a const `ProjectDocument`; gesture
callbacks hand edits to the shell, which submits them as commands. Local previews never mutate
the model. Contracts: [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md),
[EDITOR_WORKFLOW](../../docs/reference/EDITOR_WORKFLOW.md),
[VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md),
[MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md).

## Dependencies

Qt Widgets and Network. Built into one target with `src/shell/`, `multra_shell`
([ARCHITECTURE](../../docs/ARCHITECTURE.md)); the shell includes this module, and this module
never includes `src/shell/` or `src/lab/` (`multra-check-architecture`, D494). Reads
`src/model/`, `src/core/`, `src/geo/` and `src/project/` headers, and `canvas_connectors.cpp`
reads `../commands/connector_commands.hpp` for its previews.

## Files

| File | Holds | Contract |
|---|---|---|
| `canvas.*` | `EditorCanvas`: pan, zoom, grid snap, selection, drawing, dragging, points, split picking, measurement and calibration, Connector tools. Split by concern into `canvas_*.cpp`: `input`, `select`, `spatial`, `cache`, `cursors`, `feedback`, `lanes`, `connectors`, `conflicts`, `markers` (a priority rule's conflict markers, D616), `heads`, `counters`, `sections`, `decisions`, `demand`, `routeOverlay` (a route's tint and end bars, D509), `zones`, `streetSegments`, `rotation`, `display`, `map`, `run` (Run vehicles at lane centre + `Vehicle::lateral`) | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md), [VISSIM_PARITY](../../docs/audits/VISSIM_PARITY.md) |
| `canvas_hooks.hpp` | `CanvasHooks`: what a gesture asks of the canvas's owner, grouped by task, held as `EditorCanvas::hooks` (D718) | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `canvas_style.*` | Canvas colours as functions (built after `QApplication`) | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `editor_glyph.*` | `EditorIcon` and `paintEditorGlyph`: the 20-unit glyphs behind the shell's toolbar icons and the canvas's tool cursors (D306) | [UI_REDESIGN_AUDIT](../../docs/audits/UI_REDESIGN_AUDIT.md) |
| `path.hpp` | `nativePath` and `displayPath`: Unicode-safe path conversion | none |
| `ui_design_tokens.*` | The only place a hex colour literal may appear; read back by `QPalette` role | [UI_REDESIGN_AUDIT](../../docs/audits/UI_REDESIGN_AUDIT.md) |
| `canvas_detectors.cpp` | Detector zones: preview, placing, sliding and resizing, occupied zones and phase tags in a run (D855) | [SIGNAL_ACTUATION §11](../../docs/reference/SIGNAL_ACTUATION.md) |
| `canvas_hud.*` | Screen HUD: scale bar, zoom in px/m, north arrow when the georeference gives one; transparent to the mouse | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |
| `canvas_labels.*` | Upright canvas labels with a Base halo, placed per redraw in screen space beside their anchors (D424) | [CANVAS_STYLE](../../docs/plans/CANVAS_STYLE.md) |
| `canvas_markings.cpp` | Lane markings cut into true-length dashes per display type (D430) | [CANVAS_STYLE](../../docs/plans/CANVAS_STYLE.md) |
| `canvas_image.*` | Bounded PNG export from an isolated authoring canvas (max 8192 px per edge, 32 Mpx), following the live display settings | [NETWORK_IMAGE](../../docs/reference/NETWORK_IMAGE.md) |
| `road_crossbar.*` | A Run signal state's shape at a station, readable without hue | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `road_crossbar_geometry.hpp` | `RoadCrossbar` and its three constructors, the part `canvas.hpp` needs; split so a head's look rebuilds only its users | [NETWORK_EDITOR](../../docs/reference/NETWORK_EDITOR.md) |
| `vehicle_pose.*` | Display-only pose from the front-bumper station on the whole route | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md) |
| `rear_axle_pose.*` | Rear-axle reference for a prescribed front-bumper track, no lateral slip | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md) |
| `lane_change_pose.*` | A lane change's display journey, including overlapping changes and settling | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md), [LANE_CHANGE_DURATION](../../docs/reference/LANE_CHANGE_DURATION.md) |
| `vehicle_shape.*` | Plan-view silhouettes and interior decoration, separate from the solid hit shape | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md#plan-view-appearance-d333) |
| `run_vehicle_item.*` | `RunVehicleItem`: one reusable scene item per Run vehicle | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md) |
| `vehicle_color.hpp` | Fixed or mixed body colours by stable vehicle or type id, never from engine random state | [VEHICLE_POSE](../../docs/reference/VEHICLE_POSE.md) |
| `map_provider.*` | Tile providers loaded from data, with URL template and attribution | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |
| `map_tile_client.*` | Asynchronous tile requests; callbacks on the owning UI thread | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |
| `map_http_cache.*` | Response freshness, validation and Retry-After | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |
| `map_layer.*` | `MapLayer`: load state, tile meshes (`map_mesh.cpp`) and painting; hidden or unavailable layers make no requests | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |
| `map_locations.*` | The bundled country and region catalog for choosing a reference; not boundaries | [MAP_BACKGROUND](../../docs/reference/MAP_BACKGROUND.md) |

## Tests

The Qt `tests/*_ui_tests.cpp` executables, each registered in `src/shell/CMakeLists.txt`;
`tests/map_*_tests.cpp`; and the pose tests `tests/vehicle_pose_tests.cpp`,
`tests/rear_axle_pose_tests.cpp`, `tests/lane_change_pose_tests.cpp`.
