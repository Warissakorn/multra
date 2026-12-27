#include "canvas.hpp"
#include "road_crossbar.hpp"
#include "canvas_style.hpp"
#include "vehicle_shape.hpp"
#include "vehicle_color.hpp"
#include "vehicle_pose.hpp"
#include "../core/routes.hpp"
#include "../core/simulation.hpp"
#include <QGraphicsEllipseItem>
#include <QGraphicsPathItem>
#include "run_vehicle_item.hpp"
#include <QPainter>
#include <QStyleOptionGraphicsItem>
#include <algorithm>
#include <cmath>
#include <map>
#include <numbers>
#include <optional>
namespace multra {
void EditorCanvas::setRunNetwork(const Network& network) {
    runAxlePaths_.clear();runLaneChangePaths_.clear();
    runGeometry_.clear();runEquations_.clear();runLevels_.clear();runStyles_.clear();runHeadBars_.clear();runDetectors_.clear();
    for(const auto& x:network.detectors)if(const auto zone=detectorShape(x))runDetectors_[x.id]={zone->second,zone->first.level};
    // Keyed by SECTION, from the same table buildScenario compiled the scenario from, so every
    // segment a vehicle can be located on has geometry here. A lane with nothing attached to its
    // body is one section carrying the lane's own id, which is what the map held before.
    for(const auto& head:network.signalHeads)
        if(const auto bar=signalCrossbar(network,head))runHeadBars_.emplace(head.id,*bar);
    const auto table=runtimeSections(network);
    for(const auto& section:table.sections)for(const auto& l:network.links)if(l.id==section.linkId) {
        runGeometry_[section.id]=section.geometry;runLevels_[section.id]=l.level;runStyles_[section.id]=l.displayType;
    }
    for(const auto& c:network.connectors)for(const auto& p:connectorPaths(network,c)) {
        runGeometry_[p.id]=p.geometry;if(p.equation)runEquations_[p.id]=*p.equation;runLevels_[p.id]=c.level;runStyles_[p.id]=c.displayType;
    }
}
void EditorCanvas::setRunFollow(std::optional<std::uint64_t> vehicleId, bool headingUp) {
    // Leaving heading-up returns north to the top at the same scale.
    if(runHeadingUp_ && !headingUp){const double s=viewScale();setTransform(QTransform::fromScale(s,-s));}
    runFollow_=vehicleId;runHeadingUp_=headingUp;drawRunItems();
}
void EditorCanvas::setRunFrame(const SimState& frame) {
    // Scenarios are owned immutable snapshots, not mutable documents/revisions.
    const bool started=frame.scenario && !runFrame_.scenario;
    if(frame.scenario!=runFrame_.scenario){runAxlePaths_.clear();runLaneChangePaths_.clear();dropRunVehicles(true);}
    runFrame_=frame;
    if(started && document_){redraw();return;} // D423: the static scene drops edit-only decoration once, then bakes
    if(!runLayerBaked_)bakeRunLayer();
    drawRunItems();
}
// Clear the snapshot-derived geometry and head bars together; Reset restores Edit bars.
void EditorCanvas::clearRunFrame() {runAxlePaths_.clear();runLaneChangePaths_.clear();runFrame_={};runGeometry_.clear();runEquations_.clear();runLevels_.clear();runStyles_.clear();runHeadBars_.clear();runDetectors_.clear();runPhaseTags_.clear();redraw();}
void EditorCanvas::bakeRunLayer() {
    if(!runLayerCache_ || !runFrame_.scenario || runLevels_.empty())return;
    // Everything a vehicle (level·100 + 11) is drawn over on the lowest level: surfaces, markings,
    // Connectors, zones, Nodes, conflict areas. Higher levels, counters and overlays stay live.
    const auto lowest=std::min_element(runLevels_.begin(),runLevels_.end(),[](const auto& a,const auto& b){return a.second<b.second;})->second;
    const double below=lowest*100.+11;
    for(auto* item:scene_.items(Qt::AscendingOrder)) {
        if(item->zValue()>=below || !item->isVisible() || item->parentItem() || !item->childItems().isEmpty() ||
           (item->flags()&QGraphicsItem::ItemIgnoresTransformations))continue;
        item->setVisible(false);runBaked_.push_back(item);
    }
    runLayerBaked_=true;resetCachedContent();
}
void EditorCanvas::paintRunLayer(QPainter* painter,const QRectF& rect) {
    // In stacking order, each item with its own transform and opacity, as the scene would paint it.
    for(auto* item:runBaked_) {
        if(!item->sceneBoundingRect().intersects(rect))continue;
        // QGraphicsView fills its background cache in Source mode; items blend over what lies below.
        painter->save();painter->setRenderHints(renderHints());painter->setCompositionMode(QPainter::CompositionMode_SourceOver);painter->setTransform(item->sceneTransform(),true);painter->setOpacity(item->opacity());
        QStyleOptionGraphicsItem option;option.exposedRect=item->boundingRect();
        item->paint(painter,&option,nullptr);
        painter->restore();
    }
}
void EditorCanvas::dropRunVehicles(bool all) {
    std::erase_if(runVehicles_,[&](auto& entry) {
        if(!all && entry.second.seen){entry.second.seen=false;return false;}
        scene_.removeItem(entry.second.item);delete entry.second.item;return true;
    });
}
void EditorCanvas::drawRunItems() {
    for(auto* item:runItems_){scene_.removeItem(item);delete item;}runItems_.clear();
    if(!runFrame_.scenario){dropRunVehicles(true);return;}
    // style() already falls back to the default type, so resolve without at(): a segment
    // missing here must degrade like one missing from marker()'s geometry map, not throw
    // out of a paint callback.
    const auto styleOf=[&](const std::string& segment)->const DisplayType& {
        const auto it=runStyles_.find(segment);
        return style(it==runStyles_.end()?std::string{}:it->second);
    };
    for(std::size_t slot=0;slot<runFrame_.scenario->signalHeads.size();++slot) {
        const auto& h=runFrame_.scenario->signalHeads[slot];
        const auto found=runHeadBars_.find(h.id);
        if(found==runHeadBars_.end() || !levelVisible(found->second.level))continue;
        const auto color=headColorNow(runFrame_,slot);
        const auto& bar=found->second;
        // D199/D435: the lit lamp's position carries the state as well as its hue.
        auto* item=new SignalHeadItem(bar,
            color==SignalColor::red?canvasStyle::error():color==SignalColor::green?canvasStyle::ok():canvasStyle::warning(),
            viewScale(),false,color==SignalColor::red?SignalCue::stop:color==SignalColor::green?SignalCue::go:SignalCue::caution);
        scene_.addItem(item);item->setZValue(found->second.level*100.+12);
        item->setData(0,QStringLiteral("run-signal"));item->setData(1,QString::fromStdString(h.id));runItems_.push_back(item);
    }
    drawRunDetectors();
    // D97: each vehicle is its type's true length x width, front bumper at the located station.
    // Below a few pixels the size is floored so a vehicle never vanishes when zoomed far out.
    // Interior detail also needs enough width, especially on a motorcycle.
    const double scale=viewScale();
    std::map<std::uint32_t,VehicleDrawing> shapes; // per type, shared by every item of that type
    std::map<std::uint32_t,std::vector<RoutePart>> partsOf;
    const auto partsForRoute=[&](std::uint32_t route)->const std::vector<RoutePart>& {
        auto parts=partsOf.find(route);
        if(parts==partsOf.end()) {
            const auto& r=runFrame_.scenario->routes.at(route);
            auto lap=routeParts(*runFrame_.scenario,r);
            // D165: a circuit vehicle lives in [0, 2L) (BEHAVIOUR_LAB.md §1.1); two laps of parts
            // put its rear on the lap behind while it crosses the seam.
            if(r.circuit && !lap.empty()) {
                const auto count=lap.size();const double length=lap.back().start+lap.back().length;
                for(std::size_t i=0;i<count;++i){auto p=lap[i];p.start+=length;lap.push_back(std::move(p));}
            }
            parts=partsOf.emplace(route,std::move(lap)).first;
        }
        return parts->second;
    };
    QGraphicsItem* followed=nullptr;
    for(const auto& v:runFrame_.vehicles) {
        const auto& parts=partsForRoute(v.routeIndex);
        const auto location=locateOnParts(parts,v);
        const auto it=runGeometry_.find(location.segmentId);
        if(it==runGeometry_.end() || !levelVisible(runLevels_.at(location.segmentId)))continue;
        const auto& type=runFrame_.scenario->vehicleTypes.at(v.typeIndex);
        auto shape=shapes.find(v.typeIndex);
        if(shape==shapes.end()) {
            const auto appearance=display_.vehicleShapes.find(type.id);
            shape=shapes.emplace(v.typeIndex,vehicleDrawing(std::max(type.length,4/scale),
                std::max(type.width,2.5/scale),type.length*scale>=14 && type.width*scale>=5,
                appearance==display_.vehicleShapes.end()?(type.length>7?"truck":"car"):appearance->second)).first;
        }
        const auto pose=vehiclePose(parts,v.distance,type.length,runGeometry_,runEquations_);
        if(!pose)continue;
        const auto key=std::pair{v.routeIndex,v.typeIndex};
        auto track=runAxlePaths_.find(key);
        if(track==runAxlePaths_.end())track=runAxlePaths_.try_emplace(key,parts,type,runGeometry_,runEquations_).first;
        auto axlePose=track->second.pose(v.distance,pose->front);
        if(!axlePose)continue;
        // D203: a crossing made by lateral motion left the body where it was, so it is never slid.
        if(!v.laneChangeTrace.empty() && !v.laneChangeTrace.back().lateral) {
            auto changed=runLaneChangePaths_.find(v.id);
            if(changed!=runLaneChangePaths_.end() && !changed->second.matches(v)) {
                runLaneChangePaths_.erase(changed);changed=runLaneChangePaths_.end();
            }
            if(changed==runLaneChangePaths_.end())changed=runLaneChangePaths_.try_emplace(v.id,
                *runFrame_.scenario,v,runGeometry_,runEquations_).first;
            axlePose=changed->second.pose(v,runFrame_.tick,runFrame_.scenario->timeStep,*axlePose,runGeometry_,runEquations_);
            if(!axlePose)continue;
        }
        const Point heading=axlePose->heading;
        // LATERAL §10 (D203): lane centre + lateral, to the left of the body's heading. Display only.
        const double across=v.lateral/std::hypot(heading.x,heading.y);
        const Point at{axlePose->front.x-across*heading.y,axlePose->front.y+across*heading.x};
        const auto axles=vehicleAxles(type);const double lever=axles.wheelbase+axles.frontOverhang;
        // Rear axle is local origin; even a minimum-size symbol keeps its nose at
        // the traffic front station. Lane-change guides also satisfy the rear rolling equation.
        const QColor fill(QString::fromStdString(vehicleDisplayColor(display_,type.id,v.id,styleOf(location.segmentId).vehicleColor)));
        auto& kept=runVehicles_[v.id];kept.seen=true;
        if(!kept.item || kept.type!=v.typeIndex || kept.scale!=scale) {
            auto body=shape->second;body.translate(lever,0);
            if(!kept.item){kept.item=new RunVehicleItem(body,fill,scale);scene_.addItem(kept.item);}
            else{kept.item->setDrawing(body);kept.item->setPixelsPerMetre(scale);}
            kept.type=v.typeIndex;kept.scale=scale;
        }
        auto* item=kept.item;
        if(item->brush().color()!=fill)item->setBrush(fill);
        item->setPen(Qt::NoPen);item->setWireframe(wireframe_); // D466: dark casing over a road
        const double norm=std::hypot(heading.x,heading.y);
        item->setPos(at.x-lever*heading.x/norm,at.y-lever*heading.y/norm);
        item->setRotation(std::atan2(heading.y,heading.x)*180/std::numbers::pi);
        item->setData(3,lever); // local front-bumper coordinate, metres from rear axle
        item->setData(0,"run-vehicle");item->setData(1,QString::fromStdString(type.id));item->setData(2,QVariant::fromValue<qulonglong>(v.id));
        item->setZValue(runLevels_.at(location.segmentId)*100.+11);
        if(runFollow_ && *runFollow_==v.id) {
            QPen outline(canvasStyle::selection(),2);outline.setCosmetic(true);
            item->setPen(outline);item->setZValue(item->zValue()+0.5);followed=item;
        }
    }
    dropRunVehicles(false); // a vehicle gone, or not drawn this frame
    if(followed) {
        // D166: heading-up turns the world so the followed body's +x (its nose) points to the top
        // of the screen. Under fromScale(s,-s) world angles read anticlockwise on screen, so a
        // world rotation by 90 - heading does it.
        if(runHeadingUp_) {
            const double s=viewScale();
            setTransform(QTransform().rotate(90-followed->rotation())*QTransform::fromScale(s,-s));
        }
        centerOn(followed->sceneBoundingRect().center());
    }
    std::erase_if(runLaneChangePaths_,[&](const auto& entry) {
        return std::none_of(runFrame_.vehicles.begin(),runFrame_.vehicles.end(),
            [&](const Vehicle& v){return v.id==entry.first;});
    });
    // No viewport()->update() here: adding and removing items already invalidates their own
    // rectangles, and a whole-viewport repaint per frame was 7 of scenario-run-ui's 9.5 s.
}
}
