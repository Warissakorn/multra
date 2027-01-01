#include "canvas.hpp"
#include "map_layer.hpp"
#include "canvas_style.hpp"
#include "canvas_labels.hpp"
#include <QGraphicsPathItem>
#include <QGraphicsPixmapItem>
#include <QMouseEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QScrollBar>
#include <cmath>
#include <algorithm>
#include <limits>
#include <numbers>

namespace multra {
namespace {
QPointF q(Point p) { return {p.x, p.y}; }
QPainterPath path(const std::vector<Point>& points) {
    QPainterPath p;
    if (!points.empty()) { p.moveTo(q(points.front())); for (std::size_t i = 1; i < points.size(); ++i) p.lineTo(q(points[i])); }
    return p;
}
}
EditorCanvas::EditorCanvas(QWidget* parent) : QGraphicsView(parent), scene_(this) {
    initializeMap();
    setScene(&scene_); setObjectName("editorCanvas");
    setRenderHint(QPainter::Antialiasing); setMouseTracking(true);
    // The grid is ≈3.3 ms of every Run frame repainted (Windows, 1600x1000, 2026-10-02) and
    // changes only with zoom, pan, `grid` or the screen's pixel ratio; the palette is constant.
    setCacheMode(CacheBackground);
    setFocusPolicy(Qt::StrongFocus); setTransformationAnchor(NoAnchor); setResizeAnchor(AnchorViewCenter);
    setTransform(QTransform::fromScale(4, -4));
    scene_.setSceneRect(-10000, -10000, 20000, 20000); centerOn(0, 0);
}
const Link* EditorCanvas::selectedLink() const {
    const auto primary = selected();
    if (document_ && !primary.empty())
        for (const auto& l : document_->network.links) if (l.id == primary) return &l;
    return nullptr;
}
const Connector* EditorCanvas::selectedConnector() const {
    const auto primary = selected();
    if (document_ && !primary.empty())
        for (const auto& c : document_->network.connectors) if (c.id == primary) return &c;
    return nullptr;
}
const std::vector<Point>* EditorCanvas::selectedGeometry() const {
    if (const auto* link = selectedLink()) return &link->geometry;
    if (const auto* connector = selectedConnector()) return &connector->geometry;
    return nullptr;
}
void EditorCanvas::setDocument(const ProjectDocument* d) {
    document_ = d; resetGesture();
    mapLayer_->setSettings(d?d->map:std::nullopt);scheduleMapUpdate();
    // Drop ids the new document no longer has, rather than clearing an otherwise valid selection.
    std::erase_if(selection_, [&](const auto& id) {
        const auto level = objectLevel(id);
        return !level || !levelVisible(*level);
    });
    redraw();
}
void EditorCanvas::setTool(Tool tool) {
    if (tool_ == tool) return;
    tool_ = tool; clearSelection();
}
std::vector<Point> EditorCanvas::handleGeometry() const {
    const auto* geometry=selectedGeometry();
    if(!document_ || !geometry)return {};
    const auto& points=preview_.empty()?*geometry:preview_;
    try {
        if(const auto* link=selectedLink()) {
            auto preview=*link;preview.geometry=points;
            return linkCentreline(preview,document_->network.drivingSide);
        }
        if(const auto* connector=selectedConnector()) {
            auto preview=*connector;preview.geometry=points;
            if(!preview_.empty())preview.laneBlend.clear();
            return connectorGrips(document_->network,preview);
        }
    } catch(const std::exception&) { /* An invalid draft still needs draggable grips. */ }
    return points;
}
void EditorCanvas::cancel() { resetGesture(); redraw(); }
// Everything cancel() forgets, without the repaint. A caller that is about to redraw for its own
// reasons takes this one instead: rebuilding the scene is the most expensive thing the canvas
// does, and paying for two of them in one event was the whole cost of a click on a large
// network. The callbacks stay here, in the order cancel() ran them, so the only difference a
// caller can observe is the frame that is no longer drawn and immediately thrown away.
void EditorCanvas::resetGesture() {
    clearHover();
    copyPick_.clear();copyArmed_=copyDragging_=false;copyOffset_={};
    groupDrag_=groupDragging_=false;groupOffset_={};
    rotationPivot_.reset();rotationDegrees_=0;rotationDragging_=false;
    endpointDrag_.reset();endpointDraft_.reset();handleOffset_={};
    creating_=false;gestureTarget_.reset();decisionDrag_.reset();headDrag_.reset();detectorDrag_.reset();lineDrag_.reset();hoverHead_.reset();gestureFrom_.reset();rangeCorner_=0;laneResize_.reset();previewLinkCount_=0;
    draft_.clear(); preview_.clear(); original_.clear(); vertex_ = -1; band_.reset();
    connectorFrom_.reset(); connectorHover_.reset(); dragging_ = false; panning_ = false;
    clearRouteDraft(); counterDraft_.clear(); sectionStart_.reset(); zoneDraft_.clear(); draftPointer_.reset();
    if (hooks.connectorDraftChanged) hooks.connectorDraftChanged();
}
Point EditorCanvas::world(QPoint position, bool snapped) const {
    const auto p = mapToScene(position); Point result{p.x(), p.y()};
    if (snapped && snap && grid > 0) { result.x = std::round(result.x/grid)*grid; result.y = std::round(result.y/grid)*grid; }
    return result;
}
std::pair<std::string, double> EditorCanvas::hit(Point p,bool connectors) const {
    const auto hits=hitObjects(p,connectors);
    return hits.empty()?std::pair<std::string,double>{}:hits.front();
}
void EditorCanvas::scheduleRedraw() {
    if (redrawPending_) return;
    redrawPending_ = true;
    QMetaObject::invokeMethod(this, [this] { if (redrawPending_) redraw(); }, Qt::QueuedConnection);
}
void EditorCanvas::redraw() {
    redrawPending_=false;
    // The whole viewport is repainted below, so no item reports its own area while the drawing is replaced:
    // summing one region over thousands of items was a quarter of a zoom step on a large network (D886).
    struct Quiet {
        QGraphicsView& view; ViewportUpdateMode mode;
        explicit Quiet(QGraphicsView& v):view(v),mode(v.viewportUpdateMode()){view.setViewportUpdateMode(NoViewportUpdate);}
        ~Quiet(){view.setViewportUpdateMode(mode);view.viewport()->update();}
    } const quiet(*this);
    previewRouteEnd_=nullptr;previewTint_=nullptr;runItems_.clear();runVehicles_.clear();runBaked_.clear();labels_.clear();scene_.clear();pruneConnectorCache();
    if (runLayerBaked_) { runLayerBaked_=false; resetCachedContent(); }
    if (grid != cachedGrid_) { cachedGrid_ = grid; resetCachedContent(); }
    if (!document_) return;
    updateConflictRelated();
    const auto& bg=document_->background;
    if (backgroundVisible_ && !bg.pngBase64->empty()) {
        if (cachedImage_ != bg.pngBase64) {
            image_.loadFromData(QByteArray::fromBase64(QByteArray::fromStdString(*bg.pngBase64)), "PNG");
            cachedImage_ = bg.pngBase64;
        }
        auto* image=scene_.addPixmap(image_);
        const double a=bg.rotation*std::numbers::pi/180, s=bg.metresPerPixel;
        image->setTransform(QTransform(std::cos(a)*s,std::sin(a)*s,std::sin(a)*s,-std::cos(a)*s,bg.x,bg.y));
        image->setOpacity(bg.opacity); image->setZValue(-200000);
    }
    creationPreviewDrawn_=drawCreationPreview(); // D433: first, so the draft lines below know it
    drawZones(); // M8.6a: below every Link
    drawNodes(); // S0.1: an outline over the junction
    drawStreetSegments(); // S3.3b
    const auto primary = selected();
    for (auto link : document_->network.links) {
        if(!levelVisible(link.level))continue;
        const auto& appearance=style(link.displayType);const double z=link.level*100.;
        if (link.id==primary && !preview_.empty()) link.geometry=preview_;
        previewLinkLanes(link);
        const QColor colour(QString::fromStdString(appearance.linkColor));
        const auto road=linkCentreline(link,document_->network.drivingSide);
        if(!std::isfinite(polylineLength(road)) || polylineLength(road)<=0) {
            // Invalid transient geometry must remain a cancellable gesture, not an exception
            // from pointAlong while painting. The release command will reject it atomically.
            addPreviewPath(path(link.geometry),z+5,canvasStyle::previewPen(canvasStyle::error()));continue;
        }
        if (wireframe_) { drawCentreLine(link.id,road,colour,z+2);drawGeometryHandles(link.id,road,false);continue; }
        // Drawn lines only: an edge offset round a bend tighter than the lane can loop back on
        // itself, which fills as a hole and reads as a tear in the road.
        const auto left=trimSelfIntersections(laneBoundaryGeometry(link,0,document_->network.drivingSide));
        const auto right=trimSelfIntersections(laneBoundaryGeometry(link,link.lanes.size(),document_->network.drivingSide));
        auto surface=path(left);for(auto it=right.rbegin();it!=right.rend();++it)surface.lineTo(q(*it));surface.closeSubpath();
        scene_.addPath(surface,QPen(Qt::NoPen),QBrush(colour))->setZValue(z+canvasStyle::surfaceLayer);
        double narrowest=std::numeric_limits<double>::infinity();
        for(const auto& lane:link.lanes)narrowest=std::min(narrowest,lane.width);
        double roadWidth=0;for(const auto& lane:link.lanes)roadWidth+=lane.width;
        addKerb(surface,link.level,roadWidth,link.id);
        if(canvasStyle::laneMarkingsReadable(narrowest,viewScale()))
        for(const auto& marking:markingStrokes(canvasStyle::paintedLinkMarkings(linkMarkings(link,document_->network.drivingSide)))) {
            const auto pen=canvasStyle::markingPen(QColor(QString::fromStdString(appearance.laneColor)),marking.type);
            auto* mark=scene_.addPath(canvasStyle::markingPath(marking.geometry,marking.type,appearance.laneDash,appearance.laneGap),pen);
            mark->setZValue(z+canvasStyle::linkMarkingLayer);mark->setData(0,QStringLiteral("road-marking"));mark->setData(1,QString::fromStdString(link.id));
        }
        // Direction of travel is shown on the selection outline (drawObjectFeedback), not mid-road.
        drawObjectFeedback(link.id,surface,z+2.5,{left,right});
        drawGeometryHandles(link.id,road,false);
    }
    drawConnectors();
    drawLaneHandles();
    drawCopyPreview();drawRotationPreview();drawDemandOverlay();
    drawConflicts();
    drawCounters();
    drawSections();
    drawDetectors();
    drawHeads();
    if (band_) {
        // A box, not a line: a solid hairline over its wash, with no casing (D306).
        QColor wash=canvasStyle::active(); wash.setAlpha(30);
        scene_.addRect(*band_,canvasStyle::previewPen(canvasStyle::active(),1),QBrush(wash))->setZValue(200009);
    }
    if (!draft_.empty()) {
        const auto pen=canvasStyle::previewPen(canvasStyle::active());
        if(!creationPreviewDrawn_)addPreviewPath(path(draft_),200008,pen)->setData(0,QStringLiteral("creation-draft"));
        if(!creationPreviewDrawn_)for (auto p:draft_) { const double r=3/viewScale(); scene_.addEllipse(p.x-r,p.y-r,2*r,2*r,pen)->setZValue(8); }
    }
    auto extent=scene_.itemsBoundingRect().adjusted(-10000,-10000,10000,10000).united(QRectF(-10000,-10000,20000,20000));
    if (document_->map) {
        const auto& r=document_->map->reference;
        extent=extent.united(QRectF(r.anchorWorldX-mapOverviewRadius,r.anchorWorldY-mapOverviewRadius,
            2*mapOverviewRadius,2*mapOverviewRadius));
    }
    // Apply the complete extent once: an intermediate network-only rectangle clamps a
    // panned map back toward the roads. Keep the current camera reachable on every redraw.
    const auto visible=mapToScene(viewport()->rect()).boundingRect();
    extent=extent.united(visible.adjusted(-visible.width(),-visible.height(),visible.width(),visible.height()));
    scene_.setSceneRect(extent);
    updateMapOverlay();placeLabels(); // place after reserving the HUD/map overlays
    bakeRunLayer();drawRunItems();
}
double EditorCanvas::minimumViewScale() const {
    if (!document_ || !document_->map) return 0.05;
    // A large window must still fit inside the bounded overview when centred on
    // its reference. Leave a little room for integer scrollbar rounding.
    return std::max(0.0005,1.01*std::hypot(viewport()->width(),viewport()->height())/(2*mapOverviewRadius));
}
void EditorCanvas::fitNetwork() {
    QRectF bounds;
    for(auto* item:scene_.items()) {
        if(dynamic_cast<CanvasLabel*>(item)||item->data(0)==QStringLiteral("label-leader"))continue;
        if(item->isVisible())bounds=bounds.isNull()?item->sceneBoundingRect():bounds.united(item->sceneBoundingRect());
    }
    for(auto* item:runBaked_)bounds=bounds.isNull()?item->sceneBoundingRect():bounds.united(item->sceneBoundingRect());
    if(bounds.isEmpty())bounds=QRectF(-50,-50,100,100);
    // Labels remain in screen pixels. Reserve room around the geometry rather than fitting their
    // unscaled scene rectangles and then pushing the fixed-size callouts outside the viewport.
    // D461: only labels that show at Fit -- an unpinned on-lane rate hides when zoomed out (D460).
    double labelWidth=0;int kept=0;
    for(const auto* label:labels_)if(!label->laneSlot() || label->pinned()) {
        labelWidth=std::max(labelWidth,label->boundingRect().width()+20);++kept;
    }
    const double horizontal=std::min(viewport()->width()*.23,std::max(16.,labelWidth));
    const double vertical=kept==0?16.:std::min(90.,viewport()->height()*.24);
    const double scale=std::clamp(std::min(std::max(1.,viewport()->width()-2*horizontal)/std::max(1.,bounds.width()),
        std::max(1.,viewport()->height()-2*vertical)/std::max(1.,bounds.height())),minimumViewScale(),100.);
    setTransform(QTransform::fromScale(scale,-scale));centerOn(bounds.center());redraw();scheduleMapUpdate();
}
void EditorCanvas::drawBackground(QPainter* painter,const QRectF& rect) {
    painter->fillRect(rect,editorDesign::role(QPalette::Base));
    paintMap(painter,rect);
    // Two tiers, chosen from the view's level of detail: minor lines never closer than 8 px,
    // a major line every tenth. Each line is a one-device-pixel cosmetic pen centred on a
    // device pixel (+0.5), so it stays a sharp hairline at any devicePixelRatio.
    const auto tiers=editorDesign::gridTiers(grid,editorDesign::levelOfDetail(painter->worldTransform()));
    if (tiers.minor<=0) { paintRunLayer(painter,rect); return; } // the run layer lies over the grid, as its items did
    const auto device=painter->deviceTransform();
    // A rotated view (the behaviour lab's heading-up camera, D166) has no pixel grid to snap to.
    const bool rotated=std::abs(device.m12())>1e-9;
    const auto snapX=[&](double x){return rotated?x:editorDesign::snapHairline(x,device.m11(),device.dx());};
    const auto snapY=[&](double y){return rotated?y:editorDesign::snapHairline(y,device.m22(),device.dy());};
    const auto lines=[&](double step,const QColor& colour,bool skipMajor) {
        painter->setPen(editorDesign::hairlinePen(colour));
        const auto major=[&](double v){return std::fmod(std::abs(v)+step/2,step*10)<step;};
        for(double x=std::floor(rect.left()/step)*step;x<=rect.right();x+=step)
            if(!(skipMajor&&major(x))) painter->drawLine(QPointF(snapX(x),rect.top()),QPointF(snapX(x),rect.bottom()));
        for(double y=std::floor(rect.top()/step)*step;y<=rect.bottom();y+=step)
            if(!(skipMajor&&major(y))) painter->drawLine(QPointF(rect.left(),snapY(y)),QPointF(rect.right(),snapY(y)));
    };
    lines(tiers.minor,editorDesign::role(QPalette::Midlight),true);
    lines(tiers.major,editorDesign::role(QPalette::Mid),false);
    paintRunLayer(painter,rect);
}
bool EditorCanvas::event(QEvent* e) {
    // The scroll area lays out its viewport while handling the event, so the corner overlays are
    // placed afterwards, against the new viewport (D197).
    const bool handled=QGraphicsView::event(e);
    if (e->type()==QEvent::Resize || e->type()==QEvent::Show) {scheduleMapUpdate();updateMapOverlay();placeLabels();}
#if QT_VERSION >= QT_VERSION_CHECK(6,6,0)
    // drawBackground() snaps its hairlines to device pixels, so a cache drawn at another
    // pixel ratio would blur them.
    if (e->type()==QEvent::DevicePixelRatioChange) {resetCachedContent();scheduleMapUpdate();}
#endif
    return handled;
}
void EditorCanvas::wheelEvent(QWheelEvent* e) {
    clearHover();scheduleRedraw(); // asked before the view moves, so it comes before the paint that asks for
    const auto before=mapToScene(e->position().toPoint());
    const double old=viewScale(), next=std::clamp(old*std::pow(1.0015,e->angleDelta().y()),minimumViewScale(),100.0);
    // Reserve the next viewport before changing scale, so Qt cannot clamp its scroll
    // range and discard the geographic point beneath the pointer at overview zooms.
    const auto visible=mapToScene(viewport()->rect()).boundingRect();const double ratio=old/next;
    const QRectF nextView(before+(visible.topLeft()-before)*ratio,before+(visible.bottomRight()-before)*ratio);
    scene_.setSceneRect(scene_.sceneRect().united(nextView.adjusted(-nextView.width(),-nextView.height(),nextView.width(),nextView.height())));
    scale(next/old,next/old);scheduleMapUpdate();
    const auto after=mapToScene(e->position().toPoint());
    const auto centre=mapToScene(viewport()->rect().center()); centerOn(centre+before-after); e->accept();
}
}
