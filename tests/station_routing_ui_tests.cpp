#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/editor/ui_design_tokens.hpp"
#include "../src/editor/canvas_style.hpp"
#include <QApplication>
#include <QAction>
#include <QComboBox>
#include <QFile>
#include <QGraphicsPathItem>
#include <QGraphicsLineItem>
#include <QTemporaryDir>
#include <QStandardPaths>
#include <QTest>
#include <nlohmann/json.hpp>
#include <cmath>
#include <iostream>
using namespace multra;
namespace {
void require(bool yes,const char* message){if(!yes)throw std::runtime_error(message);}
void click(EditorCanvas* c,Point p){QTest::mouseClick(c->viewport(),Qt::LeftButton,{},c->mapFromScene(p.x,p.y));QApplication::processEvents();}
// D788: Ctrl+right-click sets the origin; each left click adds a destination.
void origin(EditorCanvas* c,Point p){QTest::mouseClick(c->viewport(),Qt::RightButton,Qt::ControlModifier,c->mapFromScene(p.x,p.y));QApplication::processEvents();}
void hover(EditorCanvas* c,Point p){QTest::mouseMove(c->viewport(),c->mapFromScene(p.x,p.y));QApplication::processEvents();}
void undo(EditorWindow& w){auto* a=w.findChild<QAction*>("editorUndo");require(a,"No Undo action");a->trigger();QApplication::processEvents();}
const RoutingDecision& decision(EditorWindow& w){return w.history().document().definition->routingDecisions.front();}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>1,"Expected data directory");QTemporaryDir tmp;require(tmp.isValid(),"No temporary directory");
        ProjectDocument d;d.definition=AuthoringDefinition{};
        const auto a=addLink(d,{{0,0},{100,0}},1,3.5);
        const auto b=addLink(d,{{120,0},{220,0}},1,3.5);
        const auto c=addLink(d,{{120,50},{220,50}},1,3.5);
        addConnector(d,{a,d.network.links[0].lanes[0].id},{b,d.network.links[1].lanes[0].id});
        addConnector(d,{a,d.network.links[0].lanes[0].id},{c,d.network.links[2].lanes[0].id});
        const auto file=tmp.filePath("stations.traffic.json");QFile out(file);require(out.open(QIODevice::WriteOnly),"Cannot write fixture");
        out.write(QByteArray::fromStdString(documentJson(d).dump()));out.close();
        EditorWindow w{std::filesystem::path(argv[1])};w.show();w.openFile(file);QApplication::processEvents();
        auto* canvas=w.canvas();canvas->fitNetwork();canvas->snap=false;
        w.findChild<QComboBox*>("editorTool")->setCurrentIndex(6);
        const auto before=w.history().revision();
        click(canvas,{40,0});require(canvas->routeDraft().empty(),"A left click without an origin started a route");
        origin(canvas,{40,0});
        require(canvas->routeStartPosition().has_value(),"Click did not record its station");
        const auto at=*canvas->routeStartPosition();require(std::abs(at-40)<1,"Click snapped to road start");
        hover(canvas,{160,0});
        QGraphicsItem* unchangedOverlay=nullptr;
        for(auto* item:canvas->scene()->items())if(item->data(0).toString()=="route-draft")unchangedOverlay=item;
        require(unchangedOverlay,"Route preview missing");
        hover(canvas,{170,0});require(w.history().revision()==before,"Hover wrote to History");
        bool sameOverlay=false,marker=false;
        for(auto* item:canvas->scene()->items()) {
            if(item==unchangedOverlay)sameOverlay=true;
            if(item->data(0).toString()=="route-end") {
                auto* line=dynamic_cast<QGraphicsLineItem*>(item);require(line,"Destination is not a crossbar");
                marker=std::abs(line->line().center().x()-170)<1;
            }
        }
        require(sameOverlay && marker,"Moving within a Link rebuilt the path or left the endpoint behind");
        click(canvas,{175,0}); // final click can differ from the last coalesced hover
        const auto firstRoute=decision(w).routes.front().routeId;
        require(std::abs(w.history().document().definition->routeDestinations.at(firstRoute).station-55)<1,"Destination did not reread click");
        require(decision(w).position==at,"Committed decision lost the click station");
        require(decision(w).routes.size()==1,"Route was not linked to its decision");
        bool overlay=false;for(auto* item:canvas->scene()->items())if(item->data(0).toString()=="route-overlay") {
            auto* path=dynamic_cast<QGraphicsPathItem*>(item);require(path,"Route overlay has no road shape");
            require(!path->path().contains(QPointF(10,0)),"Route tint extends upstream of recognition");overlay=true;
        }
        require(overlay,"Committed Route has no overlay");
        require(documentJson(w.history().document())["schemaVersion"]==30,"Destination not persisted in schema 30");
        // D507: the origin is picked once; each further click is another destination from it.
        require(canvas->routeDraft()==std::vector<std::string>({a}) && canvas->routeStartPosition()==at,
            "The origin was not kept after a destination");
        const auto kept=w.history().revision();click(canvas,{at,0});
        require(w.history().revision()==kept && canvas->routeDraft()==std::vector<std::string>({a}),
            "A click back on the origin's line authored a zero-length route");
        hover(canvas,{170,50});click(canvas,{170,50});
        require(w.history().document().definition->routingDecisions.size()==1 && decision(w).routes.size()==2,
            "A second destination from the kept origin did not join its decision");
        require(canvas->routeDraft()==std::vector<std::string>({a}),"The origin was lost after the second destination");
        const auto twice=w.history().revision();hover(canvas,{170,0});click(canvas,{170,0});
        require(w.history().revision()==twice && decision(w).routes.size()==2,"The same destination was added twice");
        QTest::keyClick(canvas,Qt::Key_Escape);QApplication::processEvents();
        require(canvas->routeDraft().empty() && !canvas->routeStartPosition(),"Esc did not end the origin");
        origin(canvas,{at,0});QTest::keyClick(canvas,Qt::Key_Backspace);QApplication::processEvents();
        require(canvas->routeDraft().empty(),"Backspace on the bare origin did not end it");
        undo(w);require(decision(w).routes.size()==1,"Undo did not remove the second route atomically");
        const auto barX=[&](const char* kind){double x=-1;for(auto* item:canvas->scene()->items())if(item->data(0).toString()==kind) {
            if(auto* line=dynamic_cast<QGraphicsLineItem*>(item))x=line->line().center().x();
        } return x;};
        const auto itemOf=[&](const char* kind)->QGraphicsItem*{for(auto* item:canvas->scene()->items())if(item->data(0).toString()==kind)return item;return nullptr;};
        // D509: before the origin is set, the green bar already shows where it would go.
        hover(canvas,{60,0});hover(canvas,{65,0});
        require(std::abs(barX("route-start")-65)<1,"Hovering a Link showed no origin bar at the pointer");
        require(static_cast<QGraphicsLineItem*>(itemOf("route-start"))->pen().color()==canvasStyle::routeStart(),"The origin bar is not the route green");
        // A Link holds one decision: an origin near its station joins it (snapped within 10 px).
        origin(canvas,{at+1,0});
        require(canvas->routeDraft()==std::vector<std::string>({a}) && canvas->routeStartPosition()==at,"Ctrl+right did not place and snap the origin");
        // D788: no preview over a Connector, nor upstream of the origin on its own Link.
        hover(canvas,{170,50});require(itemOf("route-end"),"A reachable Link showed no destination");
        hover(canvas,{110,25});
        // D792: not even the origin Link's band; the green origin bar alone.
        require(!itemOf("route-end") && !itemOf("route-draft") && itemOf("route-start"),"Hovering a Connector showed a route preview");
        hover(canvas,{70,0});require(std::abs(barX("route-end")-70)<1,"Downstream on the origin Link showed no destination");
        hover(canvas,{20,0});require(!itemOf("route-end"),"Upstream of the origin showed a preview");
        hover(canvas,{75,0});require(std::abs(barX("route-end")-75)<1,"Back downstream, the preview did not return");
        const auto upstream=w.history().revision();click(canvas,{20,0});
        require(w.history().revision()==upstream,"A click upstream of the origin authored a route");
        // D509: hovering the destination road shows the red bar and the tint's end at the pointer, moved in place.
        hover(canvas,{150,50});auto* tint=itemOf("route-draft");hover(canvas,{160,50});
        require(std::abs(barX("route-end")-160)<1 && itemOf("route-draft")==tint,"The hovered destination bar did not follow in place");
        require(std::abs(tint->boundingRect().right()-160)<1,"The tint did not stop at the hovered destination");
        require(static_cast<QGraphicsLineItem*>(itemOf("route-end"))->pen().color()==canvasStyle::routeEnd(),"The destination bar is not the route red");
        const auto revisionBefore=w.history().revision();
        hover(canvas,{190,50});click(canvas,{190,50});
        require(w.history().revision()!=revisionBefore && decision(w).routes.size()==2 && decision(w).position==at,
            "The left-click destination did not join the decision at its station");
        require(std::abs(w.history().document().definition->routeDestinations.at(decision(w).routes.back().routeId).station-70)<1,
            "The destination lost the clicked station");
        bool thin=true;for(auto* item:canvas->scene()->items())if(item->data(0).toString()=="route-start")
            if(auto* line=dynamic_cast<QGraphicsLineItem*>(item))thin=line->pen().widthF()<=editorDesign::crossbarPixels;
        require(thin,"Route ends are not the inputs' thin bar");
        QTest::keyClick(canvas,Qt::Key_Escape);QApplication::processEvents();
        undo(w);
        w.findChild<QComboBox*>("editorTool")->setCurrentIndex(0);
        const auto p=canvas->mapFromScene(at,0),q=canvas->mapFromScene(60,0);
        const auto revision=w.history().revision();QTest::mousePress(canvas->viewport(),Qt::LeftButton,{},p);
        QTest::mouseMove(canvas->viewport(),q);QApplication::processEvents();
        require(w.history().revision()==revision && decision(w).position==at,"Drag preview wrote to History");
        QTest::mouseRelease(canvas->viewport(),Qt::LeftButton,{},q);QApplication::processEvents();
        require(std::abs(*decision(w).position-60)<1,"Drag did not move along the Link");
        undo(w);require(decision(w).position==at,"Undo lost the original position");
        QTest::mousePress(canvas->viewport(),Qt::LeftButton,{},p);QTest::mouseMove(canvas->viewport(),q);
        QTest::keyClick(canvas,Qt::Key_Escape);QTest::mouseRelease(canvas->viewport(),Qt::LeftButton,{},q);
        require(decision(w).position==at,"Cancelled drag committed");
        const auto destinations=w.history().document().definition->routeDestinations;
        w.saveFile(file);w.openFile(file);
        require(w.history().document().definition->routeDestinations==destinations,"Reopen lost destination markers");QApplication::processEvents();require(decision(w).position==at,"Reopen lost the station");
        undo(w); // Reopened history is empty: the stored document remains intact.
        require(decision(w).position==at,"Empty Undo modified the reopened station");
        std::cout<<"station routing UI ok\n";
    }catch(const std::exception& e){std::cerr<<e.what()<<'\n';return 1;}
}
