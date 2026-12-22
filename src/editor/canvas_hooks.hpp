#pragma once
#include "../project/document.hpp"
#include <QPoint>
#include <cstdint>
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace multra {
// What the canvas asks of its owner (D718): `EditorCanvas::hooks`. The canvas draws and gestures and
// never writes to the document itself; a gesture that would change it ends in one of these. Any may
// be left empty, and the canvas then does nothing for that gesture. Grouped by task; the owner is the
// editor window, or a test standing in for it.
struct CanvasHooks {
    // Selection, view and status.
    std::function<void()> selectionChanged;
    std::function<void()> selectionCleared;
    // The level filter changed; hidden objects were dropped from the selection before this.
    std::function<void(std::optional<int>)> visibleLevelChanged;
    std::function<void(Point)> cursorMoved;
    std::function<void(Point, Point, bool calibrate)> measured;
    std::function<void(QPoint viewportPosition)> contextMenuRequested;
    std::function<void()> deleteRequested;
    std::function<void()> stopRequested; // pause the run
    // A left click on a run vehicle. The editor leaves it empty, so its clicks are unchanged (D165 lab).
    std::function<void(std::uint64_t)> runVehicleClicked;

    // Links and Connectors.
    std::function<void(const std::vector<Point>&)> createLinkGesture; // a drawn polyline, before the lane dialog
    // The Link the owner's lane dialog creates. The canvas never calls it; the owner and tests do.
    std::function<void(const std::vector<Point>&)> createLink;
    std::function<void(LaneReference, LaneReference, const std::vector<Point>&)> createRangeGesture;
    std::function<void(const LaneReference&, const LaneReference&)> createConnector;
    // Dragging a connector's end grip onto another lane or another position along it.
    std::function<void(bool leading, LaneReference)> moveConnectorEndpoint;
    std::function<void(const LaneReference&)> connectorSourcePicked;
    std::function<void()> connectorDraftChanged;
    std::function<void(const std::string&, const std::vector<Point>&)> editGeometry;
    std::function<void(const std::string&, double)> splitAt;
    std::function<void(Point)> duplicateRequested;
    std::function<void(Point)> translateRequested;
    std::function<void(Point, double)> rotateRequested;
    std::function<void(int, int, bool)> resizeRangeRequested;
    std::function<void(int, bool)> resizeLinkRequested;
    std::function<void()> creationRejected;
    // D433: the Links a StreetSegment drawn along `centreline` would generate now (empty without a template).
    std::function<std::vector<Link>(const std::vector<Point>& centreline)> streetSegmentPreview;

    // Signals and right of way. The head tool's click gives the lane or Connector path under the
    // pointer and the station on it, where the stop line goes; a drag slides a selected head.
    std::function<void(const HeadPlacement&)> headPlaced;
    std::function<void(const std::string&, double)> headMoved;
    // M4.1 A3: the Detector tool's zone, and a dragged zone's new edge and length.
    std::function<void(const NetworkDetector&)> detectorPlaced;
    std::function<void(const std::string&, double position, double length)> detectorChanged;
    // M3.2.4b: a click picks an area, a click on the highlighted one asks to cycle its priority, a drag
    // slides a waiting line along its path; M3.2.4c: a click on an automatic area asks to author it.
    std::function<void(const std::string&)> conflictPicked, conflictCycled, conflictAuthored;
    std::function<void(const std::string&, double)> waitingLineMoved;
    // STOP_LINES §5 and PRIORITY_RULES slice 2 (D616): stop lines, then their conflict markers.
    std::function<void(const ControlPoint&)> stopLinePlaced;
    std::function<void(const std::string&)> stopLinePicked, stopLineRemoved;
    std::function<void(const std::string& line, const ControlPoint&)> priorityMarkerAdded;
    std::function<void(const std::string& rule, std::size_t, double)> priorityMarkerMoved;
    std::function<void(const std::string& rule, std::size_t)> priorityMarkerRemoved;

    // Demand. A route drawn by pointer: its segments in travel order, exactly as the dialog would
    // store them, the start position and the destination when the draft has them.
    std::function<void(std::vector<std::string>, std::optional<double>, std::optional<RouteDestination>)> routeCommitted;
    std::function<void()> routeDraftChanged;
    std::function<void(const std::string&, double)> decisionMoved;
    std::function<void(std::string)> inputPlaced;

    // Measurement and areas. A polygon or centreline commit returns false to refuse it, and the
    // draft then stays (M8.6a zones, S0.1 Nodes, S3.3b StreetSegments).
    std::function<void(std::vector<MeasurementLine>)> counterDraftCommitted;
    std::function<void(SectionLine start, SectionLine end)> sectionCommitted;
    std::function<bool(std::vector<Point>)> zoneCommitted;
    std::function<bool(std::vector<Point>)> nodeCommitted;
    std::function<bool(std::vector<Point>)> streetSegmentCommitted;
};
}
