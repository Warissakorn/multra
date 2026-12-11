// A route's surface tint and its origin/destination bars, stored or previewed (D96, D435, D508,
#include "road_crossbar.hpp"
// D509, D509c). The tint lies between the two bars only, inset from the road's outer edges, in
// its own colour; a preview re-tints in place while the pointer moves along one road.
#include "canvas.hpp"
#include "canvas_style.hpp"
#include "../project/route_destination.hpp"
#include "../model/network/conflict_display.hpp"
#include <QGraphicsPathItem>
#include <QPainterPathStroker>
#include <algorithm>
#include <cmath>

namespace multra {
namespace {
QPainterPath polylinePath(const std::vector<Point>& points) {
    QPainterPath path;
    if(points.empty())return path;
    path.moveTo(points.front().x,points.front().y);
    for(std::size_t i=1;i<points.size();++i)path.lineTo(points[i].x,points[i].y);
    return path;
}
// The chain up to where it last crosses the destination bar (lengthened a little past both rails,
// so a kerb lane's centre still meets it). A chain the bar does not cross is kept whole.
std::vector<Point> cutAtBar(const std::vector<Point>& chain,const RoadCrossbar& bar) {
    QLineF across(bar.first.x,bar.first.y,bar.second.x,bar.second.y);
    const auto grow=across.length()>0?QPointF(across.dx(),across.dy())/across.length()*2.0:QPointF();
    across=QLineF(across.p1()-grow,across.p2()+grow);
    std::optional<std::pair<std::size_t,QPointF>> cut;
    for(std::size_t i=1;i<chain.size();++i) {
        QPointF at;
        if(QLineF(chain[i-1].x,chain[i-1].y,chain[i].x,chain[i].y).intersects(across,&at)==QLineF::BoundedIntersection)cut={{i,at}};
    }
    if(!cut)return chain;
    std::vector<Point> out(chain.begin(),chain.begin()+static_cast<std::ptrdiff_t>(cut->first));
    out.push_back({cut->second.x(),cut->second.y()});
    return out;
}
// D509d: 0.6 m inside the painted rails (D509c had 0.8 m), at most a quarter of the narrowest
// lane, so a grey edge shows between the tint and the selection outline (a conflict area keeps
// kConflictRailOffset).
constexpr double kRouteTintInset=0.6;
double tintInset(const Network& n,const std::vector<std::string>& segments) {
    double narrowest=std::numeric_limits<double>::infinity();
    for(const auto& id:segments) {
        for(const auto& l:n.links)if(l.id==id)for(const auto& lane:l.lanes)narrowest=std::min(narrowest,lane.width);
        for(const auto& c:n.connectors)if(c.id==id)for(const auto w:c.laneWidths)narrowest=std::min(narrowest,w);
    }
    return std::isfinite(narrowest)?std::min(kRouteTintInset,0.25*narrowest):0;
}
// D800 (#174 image 4): the lanes' corridors are inset by the same margin as the road, so a
// Connector's band and the Link lane it joins have one width. Insetting the road alone left the
// band full width inside the Link and narrower on the Connector: a step at the mouth's corner.
// Each chain runs on 2*inset past its ends first (D801), so the erosion leaves its start and end in place.
std::vector<Point> extended(std::vector<Point> chain,double by) {
    if(chain.size()<2 || by<=0)return chain;
    const auto push=[&](Point from,Point to)->Point{const double d=std::hypot(to.x-from.x,to.y-from.y);
        return d>0?Point{to.x+(to.x-from.x)/d*by,to.y+(to.y-from.y)/d*by}:to;};
    const auto head=push(chain[1],chain[0]),tail=push(chain[chain.size()-2],chain.back());
    chain.insert(chain.begin(),head);chain.push_back(tail);
    return chain;
}
QPainterPath tintPath(const std::vector<std::vector<Point>>& chains,const QPainterPath& roads,double width,
                      const std::optional<RoadCrossbar>& end,double inset) {
    // D801 (#175): each chain is stroked `inset` wider on both sides, so neighbouring lanes overlap and
    // their union has no seam along the lane line; round joins keep a curve's boundary smooth. The
    // union is then eroded by a disc of 2*inset (a round-joined stroke of its boundary), which leaves
    // every outer edge `inset` inside the lane and throws no spike at a curve's many small corners.
    QPainterPathStroker stroke;stroke.setWidth(width+2*inset);stroke.setCapStyle(Qt::FlatCap);stroke.setJoinStyle(Qt::RoundJoin);
    QPainterPath corridors;corridors.setFillRule(Qt::WindingFill);
    for(const auto& chain:chains)corridors=corridors.united(stroke.createStroke(polylinePath(extended(end?cutAtBar(chain,*end):chain,2*inset))));
    corridors=corridors.simplified();
    if(inset>0) {
        QPainterPathStroker shrink;shrink.setWidth(4*inset);shrink.setJoinStyle(Qt::RoundJoin);
        corridors=corridors.subtracted(shrink.createStroke(corridors));
    }
    return roads.intersected(corridors);
}
double widestLane(const Network& n) {
    double width=0;
    for(const auto& l:n.links)for(const auto& lane:l.lanes)width=std::max(width,lane.width);
    for(const auto& c:n.connectors)for(const auto w:c.laneWidths)width=std::max(width,w);
    return width;
}
std::optional<RoadCrossbar> originBar(const Network& n,const std::string& object,std::optional<double> station) {
    if(station)for(const auto& link:n.links)if(link.id==object) {
        const auto axis=linkCentreline(link,n.drivingSide);
        return roadCrossbar(axis,laneBoundaryGeometry(link,0,n.drivingSide),laneBoundaryGeometry(link,link.lanes.size(),n.drivingSide),
            matchedStation(link.geometry,axis,*station),link.level);
    }
    return objectCrossbar(n,object,false);
}
}
// The preview's destination: a traced or released end on the preview's last road, else where a
// Ctrl+right release on the hovered road would place it (none, its far end, within 10 px of it).
std::optional<RouteDestination> EditorCanvas::previewDestination() const {
    const auto& segments=routePreview_.empty()?routeDraft_:routePreview_;
    if(segments.empty())return std::nullopt;
    if(routeEnd_ && routeEnd_->objectId==segments.back())return routeEnd_;
    if(routeTracing_ || segments==routeDraft_ || !routeHover_ || routeHover_->objectId!=segments.back())return std::nullopt;
    const auto geometry=routeDestinationGeometry(document_->network,routeHover_->objectId);
    if(geometry.size()<2 || (polylineLength(geometry)-routeHover_->station)*viewScale()<=10)return std::nullopt;
    return routeHover_;
}
void EditorCanvas::drawRouteOverlay(const std::vector<std::string>& segments,const std::string& id,bool preview) {
    if(segments.empty())return;
    const auto& n=document_->network;
    auto destination=preview?previewDestination():std::optional<RouteDestination>{};
    if(!preview && document_->definition) {
        const auto found=document_->definition->routeDestinations.find(id);
        if(found!=document_->definition->routeDestinations.end())destination=found->second;
    }
    auto position=preview?routeStartPosition_:std::optional<double>{};
    if(!preview && document_->definition)for(const auto& decision:document_->definition->routingDecisions)
        for(const auto& entry:decision.routes)if(entry.routeId==id && decision.position)position=decision.position;
    // Keep D96's compiled spans: tint never extends upstream of a mid-Link arrival.
    // Clip a lane-centre corridor to real road surfaces rather than inventing another road.
    QPainterPath roads;
    for(const auto& object:segments) {
        const auto level=objectLevel(object);
        if(level && levelVisible(*level))roads=roads.united(objectShape(object));
    }
    if(const double inset=tintInset(n,segments);inset>0) {
        // Close the seams where a Link meets a Connector first (their shapes touch, not share an
        // edge), so only the outer road edge is inset, not each object's ends.
        constexpr double seam=0.1;
        QPainterPathStroker close;close.setWidth(2*seam);close.setJoinStyle(Qt::MiterJoin);
        roads=roads.united(close.createStroke(roads)).simplified();
        QPainterPathStroker edge;edge.setWidth(2*(inset+seam));edge.setJoinStyle(Qt::MiterJoin);
        roads=roads.subtracted(edge.createStroke(roads));
    }
    // D792: the chosen route's selected objects, outlined together (drawObjectFeedback skips them).
    if(!preview && id==highlightedRoute_) {
        QPainterPath chosen;
        for(const auto& object:segments)if(isSelected(object)) {
            const auto level=objectLevel(object);
            if(level && levelVisible(*level))chosen=chosen.united(objectShape(object));
        }
        if(!chosen.isEmpty()) {
            chosen=chosen.simplified();
            QPen pen(canvasStyle::selection(),1.5);pen.setCosmetic(true);pen.setJoinStyle(Qt::RoundJoin);
            QColor fill=canvasStyle::selection();fill.setAlpha(32);
            auto* outline=scene_.addPath(chosen,pen,QBrush(fill));outline->setZValue(200003.5);
            outline->setData(0,QStringLiteral("object-feedback"));outline->setData(1,QString::fromStdString(id));
            outline->setData(2,QStringLiteral("selected-route"));
        }
    }
    // D789: the lanes the route's vehicles use, from the one module the compiler's lanes come from.
    auto chains=routeLaneBand(n,segments,position);
    const auto endObject=destination?destination->objectId:segments.back();
    const auto endBar=objectCrossbar(n,endObject,true,destination?std::optional<double>(destination->station):std::nullopt);
    // D509: the tint stops at the destination bar; vehicles still drive on to the road's end.
    auto* overlay=scene_.addPath(tintPath(chains,roads,widestLane(n),destination?endBar:std::nullopt,tintInset(n,segments)),QPen(Qt::NoPen),QBrush(canvasStyle::routeTint(preview)));
    overlay->setZValue(200004);overlay->setData(0,preview?QStringLiteral("route-draft"):QStringLiteral("route-overlay"));
    overlay->setData(1,QString::fromStdString(id));
    if(preview){previewTint_=overlay;previewChains_=std::move(chains);previewRoads_=roads;}
    const auto mark=[&](std::optional<RoadCrossbar> bar,bool end) {
        if(!bar || !levelVisible(bar->level))return;
        // D435: origin green, destination red; D508: the inputs' thin bar; D509: canvas tones that
        // read on every road, with no Base casing even while the bar moves (owner: no white frame).
        auto* line=new RoadCrossbarItem(*bar,end?canvasStyle::routeEnd():canvasStyle::routeStart(),viewScale());
        scene_.addItem(line);line->setZValue(200008.5); // D508: above a placed decision's bar of the same width
        if(preview && end)previewRouteEnd_=line;
        line->setData(0,end?QStringLiteral("route-end"):QStringLiteral("route-start"));line->setData(1,QString::fromStdString(id));
    };
    mark(originBar(n,segments.front(),position),false);
    // D508: a draft that is only its origin has no destination yet, so no red bar at its far end.
    if(!preview || destination || segments.size()>1)mark(endBar,true);
}
// The preview follows the pointer along one road without a scene rebuild: the destination bar
// moves and the tint is re-cut at it from the chains drawRouteOverlay kept.
void EditorCanvas::retintRoutePreview() {
    if(!document_ || !previewTint_)return;
    const auto& n=document_->network;
    const auto& segments=routePreview_.empty()?routeDraft_:routePreview_;
    if(segments.empty())return;
    const auto destination=previewDestination();
    const auto bar=objectCrossbar(n,destination?destination->objectId:segments.back(),true,
                                  destination?std::optional<double>(destination->station):std::nullopt);
    if(previewRouteEnd_ && bar)previewRouteEnd_->setLine(bar->first.x,bar->first.y,bar->second.x,bar->second.y);
    previewTint_->setPath(tintPath(previewChains_,previewRoads_,widestLane(n),destination?bar:std::nullopt,tintInset(n,segments)));
}
bool EditorCanvas::onHighlightedRoute(const std::string& object) const {
    if(highlightedRoute_.empty() || !document_ || !document_->definition)return false;
    for(const auto& route:document_->definition->routes)if(route.id==highlightedRoute_)
        return std::find(route.segmentIds.begin(),route.segmentIds.end(),object)!=route.segmentIds.end();
    return false;
}
// D792: the draft's origin bar alone, while no reachable destination is hovered.
void EditorCanvas::drawRouteDraftOrigin() {
    if(!document_ || routeDraft_.empty())return;
    const auto bar=originBar(document_->network,routeDraft_.front(),routeStartPosition_);
    if(!bar || !levelVisible(bar->level))return;
    auto* line=new RoadCrossbarItem(*bar,canvasStyle::routeStart(),viewScale());
    scene_.addItem(line);line->setZValue(200008.5);
    line->setData(0,QStringLiteral("route-start"));
}
}
