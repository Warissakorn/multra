// LANE_CHANGE_DISTANCE (D806): mandatory changes start 200 m before a stub's dead end, rows BA306-BA309;
// D807: a swap pair that meets at a dead end resolves, rows BA310-BA311.
#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/project/run.hpp"
#include "../src/core/validate.hpp"
#include "../src/core/simulation.hpp"
#include "../src/project/document.hpp"
#include <fstream>
#include <iostream>
#include <algorithm>
#include <map>
using namespace multra;
namespace {
constexpr double kDistance = 200; // Vissim's standard value (LANE_CHANGE_DISTANCE §2)
// A `lanes`-lane Link of `length` m. Exit from lane 0 only (the rest lead to another Link), or
// with `allOn` every lane carried on by one Connector.
struct Fixture { ProjectDocument d; std::vector<std::string> laneIds; std::string route; };
Fixture fixture(double length, int lanes, bool allOn) {
    Fixture f; auto& d=f.d; d.definition=AuthoringDefinition{};
    const auto a=addLink(d,{{0,0},{length,0}},lanes,3.5);
    const auto out=addLink(d,{{length+10,0},{length+200,0}},allOn?lanes:1,3.5);
    const auto other=addLink(d,{{length+10,30},{length+200,60}},std::max(1,lanes-1),3.5);
    for(const auto& l:d.network.links[0].lanes)f.laneIds.push_back(l.id);
    const auto& lo=d.network.links[1].lanes;const auto& lt=d.network.links[2].lanes;
    const auto exit=allOn?addConnectorRange(d,{a,f.laneIds[0]},{out,lo[0].id},lanes,lanes):addConnector(d,{a,f.laneIds[0]},{out,lo[0].id});
    if(!allOn)for(int k=1;k<lanes;++k)addConnector(d,{a,f.laneIds[k]},{other,lt[k-1].id});
    f.route=putRoute(d,{"",{a,exit,out}});
    putInput(d,{"",f.route,"car",1,0,1,{}});
    return f;
}
Scenario compiled(Fixture& f) {
    auto s=buildScenario(f.d.network,*f.d.definition);
    const auto catalog=resolveCatalogs(AuthoringDefinition{},test::root()/"data");
    s.vehicleTypes=catalog.vehicleTypes;s.behaviours=catalog.behaviours;
    return s;
}
std::map<std::string,double> deadEnds(const Scenario& s) {
    std::map<std::string,double> result;for(const auto& e:s.routeDeadEnds)result[e.routeId]=e.at;return result;
}
// The compiled route that starts on lane k of the first Link.
std::string routeOnLane(const Scenario& s,const Fixture& f,std::size_t k) {
    for(const auto& r:s.routes)if(!r.segmentIds.empty() && r.segmentIds.front().rfind(f.laneIds[k],0)==0)return r.id;
    return {};
}
}
TEST(lanechangedistance, ba306_a_car_that_must_leave_its_lane_keeps_it_until_200_m_before_its_dead_end) {
    auto f=fixture(1500,3,false);auto s=compiled(f);s.inputs.clear();s.duration=300;
    CHECK(validateScenario(s).empty());
    const auto ends=deadEnds(s);const auto r2=routeOnLane(s,f,2);
    CHECK(ends.contains(r2));
    auto state=createSimulation(s,1);state=placeVehicle(std::move(state),{r2,"car",10,13.9});
    const auto start=state.vehicles.front().routeIndex;
    std::optional<double> firstChange;
    while(state.time<s.duration && !state.vehicles.empty()) {
        const auto& v=state.vehicles.front();
        if(!firstChange && v.routeIndex!=start)firstChange=v.distance;
        state=stepSimulation(std::move(state));
    }
    CHECK(firstChange.has_value());
    CHECK(*firstChange>=ends.at(r2)-kDistance-1); // today: 11.4 m
    CHECK(state.vehicles.empty());CHECK(state.completed==1);
}
TEST(lanechangedistance, ba307_spans_from_a_stub_start_200_m_before_its_dead_end) {
    auto f=fixture(1500,3,false);const auto s=compiled(f);
    const auto ends=deadEnds(s);
    CHECK(ends.size()==2);
    std::map<std::string,int> spansOf;
    for(const auto& span:s.laneChanges) {
        if(!ends.contains(span.fromRouteId))continue;
        ++spansOf[span.fromRouteId];
        CHECK(span.fromStart>=ends.at(span.fromRouteId)-kDistance-1e-6);
        CHECK(span.fromEnd<=ends.at(span.fromRouteId)+1e-6);
        CHECK(span.toStart<=span.toEnd);
    }
    for(const auto& [id,at]:ends){CHECK(spansOf[id]>=1);CHECK(at>1300);}
    CHECK(validateScenario(s).empty());
}
TEST(lanechangedistance, ba308_discretionary_spans_are_not_cut) {
    auto f=fixture(1500,3,true);
    const auto s=compiled(f);
    CHECK(s.routeDeadEnds.empty());
    // Every lane reaches the exit: the spans between them run the whole Link from its start.
    bool fromStart=false;
    for(const auto& span:s.laneChanges)if(span.fromStart<1e-6)fromStart=true;
    CHECK(!s.laneChanges.empty());CHECK(fromStart);
}
TEST(lanechangedistance, ba309_a_stub_shorter_than_200_m_is_untouched) {
    auto f=fixture(150,2,false);const auto s=compiled(f);
    const auto ends=deadEnds(s);
    CHECK(ends.size()==1);
    bool fromStart=false;
    for(const auto& span:s.laneChanges)if(ends.contains(span.fromRouteId) && span.fromStart<1e-6)fromStart=true;
    CHECK(fromStart); // the span still opens at the Link's start
    CHECK(ends.begin()->second<kDistance);
}
namespace {
// D807: the longest time any vehicle stands (below 0.1 m/s) within 5 m of its route's dead end.
double longestDeadEndWait(const Scenario& s, SimState state) {
    std::map<std::string,double> ends;for(const auto& e:s.routeDeadEnds)ends[e.routeId]=e.at;
    std::map<std::uint64_t,double> since;double longest=0;
    while(state.time<s.duration) {
        state=stepSimulation(std::move(state));
        std::map<std::uint64_t,double> now;
        for(const auto& v:state.vehicles) {
            const auto end=ends.find(s.routes[v.routeIndex].id);
            if(end==ends.end() || v.speed>=0.1 || end->second-v.distance>5)continue;
            const auto was=since.find(v.id);
            now[v.id]=was==since.end()?state.time:was->second;
            longest=std::max(longest,state.time-now[v.id]);
        }
        since=std::move(now);
    }
    return longest;
}
}
// A swap pair on Link a (2 lanes, 300 m): x on lane 0 must reach lane 1 by a's end (route X leaves from lane
// 1); y on lane 1 goes on to Link b and must reach lane 0 before b's end (route Y leaves b from lane 0).
// x stands at its dead end; y stands beside it, its front 1.5 m behind x's.
TEST(lanechangedistance, ba310_a_swap_partner_beside_a_car_waiting_at_its_dead_end_drives_on) {
    ProjectDocument d;d.definition=AuthoringDefinition{};
    const auto a=addLink(d,{{0,0},{300,0}},2,3.5);
    const auto b=addLink(d,{{310,0},{410,0}},2,3.5);
    const auto out=addLink(d,{{420,0},{600,0}},1,3.5);
    const auto other=addLink(d,{{310,40},{500,80}},1,3.5);
    const auto la=d.network.links[0].lanes,lb=d.network.links[1].lanes;
    const auto ab=addConnectorRange(d,{a,la[0].id},{b,lb[0].id},2,2);
    const auto bo=addConnector(d,{b,lb[0].id},{out,d.network.links[2].lanes[0].id});
    const auto ao=addConnector(d,{a,la[1].id},{other,d.network.links[3].lanes[0].id});
    const auto y=putRoute(d,{"",{a,ab,b,bo,out}});const auto x=putRoute(d,{"",{a,ao,other}});
    putInput(d,{"",x,"car",1,0,1,{}});
    auto s=buildScenario(d.network,*d.definition);
    const auto catalog=resolveCatalogs(AuthoringDefinition{},test::root()/"data");
    s.vehicleTypes=catalog.vehicleTypes;s.behaviours=catalog.behaviours;s.inputs.clear();s.duration=120;
    CHECK(validateScenario(s).empty());
    auto onLane=[&](const std::string& route,std::size_t k){
        for(const auto& r:s.routes)if(r.id.rfind(route+"/",0)==0 && r.segmentIds.front().rfind(la[k].id,0)==0)return r.id;
        return std::string{};};
    const auto xs=onLane(x,0),ys=onLane(y,1);
    const auto ends=deadEnds(s);
    CHECK(ends.contains(xs));CHECK(ends.contains(ys));CHECK(ends.at(ys)>ends.at(xs)+50);
    auto state=createSimulation(s,1);
    state=placeVehicle(std::move(state),{xs,"car",ends.at(xs)-1,0});
    state=placeVehicle(std::move(state),{ys,"car",ends.at(xs)-2.5,0});
    CHECK(state.vehicles.size()==2);
    CHECK(longestDeadEndWait(s,state)<30); // today: x waits the whole 120 s
    while(state.time<s.duration && !state.vehicles.empty())state=stepSimulation(std::move(state));
    CHECK(state.vehicles.empty());CHECK(state.completed==2);
}
// D807: the line-stop lab locked in seeds 12, 31 and 51 of 1-60 once D806 moved mandatory changes to the
// last 200 m. No vehicle may wait at its dead end for longer than two signal cycles.
TEST(lanechangedistance, ba311_the_line_stop_lab_runs_without_a_dead_end_lock) {
    std::ifstream f(test::root()/"data/projects/line-stop-lab.traffic.json");Json j;f>>j;
    const auto s=compileDocument(parseDocument(j),test::root()/"data").scenario;
    for(const int seed:{12,31,51}) {
        const auto wait=longestDeadEndWait(s,createSimulation(s,seed));
        std::cout<<"  seed "<<seed<<": longest dead-end wait "<<wait<<" s\n";
        CHECK(wait<=120);
    }
}
