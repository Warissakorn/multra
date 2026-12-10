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
