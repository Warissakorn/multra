#include "node_model_demand_fixture.hpp"
#include "../src/editor/canvas.hpp"
#include "../src/editor/canvas_style.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/core/simulation.hpp"
#include <QApplication>
#include <QFocusEvent>
#include <QGraphicsSimpleTextItem>
#include <QTest>
#include <cmath>
#include <memory>
#include <filesystem>
#include <fstream>
#include <algorithm>
#include "../src/project/document.hpp"
#include "../src/project/json.hpp"
#include <nlohmann/json.hpp>
#include "../src/editor/road_crossbar.hpp"
#include <iostream>

using namespace multra;
namespace {
void require(bool ok,const char* message) {if(!ok)throw std::runtime_error(message);}
QGraphicsItem* drawn(EditorCanvas& c,const char* kind) {
    for(auto* item:c.scene()->items())if(item->data(0).toString()==kind)return item;
    return nullptr;
}
QPoint middle(EditorCanvas& c,const Network& n,const std::string& id) {
    const auto g=objectGeometry(n,id);
    const auto p=pointAlong(g,polylineLength(g)/2);
    const auto at=c.mapFromScene(p.x,p.y);
    require(c.viewport()->rect().contains(at),"Fixture point outside viewport");return at;
}
void click(EditorCanvas& c,QPoint p) {QTest::mouseClick(c.viewport(),Qt::LeftButton,{},p);}
// D788: Ctrl+right-click sets a route's origin.
void origin(EditorCanvas& c,QPoint p) {QTest::mouseClick(c.viewport(),Qt::RightButton,Qt::ControlModifier,p);}
void move(EditorCanvas& c,QPoint p) {QTest::mouseMove(c.viewport(),p);QApplication::processEvents();}
void geometry() {
    for(const auto side:{DrivingSide::left,DrivingSide::right}) {
        ProjectDocument d;d.network.drivingSide=side;
        const auto a=addLink(d,{{0,0},{30,0},{80,25}},3,3.5);
        const auto& l=d.network.links.front();
        NetworkSignalHead h;h.lane={a,l.lanes[1].id};h.position=45;
        const auto bar=signalCrossbar(d.network,h);require(bar.has_value(),"Curved lane has no crossbar");
        const auto lane=laneGeometry(l,h.lane.laneId,side);
        const auto at=pointAlong(lane,h.position),u=directionAlong(lane,h.position,false);
        for(const auto p:{bar->first,bar->second})
            require(std::abs((p.x-at.x)*u.x+(p.y-at.y)*u.y)<1e-6,"Crossbar is not normal to traffic");
        require(std::abs(std::hypot(bar->first.x-bar->second.x,bar->first.y-bar->second.y)-3.5)<1e-6,
            "Signal crossbar extends outside its lane");
        const auto start=objectCrossbar(d.network,a,false);require(start.has_value(),"No road start bar");
        require(std::abs(std::hypot(start->first.x-start->second.x,start->first.y-start->second.y)-10.5)<1e-6,
            "Input/route crossbar does not span the carriageway");
        for(const double scale:{.25,4.,20.}) {
            RoadCrossbarItem item(*bar,canvasStyle::active(),scale);
            const QPointF centre((bar->first.x+bar->second.x)/2,(bar->first.y+bar->second.y)/2);
            require(item.pen().isCosmetic() && item.pen().widthF()==editorDesign::crossbarPixels,"Stroke scales with zoom");
            require(item.shape().contains(centre+QPointF(u.x*4/scale,u.y*4/scale)),"Hit target shrinks at low zoom");
            const QPointF edge(bar->first.x,bar->first.y);
            const auto outward=edge-centre;
            require(!item.shape().contains(edge+outward*.01),"Hit target spills into the adjacent lane");
        }
        const auto destination=objectCrossbar(d.network,a,true,45);
        require(destination.has_value(),"No crossbar at an interior destination station");
        const auto axis=linkCentreline(l,side);
        const double onAxis=matchedStation(l.geometry,axis,45);
        const auto middle=pointAlong(axis,onAxis),direction=directionAlong(axis,onAxis,false);
        for(const auto edge:{destination->first,destination->second})
            require(std::abs((edge.x-middle.x)*direction.x+(edge.y-middle.y)*direction.y)<1e-6,
                "Interior destination crossbar is not normal to the curved road");
        const auto fromLane=l.lanes.front().id;
        const auto b=addLink(d,{{110,65},{180,65}},1,3.5);
        addConnector(d,{a,fromLane},{b,d.network.links.back().lanes.front().id});
        const auto path=connectorPaths(d.network,d.network.connectors.front()).front();
        require(objectCrossbar(d.network,d.network.connectors.front().id,true,
            polylineLength(objectGeometry(d.network,d.network.connectors.front().id))/2).has_value(),
            "No crossbar at an interior Connector destination");
        h.lane={};h.connectorId=path.id;
        for(const double station:{0.,connectorPathLength(path)/2,connectorPathLength(path)}) {
            h.position=station;
            require(signalCrossbar(d.network,h).has_value(),"Connector-mounted head lost its crossbar");
        }
    }
}
void trace(EditorCanvas& c) {
    ProjectDocument d;
    const auto start=addLink(d,{{-100,0},{-30,0}},1,3.5);
    const auto upper=addLink(d,{{5,40},{60,40}},1,3.5);
    const auto lower=addLink(d,{{5,-40},{60,-40}},1,3.5);
    const auto end=addLink(d,{{100,0},{160,0}},1,3.5);
    const auto isolated=addLink(d,{{100,75},{160,75}},1,3.5);
    const auto lane=[&](int k){return d.network.links[k].lanes.front().id;};
    const auto a=addConnector(d,{start,lane(0)},{upper,lane(1)});
    addConnector(d,{start,lane(0)},{lower,lane(2)});
    const auto b=addConnector(d,{upper,lane(1)},{end,lane(3)});
    addConnector(d,{lower,lane(2)},{end,lane(3)});
    c.setDocument(&d);c.fitNetwork();c.setTool(EditorCanvas::Tool::route);
    int commits=0,rejects=0;std::vector<std::string> saved;
    c.hooks.routeCommitted=[&](auto ids,auto,auto){++commits;saved=std::move(ids);};c.hooks.creationRejected=[&]{++rejects;};
    const auto from=middle(c,d.network,start),to=middle(c,d.network,end);
    origin(c,from);require(c.routeDraft()==std::vector<std::string>{start},"Ctrl+right did not start the trace");
    move(c,to);require(!routeChainTo(d.network,{start},end).size(),"Ambiguity fixture was not ambiguous");
    click(c,to);require(commits==0 && rejects==0,"Ambiguous destination guessed a branch"); // D792: silent
    move(c,middle(c,d.network,upper));
    require(c.routePreview()==std::vector<std::string>({start,a,upper}),"Hover did not remember the chosen branch");
    move(c,to);require(c.routePreview()==std::vector<std::string>({start,a,upper,b,end}),"Preview missed the destination chain");
    require(drawn(c,"route-start") && drawn(c,"route-end") && !drawn(c,"route-band"),"Preview is not road crossbars");
    require(commits==0 && !d.definition,"Hover mutated the authored document");
    move(c,middle(c,d.network,isolated));click(c,middle(c,d.network,isolated));
    require(commits==0 && rejects==0,"Unreachable destination committed"); // D792: silent
    move(c,to);QTest::keyClick(&c,Qt::Key_Backspace);
    require(c.routePreview()==std::vector<std::string>({start,a,upper,b}),"Backspace did not go back");
    click(c,to);require(commits==1 && saved==std::vector<std::string>({start,a,upper,b,end}),"Final click did not commit once");
    // D507: the commit keeps only the origin, ready for another destination.
    require(c.routeDraft()==std::vector<std::string>{start} && c.routePreview().empty(),"Commit did not keep just the origin");
    click(c,from);move(c,middle(c,d.network,upper));QTest::keyClick(&c,Qt::Key_Escape);
    require(commits==1 && c.routePreview().empty(),"Escape committed or retained preview");
    origin(c,from);QFocusEvent blur(QEvent::FocusOut);QApplication::sendEvent(&c,&blur);
    require(c.routeDraft().empty(),"Focus loss retained trace");
    origin(c,from);c.setTool(EditorCanvas::Tool::input);
    require(c.routeDraft().empty() && c.routePreview().empty(),"Tool change retained trace");
    c.hooks={};c.setDocument(nullptr);
}
void signalsAndInputs(EditorCanvas& c,const char* preview) {
    ProjectDocument d;
    const auto link=addLink(d,{{-70,0},{30,0}},3,3.5);
    const auto route=putRoute(d,{{},{link}});
    VehicleInput input;input.routeId=route;input.vehicleTypeId="car";input.vehiclesPerHour=900;input.endTime=60;input.laneShares={1,0,1};
    const auto id=putInput(d,input);
    const auto program=putProgram(d,{{},0,{{10,SignalColor::green},{3,SignalColor::amber},{10,SignalColor::red}}});
    const auto head=putSignalHead(d,{{},{link,d.network.links.front().lanes[1].id},50,program,{}});
    c.setDocument(&d);c.fitNetwork();c.setDemandLabels("veh/h","%1 periods");
    int inputs=0;
    for(auto* item:c.scene()->items())if(item->data(0).toString()=="input-marker") {
        auto* bar=dynamic_cast<RoadCrossbarItem*>(item);require(bar,"Input still uses a chevron");++inputs;
        require(std::abs(bar->line().length()-3.5)<1e-6,"Input includes its excluded lane");
        const auto found=c.demandObjectAt(c.mapFromScene(bar->line().center()));
        require(found==std::pair<std::string,std::string>{"input",id},"Crossbar is not selectable");
    }
    require(inputs==2,"Non-contiguous input lanes were not separate bars");
    auto* stop=dynamic_cast<RoadCrossbarItem*>(drawn(c,"stop-line"));require(stop,"Head still uses a dot");
    const auto original=stop->line();
    // D460: the head has a real size -- its square (beyond the stop-line band) spans the same
    // metres at any zoom, 0.9 m across the 3.5 m lane, and sits past the line (D466) on a pole.
    for(const double s:{12.,40.}) {
        c.setTransform(QTransform::fromScale(s,-s));c.redraw();
        auto* item=dynamic_cast<SignalHeadItem*>(drawn(c,"stop-line"));require(item,"A head is not a signal head item");
        const auto plate=item->shape().subtracted(static_cast<RoadCrossbarItem*>(item)->RoadCrossbarItem::shape()).boundingRect();
        require(std::abs(plate.height()-headSize)<.05 && plate.left()>original.x1()-1e-6 &&
                item->boundingRect().height()>headSize+3.5,
                "A head's size changes with zoom or it sits upstream of its line (D466)");
    }
    // D461: zoomed out, a head is its stop line alone -- no box, arm or pole pixels -- and the box
    // is back at a normal zoom. The box is the only metal-grey paint here.
    const auto boxPixels=[&](double scale) {
        c.setTransform(QTransform::fromScale(scale,-scale));c.centerOn(original.center());c.redraw();QApplication::processEvents();
        const auto image=c.viewport()->grab().toImage();int n=0;
        for(int y=0;y<image.height();++y)for(int x=0;x<image.width();++x) {
            const QColor p=image.pixelColor(x,y);n+=std::abs(p.red()-58)<=3&&std::abs(p.green()-63)<=3&&std::abs(p.blue()-70)<=3;
        }
        return n;
    };
    require(boxPixels(2)==0,"A head under 4 px still paints its box (D461)");
    require(boxPixels(40)>0,"A head at 40 px/m lost its box");
    // D464: an exported image keeps every head -- the same 2 px/m view rendered for a PNG paints the box.
    c.setProperty("editorImageRendering",true);
    require(boxPixels(2)>0,"An exported head under 4 px lost its box");
    c.setProperty("editorImageRendering",QVariant());
    c.fitNetwork();
    Scenario scenario;scenario.duration=60;scenario.timeStep=.1;
    scenario.signalPrograms=d.definition->signalPrograms;scenario.signalHeads={{head,"unused",50,program}};
    SimState state;state.scenario=std::make_shared<const Scenario>(scenario);
    c.setRunNetwork(d.network);
    for(const auto& [time,colour]:{std::pair{0.,canvasStyle::ok()},std::pair{11.,canvasStyle::warning()},std::pair{14.,canvasStyle::error()}}) {
        state.time=time;c.setRunFrame(state);
        auto* bar=dynamic_cast<RoadCrossbarItem*>(drawn(c,"run-signal"));require(bar,"Run signal still uses a dot");
        require(bar->line()==original && bar->pen().color()==colour,"Run bar position or colour disagrees with the signal");
        if(preview) { // D460 review image: the run head at 40 px/m, one box in the state's colour
            c.setTransform(QTransform::fromScale(40,-40));c.centerOn(original.center());c.setRunFrame(state);
            require(c.viewport()->grab().save(QString::fromLocal8Bit(preview)+QString("-run-%1.png").arg(time)),"Run review image failed");
            c.fitNetwork();c.setRunFrame(state);
        }
    }
    c.clearRunFrame();require(drawn(c,"stop-line") && !drawn(c,"run-signal"),"Reset did not restore authored heads");
    c.setHighlightedRoute(route);
    if(preview)require(c.grab().save(QString::fromLocal8Bit(preview)),"Could not save visual review image");
    c.setVisibleLevel(1);require(!drawn(c,"input-marker") && !drawn(c,"stop-line"),"Hidden level leaked crossbars");
    c.setVisibleLevel({});c.setDocument(nullptr);
}
}
// D461: a head on a Connector at a mouth hangs from a pole beside the attached Link's edge; one
// in the middle of the junction, away from any mouth, has none.
void connectorPoles() {
    ProjectDocument d;d.network.drivingSide=DrivingSide::left;
    const auto in=addLink(d,{{-80,0},{-20,0}},2,3.5),out=addLink(d,{{20,40},{20,100}},2,3.5);
    addConnectorRange(d,{in,d.network.links[0].lanes[0].id},{out,d.network.links[1].lanes[0].id},2,2);
    const auto& n=d.network;const auto paths=connectorPaths(n,n.connectors.front());
    require(!paths.empty(),"Setup: the Connector has no paths");
    const auto& path=paths.front();const double length=connectorPathLength(path);
    NetworkSignalHead mouth;mouth.connectorId=path.id;mouth.position=.5;
    const auto bar=signalCrossbar(n,mouth);require(bar && bar->pole,"A head at a Connector mouth has no pole");
    { // D467: drawn past the stop line (D466), the mouth head's pole still stands off every road surface
        EditorCanvas canvas;canvas.resize(400,300);canvas.setDocument(&d);canvas.setTransform(QTransform::fromScale(100,-100));
        const auto arm=SignalHeadItem(*bar,QColor(Qt::black),100.).arm();require(arm.has_value(),"A mouth head lost its arm");
        require(canvas.hitObjects({arm->p1().x(),arm->p1().y()}).empty(),"A Connector-mouth pole stands on a road surface");
    }
    // Beside the Link's edge: 3.5 m from the in-Link's centreline (half its two-lane road), at its end.
    require(std::abs(std::abs(bar->pole->y)-3.5)<1e-6 && std::abs(bar->pole->x+20)<1e-6,"The pole is not at the attached Link's edge");
    NetworkSignalHead middle=mouth;middle.position=length/2;
    const auto inside=signalCrossbar(n,middle);require(inside && !inside->pole,"A head inside the junction stands on a pole");
}
// D466: on a three-lane stop line every box lies past the line, hangs by its back edge from one
// straight arm, and no arm crosses a box; all three arms start at one pole.
void oneArm() {
    for(const auto side:{DrivingSide::left,DrivingSide::right}) {
        ProjectDocument d;d.network.drivingSide=side;
        const auto a=addLink(d,{{0,0},{60,0}},3,3.5);const auto& l=d.network.links.front();
        std::vector<std::unique_ptr<SignalHeadItem>> heads;
        for(const auto& lane:l.lanes) {
            NetworkSignalHead h;h.lane={a,lane.id};h.position=50;
            const auto bar=signalCrossbar(d.network,h);require(bar && bar->pole,"Setup: a stop-line head has no pole");
            heads.push_back(std::make_unique<SignalHeadItem>(*bar,QColor(Qt::red),20.));
        }
        std::optional<QPointF> pole;
        for(const auto& head:heads) {
            const auto plate=head->shape().subtracted(static_cast<RoadCrossbarItem*>(head.get())->RoadCrossbarItem::shape()).boundingRect();
            require(plate.left()>50-1e-6,"A head box lies before its stop line");
            const auto arm=head->arm();require(arm.has_value(),"A head lost its arm");
            if(!pole)pole=arm->p1();
            require(QLineF(*pole,arm->p1()).length()<1e-6,"The heads of one stop line stand on different poles");
            require(std::abs(arm->p1().x()-plate.right())<1e-6 && std::abs(arm->p2().x()-plate.right())<1e-6,
                    "The arm does not run along the boxes' back edge");
            for(const auto& other:heads) {
                const auto box=other->shape().subtracted(static_cast<RoadCrossbarItem*>(other.get())->RoadCrossbarItem::shape()).boundingRect().adjusted(.02,.02,-.02,-.02);
                for(int k=0;k<=200;++k)require(!box.contains(arm->pointAt(k/200.)),"An arm crosses a head box");
            }
        }
    }
}
// D467: in the shipped signalised projects every drawn pole (the arm's first point) stands off every
// Link and Connector surface -- D466 moved Connector-mouth poles 1.25 m into the junction.
void polesOffRoad(const std::filesystem::path& data) {
    for(const auto* name:{"four-leg-signalised.traffic.json","m2.6-study-template.traffic.json"}) {
        const auto document=parseDocument(Json::parse(std::ifstream(data/"projects"/name)));
        require(!document.network.signalHeads.empty(),"Setup: a signalised project has no heads");
        EditorCanvas canvas;canvas.resize(400,300);canvas.setDocument(&document);
        canvas.setTransform(QTransform::fromScale(100,-100)); // hit tolerance 6 px = 0.06 m
        int poles=0;
        for(const auto& head:document.network.signalHeads) {
            const auto bar=signalCrossbar(document.network,head);if(!bar)continue;
            const auto arm=SignalHeadItem(*bar,QColor(Qt::black),100.).arm();if(!arm)continue;++poles;
            for(const auto& [id,station]:canvas.hitObjects({arm->p1().x(),arm->p1().y()})) {
                const bool isHead=std::any_of(document.network.signalHeads.begin(),document.network.signalHeads.end(),[&](const auto& h){return h.id==id;});
                if(!isHead){std::cerr<<name<<": the pole of "<<head.id<<" stands on "<<id<<'\n';throw std::runtime_error("A signal pole stands on a road surface");}
            }
        }
        require(poles>0,"Setup: no head in a signalised project has a pole");
    }
}
// D767 (owner on #159, "สัญญาณไฟจราจรไม่การซ้อนกันหลายต้น"): the heads of one stop line -- those whose bar finds the
// same kerb point -- hang from one pole, however their turning paths bend: the pole follows the road, not the path.
void onePolePerStopLine(const std::filesystem::path& data) {
    for(const auto* name:{"four-leg-signalised.traffic.json","m2.6-study-template.traffic.json"}) {
        const auto document=parseDocument(Json::parse(std::ifstream(data/"projects"/name)));
        std::vector<std::pair<Point,QPointF>> seen;int shared=0;
        for(const auto& head:document.network.signalHeads) {
            const auto bar=signalCrossbar(document.network,head);if(!bar||!bar->pole)continue;
            const auto arm=SignalHeadItem(*bar,QColor(Qt::black),100.).arm();if(!arm)continue;
            for(const auto& [kerb,pole]:seen)if(std::hypot(kerb.x-bar->pole->x,kerb.y-bar->pole->y)<1e-6) {
                ++shared;
                if(QLineF(pole,arm->p1()).length()>1e-6){std::cerr<<name<<": "<<head.id<<" stands "<<QLineF(pole,arm->p1()).length()<<" m from its stop line's pole\n";throw std::runtime_error("The heads of one stop line stand on different poles");}
            }
            seen.emplace_back(*bar->pole,arm->p1());
        }
        require(shared>0,"Setup: no stop line in a signalised project has two heads");
    }
    // E32's junction (the owner's file): left, straight and right paths leave each stop line, each bending its own way.
    for(const auto side:{DrivingSide::left,DrivingSide::right}) {
        const auto document=nodeModelTest::fixture(side);
        std::vector<std::pair<Point,QPointF>> seen;int shared=0;
        for(const auto& head:document.network.signalHeads) {
            const auto bar=signalCrossbar(document.network,head);if(!bar||!bar->pole)continue;
            const auto arm=SignalHeadItem(*bar,QColor(Qt::black),100.).arm();if(!arm)continue;
            for(const auto& [kerb,pole]:seen)if(std::hypot(kerb.x-bar->pole->x,kerb.y-bar->pole->y)<1e-6) {
                ++shared;require(QLineF(pole,arm->p1()).length()<1e-6,"The heads of one E32 stop line stand on different poles");
            }
            seen.emplace_back(*bar->pole,arm->p1());
        }
        require(shared>=8,"Setup: E32's stop lines do not each hold several heads");
    }
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);
    try {
        geometry();connectorPoles();oneArm();
        require(argc>2,"Expected the data directory as the second argument");polesOffRoad(argv[2]);onePolePerStopLine(argv[2]);
        EditorCanvas canvas;canvas.resize(1000,700);canvas.show();QTest::qWait(20);
        trace(canvas);signalsAndInputs(canvas,argc>1&&*argv[1]?argv[1]:nullptr);std::cout<<"road crossbars ok\n";
    } catch(const std::exception& e){std::cerr<<"FAIL: "<<e.what()<<'\n';return 1;}
}
