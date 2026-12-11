// D789: the route band is the lanes the compiled routes use, nothing more and nothing less.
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
double chainLength(const Network& n,const std::vector<std::string>& ids) {
    const auto table=runtimeSections(n);double length=0;
    for(const auto& id:expandRouteSegments(table,ids)) {
        for(const auto& s:table.sections)if(s.id==id)length+=s.end-s.start;
        for(const auto& p:table.paths)if(p.id==id)length+=polylineLength(p.geometry);
    }
    return length;
}
// Each drawn polyline is one compiled chain, in the family's order with full chains first. A stub
// stops at its dead end and a joined chain starts where vehicles may first move onto it.
void requireCompiled(const Network& n,const std::vector<std::string>& route,const std::vector<std::vector<Point>>& drawn) {
    auto family=routeLaneFamily(n,route);
    std::stable_partition(family.begin(),family.end(),[](const auto& c){return !c.stub;});
    CHECK(drawn.size()==family.size());
    for(std::size_t k=0;k<std::min(drawn.size(),family.size());++k)
        if(!family[k].stub && !family[k].joined)test::near(polylineLength(drawn[k]),chainLength(n,family[k].ids),1e-3);
        else CHECK(polylineLength(drawn[k])<=chainLength(n,family[k].ids)+1e-3);
}
}
TEST(editor, a_route_over_a_lane_drop_draws_only_the_lanes_its_vehicles_use) {
    // 2 lanes -> a 1-lane Connector -> 2 lanes. West's other lane is a stub whose vehicles change
    // lanes; East's other lane is one vehicles move onto after they arrive (D794), so it is drawn.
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
        const auto drawn=routeLaneBand(d.network,route);
        requireCompiled(d.network,route,drawn);
        const auto westOther=laneGeometry(d.network.links[0],westLanes[1].id,d.network.drivingSide);
        // Which drawn chain lies along a lane: its middle point is on that lane's centre.
        const auto along=[&](const std::vector<Point>& lane)->const std::vector<Point>*{
            for(const auto& chain:drawn){const auto m=pointAlong(chain,polylineLength(chain)/2);const auto q=pointAlong(lane,stationOfClosestPoint(lane,m));
                if(std::hypot(m.x-q.x,m.y-q.y)<0.1)return &chain;}
            return nullptr;};
        CHECK(along(westOther) && polylineLength(*along(westOther))<=polylineLength(westOther)+1e-6); // the stub, to its dead end
        // East's other lane is drawn from where the route arrives (D792, D794).
        const auto eastOther=laneGeometry(d.network.links[1],eastLanes[1].id,d.network.drivingSide);
        const double arrival=station?*station:0;
        CHECK(along(eastOther));
        if(along(eastOther))test::near(polylineLength(*along(eastOther)),polylineLength(eastOther)-arrival,0.5);
    }
}
TEST(editor, a_route_leaving_a_link_mid_body_draws_no_lane_past_its_exit) {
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
    const auto drawn=routeLaneBand(d.network,route);
    requireCompiled(d.network,route,drawn);
    // Nothing on B downstream of the exit: no drawn point lies on one of B's lanes past station 51,
    // other than on the exit Connector's own paths (a stub stops at its dead end, D789).
    const auto near=[](const std::vector<Point>& line,Point p){const auto q=pointAlong(line,stationOfClosestPoint(line,p));return std::hypot(p.x-q.x,p.y-q.y)<0.5;};
    std::vector<std::vector<Point>> exits;
    for(const auto& c:d.network.connectors)if(c.id==out)for(const auto& path:connectorPaths(d.network,c))exits.push_back(path.geometry);
    for(const auto& lane:d.network.links[1].lanes) {
        const auto line=laneGeometry(d.network.links[1],lane.id,d.network.drivingSide);
        for(const auto& chain:drawn)for(const auto& p:chain)
            if(near(line,p) && stationOfClosestPoint(line,p)>51)
                CHECK(std::any_of(exits.begin(),exits.end(),[&](const auto& e){return near(e,p);}));
    }
    // And no chain is missing: each lane of A carries one (full, or a kept stub).
    std::size_t fromA=0;
    for(const auto& chain:routeLaneFamily(d.network,route))if(!chain.joined)++fromA;
    CHECK(fromA==la.size());
    // A positioned origin trims the chains that start on A, and only those.
    const auto trimmed=routeLaneBand(d.network,route,40.0);
    CHECK(trimmed.size()==drawn.size());
    auto chains=routeLaneFamily(d.network,route);
    std::stable_partition(chains.begin(),chains.end(),[](const auto& c){return !c.stub;});
    for(std::size_t k=0;k<drawn.size();++k)
        if(!chains[k].joined)CHECK(polylineLength(trimmed[k])<polylineLength(drawn[k]));
        else test::near(polylineLength(trimmed[k]),polylineLength(drawn[k]),1e-9);
}
TEST(editor, a_lane_joined_on_a_later_link_is_drawn_only_from_where_the_route_arrives) {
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
    const auto drawn=routeLaneBand(d.network,route);
    CHECK(!drawn.empty());
    const auto centre=d.network.links[1].geometry;
    for(const auto& lane:lb) {
        const auto line=laneGeometry(d.network.links[1],lane.id,d.network.drivingSide);
        for(const auto& chain:drawn)for(const auto& p:chain) {
            const auto q=pointAlong(line,stationOfClosestPoint(line,p));
            if(std::hypot(p.x-q.x,p.y-q.y)<0.5 && std::abs(p.y)<4)CHECK(stationOfClosestPoint(centre,p)>=arrival-1.0);
        }
    }
    // B's lane 1 still carries the band from the arrival to the exit.
    const auto lane1=laneGeometry(d.network.links[1],lb[1].id,d.network.drivingSide);
    bool reached=false;
    for(const auto& chain:drawn)for(const auto& p:chain) {
        const auto q=pointAlong(lane1,stationOfClosestPoint(lane1,p));
        if(std::hypot(p.x-q.x,p.y-q.y)<0.1 && std::abs(stationOfClosestPoint(centre,p)-arrival)<3)reached=true;
    }
    CHECK(reached);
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
    const auto drawn=routeLaneBand(d.network,route);
    const auto lane1=laneGeometry(d.network.links[1],lb[1].id,d.network.drivingSide);
    bool covered=false;
    for(const auto& chain:drawn)for(const auto& p:chain){const auto q=pointAlong(lane1,stationOfClosestPoint(lane1,p));if(std::hypot(p.x-q.x,p.y-q.y)<0.1)covered=true;}
    CHECK(covered);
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
    const auto drawn=routeLaneBand(d.network,route);
    requireCompiled(d.network,route,drawn);
    const auto lane1=laneGeometry(d.network.links[2],lb[1].id,d.network.drivingSide);
    bool covered=false; // the band covers lane 2 of B, up to where it must be left
    for(const auto& chain:drawn)for(const auto& p:chain){const auto q=pointAlong(lane1,stationOfClosestPoint(lane1,p));if(std::hypot(p.x-q.x,p.y-q.y)<0.1)covered=true;}
    CHECK(covered);
    CHECK(validateScenario(s).empty());
    for(auto& behaviour:s.behaviours){behaviour.discretionaryLaneChangeThreshold=0.5;behaviour.acceptedDecelerationTrailingVehicle=1;}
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
// The furthest station, along any lane of `link`, of a drawn point lying on that lane's line; -1 when none.
double stationOn(const Network& n,const std::string& link,const Point& p) {
    double best=-1;
    for(const auto& l:n.links)if(l.id==link)for(const auto& lane:l.lanes){
        const auto g=laneGeometry(l,lane.id,n.drivingSide);
        const double s=stationOfClosestPoint(g,p);const auto q=pointAlong(g,s);
        if(std::hypot(p.x-q.x,p.y-q.y)<0.1)best=std::max(best,s);
    }
    return best;
}
}
TEST(editor, the_band_on_a_loop_stops_at_the_exit_and_covers_every_object) {
    auto t=triangle();
    // Image 5: round the loop and off R at its exit -- nothing drawn on R past 60 m.
    const std::vector<std::string> five{t.s1,t.cIn,t.b,t.cLeft,t.dl,t.cTop,t.r,t.cE,t.e};
    CHECK(routeChainTo(t.d.network,{t.s1},t.e)==std::vector<std::string>(five.begin()+1,five.end()));
    const auto drawnFive=routeLaneBand(t.d.network,five);
    double past=0;
    for(const auto& chain:drawnFive)for(const auto& p:chain)past=std::max(past,stationOn(t.d.network,t.r,p));
    CHECK(past<60+3.5);
    // Image 6: round the loop and back onto B before where S1 came in -- the Connector from R to B is drawn.
    const std::vector<std::string> six{t.s1,t.cIn,t.b,t.cLeft,t.dl,t.cTop,t.r,t.cRight,t.b,t.cS2,t.s2};
    CHECK(routeChainTo(t.d.network,{t.s1,t.cIn,t.b,t.cLeft,t.dl,t.cTop,t.r},t.s2)==std::vector<std::string>({t.cRight,t.b,t.cS2,t.s2}));
    const auto family=routeLaneFamily(t.d.network,six);
    CHECK(std::any_of(family.begin(),family.end(),[](const auto& f){return !f.stub;}));
    const auto drawnSix=routeLaneBand(t.d.network,six);
    double onB=1e9; // the second pass on B starts at its 0 m
    for(const auto& chain:drawnSix)for(const auto& p:chain){const double s=stationOn(t.d.network,t.b,p);if(s>=0)onB=std::min(onB,s);}
    CHECK(onB<5);
    for(const auto* route:{&five,&six}){
        auto d=t.d;const auto id=putRoute(d,{"",*route});putInput(d,{"",id,"car",600,0,120,{}});
        auto s=buildScenario(d.network,*d.definition);
        const auto catalog=resolveCatalogs(AuthoringDefinition{},test::root()/"data");
        s.vehicleTypes=catalog.vehicleTypes;s.behaviours=catalog.behaviours;s.duration=400;
        for(const auto& issue:validateScenario(s))std::fprintf(stderr,"ISSUE %s %s\n",issue.code.c_str(),issue.path.c_str());
        CHECK(validateScenario(s).empty());
        const auto end=runSimulation(s,5);
        CHECK(end.completed>0);CHECK(end.vehicles.empty());
    }
}
