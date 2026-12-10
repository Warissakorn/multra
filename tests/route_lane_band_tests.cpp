// D789: the route band is the lanes the compiled routes use, nothing more and nothing less.
#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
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
// Each drawn polyline is one compiled chain, in the family's order with full chains first.
void requireCompiled(const Network& n,const std::vector<std::string>& route,const std::vector<std::vector<Point>>& drawn) {
    auto family=routeLaneFamily(n,route);
    std::stable_partition(family.begin(),family.end(),[](const auto& c){return !c.stub;});
    CHECK(drawn.size()==family.size());
    for(std::size_t k=0;k<std::min(drawn.size(),family.size());++k)
        if(!family[k].stub)test::near(polylineLength(drawn[k]),chainLength(n,family[k].ids),1e-3);
        else CHECK(polylineLength(drawn[k])<=chainLength(n,family[k].ids)+1e-3);
}
}
TEST(editor, a_route_over_a_lane_drop_draws_only_the_lanes_its_vehicles_use) {
    // 2 lanes -> a 1-lane Connector -> 2 lanes. West's other lane is a stub whose vehicles change
    // lanes; East's other lane is entered by no compiled route, so it is not drawn (D789; D96 drew it).
    for(const std::optional<double> station:{std::optional<double>{},std::optional<double>{35.0}}) {
        ProjectDocument d;
        const auto west=addLink(d,{{-100,0},{-10,0}},2,3.5);
        const auto east=addLink(d,{{0,0},{90,0}},2,3.5);
        const auto westLanes=d.network.links[0].lanes;
        const auto eastLanes=d.network.links[1].lanes;
        const auto connector=addConnector(d,{west,westLanes[0].id},{east,eastLanes[0].id,station});
        const std::vector<std::string> route{west,connector,east};
        const auto family=routeLaneFamily(d.network,route);
        CHECK(family.size()==2);
        CHECK(std::count_if(family.begin(),family.end(),[](const auto& c){return c.stub;})==1);
        const auto drawn=routeLaneBand(d.network,route);
        requireCompiled(d.network,route,drawn);
        const auto westOther=laneGeometry(d.network.links[0],westLanes[1].id,d.network.drivingSide);
        test::near(polylineLength(drawn[1]),polylineLength(westOther),1e-6);
        const auto eastOther=laneGeometry(d.network.links[1],eastLanes[1].id,d.network.drivingSide);
        for(const auto& chain:drawn)for(const auto& p:chain)
            for(const auto& q:eastOther)CHECK(std::hypot(p.x-q.x,p.y-q.y)>1.0);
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
    for(std::size_t k=0;k<drawn.size();++k)CHECK(polylineLength(trimmed[k])<polylineLength(drawn[k]));
}
