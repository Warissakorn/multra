#include "demand_paths.hpp"
#include "demand_time_types.hpp"
#include "station_routing.hpp"
#include "../model/demand/signal_control.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <set>

namespace multra {
namespace {
bool hasLink(const Network& n, const std::string& id) {
    return std::any_of(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == id; });
}
const RoutingDecision* decisionById(const AuthoringDefinition& d, const std::string& id) {
    for (const auto& x : d.routingDecisions) if (x.id == id) return &x;
    return nullptr;
}
// The Link an authored input enters on when it has no route: its own, or its placed decision's.
std::string routelessLink(const AuthoringDefinition& d, const VehicleInput& input) {
    if (!input.linkId.empty()) return input.linkId;
    if (const auto* x = decisionById(d, input.routingDecisionId); x && !x->linkId.empty()) return x->linkId;
    return {};
}
}
InputLanePolicy inputLanePolicy(const Network& n,const AuthoringDefinition& d,const VehicleInput& input) {
    std::string link=input.linkId;
    if(const auto* decision=decisionById(d,input.routingDecisionId)) {
        if(!decision->linkId.empty())link=decision->linkId;
        else if(decision->routes.size()>1)return {0,false};
        else if(!decision->routes.empty()) {
            auto routed=input;routed.routingDecisionId.clear();routed.routeId=decision->routes.front().routeId;
            return inputLanePolicy(n,d,routed);
        }
    }
    if(!link.empty())for(const auto& l:n.links)if(l.id==link) {
        const bool decided=std::any_of(d.routingDecisions.begin(),d.routingDecisions.end(),[&](const auto& x){return x.linkId==link && !x.position;});
        return {l.lanes.size(),!decided};
    }
    for(const auto& route:d.routes)if(route.id==input.routeId)
        return {routeLaneShareCount(n,route.segmentIds),true};
    return {};
}
std::vector<ValidationIssue> demandAdvisories(const Network& n,const AuthoringDefinition& d) {
    std::vector<ValidationIssue> result;
    for(std::size_t k=0;k<d.inputs.size();++k) {
        const auto& input=d.inputs[k];if(input.laneShares.empty())continue;
        const auto policy=inputLanePolicy(n,d,input);
        const auto path="inputs["+std::to_string(k)+"].laneShares";
        if(!policy.acceptsShares)result.push_back({"DEMAND_LANE_SHARES_IGNORED",path});
        else if(policy.lanes && policy.lanes!=input.laneShares.size())result.push_back({"DEMAND_LANE_SHARES_STALE",path});
    }
    return result;
}
std::string routelessRouteId(const std::string& linkId, std::size_t k, std::size_t n) {
    return n == 1 ? "link:" + linkId : "link:" + linkId + "/path-" + std::to_string(k + 1);
}
std::string routelessEntryLink(const std::string& routeId) {
    if (routeId.rfind("link:", 0) != 0) return {};
    return routeId.substr(5, routeId.find('/', 5) == std::string::npos ? std::string::npos : routeId.find('/', 5) - 5);
}
namespace {
// D140: a destination's reachable chains, by (decision Link, destination), for one walk over one unchanged Network.
using ChainMemo = std::map<std::pair<std::string, std::string>, std::vector<std::vector<std::string>>>;
std::vector<PlacedDecision> placedDecisions(const Network& network, const ConnectorPathTable& table, const AuthoringDefinition& d,
                                            std::vector<ValidationIssue>* issues, std::optional<double> time,const std::string& type,
                                            ChainMemo* memo = nullptr) {
    const auto reachable = [&](std::vector<std::vector<std::string>> chains) {
        std::erase_if(chains, [&](const auto& c) { return routeLaneChains(network, table, c).empty(); });
        return chains;
    };
    std::vector<PlacedDecision> result;
    const auto report = [&](std::string code, std::string path) { if (issues) issues->push_back({std::move(code), std::move(path)}); };
    for (std::size_t k = 0; k < d.routingDecisions.size(); ++k) {
        const auto& decision = d.routingDecisions[k];
        if (decision.linkId.empty()) continue;
        const auto path = "routingDecisions[" + std::to_string(k) + "]";
        if (!hasLink(network, decision.linkId)) { report("UNKNOWN_LINK", path + ".linkId"); continue; }
        if(decision.position)for(const auto& link:network.links)if(link.id==decision.linkId)
            if(!std::isfinite(*decision.position) || *decision.position<0 || *decision.position>=polylineLength(link.geometry))
                report("INVALID_POSITION",path+".position");
        PlacedDecision placed{decision.id, decision.linkId, path, {},decision.position,decision.entryLanes=="serving"};
        for (std::size_t j = 0; j < decision.routes.size(); ++j) {
            const auto& entry = decision.routes[j];
            const auto at = path + ".routes[" + std::to_string(j) + "]";
            std::vector<std::vector<std::string>> chains;
            if (!entry.destinationLinkId.empty()) {
                if (!hasLink(network, entry.destinationLinkId)) { report("UNKNOWN_LINK", at); continue; }
                const std::pair key{decision.linkId, entry.destinationLinkId};
                if (const auto found = memo ? memo->find(key) : ChainMemo::iterator{}; memo && found != memo->end())
                    chains = found->second;
                else {
                    try { chains = reachable(routeShortestChains(network, table, decision.linkId, entry.destinationLinkId)); }
                    catch (const std::length_error&) {
                        if (!issues) throw;
                        report("ROUTE_SEARCH_LIMIT", at); continue;
                    }
                    if (memo) memo->emplace(key, chains);
                }
            } else {
                const auto route = std::find_if(d.routes.begin(), d.routes.end(), [&](const auto& r) { return r.id == entry.routeId; });
                if (route == d.routes.end()) continue; // routingDecisionIssues names it
                chains = reachable({route->segmentIds});
            }
            if (chains.empty()) { report("ROUTING_DECISION_UNREACHABLE", at); continue; }
            const double weight = decision.position?1.:typeDecisionFlowAt(decision,j,time.value_or(-1),type);
            if (weight > 0) placed.destinations.push_back({std::move(chains), weight});
        }
        result.push_back(std::move(placed));
    }
    return result;
}
}
std::vector<PlacedDecision> placedDecisions(const Network& network, const AuthoringDefinition& d,
                                            std::vector<ValidationIssue>* issues, std::optional<double> time,const std::string& type) {
    return placedDecisions(network, ConnectorPathTable(network), d, issues, time, type);
}
namespace {
// M2.1.2: the times at which the placed decisions' flows change, and one representative time per
// slice between them (its midpoint; the first and last slices are open-ended). No decision with
// intervals: one slice and no time, which is exactly the M2.1.1 walk.
struct Slices { std::vector<double> points; std::vector<std::optional<double>> times; };
Slices slices(const AuthoringDefinition& d) {
    std::vector<const RoutingDecision*> timed;
    for (const auto& x : d.routingDecisions) if (!x.linkId.empty() && !x.position && !x.intervals.empty()) timed.push_back(&x);
    Slices result{decisionBreakpoints(timed), {}};
    if (result.points.empty()) { result.times.push_back(std::nullopt); return result; }
    result.times.push_back(result.points.front() - 1);
    for (std::size_t k = 0; k + 1 < result.points.size(); ++k) result.times.push_back((result.points[k] + result.points[k + 1]) / 2);
    result.times.push_back(result.points.back() + 1);
    return result;
}
std::size_t sliceOf(const std::vector<double>& points, double t) {
    return static_cast<std::size_t>(std::upper_bound(points.begin(), points.end(), t) - points.begin());
}
}
std::vector<VolumeInterval> cutPeriods(const VehicleInput& input, const std::vector<double>& breakpoints) {
    std::vector<VolumeInterval> pieces;
    for (const auto& period : inputPeriods(input)) {
        double from = period.startTime;
        for (double b : breakpoints)
            if (b > from && b < period.endTime) { pieces.push_back({from, b, period.vehiclesPerHour}); from = b; }
        if (period.endTime > from) pieces.push_back({from, period.endTime, period.vehiclesPerHour});
    }
    return pieces;
}
RoutelessDemand::RoutelessDemand(const Network& n, const AuthoringDefinition& d) : network(n), definition(d), table(n) {
    auto cut = slices(d);
    points_ = std::move(cut.points);
    times_ = std::move(cut.times);
}
const std::vector<std::vector<PlacedDecision>>& RoutelessDemand::placed(const std::string& type) {
    auto [it, fresh] = placed_.try_emplace(type);
    if (fresh) for (const auto& t : times_) it->second.push_back(placedDecisions(network, table, definition, nullptr, t, type, &memo));
    return it->second;
}
const RoutelessResult& RoutelessDemand::walk(const std::string& linkId, const std::string& type, std::size_t slice) {
    auto [it, fresh] = walks_.try_emplace({linkId, type, slice});
    if (fresh) it->second = routelessChains(network, table, linkId, placed(type)[slice]);
    return it->second;
}
namespace {
bool loops(const RoutelessResult& walk) {
    return std::any_of(walk.issues.begin(), walk.issues.end(), [](const auto& i) { return i.code == "ROUTELESS_CYCLE"; });
}
double longestType(const std::vector<VehicleType>& types) {
    double reach = 0;
    for (const auto& type : types) if (std::isfinite(type.length)) reach = std::max(reach, type.length);
    return reach;
}
std::string typeSuffix(const std::string& type) { return type.empty() ? std::string{} : "/type-" + std::to_string(type.size()) + ":" + type; }
}
const RoutelessLaps* RoutelessDemand::laps(const std::string& linkId, const std::string& type, double reach, bool changes) {
    auto [it, fresh] = laps_.try_emplace({linkId, type, reach, changes});
    if (fresh) {
        bool looping = false;
        std::set<std::string> decisionLinks;
        for (std::size_t s = 0; s < placed(type).size(); ++s) {
            looping = looping || loops(walk(linkId, type, s));
            for (const auto& d : placed(type)[s]) decisionLinks.insert(d.linkId);
        }
        if (looping) {
            std::size_t lanes = 0;
            for (const auto& l : network.links) if (l.id == linkId) lanes = l.lanes.size();
            std::vector<std::string> ids;
            for (std::size_t k = 0; k < lanes; ++k) ids.push_back(routelessRouteId(linkId, k, lanes) + typeSuffix(type));
            it->second = routelessLaps(network, sections(), linkId, decisionLinks, reach, ids, "link:" + linkId + typeSuffix(type), changes);
        }
    }
    return it->second ? &*it->second : nullptr;
}
const RuntimeSections& RoutelessDemand::sections() {
    if (!sections_) sections_ = runtimeSections(network);
    return *sections_;
}
RoutelessIssues RoutelessDemand::issues() {
    auto& walks = *this;
    const auto& network = walks.network;
    const auto& d = walks.definition;
    RoutelessIssues result;
    // Reachability does not depend on the flows, so the static pass reports it once.
    const auto statics = placedDecisions(network, walks.table, d, &result.blocking, std::nullopt, {}, &walks.memo);
    if (std::any_of(result.blocking.begin(), result.blocking.end(),
                    [](const auto& issue) { return issue.code == "ROUTE_SEARCH_LIMIT"; })) return result;
    std::map<std::string, RoutelessResult> staticWalks;
    // The walks in the order they are reported: the static pass, then every slice untyped when
    // the flows change over time, then every slice per routed vehicle type.
    const bool timed = walks.times().front().has_value();
    std::vector<std::pair<std::string, std::size_t>> sliced;
    if (timed) for (std::size_t s = 0; s < walks.times().size(); ++s) sliced.push_back({{}, s});
    std::set<std::string> typeIds;
    for(const auto& x:d.routingDecisions)for(const auto& rule:x.typeRules)typeIds.insert(rule.vehicleTypeId);
    for(const auto& type:typeIds)for(std::size_t s=0;s<walks.times().size();++s)sliced.push_back({type,s});
    for (std::size_t i = 0; i < d.inputs.size(); ++i) {
        const auto link = routelessLink(d, d.inputs[i]);
        if (link.empty()) continue;
        const auto field = "inputs[" + std::to_string(i) + "]." + (d.inputs[i].linkId.empty() ? "routingDecisionId" : "linkId");
        const auto record = [&](const RoutelessResult& walk, const std::string& type) {
            // D829: a loop with no placed decision on its way runs as lap routes; their issues stand instead.
            const auto* laps = loops(walk) ? walks.laps(link, type, longestType(d.vehicleTypes)) : nullptr;
            for (const auto& issue : laps ? laps->issues : walk.issues)
                if (std::find(result.blocking.begin(), result.blocking.end(), ValidationIssue{issue.code, field}) == result.blocking.end())
                    result.blocking.push_back({issue.code, field});
            for (const auto& issue : walk.advisories)
                if (std::find(result.advisory.begin(), result.advisory.end(), issue) == result.advisory.end())
                    result.advisory.push_back(issue);
        };
        // Without timed flows the static placement is the one slice's, so its walk is shared too.
        if (!timed) record(walks.walk(link, {}, 0), {});
        else {
            auto [it, fresh] = staticWalks.try_emplace(link);
            if (fresh) it->second = routelessChains(network, walks.table, link, statics);
            record(it->second, {});
        }
        for (const auto& [type, s] : sliced) record(walks.walk(link, type, s), type);
    }
    return result;
}
ScenarioDefinition RoutelessDemand::expand(ScenarioDefinition resolved, RouteFamilies* familiesOut) {
    auto& shared = *this;
    const auto& network = shared.network;
    const auto& authored = shared.definition;
    // M2.7b: every signal group becomes an ordinary core program here, the one compile step
    // every Run, diagnostic and validation already goes through, so core never sees a fixed-time controller.
    // M4.1: an actuated controller becomes the engine's own.
    appendSignalControl(authored.signalControllers, resolved, authored.clockStart);
    if (std::none_of(resolved.inputs.begin(), resolved.inputs.end(), [](const auto& i) { return !i.linkId.empty(); }))
        return resolved; // nothing to do, and nothing to compute: every existing project
    const bool typed=hasTypeRouting(authored);
    const auto& table = shared.sections();
    // Per Link: the union of every slice's paths, in order of first appearance, so one runtime
    // route serves a path in every slice; and each slice's share of each path.
    // M3.2.8b: `stub` and `family` per path, so an entry decision's destination gets its lateral
    // spans; a stub is a path of its own family only, never merged with a full one.
    // D93: a path can belong to several families (an entry decision's, then a downstream one's).
    struct Walks { std::vector<std::vector<std::string>> paths; std::vector<std::size_t> lanes;
                   std::vector<std::vector<double>> share; std::vector<bool> stub; std::vector<std::vector<FamilyTag>> families;
                   std::vector<bool> joined; // D809
                   std::vector<std::vector<std::size_t>> steps; // D812: the entry family's route steps
                   bool byDestination{}; bool failed{};
                   const RoutelessLaps* laps{}; }; // D829: the input runs as lap routes, one per entry lane
    std::map<std::pair<std::string,std::string>, Walks> walks;
    std::vector<VehicleInput> inputs;
    for (const auto& input : resolved.inputs) {
        if (input.linkId.empty()) { inputs.push_back(input); continue; }
        const auto type=typed?input.vehicleTypeId:std::string{};
        const auto& placed=shared.placed(type);
        const auto routeId=[&](std::size_t k,std::size_t n){
            const auto base=routelessRouteId(input.linkId,k,n);
            return typed?base+"/type-"+std::to_string(type.size())+":"+type:base;
        };
        auto [it, fresh] = walks.try_emplace(std::pair{input.linkId,type});
        auto& w = it->second;
        // D823/D830: changes by choice are built only when a behaviour makes them.
        const bool changing = std::any_of(resolved.behaviours.begin(), resolved.behaviours.end(), [](const auto& b) {
            return b.discretionaryLaneChangeThreshold || b.speedGainEagerness; });
        if (fresh) w.laps = shared.laps(input.linkId, type, longestType(resolved.vehicleTypes), changing);
        if (fresh && w.laps) {
            if (!w.laps->issues.empty()) w.failed = true;
            else {
                for (const auto& r : w.laps->routes) resolved.routes.push_back(r);
                for (const auto& d : w.laps->decisions) resolved.routeDecisions.push_back(d);
                for (const auto& tie : w.laps->ties) resolved.routeTies.push_back(tie);
                for (const auto& span : w.laps->spans) resolved.laneChanges.push_back(span);
            }
        } else if (fresh) {
            for (std::size_t s = 0; s < placed.size(); ++s) {
                const auto& walk = shared.walk(input.linkId, type, s);
                if (!walk.issues.empty()) { w.failed = true; break; }
                w.byDestination = w.byDestination || walk.byDestination;
                for (const auto& c : walk.chains) {
                    std::size_t at = 0;
                    while (at < w.paths.size() && !(w.paths[at] == c.laneChain && w.stub[at] == c.stub && w.joined[at] == c.joined &&
                                                     (!c.stub || w.families[at] == c.families))) ++at;
                    if (at == w.paths.size()) {
                        w.paths.push_back(c.laneChain); w.lanes.push_back(c.lane);
                        w.share.emplace_back(placed.size(), 0.0);
                        w.stub.push_back(c.stub); w.families.push_back(c.families); w.joined.push_back(c.joined); w.steps.push_back(c.steps);
                    } else { // a merged full path is a full member of every family either belongs to
                        if (w.steps[at] != c.steps) w.steps[at].clear(); // D814: another route's steps: unknown
                        for (const auto& tag : c.families)
                            if (std::find(w.families[at].begin(), w.families[at].end(), tag) == w.families[at].end())
                                w.families[at].push_back(tag);
                    }
                    w.share[at][s] += c.share;
                }
            }
            if (!w.failed) {
                std::vector<StationRoute> stationRoutes;
                std::map<std::string, std::vector<FamilyRoute>> families;
                std::vector<DiscretionaryRoute> full; // D95: every full path, with all its families
                std::vector<Route> walking; // D823: the free walk's paths (no family, no stub, not joined)
                for (std::size_t k = 0; k < w.paths.size(); ++k) {
                    Route route{routeId(k,w.paths.size()), expandRouteSegments(table, w.paths[k])};
                    if (!w.stub[k]) full.push_back({route.id, route.segmentIds, {}, {}});
                    if (!w.stub[k] && !w.joined[k] && w.families[k].empty()) walking.push_back(route);
                    for (std::size_t f = 0; f < w.families[k].size(); ++f) {
                        const auto& tag = w.families[k][f];
                        const bool stub = w.stub[k] && f + 1 == w.families[k].size();
                        const auto after = tag.linkId == input.linkId ? std::string{} : tag.linkId;
                        families[tag.name].push_back({route.id, route.segmentIds, stub, after, w.joined[k],
                                                      after.empty() ? w.steps[k] : std::vector<std::size_t>{}});
                        if (!w.stub[k]) {
                            full.back().names.push_back(tag.name);
                            if (!after.empty()) full.back().after.push_back(after);
                        }
                    }
                    if (familiesOut) for (const auto& tag : w.families[k]) (*familiesOut)[route.id].push_back(tag.name);
                    if (!w.joined[k]) stationRoutes.push_back({route,w.families[k]}); // D809: a joined chain never passes the decision
                    resolved.routes.push_back(std::move(route));
                }
                for (const auto& [name, members] : families) {
                    appendLaneChanges(network, table, members, resolved.laneChanges, resolved.routeDeadEnds);
                    // D809: a joined chain's lead-in and the changes by choice onto joined stubs (D797),
                    // as for a route on an input (compile.cpp).
                    if (std::none_of(members.begin(), members.end(), [](const auto& m) { return m.joined; })) continue;
                    for (std::size_t m = 0; m < members.size(); ++m)
                        if (members[m].joined)
                            for (auto& r : resolved.routes) if (r.id == members[m].id) r.leadIn = joinedLeadIn(network, table, members, m);
                    appendChoicesOntoStubs(network, table, members, resolved.routeDeadEnds, resolved.laneChanges);
                }
                appendDiscretionaryLaneChanges(network, table, full, resolved.laneChanges);
                // D823: changes by choice between routeless paths, built only when a behaviour makes such changes.
                if (!walking.empty() && changing) {
                    auto changes = routelessChanges(network, shared.table, table, walking,
                        "link:" + input.linkId + (typed ? "/type-" + std::to_string(type.size()) + ":" + type : std::string{}));
                    for (auto& r : changes.routes) resolved.routes.push_back(std::move(r));
                    for (auto& t : changes.ties) resolved.routeTies.push_back(std::move(t));
                    for (auto& s : changes.spans) resolved.laneChanges.push_back(std::move(s));
                }
                appendStationRouting(network,table,authored,type,stationRoutes,resolved);
            }
        }
        if (w.failed) continue; // issues() names it
        // The Link total divided across its lanes, as for a route (M1.26, M1.26.1).
        std::size_t lanes = 0;
        for (const auto& l : network.links) if (l.id == input.linkId) lanes = l.lanes.size();
        if (w.laps) { // D829: each lane's share on its lap route; the draws are the decisions'
            std::vector<std::size_t> every(lanes);
            for (std::size_t k = 0; k < lanes; ++k) every[k] = k;
            const auto split = laneSplit(every, lanes, input.laneShares, entryKerbLanes(network, resolved, input));
            for (std::size_t k = 0; k < lanes; ++k) {
                const double fraction = k < split.fraction.size() ? split.fraction[k] : 1.0 / static_cast<double>(lanes);
                if (!(fraction > 0)) continue;
                auto part = input;
                part.linkId.clear(); part.laneShares.clear();
                part.routeId = routeId(k, lanes);
                if (lanes > 1) part.id = input.id + "/path-" + std::to_string(k + 1);
                part.vehiclesPerHour *= fraction;
                for (auto& period : part.intervals) period.vehiclesPerHour *= fraction;
                inputs.push_back(std::move(part));
            }
            continue;
        }
        // Weights are per Link lane here, so every lane is a "chain" (laneSplit): a path takes
        // the fraction of the lane it starts on.
        std::vector<std::size_t> everyLane(lanes);
        for (std::size_t k = 0; k < lanes; ++k) everyLane[k] = k;
        const auto split = laneSplit(everyLane, lanes, input.laneShares, entryKerbLanes(network, resolved, input)); // B-7 (D234)
        const auto pieces = placed.size() > 1 ? cutPeriods(input, shared.points()) : std::vector<VolumeInterval>{};
        for (std::size_t k = 0; k < w.paths.size(); ++k) {
            const bool positionedEntry=std::any_of(authored.routingDecisions.begin(),authored.routingDecisions.end(),[&](const auto& x){return x.linkId==input.linkId && x.position;});
            const double lane = w.byDestination && !positionedEntry ? 1.0
                : w.lanes[k] < split.fraction.size() ? split.fraction[w.lanes[k]] : 1.0 / static_cast<double>(lanes);
            auto part = input;
            part.linkId.clear(); part.laneShares.clear();
            part.routeId = routeId(k,w.paths.size());
            if (w.paths.size() > 1) part.id = input.id + "/path-" + std::to_string(k + 1);
            if (placed.size() == 1) {
                const double fraction = lane * w.share[k][0]*(positionedEntry?static_cast<double>(lanes):1.);
                if (!(fraction > 0)) continue;
                part.vehiclesPerHour *= fraction;
                for (auto& period : part.intervals) period.vehiclesPerHour *= fraction;
            } else { // M2.1.2: each piece of the input at its slice's share of this path
                part.intervals.clear();
                for (const auto& piece : pieces) {
                    const double fraction = lane * w.share[k][sliceOf(shared.points(), (piece.startTime + piece.endTime) / 2)]*(positionedEntry?static_cast<double>(lanes):1.);
                    if (fraction > 0) part.intervals.push_back({piece.startTime, piece.endTime, piece.vehiclesPerHour * fraction});
                }
                if (part.intervals.empty()) continue;
                deriveInputTotals(part);
            }
            inputs.push_back(std::move(part));
        }
    }
    resolved.inputs = std::move(inputs);
    return resolved;
}
}
