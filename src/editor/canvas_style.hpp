#pragma once
#include "../model/network/network.hpp"
#include "ui_design_tokens.hpp"
#include <QColor>
#include <QPainterPath>
#include <QPen>
#include <vector>
#include <cmath>

namespace multra::canvasStyle {
// Functions, not namespace-scope QColors: the palette must not be built before QApplication.
inline QColor selection() { return editorDesign::accent(); }
inline QColor hover() { return editorDesign::accent(); }
inline QColor active() { return editorDesign::accent(); }
inline QColor error() { return editorDesign::semantic(editorDesign::Semantic::error); }
inline QColor warning() { return editorDesign::semantic(editorDesign::Semantic::warning); }
inline QColor advisory() { return editorDesign::semantic(editorDesign::Semantic::advisory); }
inline QColor ok() { return editorDesign::semantic(editorDesign::Semantic::ok); }
// D509: a route's origin and destination bars and its surface tint (no QPalette role is free).
inline QColor routeStart() { return QColor(editorDesign::routeStartHex); }
inline QColor routeEnd() { return QColor(editorDesign::routeEndHex); }
// D610: a conflict area's sides, as the owner's picture (Vissim's colours).
inline QColor conflictPriority() { return QColor(editorDesign::conflictPriorityHex); }
inline QColor conflictYield() { return QColor(editorDesign::conflictYieldHex); }
inline QColor conflictPassive() { return QColor(editorDesign::conflictPassiveHex); }
inline QColor detector() { return QColor(editorDesign::detectorHex); }
inline QColor directionEdge() { return QColor(editorDesign::directionEdgeHex); }
// D509c: 50 % stored, 35 % preview: 2.25:1 on the road, and the lane marks read through it at 2.3:1.
inline QColor routeTint(bool preview) { QColor c(editorDesign::routeTintHex); c.setAlpha(preview ? 89 : 128); return c; }
// Neutral overlay ink: linework a tool draws that is not state (draft, band, waiting line).
inline QColor ink() { return editorDesign::role(QPalette::Dark); }
// D306: a preview is never dashed. It is a solid line on a wider translucent casing in the
// background colour, so it stays readable over a road, a map or empty space; a segment that is
// still pending (a zone's closing edge, the edge to the pointer) is the same line, fainter.
inline QPen previewPen(const QColor& colour, double pixels = 2) {
    QPen pen(colour, pixels, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin); pen.setCosmetic(true);
    return pen;
}
inline QPen previewCasing(double pixels) {
    QColor casing = editorDesign::role(QPalette::Base); casing.setAlpha(170);
    QPen pen(casing, pixels + 3, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin); pen.setCosmetic(true);
    return pen;
}
inline QPen pendingPen() {
    QColor colour = active(); colour.setAlpha(100);
    return previewPen(colour, 1.5);
}
inline constexpr double markingWidth = 0.10; // metres, including each stroke of a double line
inline constexpr double laneTabLength = 24; // logical pixels along the road
inline constexpr double laneTabDepth = 8;   // logical pixels outside the road
// D200 (UI_PRESENTATION_SPEC §5): below 3 logical px a lane's 0.10 m markings are under a tenth of
// a pixel -- unreadable -- so the road draws without them. Only lane markings and mouth edges obey
// this; surfaces, controls, selection, handles and hits never depend on it.
inline constexpr double minLanePixels = 3;
// D433: the object a creation gesture would make, drawn under its draft line.
inline constexpr double creationPreviewOpacity = 0.6;
// D205: a rounding of the scale is not a zoom change -- a rotated view's hypot is the scale give or
// take an ulp, and MSVC rounds it down -- so the comparison allows a relative 1e-9.
inline bool laneMarkingsReadable(double laneWidthMetres, double pixelsPerMetre) {
    return laneWidthMetres * pixelsPerMetre >= minLanePixels * (1 - 1e-9);
}
// D423: every road surface is stroked with the kerb pen one layer below all surfaces of its level;
// the fills cover the inner half, so only the outer contour of the road shows, with no seams.
// D460 (owner review): a thin dark road edge, not a thick light kerb. The pen is 2 screen px; the
// fills cover its inner half, so 1 px shows outside the road at every zoom.
inline constexpr double kerbPixels = 2;
// D461: the edge shows while the whole road is at least this wide on screen.
inline constexpr double minRoadEdgePixels = 2;
inline bool roadEdgeReadable(double roadWidthMetres, double pixelsPerMetre) {
    return roadWidthMetres * pixelsPerMetre >= minRoadEdgePixels * (1 - 1e-9);
}
inline QColor kerb() { return QColor(28, 31, 36); }
inline QPen kerbPen() {
    QPen pen(kerb(), kerbPixels, Qt::SolidLine, Qt::RoundCap, Qt::RoundJoin); pen.setCosmetic(true);
    return pen;
}
// Layers within a level (z = level*100 + ...): road edge, surface, Link markings.
inline constexpr double kerbLayer = 0.5, surfaceLayer = 1, linkMarkingLayer = 2;

inline QColor connectorBoundaryColor(const QColor& surface) {
    const auto linear = [](double channel) {
        return channel <= .04045 ? channel / 12.92 : std::pow((channel + .055) / 1.055, 2.4);
    };
    const double luminance = .2126 * linear(surface.redF()) + .7152 * linear(surface.greenF()) +
                             .0722 * linear(surface.blueF());
    return editorDesign::role(luminance > .27 ? QPalette::Text : QPalette::Base);
}

// D430: every marking is stroked solid. A dashed line is dashed in its geometry (dashedPath), because
// Qt counts a pen's dash lengths in pen widths and floors a thin pen at one device pixel, which
// stretched a 3 m dash to 15 m at 4 px/m.
inline QPen markingPen(const QColor& colour, MarkingType) {
    return QPen(colour, markingWidth, Qt::SolidLine, Qt::FlatCap, Qt::MiterJoin);
}
// D430: the polyline cut into dash sub-paths of `dash` metres separated by `gap` metres, measured
// along the line from its start; a solid line (or a non-dashed type) is the whole polyline.
QPainterPath markingPath(const std::vector<Point>& line, MarkingType type, double dash, double gap);
// D460: a Link's plain solid outer edge is drawn as the thin dark road edge, not a white line;
// interior lines and any other edge type (dashed, double) keep their markings.
inline std::vector<ConnectorMarking> paintedLinkMarkings(std::vector<ConnectorMarking> markings) {
    std::erase_if(markings, [](const ConnectorMarking& m) { return m.edge && m.type == MarkingType::solid; });
    return markings;
}
}
