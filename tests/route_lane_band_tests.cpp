// D789, D803: the lanes a route compiles to, and the band the canvas draws (each object's stretch).
#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/project/run.hpp"
#include "../src/core/validate.hpp"
#include "../src/core/simulation.hpp"
#include <algorithm>
#include <cmath>
#include <set>
using namespace multra;
namespace {
// D803: the stretch the route travels on `id` (pass 0 is the first), when there is one.
std::optional<RouteStretch> stretchOn(const std::vector<RouteStretch>& all,const std::string& id,std::size_t pass=0) {
    for(const auto& s:all)if(s.objectId==id && pass--==0)return s;
    return std::nullopt;
}
// Whether the route band (its outlines, inset 0.6 m) covers the point.
bool covers(const Network& n,const std::vector<std::string>& route,Point p,std::optional<double> origin=std::nullopt) {
    for(const auto& piece:routeBandOutlines(n,routeStretches(n,route,origin),0.6)) {
        const auto& ring=piece.outline;bool inside=false;
        for(std::size_t i=0,j=ring.size()-1;i<ring.size();j=i++)
            if((ring[i].y>p.y)!=(ring[j].y>p.y) && p.x<(ring[j].x-ring[i].x)*(p.y-ring[i].y)/(ring[j].y-ring[i].y)+ring[i].x)inside=!inside;
        if(inside)return true;
    }
    return false;
}
}
TEST(editor, a_route_over_a_lane_drop_covers_every_lane_from_where_it_arrives) {
    // 2 lanes -> a 1-lane Connector -> 2 lanes. West's other lane is a stub whose vehicles change
    // lanes; East's other lane is one vehicles move onto after they arrive (D794). D803: the band
    // covers the whole carriageway of each object from where the route enters it.
    for(const std::optional<double> station:{std::optional<double>{},std::optional<double>{35.0}}) {
        ProjectDocument d;
        const auto west=addLink(d,{{-100,0},{-10,0}},2,3.5);
        const auto east=addLink(d,{{0,0},{90,0}},2,3.5);
        const auto westLanes=d.network.links[0].lanes;
        const auto eastLanes=d.network.links[1].lanes;
        const auto connector=addConnector(d,{west,westLanes[0].id},{east,eastLanes[0].id,station});
        const std::vector<std::string> route{west,connector,east};
        const auto family=routeLaneFamily(d.network,route);
        CHECK(family.size()==3);
        CHECK(std::count_if(family.begin(),family.end(),[](const auto& c){return c.stub;})==1);
        CHECK(std::count_if(family.begin(),family.end(),[](const auto& c){return c.joined;})==1);
        const auto stretches=routeStretches(d.network,route);
        CHECK(stretches.size()==3);
        test::near(stretchOn(stretches,east)->from,station.value_or(0),1e-6);test::near(stretchOn(stretches,east)->to,90,1e-6);
        const auto eastOther=laneGeometry(d.network.links[1],eastLanes[1].id,d.network.drivingSide);
        CHECK(covers(d.network,route,pointAlong(eastOther,station.value_or(0)+5)));
        if(station)CHECK(!covers(d.network,route,pointAlong(eastOther,*station-5)));
    }
}
TEST(editor, a_route_leaving_a_link_mid_body_covers_nothing_past_its_exit) {
    // The owner's junction (2026-12-10): 3 lanes -> a 2-lane Connector -> a 3-lane Link that the
    // route leaves part way along, by a 2-lane Connector, onto a third Link.
    ProjectDocument d;
    const auto a=addLink(d,{{-100,0},{-10,0}},3,3.5);
    const auto b=addLink(d,{{0,0},{120,0}},3,3.5);
    const auto c=addLink(d,{{70,30},{70,120}},2,3.5);
    const auto& la=d.network.links[0].lanes;const auto& lb=d.network.links[1].lanes;const auto& lc=d.network.links[2].lanes;
    const auto in=addConnectorRange(d,{a,la[0].id},{b,lb[0].id},2,2);
    const auto out=addConnectorRange(d,{b,lb[1].id,50.0},{c,lc[0].id},2,2);
    const std::vector<std::string> route{a,in,b,out,c};
    CHECK(!routeLaneChains(d.network,route).empty());
    // D803: B is covered from its start to the exit (50 m), every lane, and nothing past it.
    const auto stretches=routeStretches(d.network,route);
    test::near(stretchOn(stretches,b)->from,0,1e-6);test::near(stretchOn(stretches,b)->to,50,1e-6);
    for(const auto& lane:d.network.links[1].lanes) {
        const auto line=laneGeometry(d.network.links[1],lane.id,d.network.drivingSide);
        CHECK(covers(d.network,route,pointAlong(line,25)));
        CHECK(!covers(d.network,route,pointAlong(line,100)));
    }
    // And no chain is missing: each lane of A carries one (full, or a kept stub).
    std::size_t fromA=0;
    for(const auto& chain:routeLaneFamily(d.network,route))if(!chain.joined)++fromA;
    CHECK(fromA==la.size());
    // A positioned origin starts A's stretch there, and nothing else moves.
    const auto trimmed=routeStretches(d.network,route,40.0);
    test::near(trimmed.front().from,40,1e-6);
    CHECK(trimmed.size()==stretches.size());
    for(std::size_t k=1;k<trimmed.size();++k)test::near(trimmed[k].to-trimmed[k].from,stretches[k].to-stretches[k].from,1e-9);
}
TEST(editor, a_later_link_is_covered_only_from_where_the_route_arrives) {
    // The owner's #171 screenshot (2026-12-10): A -> a 1-lane Connector into B's lane 0 part way along
    // -> B (2 lanes) -> a Connector leaving B's lane 1 -> C. Vehicles change into B's lane 1 after they
    // arrive; nothing of B upstream of the arrival is drawn (D792).
    ProjectDocument d;
    const auto a=addLink(d,{{-100,-40},{-10,-40}},2,3.5);
    const auto b=addLink(d,{{0,0},{150,0}},2,3.5);
    const auto c=addLink(d,{{110,30},{110,120}},1,3.5);
    const auto& la=d.network.links[0].lanes;const auto& lb=d.network.links[1].lanes;const auto& lc=d.network.links[2].lanes;
    constexpr double arrival=40;
    const auto in=addConnector(d,{a,la[0].id},{b,lb[0].id,arrival});
    const auto out=addConnector(d,{b,lb[1].id,90.0},{c,lc[0].id});
    const std::vector<std::string> route{a,in,b,out,c};
    const auto family=routeLaneFamily(d.network,route);
    CHECK(std::any_of(family.begin(),family.end(),[](const auto& f){return f.joined;}));
    // D803: B from the arrival to the exit, both lanes; nothing of B upstream of the arrival.
    const auto stretches=routeStretches(d.network,route);
    test::near(stretchOn(stretches,b)->from,arrival,1e-6);test::near(stretchOn(stretches,b)->to,90,1e-6);
    for(const auto& lane:lb) {
        const auto line=laneGeometry(d.network.links[1],lane.id,d.network.drivingSide);
        CHECK(covers(d.network,route,pointAlong(line,arrival+5)));
        CHECK(!covers(d.network,route,pointAlong(line,arrival-5)));
    }
}
TEST(editor, vehicles_may_use_every_lane_of_the_link_after_a_narrower_connector) {
    // D794 (owner, #172: "แก้ simulation ด้วย"): a 1-lane Connector into a 2-lane Link. Vehicles that
    // arrive on lane 0 may move to lane 1, so the route has a full chain there, a change onto it, and
    // the band covers both lanes from the arrival.
    ProjectDocument d;d.definition=AuthoringDefinition{};
    const auto a=addLink(d,{{-100,0},{-10,0}},1,3.5);
    const auto b=addLink(d,{{0,0},{150,0}},2,3.5);
    const auto& la=d.network.links[0].lanes;const auto& lb=d.network.links[1].lanes;
    const auto in=addConnector(d,{a,la[0].id},{b,lb[0].id});
    const std::vector<std::string> route{a,in,b};
    const auto family=routeLaneFamily(d.network,route);
    CHECK(std::any_of(family.begin(),family.end(),[](const auto& f){return f.joined && !f.stub;}));
    const auto id=putRoute(d,{"",route});
    putInput(d,{"",id,"car",600,0,60,{}});
    const auto s=buildScenario(d.network,*d.definition);
    bool onto=false;
    for(const auto& c:s.laneChanges)if(c.fromRouteId!=c.toRouteId && c.toRouteId.find("/lane-")!=std::string::npos)onto=true;
    CHECK(onto);
    CHECK(covers(d.network,route,pointAlong(laneGeometry(d.network.links[1],lb[1].id,d.network.drivingSide),75)));
}
TEST(editor, vehicles_may_use_a_lane_that_ends_before_the_exit_and_change_back) {
    // D797 (owner, #174: "ให้รถใช้ช่อง 2 แล้วกลับก่อนทางออก"): a 1-lane stem into lane 0 of 2-lane A,
    // both lanes on to 2-lane B, and the exit from B's lane 0 only. Lane 1 is a lane vehicles may use
    // and must leave before the exit: kept, with a choice onto it and a forced change back.
    ProjectDocument d;d.definition=AuthoringDefinition{};
    const auto in=addLink(d,{{-100,0},{-10,0}},1,3.5);
    const auto a=addLink(d,{{0,0},{200,0}},2,3.5);
    const auto b=addLink(d,{{210,0},{400,0}},2,3.5);
    const auto out=addLink(d,{{410,0},{500,0}},1,3.5);
    const auto& li=d.network.links[0].lanes;const auto& la=d.network.links[1].lanes;
    const auto& lb=d.network.links[2].lanes;const auto& lo=d.network.links[3].lanes;
    const auto cIn=addConnector(d,{in,li[0].id},{a,la[0].id});
    const auto ab0=addConnector(d,{a,la[0].id},{b,lb[0].id});
    addConnector(d,{a,la[1].id},{b,lb[1].id});
    const auto cOut=addConnector(d,{b,lb[0].id},{out,lo[0].id});
    const std::vector<std::string> route{in,cIn,a,ab0,b,cOut,out};
    const auto family=routeLaneFamily(d.network,route);
    CHECK(std::any_of(family.begin(),family.end(),[](const auto& f){return f.joined && f.stub;}));
    const auto id=putRoute(d,{"",route});
    putInput(d,{"",id,"car",1800,0,120,{}});
    auto s=buildScenario(d.network,*d.definition);
    const auto catalog=resolveCatalogs(AuthoringDefinition{},test::root()/"data");
    s.vehicleTypes=catalog.vehicleTypes;s.behaviours=catalog.behaviours;
    std::set<std::string> stubs;for(const auto& e:s.routeDeadEnds)stubs.insert(e.routeId);
    CHECK(!stubs.empty());
    bool onto=false,back=false;
    for(const auto& c:s.laneChanges){if(stubs.contains(c.toRouteId)&&!stubs.contains(c.fromRouteId))onto=true;if(stubs.contains(c.fromRouteId)&&!stubs.contains(c.toRouteId))back=true;}
    CHECK(onto);CHECK(back);
    CHECK(covers(d.network,route,pointAlong(laneGeometry(d.network.links[2],lb[1].id,d.network.drivingSide),100))); // D803: lane 2 of B
    CHECK(validateScenario(s).empty());
    for(auto& behaviour:s.behaviours){behaviour.discretionaryLaneChangeThreshold=0.5;behaviour.acceptedDecelerationTrailingVehicle=1;behaviour.speedGainEagerness.reset();}
    s.duration=300;
    std::set<std::uint64_t> used,left;
    const auto end=runSimulation(s,11,[&](const SimEvent& e){
        if(const auto* c=std::get_if<LaneChangeEvent>(&e)){if(stubs.contains(c->toRouteId))used.insert(c->vehicleId);if(stubs.contains(c->fromRouteId))left.insert(c->vehicleId);}});
    CHECK(!used.empty());
    CHECK(used==left); // every vehicle that chose lane 2 came back
    CHECK(end.vehicles.empty()); // all arrived, none held at the dead end
    CHECK(end.completed>0);
}
namespace {
// D802: the owner's #175 triangle. Two-lane Links B (west), D (north-east) and R (south-east) close
// a loop through two-lane Connectors. Stem S1 arrives on B at 140 m; stem S2 leaves B at 120 m,
// upstream of that arrival; stem E leaves R's lane 1 at 60 m.
struct Triangle { ProjectDocument d; std::string s1,s2,e,b,dl,r,cIn,cS2,cE,cLeft,cTop,cRight; };
Triangle triangle() {
    Triangle t;t.d.definition=AuthoringDefinition{};auto& d=t.d;
    t.b=addLink(d,{{200,0},{0,0}},2,3.5);
    t.dl=addLink(d,{{-15,15},{85,115}},2,3.5);
    t.r=addLink(d,{{115,115},{215,15}},2,3.5);
    t.s1=addLink(d,{{60,-100},{60,-10}},1,3.5);
    t.s2=addLink(d,{{80,-10},{80,-100}},1,3.5);
    t.e=addLink(d,{{185,55},{300,55}},1,3.5);
    const auto lane=[&](const std::string& id,std::size_t k){for(const auto& l:d.network.links)if(l.id==id)return l.lanes.at(k).id;return std::string{};};
    t.cLeft=addConnectorRange(d,{t.b,lane(t.b,0)},{t.dl,lane(t.dl,0)},2,2);
    t.cTop=addConnectorRange(d,{t.dl,lane(t.dl,0)},{t.r,lane(t.r,0)},2,2);
    t.cRight=addConnectorRange(d,{t.r,lane(t.r,0)},{t.b,lane(t.b,0)},2,2);
    t.cIn=addConnector(d,{t.s1,lane(t.s1,0)},{t.b,lane(t.b,0),140.0});
    t.cS2=addConnector(d,{t.b,lane(t.b,0),120.0},{t.s2,lane(t.s2,0)});
    t.cE=addConnector(d,{t.r,lane(t.r,0),60.0},{t.e,lane(t.e,0)});
    return t;
}
}
TEST(editor, the_band_on_a_loop_stops_at_the_exit_and_covers_every_object) {
    auto t=triangle();
    // Image 5: round the loop and off R at its exit -- nothing drawn on R past 60 m.
    const std::vector<std::string> five{t.s1,t.cIn,t.b,t.cLeft,t.dl,t.cTop,t.r,t.cE,t.e};
    CHECK(routeChainTo(t.d.network,{t.s1},t.e)==std::vector<std::string>(five.begin()+1,five.end()));
    test::near(stretchOn(routeStretches(t.d.network,five),t.r)->to,60,1e-6); // D803
    // Image 6: round the loop and back onto B before where S1 came in -- the Connector from R to B is drawn.
    const std::vector<std::string> six{t.s1,t.cIn,t.b,t.cLeft,t.dl,t.cTop,t.r,t.cRight,t.b,t.cS2,t.s2};
    CHECK(routeChainTo(t.d.network,{t.s1,t.cIn,t.b,t.cLeft,t.dl,t.cTop,t.r},t.s2)==std::vector<std::string>({t.cRight,t.b,t.cS2,t.s2}));
    const auto family=routeLaneFamily(t.d.network,six);
    CHECK(std::any_of(family.begin(),family.end(),[](const auto& f){return !f.stub;}));
    const auto sixStretches=routeStretches(t.d.network,six);
    CHECK(stretchOn(sixStretches,t.cRight).has_value());
    test::near(stretchOn(sixStretches,t.b,0)->from,140,1e-6);
    test::near(stretchOn(sixStretches,t.b,1)->from,0,1e-6);test::near(stretchOn(sixStretches,t.b,1)->to,120,1e-6);
    for(const auto* route:{&five,&six}){
        auto d=t.d;const auto id=putRoute(d,{"",*route});putInput(d,{"",id,"car",600,0,120,{}});
        auto s=buildScenario(d.network,*d.definition);
        const auto catalog=resolveCatalogs(AuthoringDefinition{},test::root()/"data");
        s.vehicleTypes=catalog.vehicleTypes;s.behaviours=catalog.behaviours;s.duration=400;
        CHECK(validateScenario(s).empty());
        const auto end=runSimulation(s,5);
        CHECK(end.completed>0);CHECK(end.vehicles.empty());
    }
}
