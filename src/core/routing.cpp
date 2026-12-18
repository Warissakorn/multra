#include "routing.hpp"
#include "detail.hpp"
#include "conflicts.hpp"
#include <algorithm>
#include <cmath>
#include <optional>
#include <set>

namespace multra {
namespace {
double lengthOf(const Scenario& s,const std::string& id) {
    const auto segment=std::find_if(s.segments.begin(),s.segments.end(),[&](const auto& x){return x.id==id;});
    return segment==s.segments.end()?-1:segment->length;
}
// The segment holding a station (the one that starts there) and the offset into it; absent at or past the end.
std::optional<std::pair<std::size_t,double>> placeAt(const Scenario& s,const Route& r,double at) {
    double start=0;
    for(std::size_t i=0;i<r.segmentIds.size();++i) {
        const double length=lengthOf(s,r.segmentIds[i]);
        if(length<0)return std::nullopt;
        if(start+length>at+1e-9)return std::pair{i,at-start};
        start+=length;
    }
    return std::nullopt; // a decision at the route's end cannot select a continuation
}
// The full physical prefix must agree, including segment lengths, through the station.
std::vector<std::string> prefixAt(const Scenario& s,const Route& r,double at) {
    const auto place=placeAt(s,r,at);
    if(!place)return {};
    return {r.segmentIds.begin(),r.segmentIds.begin()+static_cast<std::ptrdiff_t>(place->first+1)};
}
// D824: a choice landing at `toAt` keeps the body where it is. Back from both stations over `reach` (the
// longest vehicle), the two routes hold the same segments at the same offset.
bool sameBody(const Scenario& s,const Route& a,double at,const Route& b,double toAt,double reach) {
    const auto x=placeAt(s,a,at),y=placeAt(s,b,toAt);
    if(!x||!y||a.segmentIds[x->first]!=b.segmentIds[y->first]||std::abs(x->second-y->second)>1e-9)return false;
    double covered=x->second;
    for(auto i=x->first,j=y->first;covered<reach && i>0;) {
        if(j==0)return false;
        --i;--j;
        if(a.segmentIds[i]!=b.segmentIds[j])return false;
        covered+=lengthOf(s,a.segmentIds[i]);
    }
    return true;
}
bool inConflict(const Scenario& s,const Route& route,double at) {
    const bool known=std::all_of(route.segmentIds.begin(),route.segmentIds.end(),[&](const auto& id){return lengthOf(s,id)>=0;});
    if(!known || s.conflictZones.empty())return false;
    for(const auto& zone:zoneIncidence(s,routeParts(s,route))) {
        const double entry=zone.role==ZoneRole::minor?zone.waitAt:zone.entryAt;
        if(at>=entry-1e-9 && at<=zone.exitAt+1e-9)return true;
    }
    return false;
}
}
std::vector<ValidationIssue> routingIssues(const Scenario& s) {
    std::vector<ValidationIssue> issues;std::set<std::pair<std::string,std::string>> seen;
    double reach=0;
    for(const auto& type:s.vehicleTypes)if(std::isfinite(type.length))reach=std::max(reach,type.length);
    for(std::size_t k=0;k<s.routeDecisions.size();++k) {
        const auto& d=s.routeDecisions[k];const auto path="routeDecisions["+std::to_string(k)+"]";
        const auto add=[&](const char* code){issues.push_back({code,path});};
        const auto route=std::find_if(s.routes.begin(),s.routes.end(),[&](const auto& x){return x.id==d.fromRouteId;});
        if(d.id.empty() || !seen.insert({d.id,d.fromRouteId}).second)add("DUPLICATE_ID");
        if(route==s.routes.end()){add("UNKNOWN_ROUTE");continue;}
        if(!std::isfinite(d.at) || d.at<0){add("INVALID_POSITION");continue;}
        const auto prefix=prefixAt(s,*route,d.at);
        if(prefix.empty())add("INVALID_POSITION");
        if(inConflict(s,*route,d.at))add("ROUTING_POSITION_IN_CONFLICT");
        double total=0;std::set<std::string> targets;
        for(const auto& c:d.choices) {
            const auto target=std::find_if(s.routes.begin(),s.routes.end(),[&](const auto& x){return x.id==c.routeId;});
            if(target==s.routes.end())add("UNKNOWN_ROUTE");
            else if(c.toAt) {
                if(!std::isfinite(*c.toAt) || *c.toAt<0)add("INVALID_POSITION");
                else if(c.routeId==d.fromRouteId && *c.toAt>=d.at-1e-9)add("INVALID_POSITION"); // a lap goes back
                else if(!sameBody(s,*route,d.at,*target,*c.toAt,reach))add("ROUTING_PREFIX_MISMATCH");
                else if(inConflict(s,*target,*c.toAt))add("ROUTING_POSITION_IN_CONFLICT");
            }
            else if(prefixAt(s,*target,d.at)!=prefix)add("ROUTING_PREFIX_MISMATCH");
            if(!targets.insert(c.routeId).second)add("DUPLICATE_ID");
            if(!std::isfinite(c.weight) || c.weight<0)add("INVALID_SHARE");
            total+=c.weight;
            if(c.intervalWeights.size()!=d.intervals.size())add("ROUTING_DECISION_INTERVALS");
            for(double w:c.intervalWeights)if(!std::isfinite(w)||w<0)add("INVALID_SHARE");
        }
        if(!std::isfinite(total)||!(total>0))add("INVALID_SHARE");
        for(std::size_t i=0;i<d.intervals.size();++i) {
            const auto& p=d.intervals[i];
            if(!std::isfinite(p.startTime)||!std::isfinite(p.endTime)||p.startTime<0||p.endTime<=p.startTime ||
               (i && p.startTime<d.intervals[i-1].endTime))add("INVALID_INTERVAL");
        }
    }
    return issues;
}
void indexRouteDecisions(const Scenario& s,ScenarioIndex& index) {
    index.decisionsOfRoute.assign(s.routes.size(),{});
    for(std::size_t k=0;k<s.routeDecisions.size();++k)
        for(std::size_t r=0;r<s.routes.size();++r)
            if(s.routes[r].id==s.routeDecisions[k].fromRouteId)index.decisionsOfRoute[r].push_back(k);
    for(auto& list:index.decisionsOfRoute)std::sort(list.begin(),list.end(),[&](std::size_t a,std::size_t b){
        const auto& x=s.routeDecisions[a];const auto& y=s.routeDecisions[b];return x.at!=y.at?x.at<y.at:x.id<y.id;});
}
const RouteDecision* nextRouteDecision(const Scenario& s,const ScenarioIndex& index,const Vehicle& v) {
    if(v.routeIndex>=index.decisionsOfRoute.size())return nullptr;
    for(const auto k:index.decisionsOfRoute[v.routeIndex]) {
        const auto& d=s.routeDecisions[k];
        if(d.at<v.distance-1e-9)continue; // an arrival downstream never crosses an upstream line
        if(std::find(v.passedDecisions.begin(),v.passedDecisions.end(),d.id)!=v.passedDecisions.end())continue;
        return &d;
    }
    return nullptr;
}
void applyRouteDecision(const Scenario& s,Vehicle& v,const RouteDecision& d,double time,
                        std::uint32_t seed,std::uint32_t& randomState,std::vector<SimEvent>& events) {
    std::size_t interval=d.intervals.size();
    for(std::size_t i=0;i<d.intervals.size();++i)
        if(time>=d.intervals[i].startTime && time<d.intervals[i].endTime){interval=i;break;}
    double sum=0;
    if(interval<d.intervals.size())for(const auto& c:d.choices)sum+=c.intervalWeights[interval];
    const bool counted=sum>0 && interval<d.intervals.size();
    if(!counted){sum=0;for(const auto& c:d.choices)sum+=c.weight;}
    // INPUT_STREAMS §4: under perInput the draw is hashed from who the vehicle is, not when it gets here.
    // D824: a decision met on every lap draws afresh at each passage, keyed by the tick it is met.
    const auto key=detail::streamKey(detail::kDecisionStream,d.id);
    const double u=s.randomStreams!=RandomStreams::perInput ? detail::random(randomState)
        : d.repeats ? detail::hashedUniform(seed,detail::traitIdentity(v.id,v.streamKey,v.ordinal),
                                            static_cast<std::uint32_t>(std::llround(time/s.timeStep)),key)
        : detail::hashedUniform(seed,v.streamKey,v.ordinal,key);
    const double draw=u*sum;
    double cumulative=0;const RoutingChoice* selected=nullptr;
    for(const auto& c:d.choices) {
        const double weight=counted?c.intervalWeights[interval]:c.weight;
        if(weight<=0)continue;
        selected=&c;cumulative+=weight;if(draw<cumulative)break;
    }
    if(!selected)throw std::logic_error("Routing decision has no positive choice");
    const auto from=s.routes[v.routeIndex].id;
    const auto& route=detail::byId(s.routes,selected->routeId);
    const auto target=static_cast<std::uint32_t>(&route-s.routes.data());
    if(selected->toAt) { // D824: the same place on the target, a lap back or onto a way out
        const double shift=*selected->toAt-d.at;
        v.distance+=shift;v.freeFlowFrom+=shift; // the free-flow time counts the lap driven again
        v.passedDecisions.clear();v.laneChangeTrace.clear();v.routeRemapTrace.clear();
        v.routeIndex=target;
        events.emplace_back(RoutingEvent{time,v.id,d.id,from,route.id});
        return;
    }
    if (target != v.routeIndex && !v.laneChangeTrace.empty())
        v.routeRemapTrace.push_back({v.routeIndex,target,v.distance,v.laneChangeTrace.size()});
    v.routeIndex=target;
    v.passedDecisions.push_back(d.id);
    events.emplace_back(RoutingEvent{time,v.id,d.id,from,route.id});
}
}
