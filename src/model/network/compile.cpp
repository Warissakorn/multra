#include "network.hpp"
#include "network_internal.hpp"
#include "connector_surface.hpp"
#include "detectors.hpp"
#include "right_of_way.hpp"
#include "priority_markers.hpp"
#include "turn_on_red.hpp"
#include "../../core/validate.hpp"
#include "../../core/lateral.hpp"
#include "../../core/speed_control.hpp"
#include <cmath>
#include <map>
#include <algorithm>
#include <limits>
#include <optional>
#include <vector>

namespace multra {
namespace {
// The smallest circumradius over consecutive vertex triples (infinite when every triple is
// collinear or there are fewer than three): TIGHT_CONNECTOR_RADIUS's measure and M3.6's (D212).
double minimumCircumradius(const std::vector<Point>& line) {
    double radius=std::numeric_limits<double>::infinity();
    for(std::size_t j=1;j+1<line.size();++j) {
        const auto a=line[j-1],b=line[j],d=line[j+1];
        const double ab=std::hypot(b.x-a.x,b.y-a.y),bd=std::hypot(d.x-b.x,d.y-b.y),ad=std::hypot(d.x-a.x,d.y-a.y);
        const double area=std::abs((b.x-a.x)*(d.y-a.y)-(b.y-a.y)*(d.x-a.x))/2;
        if(area>1e-12)radius=std::min(radius,ab*bd*ad/(4*area));
    }
    return radius;
}
}
LaneSplit laneSplit(const std::vector<std::size_t>& chainLanes, std::size_t shareCount,
                    const std::vector<double>& laneShares, std::optional<int> kerbLanes) {
    LaneSplit split;
    double authoredSum=0;
    for(double weight:laneShares) {
        if(!std::isfinite(weight) || weight<0)throw ValidationError({{"INVALID_SHARE","laneShares"}});
        authoredSum+=weight;
    }
    if(!laneShares.empty() && (!(authoredSum>0) || !std::isfinite(authoredSum)))
        throw ValidationError({{"INVALID_SHARE","laneShares"}});
    split.weighted = !chainLanes.empty() && laneShares.size() == shareCount;
    double sum = 0; // in chain order, as the compiler always summed
    if (split.weighted)
        for (const auto k : chainLanes) {
            if (k >= laneShares.size()) { split.weighted = false; break; }
            sum += laneShares[k];
        }
    if(split.weighted && (!(sum>0) || !std::isfinite(sum)))
        throw ValidationError({{"INVALID_SHARE","laneShares"}});
    for (const auto k : chainLanes)
        split.fraction.push_back(split.weighted ? laneShares[k] / sum : 1.0 / static_cast<double>(chainLanes.size()));
    if (!kerbLanes) return split;
    const auto allowed = [&](std::size_t k) { return k < static_cast<std::size_t>(*kerbLanes); };
    const auto kept = std::count_if(chainLanes.begin(), chainLanes.end(), allowed);
    if (kept == 0 || kept == static_cast<std::ptrdiff_t>(chainLanes.size())) return split;
    double keptSum = 0;
    for (std::size_t c = 0; c < chainLanes.size(); ++c) if (allowed(chainLanes[c])) keptSum += split.fraction[c];
    for (std::size_t c = 0; c < chainLanes.size(); ++c)
        split.fraction[c] = !allowed(chainLanes[c]) ? 0 : keptSum > 0 ? split.fraction[c] / keptSum : 1.0 / static_cast<double>(kept);
    split.weighted = true;
    return split;
}
// B-7 (D234): the input's type limit, when its route starts on a Link (lane 0 is the kerb lane).
std::optional<int> entryKerbLanes(const Network& network, const ScenarioDefinition& definition, const VehicleInput& input) {
    const auto type = std::find_if(definition.vehicleTypes.begin(), definition.vehicleTypes.end(),
                                   [&](const auto& t) { return t.id == input.vehicleTypeId; });
    if (type == definition.vehicleTypes.end() || !type->kerbLanes) return std::nullopt;
    const auto route = std::find_if(definition.routes.begin(), definition.routes.end(), [&](const auto& r) { return r.id == input.routeId; });
    if (route != definition.routes.end() && !route->segmentIds.empty() && std::none_of(network.links.begin(), network.links.end(), [&](const auto& l) { return l.id == route->segmentIds.front(); }))
        return std::nullopt;
    return type->kerbLanes;
}
namespace {
// A route already given in lane or section ids, rather than the Links and Connectors an author
// names. Compiling an already-compiled Scenario has to be a no-op -- callers do it -- so such a
// route passes through untouched instead of being reported as one no lane can travel.
// M3.7 (LATERAL §3, D187): one cross-section per segment, in the order buildScenario emits them.
// Only called with the lateral switch on, so a lane-based run never pays for it.
void appendCrossSections(const Network& network, const RuntimeSections& table, Scenario& scenario) {
    std::map<std::string, std::size_t> linkIndex, laneOfPath;
    for (std::size_t i = 0; i < network.links.size(); ++i) linkIndex[network.links[i].id] = i;
    for (const auto& section : table.sections) {
        const auto& link = network.links[linkIndex.at(section.linkId)];
        const auto lane = std::find_if(link.lanes.begin(), link.lanes.end(), [&](const auto& l) { return l.id == section.laneId; });
        // D188: the section's ends on the reference line, as lane changes map them (lane_family.cpp).
        const auto geometry = laneGeometry(link, section.laneId, network.drivingSide);
        scenario.segmentCrossSections.push_back({linkIndex.at(section.linkId), section.start,
            laneCentreOffset(link, section.laneId, network.drivingSide), lane->width, lane->width,
            matchedStation(geometry, link.geometry, section.start), matchedStation(geometry, link.geometry, section.end)});
    }
    std::map<std::string, ConnectorLaneWidths> widths;
    for (std::size_t p = 0; p < table.paths.size(); ++p) {
        const auto& id = table.pathConnector[p];
        if (!widths.contains(id))
            for (const auto& c : network.connectors) if (c.id == id) widths.emplace(id, connectorLaneWidths(network, c));
        const auto i = laneOfPath[id]++; // paths of one connector are consecutive, in lane order
        scenario.segmentCrossSections.push_back({network.links.size() + p, 0, 0,
            widths.at(id).source.at(i), widths.at(id).target.at(i), 0, connectorPathLength(table.paths[p])});
    }
    scenario.drivingSide = network.drivingSide;
}
bool routeAlreadyExpanded(const RuntimeSections& table, const std::vector<std::string>& ids) {
    if (ids.empty()) return false;
    for (const auto& id : ids) {
        if (!table.sectionById(id) && !table.pathById(id)) return false;
    }
    return true;
}
}
Scenario buildScenario(const Network& network, const ScenarioDefinition& definition, CompiledRouteOrigins* origins) {
    return buildScenario(network, runtimeSections(network), definition, origins);
}
Scenario buildScenario(const Network& network, const RuntimeSections& table, const ScenarioDefinition& definition,
                       CompiledRouteOrigins* origins) {
    Scenario scenario;
    static_cast<ScenarioDefinition&>(scenario) = definition;
    // One pass over the drawing produces the lane sections, the connector paths and where each
    // path arrives. Deriving any of it a second time here is what made an earlier version cubic,
    // and buildScenario runs on every model change.
    for (const auto& section : table.sections)
        scenario.segments.push_back({section.id, section.end - section.start, section.next});
    // M3.6 (SPEED_CONTROL §3, D212): a path's curvature only while some behaviour reads it.
    const bool curves = curveSwitch(scenario.behaviours);
    for (std::size_t p = 0; p < table.paths.size(); ++p)
        scenario.segments.push_back({table.paths[p].id, connectorPathLength(table.paths[p]),
                                     {table.pathNext[p]}, curves ? 1 / minimumCircumradius(table.paths[p].geometry) : 0});
    if (lateralSwitch(scenario.behaviours)) appendCrossSections(network, table, scenario);
    // A route is authored on LINKS AND CONNECTORS, because that is the object an author places
    // and keeps editing. The runtime travels one lane, so each authored route expands here into
    // one core route per lane the drawing actually carries -- inside buildScenario, which is the
    // one place every caller goes through, including the save-time demand validation.
    //
    // An expansion of exactly one lane keeps the authored id. That is load-bearing: every
    // reference network is single-lane, so the four frozen baselines still name the same routes
    // and replay the same trajectories. Only a genuinely multi-lane route gains "/lane-k".
    //
    // M3.2.8b: one core route per lane of the route's first Link -- a lane that cannot reach the
    // end is a stub whose vehicles change lanes (docs/reference/M3_8_CONTRACT.md §2) -- with the lateral
    // spans and dead ends between them. A route whose every lane reaches expands exactly as before.
    std::vector<Route> routes;
    std::vector<VehicleInput> inputs;
    std::map<std::string, std::vector<std::string>> expanded; // authored route id -> core ids
    std::map<std::string, std::vector<std::size_t>> laneOf;   // parallel: the lane each starts on
    std::map<std::string, std::size_t> laneCount;             // what laneShares is indexed by
    const ConnectorPathTable drawn(network); // one drawing for every route: rebuilt a route, it was most of an edit (D881)
    for (const auto& route : scenario.routes) {
        if (routeAlreadyExpanded(table, route.segmentIds)) {
            routes.push_back(route); expanded[route.id].push_back(route.id); laneOf[route.id].push_back(0);
            laneCount[route.id] = 1;
            continue;
        }
        const auto family = routeLaneFamily(network, drawn, route.segmentIds);
        std::vector<FamilyRoute> members;
        for (std::size_t k = 0; k < family.size(); ++k) {
            const auto id = family.size() == 1 ? route.id : route.id + "/lane-" + std::to_string(k + 1);
            members.push_back({id, expandRouteSegments(table, family[k].ids), family[k].stub, {}, family[k].joined, family[k].steps});
            routes.push_back({id, members.back().segments});
            expanded[route.id].push_back(id);
            laneOf[route.id].push_back(family[k].joined ? std::size_t(-1) : family[k].lane);
        }
        for (std::size_t k = 0; k < members.size(); ++k) // D459: a joined chain's free-flow lead-in
            if (members[k].joined) routes[routes.size() - members.size() + k].leadIn = joinedLeadIn(network, table, members, k);
        appendLaneChanges(network, table, members, scenario.laneChanges, scenario.routeDeadEnds);
        // D95: one authored route is one family, so its full chains may change between each other.
        std::vector<DiscretionaryRoute> full;
        for (const auto& member : members)
            if (!member.stub) full.push_back({member.id, member.segments, {route.id}, {}});
        appendDiscretionaryLaneChanges(network, table, full, scenario.laneChanges);
        appendChoicesOntoStubs(network, table, members, scenario.routeDeadEnds, scenario.laneChanges); // D797
        laneCount[route.id] = routeLaneShareCount(network, drawn, route.segmentIds);
    }
    for (const auto& input : scenario.inputs) {
        const auto found = expanded.find(input.routeId);
        // A route no lane can travel emits no core route, and its inputs go with it rather than
        // dangling as UNKNOWN_ROUTE. That is not silence: routeRuntimeIssues names the route,
        // the Problems panel shows it and Run refuses, while the EDIT still goes through -- an
        // author must be able to move a Connector without the document rejecting the change.
        const bool authored = std::any_of(definition.routes.begin(), definition.routes.end(),
                                          [&](const auto& r) { return r.id == input.routeId; });
        if (found == expanded.end() || found->second.empty()) {
            if (!authored) inputs.push_back(input);
            continue;
        }
        // D459: a joined chain (lane npos) has no first-Link lane, so no input enters it.
        std::vector<std::string> lanes;
        std::vector<std::size_t> lane;
        for (std::size_t k = 0; k < found->second.size(); ++k)
            if (laneOf[input.routeId][k] != std::size_t(-1)) { lanes.push_back(found->second[k]); lane.push_back(laneOf[input.routeId][k]); }
        // laneShares are weights, one per lane of the route's first Link (M3.2.8b), and `lane`
        // says which each chain starts on (laneSplit has the stale-size fallback).
        const auto split = laneSplit(lane, laneCount[input.routeId], input.laneShares, entryKerbLanes(network, scenario, input));
        // One core input per period (M2.2), then per lane. A Poisson stream restarted at each
        // period boundary is still Poisson, so splitting by period changes no statistics -- and
        // one period keeps the plain id, which is what keeps every existing run byte-identical.
        const auto periods = inputPeriods(input);
        for (std::size_t p = 0; p < periods.size(); ++p) {
            const auto periodId = periods.size() == 1 ? input.id : input.id + "/int-" + std::to_string(p + 1);
            for (std::size_t k = 0; k < lanes.size(); ++k) {
                auto share = input;
                share.id = lanes.size() == 1 ? periodId : periodId + "/lane-" + std::to_string(k + 1);
                share.routeId = lanes[k];
                share.laneShares.clear();
                share.intervals.clear();
                share.startTime = periods[p].startTime;
                share.endTime = periods[p].endTime;
                // The authored volume is the LINK total, divided across its lanes -- equally by
                // default, or by the authored weights. It is an authoring convenience, not a
                // lane-choice model: a vehicle entering on a stub changes lanes (M3.2.8b), but
                // nothing here claims that this is how traffic really distributes itself.
                const double total = periods[p].vehiclesPerHour;
                share.vehiclesPerHour = split.weighted ? total * split.fraction[k]
                                                       : total / static_cast<double>(lanes.size());
                inputs.push_back(std::move(share));
            }
        }
    }
    scenario.routes = std::move(routes);
    scenario.inputs = std::move(inputs);
    for (const auto& head : network.signalHeads) scenario.signalHeads.push_back(rebaseHead(table, head));
    appendTurnsOnRed(network, table, scenario); // D905
    appendDetectors(network, table, scenario); // M4.1 (SIGNAL_ACTUATION §10.2)
    // Appended, not assigned: a C++-supplied rule keeps its own two numbers. Then the resolver's
    // rules: each derived merge nobody overrode, in path order, and the authored ones (M3.2.2).
    // With no authored control this is exactly derivedPriorityRules, rule for rule.
    auto rightOfWay = resolveRightOfWay(network, table, definition.priorityDefaults);
    for (auto& rule : rightOfWay.rules) scenario.priorityRules.push_back(std::move(rule));
    for (auto& rule : resolvePriorityMarkers(network, table).rules) scenario.priorityRules.push_back(std::move(rule)); // D606
    // M3.2.3a: each runnable authored crossing, after any C++-supplied zone.
    for (auto& zone : rightOfWay.zones) scenario.conflictZones.push_back(std::move(zone));
    scenario.branchings = compiledBranchings(network, table); // D623: red-red branching, as the editor draws it
    if (origins) {
        CompiledRouteOrigins mapping;
        for (const auto& [authored, runtime] : expanded)
            for (const auto& id : runtime) mapping.emplace(id, authored);
        *origins = std::move(mapping);
    }
    return scenario; // All fields are owned values, independent of the editor model.
}
std::vector<ValidationIssue> connectorRuntimeIssues(const Network& network) {
    return connectorRuntimeIssues(network, runtimeSections(network));
}
std::vector<ValidationIssue> connectorRuntimeIssues(const Network& network, const RuntimeSections& table) {
    std::vector<ValidationIssue> issues;
    for(std::size_t i=0;i<network.connectors.size();++i) {
        const auto& c=network.connectors[i];
        const auto path="connectors["+std::to_string(i)+"]";
        // Both directions are runnable now: a Connector leaving a lane body is a diverge, and one
        // arriving on it is a merge that M3.1 arbitrates with a derived priority rule. The one
        // case that still cannot run is a cut with no room for a section either side of it, since
        // a zero-length segment is not a thing the core accepts.
        if(std::find(table.unsectionable.begin(),table.unsectionable.end(),c.id)!=
           table.unsectionable.end())
            issues.push_back({"UNSUPPORTED_CONNECTOR_POSITION",path});
    }
    return issues;
}
std::vector<ValidationIssue> routeRuntimeIssues(const Network& network,
                                                const ScenarioDefinition& definition) {
    return routeRuntimeIssues(network, runtimeSections(network), definition);
}
std::vector<ValidationIssue> routeRuntimeIssues(const Network& network, const RuntimeSections& table,
                                                const ScenarioDefinition& definition) {
    std::vector<ValidationIssue> issues;
    const ConnectorPathTable drawn(network);
    for (std::size_t i = 0; i < definition.routes.size(); ++i) {
        const auto& route = definition.routes[i];
        if (route.segmentIds.empty() || routeAlreadyExpanded(table, route.segmentIds) ||
            !routeLaneChains(network, drawn, route.segmentIds).empty()) continue;
        // The objects named do not join up for a single lane, so nothing can travel this route.
        // UNSUPPORTED_ prefix on purpose: authoring tolerates it (D18b), Run does not.
        issues.push_back({"UNSUPPORTED_ROUTE_TOPOLOGY", "routes[" + std::to_string(i) + "]"});
    }
    return issues;
}
std::vector<VolumeInterval> inputPeriods(const VehicleInput& input) {
    if (!input.intervals.empty()) return input.intervals;
    return {{input.startTime, input.endTime, input.vehiclesPerHour}};
}
void deriveInputTotals(VehicleInput& input) {
    if (input.intervals.empty()) return;
    double vehicles = 0;
    for (const auto& period : input.intervals)
        vehicles += period.vehiclesPerHour * (period.endTime - period.startTime) / 3600;
    input.startTime = input.intervals.front().startTime;
    input.endTime = input.intervals.back().endTime;
    const double span = input.endTime - input.startTime;
    input.vehiclesPerHour = span > 0 ? vehicles * 3600 / span : 0;
}
std::vector<ValidationIssue> inputIntervalIssues(const ScenarioDefinition& definition) {
    std::vector<ValidationIssue> issues;
    for (std::size_t i = 0; i < definition.inputs.size(); ++i) {
        const auto& periods = definition.inputs[i].intervals;
        for (std::size_t k = 0; k < periods.size(); ++k) {
            const auto& p = periods[k];
            const bool finite = std::isfinite(p.startTime) && std::isfinite(p.endTime) &&
                                std::isfinite(p.vehiclesPerHour);
            if (!finite || p.startTime < 0 || p.startTime >= p.endTime || p.vehiclesPerHour < 0 ||
                (k > 0 && p.startTime < periods[k - 1].endTime))
                issues.push_back({"INVALID_INTERVAL",
                                  "inputs[" + std::to_string(i) + "].intervals[" + std::to_string(k) + "]"});
        }
    }
    return issues;
}
std::vector<ValidationIssue> routeAmbiguityIssues(const Network& network,
                                                  const ScenarioDefinition& definition) {
    std::vector<ValidationIssue> issues;
    const auto table = runtimeSections(network);
    const ConnectorPathTable drawn(network);
    for (std::size_t i = 0; i < definition.routes.size(); ++i) {
        const auto& route = definition.routes[i];
        if (route.segmentIds.empty() || routeAlreadyExpanded(table, route.segmentIds)) continue;
        std::vector<std::string> dropped;
        // Only a route that still runs: one that does not is UNSUPPORTED_ROUTE_TOPOLOGY already,
        // and a second row about the same route would say less than the first.
        const auto family = routeLaneFamily(network, drawn, route.segmentIds, &dropped);
        if (std::all_of(family.begin(), family.end(), [](const auto& c) { return c.stub; }) || dropped.empty()) continue;
        issues.push_back({"AMBIGUOUS_ROUTE_STEP", "routes[" + std::to_string(i) + "]"});
    }
    return issues;
}
std::vector<ValidationIssue> priorityDefaultsIssues(const Network& network,
                                                    const PriorityDefaults& defaults) {
    // A merge the drawing creates is arbitrated by a DERIVED rule, and a rule with a zero gap
    // time and headway is a merge nobody gives way at. So a network that needs one cannot run
    // without the numbers from data/priority-rules/. One helper, two callers: compileScenario
    // throws on it and runtimeDiagnostics reports it, so Run and the panel cannot disagree.
    if(defaults.gapTime>0 && defaults.headway>0)return {};
    // Exactly the Connectors that would give way under a derived rule: a body arrival, and since
    // M2.0.1 every Connector after the first meeting at one lane start. Asking the rules
    // themselves keeps this from drifting from derivedPriorityRules (hard rule 3).
    std::vector<ValidationIssue> issues;
    // M3.2.2: only the derived rules the resolver keeps -- a merge the author overrode carries
    // its own numbers, so a saved explicit group runs without the catalog (A08).
    auto rules=resolveRightOfWay(network,runtimeSections(network),{1,1}).rules;
    std::erase_if(rules,[](const auto& r){return r.id.rfind("give-way/",0)!=0;});
    for(std::size_t i=0;i<network.connectors.size();++i) {
        std::vector<ConnectorPath> paths;
        try { paths=connectorPaths(network,network.connectors[i]); } catch(const std::exception&) { continue; }
        const bool yields=std::any_of(paths.begin(),paths.end(),[&](const auto& path){
            return std::any_of(rules.begin(),rules.end(),[&](const auto& r){return r.yieldSegmentId==path.id;});});
        if(yields)issues.push_back({"EDIT_NO_PRIORITY_DEFAULTS","connectors["+std::to_string(i)+"]"});
    }
    return issues;
}
std::vector<ValidationIssue> connectorShapeIssues(const Network& network) {
    std::vector<ValidationIssue> issues;
    for(std::size_t i=0;i<network.connectors.size();++i) {
        const auto& c=network.connectors[i];
        double width=0,radius=std::numeric_limits<double>::infinity();
        if(polylineLength(c.geometry)<5)
            issues.push_back({"WARN_SHORT_CONNECTOR","connectors["+std::to_string(i)+"]"});
        std::vector<ConnectorPath> paths;
        try { paths=connectorPaths(network,c); } catch(const std::exception&) { continue; }
        try {
            const auto surface=connectorSurface(network,c);
            if(!surface.source || !surface.target || surface.selfIntersecting)
                issues.push_back({"WARN_CONNECTOR_ALIGNMENT","connectors["+std::to_string(i)+"]"});
        } catch(const std::exception&) { continue; }
        // The same widths connectorBoundaries draws from, so an authored width is measured
        // against rather than silently ignored here (hard rule 3).
        try { for(const double w:connectorLaneWidths(network,c).source)width+=w; }
        catch(const std::exception&) { continue; }
        for(const auto& path:paths)if(path.equation)for(int j=0;j<=64;++j) {
            // Advisory curvature samples evaluate derivatives of the equation, never corners
            // of the display polyline. The runtime itself has no sampled-point path.
            const auto d=equationDerivative(*path.equation,j/64.),dd=equationSecondDerivative(*path.equation,j/64.);
            const double speed=std::hypot(d.x,d.y),cross=std::abs(d.x*dd.y-d.y*dd.x);
            if(speed<=1e-12)radius=0;
            else if(cross>1e-12)radius=std::min(radius,speed*speed*speed/cross);
        }
        // Check the actual lane path, including corners introduced by interior edits.
        for(const auto& path:paths)radius=std::min(radius,minimumCircumradius(path.geometry));
        if(width>0 && radius<width/2)issues.push_back({"TIGHT_CONNECTOR_RADIUS","connectors["+std::to_string(i)+"]"});
    }
    return issues;
}
Scenario compileScenario(const Network& network, const ScenarioDefinition& definition,
                         const RuntimeSections* known, CompiledRouteOrigins* origins) {
    // Order is load-bearing: the network pass reports UNKNOWN_LANE before laneGeometry can throw.
    assertValidNetwork(network);
    // One table for every check and the build: the same Network, derived once.
    std::optional<RuntimeSections> built;
    const auto& table = known ? *known : built.emplace(runtimeSections(network));
    auto issues=connectorRuntimeIssues(network,table);
    for(auto& issue:routeRuntimeIssues(network,table,definition))
        issues.push_back(std::move(issue));
    for(auto& issue:priorityDefaultsIssues(network,definition.priorityDefaults))
        issues.push_back(std::move(issue));
    for(auto& issue:resolveRightOfWay(network,table,definition.priorityDefaults).issues)
        issues.push_back(std::move(issue));
    if(!issues.empty())throw ValidationError(std::move(issues));
    CompiledRouteOrigins mapping;
    auto scenario = buildScenario(network, table, definition, origins ? &mapping : nullptr);
    assertValidScenario(scenario);
    if (origins) *origins = std::move(mapping);
    return scenario;
}
double authoredRouteLength(const Scenario& scenario, const CompiledRouteOrigins& origins, const std::string& routeId) {
    const auto stub = [&](const std::string& id) {
        return std::any_of(scenario.routeDeadEnds.begin(), scenario.routeDeadEnds.end(),
                           [&](const auto& d) { return d.routeId == id; });
    };
    const Route* chosen = nullptr;
    for (const auto& route : scenario.routes) {
        if (const auto origin = origins.find(route.id); origin == origins.end() || origin->second != routeId) continue;
        if (!chosen) chosen = &route; // only if every chain is a stub
        if (!stub(route.id)) { chosen = &route; break; }
    }
    double length = 0;
    if (chosen)
        for (const auto& id : chosen->segmentIds)
            for (const auto& s : scenario.segments) if (s.id == id) length += s.length;
    return length;
}
}
