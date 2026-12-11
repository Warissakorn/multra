// D792: the owner's #171 junction (2026-12-10). The route band is one continuous tint across
// Link/Connector joints, no lane is tinted upstream of where the route arrives, and nothing is
// tinted until a reachable destination is hovered.
#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/connector_commands.hpp"
#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QGraphicsLineItem>
#include <QGraphicsPathItem>
#include <QImage>
#include <QPainter>
#include <QTemporaryDir>
#include <QTest>
#include <nlohmann/json.hpp>
#include <cmath>
#include <iostream>
using namespace multra;
namespace {
void require(bool yes,const char* message){if(!yes)throw std::runtime_error(message);}
void origin(EditorCanvas* c,Point p){QTest::mouseClick(c->viewport(),Qt::RightButton,Qt::ControlModifier,c->mapFromScene(p.x,p.y));QApplication::processEvents();}
void hover(EditorCanvas* c,Point p){QTest::mouseMove(c->viewport(),c->mapFromScene(p.x,p.y));QApplication::processEvents();}
QGraphicsPathItem* tint(EditorCanvas* c) {
    for(auto* item:c->scene()->items())if(item->data(0).toString()=="route-draft")return dynamic_cast<QGraphicsPathItem*>(item);
    return nullptr;
}
bool has(EditorCanvas* c,const char* kind){for(auto* item:c->scene()->items())if(item->data(0).toString()==kind)return true;return false;}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>1,"Expected data directory");QTemporaryDir tmp;require(tmp.isValid(),"No temporary directory");
        ProjectDocument d;d.definition=AuthoringDefinition{};
        // A (2 lanes) -> a 1-lane Connector into B's lane 0 at 40 m -> B (2 lanes, bent at the merge)
        // -> a Connector from B's lane 1 at 90 m -> C.
        const auto a=addLink(d,{{-100,-40},{-10,-40}},2,3.5);
        const auto b=addLink(d,{{0,0},{150,0}},2,3.5);
        const auto c=addLink(d,{{110,40},{200,40}},1,3.5);
        const auto la=d.network.links[0].lanes;const auto lb=d.network.links[1].lanes;const auto lc=d.network.links[2].lanes;
        const auto in=addConnector(d,{a,la[0].id},{b,lb[0].id,40.0});
        const auto out=addConnector(d,{b,lb[1].id,90.0},{c,lc[0].id});
        const auto file=tmp.filePath("band.traffic.json");QFile f(file);require(f.open(QIODevice::WriteOnly),"Cannot write fixture");
        f.write(QByteArray::fromStdString(documentJson(d).dump()));f.close();
        EditorWindow w{std::filesystem::path(argv[1])};w.resize(1200,800);w.show();w.openFile(file);QApplication::processEvents();
        auto* canvas=w.canvas();canvas->fitNetwork();canvas->snap=false;
        w.findChild<QComboBox*>("editorTool")->setCurrentIndex(6);
        int rejected=0;const auto previous=canvas->hooks.creationRejected;
        canvas->hooks.creationRejected=[&]{++rejected;if(previous)previous();};
        // A left click without an origin does nothing at all.
        QTest::mouseClick(canvas->viewport(),Qt::LeftButton,{},canvas->mapFromScene(-50,-40));QApplication::processEvents();
        require(rejected==0 && canvas->routeDraft().empty(),"A left click without an origin was answered");
        origin(canvas,{-80,-40});require(canvas->routeDraft()==std::vector<std::string>({a}),"Ctrl+right did not set the origin");
        // In empty space the origin bar alone shows; D799 (#174 image 3): on a Connector the band and
        // the red bar follow the pointer onto it.
        const auto& net=w.history().document().network;
        Point onConnector{};for(const auto& k:net.connectors)if(k.id==in)onConnector=pointAlong(connectorPaths(net,k).front().geometry,5);
        const auto endNear=[&](Point p){for(auto* item:canvas->scene()->items())if(item->data(0).toString()=="route-end")
            if(const auto* bar=dynamic_cast<QGraphicsLineItem*>(item)){const auto m=bar->line().center();return std::hypot(m.x()-p.x,m.y()-p.y)<4.0;}
            return false;};
        hover(canvas,{-50,60});
        require(has(canvas,"route-start"),"The origin bar disappeared");
        require(!tint(canvas) || tint(canvas)->path().isEmpty(),"A route band showed with no reachable destination");
        hover(canvas,onConnector);
        require(tint(canvas) && !tint(canvas)->path().isEmpty() && endNear(onConnector),"The preview did not follow the pointer onto a Connector");
        QTest::mouseClick(canvas->viewport(),Qt::LeftButton,{},canvas->mapFromScene(onConnector.x,onConnector.y));QApplication::processEvents();
        require(rejected==0 && w.history().document().definition->routes.empty(),"A left click on a Connector saved or answered");
        // D793: on B, upstream of where the route's Connector arrives (40 m) is against the travel of
        // the route: no destination there, and no click saves one.
        hover(canvas,{120,40});hover(canvas,{20,0});
        require(!has(canvas,"route-end"),"A destination upstream of the route's arrival on a Link was previewed");
        {const auto before=w.history().revision();
         QTest::mouseClick(canvas->viewport(),Qt::LeftButton,{},canvas->mapFromScene(20,0));QApplication::processEvents();
         require(w.history().revision()==before,"A click upstream of the route's arrival saved a route");}
        hover(canvas,{60,0});require(has(canvas,"route-end"),"Downstream of the arrival showed no destination");
        // D799: over a Connector, the preview runs onto it.
        {Point onOut{};for(const auto& k:net.connectors)if(k.id==out)onOut=pointAlong(connectorPaths(net,k).front().geometry,polylineLength(connectorPaths(net,k).front().geometry)/2);
         hover(canvas,onOut);
         require(endNear(onOut) && tint(canvas) && !tint(canvas)->path().isEmpty(),"The preview did not run onto the Connector");}
        // To C: one continuous band.
        hover(canvas,{180,40});
        auto* band=tint(canvas);require(band && !band->path().isEmpty(),"No band towards a reachable destination");
        const auto shape=band->path();
        if(std::getenv("MULTRA_ROUTE_BAND_DUMP"))for(auto* item:canvas->scene()->items())if(item->zValue()>0 && item->zValue()<200004)
            std::cerr<<item->data(0).toString().toStdString()<<' '<<item->data(1).toString().toStdString()<<' '<<item->data(2).toString().toStdString()<<' '<<item->zValue()<<'\n';
        QImage image(1200,800,QImage::Format_ARGB32);image.fill(Qt::white);
        {QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing);canvas->scene()->render(&painter,{},canvas->mapToScene(canvas->viewport()->rect()).boundingRect());}
        if(const char* out=std::getenv("MULTRA_ROUTE_BAND_PNG"))image.save(out);
        if(const char* out=std::getenv("MULTRA_ROUTE_BAND_ZOOM_PNG"))for(const auto& [name,x,y]:std::vector<std::tuple<const char*,double,double>>{{"merge",35,-4},{"exit",95,8},{"start",-12,-40}}) {
            QImage zoom(900,600,QImage::Format_ARGB32);zoom.fill(Qt::white);
            {QPainter painter(&zoom);painter.setRenderHint(QPainter::Antialiasing);canvas->scene()->render(&painter,{},QRectF(x-15,y-10,30,20));}
            zoom.save(QString(out).arg(name));
        }
        // D803: along the centre of every stretch the route travels, the tint has no gap at a joint.
        const auto& doc=w.history().document().network;
        for(const auto& stretch:routeStretches(doc,{a,in,b,out,c},canvas->routeStartPosition())) {
            std::vector<Point> centre;double from=stretch.from,to=stretch.to;
            for(const auto& l:doc.links)if(l.id==stretch.objectId){centre=linkCentreline(l,doc.drivingSide);from=matchedStation(l.geometry,centre,from);to=matchedStation(l.geometry,centre,to);}
            if(centre.empty())centre=objectGeometry(doc,stretch.objectId);
            for(double s=from+0.5;s<to-0.5;s+=0.25) {
                const auto p=pointAlong(centre,s);
                if(p.x>175)break; // the tint stops at the destination bar
                require(shape.contains(QPointF(p.x,p.y)),"The route band has a gap along the road the route travels");
            }
        }
        // Nothing on B upstream of the merge.
        const auto bLane1=laneGeometry(doc.links[1],lb[1].id,doc.drivingSide);
        require(!shape.contains(QPointF(pointAlong(bLane1,20).x,pointAlong(bLane1,20).y)),"B is tinted upstream of the route's arrival");
        // A committed route chosen in the Routes table: its objects are selected under its band. No
        // object's own end edge may cross the band where a Link meets a Connector (#171's light lines).
        QTest::mouseClick(canvas->viewport(),Qt::LeftButton,{},canvas->mapFromScene(180,40));QApplication::processEvents();
        QTest::keyClick(canvas,Qt::Key_Escape);QApplication::processEvents();
        const auto& def=*w.history().document().definition;require(def.routes.size()==1,"The route was not committed");
        canvas->setSelection(def.routes.front().segmentIds);canvas->setHighlightedRoute(def.routes.front().id);QApplication::processEvents();
        hover(canvas,{-50,80});
        const auto zoomed=[&](double x,double y){
            QImage zoom(900,600,QImage::Format_ARGB32);zoom.fill(Qt::white);
            {QPainter painter(&zoom);painter.setRenderHint(QPainter::Antialiasing);canvas->scene()->render(&painter,{},QRectF(x-15,y-10,30,20));}
            return zoom;
        };
        if(const char* out=std::getenv("MULTRA_ROUTE_BAND_ZOOM_PNG"))zoomed(-10,-40).save(QString(out).arg("chosen"));
        // Along A's lane 0 centre, across A's end at x=-10, the band's colour stays the same.
        {
            const auto image=zoomed(-10,-40); // A ends at x=-10, where its Connector starts
            // The row of A's lane 0 centre (30 px a metre; the zoom spans y-10..y+10). D803: the band is
            // A's whole carriageway, so its middle row would run along the lane line.
            const auto& an=w.history().document().network;
            const auto centre=pointAlong(laneGeometry(an.links[0],la[0].id,an.drivingSide),89);
            const int row=static_cast<int>(std::lround((centre.y-(-40-10))*30));
            {const QColor c=image.pixelColor(400,row);require(c.red()-c.blue()>60,"No band at the joint");}
            const QColor reference=image.pixelColor(400,row);
            for(int px=400;px<=480;++px) {
                const QColor seen=image.pixelColor(px,row);
                const int delta=std::abs(seen.red()-reference.red())+std::abs(seen.green()-reference.green())+std::abs(seen.blue()-reference.blue());
                if(std::getenv("MULTRA_ROUTE_BAND_DUMP") && delta>4)std::cerr<<"d "<<row<<" "<<px<<" "<<delta<<"\n";
                if(delta>12)throw std::runtime_error("A line crosses the chosen route's band at a Link/Connector joint");
            }
        }
        // D793: the owner's #172 screenshot 1. A two-way road (a Link and its opposite) whose route
        // leaves one direction, loops round and ends on the other direction, beside where it began.
        {
            ProjectDocument loop;loop.definition=AuthoringDefinition{};
            const auto out=addLink(loop,{{0,100},{0,0}},1,3.5);
            const auto back=oppositeLink(loop,out,0.5);
            const auto a1=addLink(loop,{{-2,-12},{-40,-60}},1,3.5);
            const auto a2=addLink(loop,{{-35,-72},{40,-72}},1,3.5);
            const auto a3=addLink(loop,{{45,-60},{6,-12}},1,3.5);
            const auto lane=[&](const std::string& id){for(const auto& l:loop.network.links)if(l.id==id)return l.lanes.front().id;return std::string{};};
            addConnector(loop,{out,lane(out)},{a1,lane(a1)});addConnector(loop,{a1,lane(a1)},{a2,lane(a2)});
            addConnector(loop,{a2,lane(a2)},{a3,lane(a3)});addConnector(loop,{a3,lane(a3)},{back,lane(back)});
            const auto loopFile=tmp.filePath("loop.traffic.json");QFile lf(loopFile);require(lf.open(QIODevice::WriteOnly),"Cannot write loop fixture");
            lf.write(QByteArray::fromStdString(documentJson(loop).dump()));lf.close();
            w.openFile(loopFile);QApplication::processEvents();canvas->fitNetwork();
            w.findChild<QComboBox*>("editorTool")->setCurrentIndex(6);
            const auto& net=w.history().document().network;
            Point backMiddle{};for(const auto& l:net.links)if(l.id==back)backMiddle=pointAlong(l.geometry,70);
            origin(canvas,{0,70});require(canvas->routeDraft()==std::vector<std::string>({out}),"No origin on the two-way road");
            // As the owner moves: along the loop, then over the origin's own Link, then onto the other direction.
            for(const auto& id:{a1,a2,a3})for(const auto& l:net.links)if(l.id==id)hover(canvas,pointAlong(l.geometry,polylineLength(l.geometry)/2));
            for(const double y:{40.0,90.0}){hover(canvas,{0,y});
                if(std::getenv("MULTRA_ROUTE_BAND_DUMP")){std::cerr<<"at y="<<y<<" preview:";for(const auto& id:canvas->routePreview())std::cerr<<' '<<id;std::cerr<<'\n';}}
            hover(canvas,backMiddle);
            if(std::getenv("MULTRA_ROUTE_BAND_DUMP")){std::cerr<<"on back preview:";for(const auto& id:canvas->routePreview())std::cerr<<' '<<id;std::cerr<<'\n';}
            if(const char* png=std::getenv("MULTRA_ROUTE_BAND_LOOP_PNG")) {
                QImage image(1200,800,QImage::Format_ARGB32);image.fill(Qt::white);
                {QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing);canvas->scene()->render(&painter,{},canvas->mapToScene(canvas->viewport()->rect()).boundingRect());}
                image.save(png);
            }
            const auto preview=canvas->routePreview();
            require(!preview.empty() && preview.back()==back && preview.size()>=9,"Hovering the road's other direction did not preview the loop");
            QTest::mouseClick(canvas->viewport(),Qt::LeftButton,{},canvas->mapFromScene(backMiddle.x,backMiddle.y));QApplication::processEvents();
            const auto& def=*w.history().document().definition;
            require(def.routes.size()==1 && def.routes.front().segmentIds.back()==back,"The loop route was not saved");
        }
        // D795: the owner's #173 screenshots. A racetrack whose stem arrives on L at 100 m and
        // leaves it at 50 m: the route to the exit goes round and passes L twice, never back.
        {
            ProjectDocument track;track.definition=AuthoringDefinition{};
            const auto l=addLink(track,{{0,0},{0,200}},1,3.5);const auto r=addLink(track,{{30,200},{30,0}},1,3.5);
            const auto in=addLink(track,{{-100,120},{-6,100}},1,3.5);const auto out=addLink(track,{{-6,45},{-100,25}},1,3.5);
            const auto lane=[&](const std::string& id){for(const auto& k:track.network.links)if(k.id==id)return k.lanes.front().id;return std::string{};};
            const auto cIn=addConnector(track,{in,lane(in)},{l,lane(l),100.0});const auto cOut=addConnector(track,{l,lane(l),50.0},{out,lane(out)});
            const auto cTop=addConnector(track,{l,lane(l)},{r,lane(r)});const auto cBottom=addConnector(track,{r,lane(r)},{l,lane(l)});
            const auto trackFile=tmp.filePath("track.traffic.json");QFile tf(trackFile);require(tf.open(QIODevice::WriteOnly),"Cannot write track fixture");
            tf.write(QByteArray::fromStdString(documentJson(track).dump()));tf.close();
            w.openFile(trackFile);QApplication::processEvents();canvas->fitNetwork();
            w.findChild<QComboBox*>("editorTool")->setCurrentIndex(6);
            rejected=0;origin(canvas,{-80,116});require(canvas->routeDraft()==std::vector<std::string>({in}),"No origin on the stem");
            const std::vector<std::string> loop{in,cIn,l,cTop,r,cBottom,l,cOut,out};
            // Straight to the exit, and as the owner moves: up L, round R, down onto L, then the exit.
            hover(canvas,{-60,35});
            require(canvas->routePreview()==loop,"The exit was not previewed round the loop");
            for(const Point p:{Point{0,150},Point{30,100},Point{0,20},Point{-60,35}})hover(canvas,p);
            if(const char* png=std::getenv("MULTRA_ROUTE_BAND_TRACK_PNG")) {
                QImage image(1200,800,QImage::Format_ARGB32);image.fill(Qt::white);
                {QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing);canvas->scene()->render(&painter,{},canvas->mapToScene(canvas->viewport()->rect()).boundingRect());}
                image.save(png);
            }
            require(canvas->routePreview()==loop,"Tracing round the loop did not preview it");
            QTest::mouseClick(canvas->viewport(),Qt::LeftButton,{},canvas->mapFromScene(-60,35));QApplication::processEvents();
            const auto& def=*w.history().document().definition;
            require(rejected==0 && def.routes.size()==1 && def.routes.front().segmentIds==loop,"The loop route was not saved");
            // D798 (#174 image 2): round the loop and back onto L below where the route first came in.
            const std::vector<std::string> back{in,cIn,l,cTop,r,cBottom,l};
            for(const Point p:{Point{0,150},Point{30,100},Point{0,20}})hover(canvas,p);
            require(canvas->routePreview()==back && tint(canvas) && !tint(canvas)->path().isEmpty(),"Back onto the Link passed before was not previewed");
            hover(canvas,{0,130});
            require(!tint(canvas) || tint(canvas)->path().isEmpty(),"A destination over the first pass was previewed");
            hover(canvas,{0,20});
            QTest::mouseClick(canvas->viewport(),Qt::LeftButton,{},canvas->mapFromScene(0,20));QApplication::processEvents();
            const auto& saved=*w.history().document().definition;
            require(saved.routes.size()==2 && saved.routes.back().segmentIds==back,"The route ending on its second pass was not saved");
        }
        // D800: the owner's #174 image 4. A 1-lane stem arrives part way along a 2-lane Link, beside an
        // exit Connector. Where the stem's Connector meets the Link, no tint spills outside the lanes.
        {
            ProjectDocument joint;joint.definition=AuthoringDefinition{};
            const auto m=addLink(joint,{{0,0},{200,0}},2,3.5);
            const auto in=addLink(joint,{{10,-60},{50,-10}},1,3.5);const auto out=addLink(joint,{{68,-12},{90,-100}},1,3.5);
            const auto laneOf=[&](const std::string& id,std::size_t k){for(const auto& l:joint.network.links)if(l.id==id)return l.lanes[k].id;return std::string{};};
            addConnector(joint,{in,laneOf(in,0)},{m,laneOf(m,0),60.0});addConnector(joint,{m,laneOf(m,0),62.0},{out,laneOf(out,0)});
            const auto jointFile=tmp.filePath("joint.traffic.json");QFile jf(jointFile);require(jf.open(QIODevice::WriteOnly),"Cannot write joint fixture");
            jf.write(QByteArray::fromStdString(documentJson(joint).dump()));jf.close();
            w.openFile(jointFile);QApplication::processEvents();canvas->fitNetwork();
            w.findChild<QComboBox*>("editorTool")->setCurrentIndex(6);
            origin(canvas,{20,-47});hover(canvas,{150,0});
            require(tint(canvas) && !tint(canvas)->path().isEmpty(),"No band on the joint fixture");
            // Along the stem's Connector, into the Link too, the band keeps the inset width: 1.35 m off
            // its path (a 3.5 m lane less the 0.6 m margin is 1.15 m) is never tinted on either side.
            {const auto& jn=w.history().document().network;const auto shape=tint(canvas)->path();
             for(const auto& k:jn.connectors)if(k.from.linkId==in) {
                 const auto path=connectorPaths(jn,k).front().geometry;const double length=polylineLength(path);
                 for(double s=0.5;s<length-4;s+=0.25) { // the last 4 m bend into the lane the band runs on
                     const auto a=pointAlong(path,s),b=pointAlong(path,s+0.1);const double d=std::hypot(b.x-a.x,b.y-a.y);
                     const Point normal{-(b.y-a.y)/d,(b.x-a.x)/d};
                     for(const double side:{-1.35,1.35})
                         require(!shape.contains(QPointF(a.x+normal.x*side,a.y+normal.y*side)),"The band spills past its lane where a Connector joins a Link");
                 }
             }}
            if(const char* png=std::getenv("MULTRA_ROUTE_BAND_JOINT_PNG")) {
                QImage image(900,600,QImage::Format_ARGB32);image.fill(Qt::white);
                {QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing);canvas->scene()->render(&painter,{},QRectF(45,-15,30,20));}
                image.save(png);
            }
        }
        std::cout<<"route band UI ok\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
