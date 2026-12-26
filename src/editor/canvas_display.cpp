#include "canvas.hpp"
#include "canvas_style.hpp"
#include <QKeyEvent>
#include <QPainterPathStroker>
#include <algorithm>
#include <cmath>
namespace multra {
const DisplayType& EditorCanvas::style(const std::string& id) const {
    for(const auto& type:display_.types)if(type.id==id)return type;
    for(const auto& type:display_.types)if(type.id=="default")return type;
    static const DisplayType absent{};return absent;
}
// D423: the road edge is decoration under every surface of its level -- no hit, tool or selection
// reads it. D461: it stays while the whole road is 2 px wide, not only while lanes are readable.
void EditorCanvas::addKerb(const QPainterPath& surface,double level,double roadWidth,const std::string& id) {
    if(surface.isEmpty() || !canvasStyle::roadEdgeReadable(roadWidth,viewScale()))return;
    auto* kerb=scene_.addPath(surface,canvasStyle::kerbPen(),QBrush(Qt::NoBrush));
    kerb->setZValue(level*100.+canvasStyle::kerbLayer);
    kerb->setData(0,QStringLiteral("road-kerb"));kerb->setData(1,QString::fromStdString(id));
}
std::vector<std::pair<std::string,double>> EditorCanvas::hitObjects(Point p,bool connectors) const {
    struct Hit {std::string id;double station{},distance{};int level{},order{};};
    std::vector<Hit> hits;
    if(!document_)return {};
    const double tolerance=6/viewScale();
    QPainterPathStroker stroke;stroke.setWidth(tolerance*2);
    // Every mouse move lands here, so an object whose padded bounds miss the point is rejected
    // before the stroke is built. Three tolerances cover the stroke's half-width, square cap and
    // miter limit with room to spare; the distance is only worked out for objects that are hit.
    const QPointF cursor(p.x,p.y);
    const auto contains=[&](const QPainterPath& shape) {
        const double pad=3*tolerance;
        if(!shape.boundingRect().adjusted(-pad,-pad,pad,pad).contains(cursor))return false;
        return shape.contains(cursor) || stroke.createStroke(shape).contains(cursor);
    };
    const auto proximity=[&](const std::vector<Point>& geometry){
        const auto point=pointAlong(geometry,stationOfClosestPoint(geometry,p));return std::hypot(point.x-p.x,point.y-p.y);
    };
    for(const auto& l:document_->network.links)if(levelVisible(l.level) && contains(linkShape(l))) {
        double distance=1e300;
        for(const auto& lane:l.lanes)distance=std::min(distance,proximity(laneGeometry(l,lane.id,document_->network.drivingSide)));
        hits.push_back({l.id,stationOfClosestPoint(l.geometry,p),distance,l.level,1});
    }
    if(connectors)for(const auto& c:document_->network.connectors)if(levelVisible(c.level) && contains(connectorShape(c))) {
        double distance=proximity(c.geometry);
        for(const auto& path:cachedPaths(c))distance=std::min(distance,proximity(path.geometry));
        hits.push_back({c.id,stationOfClosestPoint(c.geometry,p),distance,c.level,4});
    }
    if(connectors)for(const auto& h:document_->network.signalHeads)if(contains(headShape(h)))
        if(const auto at=headPosition(h);at && levelVisible(at->second))hits.push_back({h.id,h.position,-1,at->second,10});
    if(connectors)for(const auto& x:document_->network.detectors)if(const auto zone=detectorShape(x)) // under a head, over its road
        if(levelVisible(zone->first.level) && contains(zone->second))hits.push_back({x.id,x.position,-.5,zone->first.level,9});
    std::stable_sort(hits.begin(),hits.end(),[](const auto& a,const auto& b){
        if(a.level!=b.level)return a.level>b.level;
        if(std::abs(a.distance-b.distance)>1e-7)return a.distance<b.distance;
        return a.order>b.order;
    });
    std::vector<std::pair<std::string,double>> result;for(const auto& hit:hits)result.emplace_back(hit.id,hit.station);
    return result;
}
std::optional<LaneReference> EditorCanvas::nearestLane(Point p) const {
    if(!document_)return {};
    const auto hits=hitObjects(p,false);if(hits.empty())return {};
    for(const auto& l:document_->network.links)if(l.id==hits.front().first) {
        double best=1e300;std::optional<LaneReference> result;
        for(const auto& lane:l.lanes) {
            const auto g=laneGeometry(l,lane.id,document_->network.drivingSide);
            const auto at=pointAlong(g,stationOfClosestPoint(g,p));const double distance=std::hypot(p.x-at.x,p.y-at.y);
            if(distance<best){best=distance;result=LaneReference{l.id,lane.id};}
        }
        return result;
    }
    return {};
}
void EditorCanvas::cycleOverlap() {
    if(mouseGestureActive() || (tool_!=Tool::select && tool_!=Tool::conflict))return;
    if(tool_==Tool::conflict) {
        // The next area under the last click, the way Tab cycles objects under Select.
        const auto areas=conflictsAt(lastPick_);if(areas.empty())return;
        const auto at=std::find(areas.begin(),areas.end(),highlightedConflict_);
        const auto& next=areas[at==areas.end()?0:(static_cast<std::size_t>(at-areas.begin())+1)%areas.size()];
        if(hooks.conflictPicked)hooks.conflictPicked(next);
        return;
    }
    const auto hits=hitObjects(lastPick_);if(hits.empty())return;
    const auto at=std::find_if(hits.begin(),hits.end(),[&](const auto& hit){return hit.first==selected();});
    const auto i=at==hits.end()?0:(static_cast<std::size_t>(std::distance(hits.begin(),at))+1)%hits.size();
    select(hits[i].first);
}
bool EditorCanvas::focusNextPrevChild(bool next) {
    if(mouseGestureActive())return true; // Tab must not move focus away from an unfinished draft.
    return QGraphicsView::focusNextPrevChild(next);
}
}
