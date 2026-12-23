#include "canvas.hpp"
#include "canvas_style.hpp"
#include "road_crossbar.hpp"
#include "../model/network/detectors.hpp"
#include <QApplication>
#include <QGraphicsItem>
#include <QGraphicsPathItem>
#include <QMouseEvent>
#include <QPainter>
#include <algorithm>
#include <cmath>

// M4.1 A3 (docs/reference/SIGNAL_ACTUATION.md §11): detector zones on the canvas. A zone is drawn over the lane it
// lies on, at its own length; the Detector tool offers one from the pointer downstream, a selected one
// slides along its lane and its two ends set its length. In a run a zone with a vehicle in it is filled.
namespace multra {
namespace {
constexpr double leastLength=.1; // a dragged end stops here; the dialog and the commands check the rest
QPainterPath ring(const std::vector<Point>& points) {
    QPainterPath path;
    if(points.empty())return path;
    path.moveTo(points.front().x,points.front().y);
    for(std::size_t i=1;i<points.size();++i)path.lineTo(points[i].x,points[i].y);
    path.closeSubpath();return path;
}
QColor wash(double alpha) { auto c=canvasStyle::detector();c.setAlphaF(static_cast<float>(alpha));return c; }
double stationAt(const HeadSlot& slot,Point p) {
    return slot.equation?equationClosestStation(*slot.equation,p):stationOfClosestPoint(slot.geometry,p);
}
// Fixed-size words beside a road, clear of it: `outward` points from the road to them, in the scene.
class PhaseTagItem : public QGraphicsItem {
public:
    PhaseTagItem(QString text,bool green,QPointF outward,int stack,bool up) : text_(std::move(text)),green_(green) {
        setFlag(ItemIgnoresTransformations);
        const QFontMetricsF metrics(editorDesign::numericFont());
        const QSizeF size(metrics.horizontalAdvance(text_)+2*editorDesign::space2,metrics.height()+editorDesign::space1);
        const double length=std::hypot(outward.x(),outward.y());
        const QPointF way=length>0?QPointF(outward.x()/length,-outward.y()/length):QPointF(0,-1); // the scene's y is up
        const double reach=std::abs(way.x())*size.width()/2+std::abs(way.y())*size.height()/2+editorDesign::space4;
        const double down=std::abs(way.y())>.3?(way.y()>0?1:-1):up?-1:1; // away from the junction, so nothing covers the road
        box_=QRectF(way*reach-QPointF(size.width()/2,size.height()/2)+QPointF(0,down*stack*(size.height()+editorDesign::space1)),size);
    }
    QRectF boundingRect() const override { return box_.adjusted(-1,-1,1,1); }
    void paint(QPainter* p,const QStyleOptionGraphicsItem*,QWidget*) override {
        p->setPen(Qt::NoPen);p->setBrush(green_?canvasStyle::ok():editorDesign::role(QPalette::Text));
        p->drawRoundedRect(box_,editorDesign::maxRadius,editorDesign::maxRadius);
        p->setPen(editorDesign::role(QPalette::Base));p->setFont(editorDesign::numericFont());
        p->drawText(box_,Qt::AlignCenter,text_);
    }
private:
    QString text_; bool green_{}; QRectF box_;
};
}
std::optional<std::pair<HeadSlot,QPainterPath>> EditorCanvas::detectorShape(const NetworkDetector& d) const {
    if(!document_)return {};
    NetworkSignalHead probe;probe.lane=d.lane;probe.connectorId=d.connectorId;
    const auto geometry=headGeometry(probe); // the canvas's cached Connector paths
    if(!geometry || geometry->points.size()<2)return {};
    HeadSlot slot{d.lane,d.connectorId,geometry->points,geometry->width,geometry->level,geometry->equation};
    auto path=ring(zoneOutline(slot,d.position,d.position+d.length));
    if(path.isEmpty())return {};
    return std::pair{std::move(slot),std::move(path)};
}
std::optional<NetworkDetector> EditorCanvas::detectorAt(const HeadPlacement& placed) const {
    // From the pointer downstream; near the lane's end it backs up to fit, and a shorter lane is all zone.
    const double end=slotLength(placed.slot),length=std::min(newDetectorLength_,end);
    if(!(length>0))return {};
    return NetworkDetector{{},{},placed.slot.lane,placed.slot.connectorId,std::min(placed.station,end-length),length};
}
bool EditorCanvas::detectorPress(QMouseEvent* e) {
    if(tool_!=Tool::detector || e->button()!=Qt::RightButton || !(e->modifiers()&Qt::ControlModifier))return false; // D84
    const auto placed=headAt(world(e->pos(),false));
    hoverHead_.reset();
    const auto zone=placed?detectorAt(*placed):std::nullopt;
    if(!zone){clearSelection(false);return true;}
    redraw();
    if(hooks.detectorPlaced)hooks.detectorPlaced(*zone);
    return true;
}
bool EditorCanvas::startDetectorGrip(QPoint press) {
    if(!document_ || selection_.size()!=1)return false;
    for(const auto& d:document_->network.detectors)if(d.id==selection_.front()) {
        const auto zone=detectorShape(d);
        if(!zone)return false;
        const auto screen=[&](double station) {
            const auto at=zone->first.equation?equationPoint(*zone->first.equation,equationParameter(*zone->first.equation,station)):pointAlong(zone->first.geometry,station);
            return mapFromScene(at.x,at.y);
        };
        // On the zone itself a grip takes at most a third of it, so a short one still slides by its middle (D864).
        const double station=stationAt(zone->first,world(press,false));
        const bool on=station>d.position && station<d.position+d.length;
        int grip=0,best=on?std::min(9,(screen(d.position)-screen(d.position+d.length)).manhattanLength()/3+1):9;
        for(int end:{1,2}) {
            const int distance=(screen(end==1?d.position:d.position+d.length)-press).manhattanLength();
            if(distance<best){best=distance;grip=end;}
        }
        if(!grip)return false;
        detectorDrag_=DetectorDrag{d,d,zone->first,grip};dragPress_=press;
        return true;
    }
    return false;
}
bool EditorCanvas::startDetectorDrag(const std::string& id,QPoint press) {
    if(!document_ || tool_!=Tool::select)return false;
    for(const auto& d:document_->network.detectors)if(d.id==id) {
        const auto zone=detectorShape(d);
        if(!zone)return false;
        detectorDrag_=DetectorDrag{d,d,zone->first,0,stationAt(zone->first,world(press,false))-d.position};dragPress_=press;
        return true;
    }
    return false;
}
void EditorCanvas::updateDetectorDrag(QPoint position) {
    if(!detectorDrag_)return;
    auto& drag=*detectorDrag_;
    if((position-dragPress_).manhattanLength()<QApplication::startDragDistance() && !drag.moved)return;
    drag.moved=true;showMoveCursor();
    // Along its own lane only, as a stop line: another lane is chosen in the dialog.
    const double end=slotLength(drag.slot),at=stationAt(drag.slot,world(position,false));
    const double from=drag.original.position,to=from+drag.original.length;
    if(drag.grip==0)drag.value.position=std::clamp(at-drag.grab,0.,std::max(0.,end-drag.original.length));
    else if(drag.grip==1) {
        drag.value.position=std::clamp(at,0.,std::max(0.,to-leastLength));drag.value.length=to-drag.value.position;
    } else drag.value.length=std::clamp(at-from,leastLength,std::max(leastLength,end-from));
    redraw();
}
void EditorCanvas::finishDetectorDrag(QPoint position) {
    if(!detectorDrag_)return;
    updateDetectorDrag(position); // the release is authoritative: the last move may be coalesced
    const auto drag=*detectorDrag_;detectorDrag_.reset();redraw();
    if(drag.grip && !drag.moved) { // a click beside an end: it chooses what is under it
        if(const auto under=hit(world(dragPress_,false)).first;!under.empty() && under!=drag.value.id)select(under);
        return;
    }
    if(drag.moved && !(drag.value==drag.original) && hooks.detectorChanged)
        hooks.detectorChanged(drag.value.id,drag.value.position,drag.value.length);
}
void EditorCanvas::drawDetectors() {
    if(!document_)return;
    const auto draw=[&](const NetworkDetector& d,bool preview) {
        const auto zone=detectorShape(d);
        if(!zone || !levelVisible(zone->first.level))return;
        const double z=zone->first.level*100.+10.2; // over the road, under the stop lines and the vehicles
        const bool chosen=!preview && !runFrame_.scenario && isSelected(d.id);
        QPen pen(chosen?canvasStyle::selection():!preview && d.id==hoverObject_?canvasStyle::hover():canvasStyle::detector(),chosen?2.5:1.5);
        pen.setCosmetic(true);pen.setJoinStyle(Qt::MiterJoin);
        auto* item=scene_.addPath(zone->second,pen,wash(.16));item->setZValue(z);
        item->setData(0,preview?QStringLiteral("detector-preview"):QStringLiteral("detector"));item->setData(1,QString::fromStdString(d.id));
        if(!chosen || selection_.size()!=1 || tool_!=Tool::select)return;
        for(const double s:{d.position,d.position+d.length}) {
            const auto at=zone->first.equation?equationPoint(*zone->first.equation,equationParameter(*zone->first.equation,s)):pointAlong(zone->first.geometry,s);
            const double r=3.5/viewScale();
            QPen edge(canvasStyle::selection(),1.5);edge.setCosmetic(true);
            auto* grip=scene_.addRect(at.x-r,at.y-r,2*r,2*r,edge,editorDesign::role(QPalette::Base));
            grip->setZValue(zone->first.level*100.+10.8);grip->setData(0,QStringLiteral("detector-grip"));
        }
    };
    for(const auto& d:document_->network.detectors)draw(detectorDrag_ && detectorDrag_->moved && detectorDrag_->value.id==d.id?detectorDrag_->value:d,false);
    if(hoverHead_ && tool_==Tool::detector && !runFrame_.scenario)if(const auto zone=detectorAt(*hoverHead_))draw(*zone,true);
}
void EditorCanvas::drawRunDetectors() {
    for(const auto& id:occupiedDetectorIds(runFrame_)) {
        const auto at=runDetectors_.find(id);
        if(at==runDetectors_.end() || !levelVisible(at->second.second))continue;
        auto* item=scene_.addPath(at->second.first,QPen(Qt::NoPen),wash(.5));
        item->setZValue(at->second.second*100.+10.3);item->setData(0,QStringLiteral("run-detector"));
        item->setData(1,QString::fromStdString(at->first));runItems_.push_back(item);
    }
    QPointF centre;int count=0;
    for(const auto& tag:runPhaseTags_)for(const auto& id:tag.headIds)if(const auto bar=runHeadBars_.find(id);bar!=runHeadBars_.end()) {
        centre+=QPointF(bar->second.first.x+bar->second.second.x,bar->second.first.y+bar->second.second.y)/2;++count;
    }
    if(!count)return;
    centre/=count;
    // Beside the phase's stop line, at its end farthest from the middle of the junction: the kerb side.
    // Phases that share an approach (two rings: its turn and its through lanes) share the place and stand in a stack.
    struct Placed { double best{-1}; Point at{},other{}; int level{}; };
    std::vector<Placed> places;
    for(const auto& tag:runPhaseTags_) {
        auto& [best,at,other,level]=places.emplace_back();
        for(const auto& id:tag.headIds)if(const auto bar=runHeadBars_.find(id);bar!=runHeadBars_.end())
            for(const auto& [a,b]:{std::pair{bar->second.first,bar->second.second},std::pair{bar->second.second,bar->second.first}})
                if(const double d=std::hypot(a.x-centre.x(),a.y-centre.y());d>best){best=d;at=a;other=b;level=bar->second.level;}
    }
    const auto together=[](const Placed& a,const Placed& b) { // one stop line: b's end is on a's line, and near
        const double x=a.at.x-a.other.x,y=a.at.y-a.other.y,length=std::hypot(x,y),dx=b.at.x-a.at.x,dy=b.at.y-a.at.y;
        return b.best>=0 && a.best>=0 && a.level==b.level && length>0 && std::abs(dx*y-dy*x)/length<2 && std::hypot(dx,dy)<25;
    };
    // D863: with the whole network in view the words of one approach cover another's; then every tag is its number alone.
    std::vector<QRectF> taken;std::vector<QGraphicsItem*> placed;
    for(const bool brief:{false,true}) {
    for(std::size_t i=0;i<places.size();++i) {
        const auto& tag=runPhaseTags_[i];auto shown=places[i];int stack=0;
        if(shown.best<0 || !levelVisible(shown.level))continue;
        for(std::size_t j=0;j<places.size();++j)if(j!=i && together(places[i],places[j])) {
            if(places[j].best>shown.best)shown=places[j];
            stack+=j<i;
        }
        const auto& [best,at,other,level]=shown;
        auto* item=new PhaseTagItem(brief&&!tag.brief.isEmpty()?tag.brief:tag.text,tag.green,QPointF(at.x-other.x,at.y-other.y),stack,at.y>centre.y());
        scene_.addItem(item);item->setPos(at.x,at.y);item->setZValue(200007);
        item->setData(0,QStringLiteral("run-phase"));item->setData(1,tag.text);placed.push_back(item);
        taken.push_back(item->boundingRect().translated(transform().map(item->pos())));
    }
    bool covered=false;
    for(std::size_t i=0;i<taken.size();++i)for(std::size_t j=0;j<i;++j)covered=covered||taken[i].intersects(taken[j]);
    if(brief||!covered)break;
    for(auto* item:placed){scene_.removeItem(item);delete item;}
    placed.clear();taken.clear();
    }
    runItems_.insert(runItems_.end(),placed.begin(),placed.end());
}
}
