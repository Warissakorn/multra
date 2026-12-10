// D791: an authored conflict area must compile to a valid zone side, or be named as a draft
// problem; it must never turn into a core INVALID_RANGE that refuses every later edit.
#include "test.hpp"
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "../src/model/network/right_of_way.hpp"
#include "../src/core/validate.hpp"
#include <string>
using namespace multra;
namespace {
const PriorityDefaults kDefaults{3, 7};
std::string laneOf(const ProjectDocument& d,const std::string& link,std::size_t k) {
    for(const auto& l:d.network.links)if(l.id==link)return l.lanes.at(k).id;
    return {};
}
// Authors every automatic crossing and reports the compiled zones the core calls out of range.
std::vector<ValidationIssue> rangeIssues(ProjectDocument& d) {
    for(const auto& area:automaticConflicts(d.network))
        if(area.kind==ConflictKind::crossing)try{authorAutomaticConflict(d,area,kDefaults);}catch(const std::exception&){}
    std::vector<ValidationIssue> out;
    const auto scenario=buildScenario(d.network,*d.definition);
    for(const auto& issue:validateScenario(scenario))
        if(issue.code=="INVALID_RANGE" && issue.path.rfind("conflictZones",0)==0)out.push_back(issue);
    return out;
}
}
TEST(rightofway, a_mid_link_diverge_and_merge_author_valid_zones) {
    // The owner's junction (2026-12-10): Connectors leave and join a multi-lane Link part way along
    // and cross its other lanes, at several stations, lane counts and sides.
    int cases=0;
    for(const std::size_t lanes:{2u,3u})for(const double station:{30.0,50.0,50.5})for(const int side:{-1,1})
        for(std::size_t from=0;from<lanes;++from) {
            ProjectDocument d;d.definition=AuthoringDefinition{};
            const auto main=addLink(d,{{0,0},{60,20},{140,60}},lanes,3.5);
            const auto away=addLink(d,{{80,20.0+side*40.0},{90,20.0+side*120.0}},2,3.5);
            const auto into=addLink(d,{{40,10.0-side*60.0},{40,10.0-side*20.0}},1,3.5);
            if(from+1<lanes)addConnectorRange(d,{main,laneOf(d,main,from),station},{away,laneOf(d,away,0)},2,2);
            else addConnector(d,{main,laneOf(d,main,from),station},{away,laneOf(d,away,0)});
            addConnector(d,{into,laneOf(d,into,0)},{main,laneOf(d,main,lanes-1-from),station+20});
            const auto issues=rangeIssues(d);
            for(const auto& issue:issues)
                std::fprintf(stderr,"lanes %zu station %.1f side %d from %zu: %s %s\n",lanes,station,side,from,issue.code.c_str(),issue.path.c_str());
            CHECK(issues.empty());
            ++cases;
        }
    CHECK(cases==30);
}
TEST(rightofway, an_overlap_of_half_a_metre_or_less_is_not_offered) {
    // D791 (Vissim's 0.5 m rule): on the owner-like junction a Connector grazes the other lane over
    // about 0.24 m by 3 cm. The raw measurement still sees it; the automatic list does not offer it.
    ProjectDocument d;d.definition=AuthoringDefinition{};
    const auto main=addLink(d,{{0,0},{60,20},{140,60}},2,3.5);
    const auto away=addLink(d,{{80,-20},{90,-100}},2,3.5);
    const auto into=addLink(d,{{40,70},{40,30}},1,3.5);
    addConnector(d,{main,laneOf(d,main,1),30.0},{away,laneOf(d,away,0)});
    addConnector(d,{into,laneOf(d,into,0)},{main,laneOf(d,main,0),50.0});
    std::vector<ControlPathRef> refs;
    for(const auto& link:d.network.links)for(const auto& lane:link.lanes)refs.push_back({link.id,lane.id,"","",""});
    for(const auto& c:d.network.connectors)for(const auto& path:connectorPaths(d.network,c))refs.push_back({"","",c.id,path.from.laneId,path.to.laneId});
    bool sliver=false;
    for(std::size_t i=0;i<refs.size();++i)for(std::size_t j=i+1;j<refs.size();++j)
        for(const auto& o:crossingOverlaps(d.network,refs[i],refs[j]))
            if(o.status==SurfaceOverlap::Status::overlap && belowConflictMinimum(o.first.to-o.first.from,o.second.to-o.second.from))sliver=true;
    CHECK(sliver); // the forcing
    const auto automatic=automaticConflicts(d.network);
    CHECK(!automatic.empty());
    for(const auto& a:automatic)CHECK(!belowConflictMinimum(a.first.exitStation-a.first.entryStation,a.second.exitStation-a.second.entryStation));
}
