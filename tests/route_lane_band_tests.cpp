// D789: the route band is the lanes the compiled routes use, nothing more and nothing less.
#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/project/run.hpp"
#include <algorithm>
#include <cmath>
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
