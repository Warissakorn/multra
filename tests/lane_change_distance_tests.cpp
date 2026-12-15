// LANE_CHANGE_DISTANCE (D806): mandatory changes start 200 m before a stub's dead end, rows BA306-BA309.
#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/project/run.hpp"
#include "../src/core/validate.hpp"
#include "../src/core/simulation.hpp"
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
