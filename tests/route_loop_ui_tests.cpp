// D802: the owner's #175 triangle (2026-12-11). Dragging a route round a loop of two-lane Links
// tints every object the route travels, and nothing past where it leaves.
#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/connector_commands.hpp"
#include <QApplication>
#include <QComboBox>
#include <QFile>
#include <QGraphicsPathItem>
#include <QImage>
#include <QPainter>
#include <QTemporaryDir>
#include <QTest>
#include <nlohmann/json.hpp>
#include <cmath>
#include <cstdlib>
#include <iostream>
using namespace multra;
namespace {
void require(bool yes,const char* message){if(!yes)throw std::runtime_error(message);}
void hover(EditorCanvas* c,Point p){QTest::mouseMove(c->viewport(),c->mapFromScene(p.x,p.y));QApplication::processEvents();}
QPainterPath tint(EditorCanvas* c) {
    for(auto* item:c->scene()->items())if(item->data(0).toString()=="route-draft")
        if(auto* path=dynamic_cast<QGraphicsPathItem*>(item))return path->path();
    return {};
}
Point onLane(const Network& n,const std::string& link,std::size_t lane,double station) {
    for(const auto& l:n.links)if(l.id==link)return pointAlong(laneGeometry(l,l.lanes.at(lane).id,n.drivingSide),station);
    throw std::runtime_error("no link");
}
void render(EditorCanvas* c,const char* name) {
    const char* dir=std::getenv("MULTRA_ROUTE_LOOP_PNG");if(!dir)return;
    QImage image(1200,900,QImage::Format_ARGB32);image.fill(Qt::white);
    {QPainter painter(&image);painter.setRenderHint(QPainter::Antialiasing);c->scene()->render(&painter,{},QRectF(-40,-120,360,270));}
    image.save(QString(dir)+"/"+name);
}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>1,"Expected data directory");QTemporaryDir tmp;require(tmp.isValid(),"No temporary directory");
        ProjectDocument d;d.definition=AuthoringDefinition{};
        const auto b=addLink(d,{{200,0},{0,0}},2,3.5);
        const auto dl=addLink(d,{{-15,15},{85,115}},2,3.5);
        const auto r=addLink(d,{{115,115},{215,15}},2,3.5);
        const auto s1=addLink(d,{{60,-100},{60,-10}},1,3.5);
        const auto s2=addLink(d,{{80,-10},{80,-100}},1,3.5);
        const auto e=addLink(d,{{185,55},{300,55}},1,3.5);
        const auto lane=[&](const std::string& id,std::size_t k){for(const auto& l:d.network.links)if(l.id==id)return l.lanes.at(k).id;return std::string{};};
        addConnectorRange(d,{b,lane(b,0)},{dl,lane(dl,0)},2,2);
        addConnectorRange(d,{dl,lane(dl,0)},{r,lane(r,0)},2,2);
        addConnectorRange(d,{r,lane(r,0)},{b,lane(b,0)},2,2);
        addConnector(d,{s1,lane(s1,0)},{b,lane(b,0),140.0});
        addConnector(d,{b,lane(b,0),120.0},{s2,lane(s2,0)});
        addConnector(d,{r,lane(r,0),60.0},{e,lane(e,0)});
        const auto file=tmp.filePath("loop.traffic.json");QFile f(file);require(f.open(QIODevice::WriteOnly),"Cannot write fixture");
        f.write(QByteArray::fromStdString(documentJson(d).dump()));f.close();
        EditorWindow w{std::filesystem::path(argv[1])};w.resize(1200,800);w.show();w.openFile(file);QApplication::processEvents();
        auto* canvas=w.canvas();canvas->fitNetwork();canvas->snap=false;
        w.findChild<QComboBox*>("editorTool")->setCurrentIndex(6);
        const auto& n=w.history().document().network;
        const auto drag=[&](const std::vector<std::pair<std::string,double>>& along){for(const auto& [link,s]:along)hover(canvas,onLane(n,link,0,s));};
        const auto start=onLane(n,s1,0,20);
        QTest::mouseClick(canvas->viewport(),Qt::RightButton,Qt::ControlModifier,canvas->mapFromScene(start.x,start.y));QApplication::processEvents();
        // Image 5: round the loop and off R at its exit.
        drag({{s1,60},{b,150},{b,190},{dl,20},{dl,70},{dl,130},{r,20},{r,50},{e,40}});
        render(canvas,"five.png");
        {const auto shape=tint(canvas);
         require(!shape.isEmpty(),"No preview off the loop's exit");
         // D801 (#175 images 1-3): no seam along the line between D's two lanes, and no untinted
         // wedge on either lane of the curved Connector from B to D.
         for(double s=10;s<130;s+=2){const auto a=onLane(n,dl,0,s),c=onLane(n,dl,1,s);
             require(shape.contains(QPointF((a.x+c.x)/2,(a.y+c.y)/2)),"A seam runs between the band's lanes");}
         for(auto& k:n.connectors)if(k.from.linkId==b && k.to.linkId==dl)for(const auto& path:connectorPaths(n,k)){
             const double length=polylineLength(path.geometry);
             for(double s=1;s<length-1;s+=0.5){const auto q=pointAlong(path.geometry,s);
                 require(shape.contains(QPointF(q.x,q.y)),"A spike cuts the band on a curved Connector");}}
         // Lane 1 from 75 m; lane 0 from 95 m, clear of the exit Connector running beside R.
         for(std::size_t k=0;k<2;++k)for(double s=k?75:95;s<135;s+=5){const auto p=onLane(n,r,k,s);
             require(!shape.contains(QPointF(p.x,p.y)),"The band runs on past the route's exit");}}
        // Image 6: on round, past the exit, and back onto B before where S1 came in.
        drag({{r,90},{r,135},{b,20},{b,80},{s2,40}});
        render(canvas,"six.png");
        {const auto shape=tint(canvas);
         for(auto& k:n.connectors)if(k.from.linkId==r && k.to.linkId==b){const auto g=connectorPaths(n,k).front().geometry;
             const auto mid=pointAlong(g,polylineLength(g)/2);
             require(shape.contains(QPointF(mid.x,mid.y)),"The Connector the route takes from R to B is not tinted");}
         const auto p=onLane(n,b,0,60);require(shape.contains(QPointF(p.x,p.y)),"B's second pass is not tinted");}
        std::cout<<"route loop UI ok\n";
    }catch(const std::exception& ex){std::cerr<<ex.what()<<'\n';return 1;}
}
