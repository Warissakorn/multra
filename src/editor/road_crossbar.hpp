#pragma once
#include "road_crossbar_geometry.hpp"
#include <QGraphicsLineItem>
#include <QLineF>
#include <QColor>

namespace multra {
// A run signal state's shape (D199), so it reads without hue: stop is the full bar, caution thins
// its middle third, go opens it. none is the plain stroke every edit-mode bar uses.
enum class SignalCue { none, stop, caution, go };
// A line across a lane that never moves once drawn: its bounds are worked out once. Qt strokes the line
// again at every question about it, and a large network asks for thousands at each zoom step (D886).
class FixedLineItem : public QGraphicsLineItem {
public:
    FixedLineItem(const QLineF& line, const QPen& pen) : QGraphicsLineItem(line) { setPen(pen); bounds_ = QGraphicsLineItem::boundingRect(); }
    QRectF boundingRect() const override { return bounds_; }
private:
    QRectF bounds_;
};
// The hit region is wider than the visible cosmetic stroke, at every zoom; a cue changes only paint.
class RoadCrossbarItem : public QGraphicsLineItem {
public:
    // `preview` marks a bar not yet placed (a head under the pointer, a route's moving end): solid,
    // on a translucent Base casing (D306), never dashed.
    RoadCrossbarItem(const RoadCrossbar&, QColor, double scale, bool preview = false, SignalCue cue = SignalCue::none);
    QPainterPath shape() const override;
    QRectF boundingRect() const override;
    void paint(QPainter*, const QStyleOptionGraphicsItem*, QWidget*) override;
private:
    double hitWidth_{};
    SignalCue cue_{};
    bool preview_{};
};
// D435: a signal head -- its stop line plus a head just past it (D466; upstream before). D460 (owner review): the head is
// one square box of one colour with sharp corners, in real metres, hung on a mast arm that meets
// its kerb-side edge from a pole beside the road; dark while editing, the state's colour in a run,
// where the stop line also keeps D199's shape cue (full, thinned middle, open) so it reads without hue.
inline constexpr double headSize=0.90,headGap=0.35,poleRadius=0.22,poleSetback=0.50;
inline constexpr double headMinPixels=4; // D461: below this the box, arm and pole are left out
class SignalHeadItem : public RoadCrossbarItem {
public:
    SignalHeadItem(const RoadCrossbar&, QColor line, double scale, bool preview = false, SignalCue cue = SignalCue::none);
    QPainterPath shape() const override;
    QRectF boundingRect() const override;
    void paint(QPainter*, const QStyleOptionGraphicsItem*, QWidget*) override;
    // An exported image keeps every head: a box under headMinPixels grows to that size on screen
    // and drops its arm and pole, instead of leaving the stop line alone (D464).
    void keepVisible() { prepareGeometryChange(); keepVisible_ = true; bounds_.reset(); }
    // D466: the mast arm, pole first, along the boxes' back edge past the stop line; none when the
    // head has no pole or its box is grown for an export.
    std::optional<QLineF> arm() const;
private:
    // ahead: the direction of travel at the stop line (D466: the box lies that way); floored: grown to headMinPixels
    struct HeadFrame { QPointF centre, across, ahead; double size{}; bool floored{}; };
    std::optional<HeadFrame> frame() const; // the housing's placement; none for a degenerate bar
    QPainterPath housing() const; // the head's square: also the hit region beside the stop line
    QPainterPath square(QPointF centre,double side) const; // a square aligned with the bar
    std::optional<QPointF> poleAt() const; // the pole's centre, when the bar knows its kerb
    Point travel_{}; double scale_{}; SignalCue lamp_{}; std::optional<Point> pole_,poleTravel_; // lamp_: the run state
    bool keepVisible_{};
    mutable std::optional<QRectF> bounds_; // the scene asks for it on every paint
};
}
