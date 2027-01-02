#include "routes.hpp"
#include "speed_decision.hpp"
#include "speed_area.hpp"
#include "conflicts.hpp"
#include "lanes.hpp"
#include "routing.hpp"
#include "detail.hpp"
#include "lateral.hpp"
#include "join_anticipation.hpp"
#include "rule_lookback.hpp"
#include "turn_on_red.hpp"
#include "signal_actuation.hpp"
#include <cstdint>

namespace multra {
namespace {
// Shared by both overloads so the cached and uncached paths cannot diverge.
VehicleLocation locate(const std::vector<RoutePart>& parts, const Vehicle& vehicle) {
    const auto& part = frontPart(parts, vehicle.distance);
    return {part.segmentId, std::clamp(vehicle.distance - part.start, 0.0, part.length)};
}
void appendSpans(std::vector<OccupiedSpan>& spans, const std::vector<RoutePart>& parts,
                 const Vehicle& vehicle, double length) {
    // Parts are contiguous and ordered by station, so the ones a vehicle covers are a single
    // run: from the first whose end is past the rear bumper, through the last whose start the
    // front has reached. A corridor route crosses twenty-five segments and a vehicle occupies
    // one or two, so the scan this replaces read the whole route for every vehicle every tick.
    // Both comparisons are written exactly as the scan wrote them -- the same subtraction, the
    // same operand order -- so the same parts match in the same order and the spans are
    // identical, which is what replay depends on.
    const double rear = vehicle.distance - length;
    const auto first = std::lower_bound(parts.begin(), parts.end(), rear,
        [](const RoutePart& part, double at) { return !(at < part.start + part.length); });
    for (auto part = first; part != parts.end() && vehicle.distance >= part->start; ++part)
        spans.push_back({vehicle.id, part->segmentIndex,
            std::max(0.0, rear - part->start),
            std::min(part->length, vehicle.distance - part->start), vehicle.speed, vehicle.acceleration});
}
}
namespace {
// A long route's front part by bisection, kept apart so the short-route scan below stays small
// enough to inline into locate (D598).
const RoutePart& bisectFrontPart(const std::vector<RoutePart>& parts, double distance) {
    const auto part = std::partition_point(parts.begin(), parts.end(),
                                           [distance](const RoutePart& p) { return !(distance < p.start + p.length); });
    return part == parts.end() ? parts.back() : *part;
}
}
const RoutePart& frontPart(const std::vector<RoutePart>& parts, double distance) {
    // Strictly less than: a front exactly at a join is on the downstream part. Past the end, the
    // last part -- the sink rule. One comparison for locate and behaviour selection, so they cannot
    // differ. Part ends ascend (contiguous parts of positive length), so a long route bisects with
    // the same comparison; bisecting the two or three parts of a short route cost the study Ir (D598).
    if (parts.size() > 8) [[unlikely]] return bisectFrontPart(parts, distance);
    for (const auto& part : parts)
        if (distance < part.start + part.length) return part;
    return parts.back();
}
std::size_t effectiveBehaviour(const ScenarioIndex& index, const Vehicle& vehicle) {
    if (index.behaviourOfSegmentType.empty()) return index.behaviourOfType[vehicle.typeIndex];
    const auto& part = frontPart(index.parts[vehicle.routeIndex], vehicle.distance);
    return index.behaviourOfSegmentType[part.segmentIndex * index.behaviourOfType.size() + vehicle.typeIndex];
}
std::vector<RoutePart> routeParts(const Scenario& scenario, const Route& route) {
    double start = 0;
    std::vector<RoutePart> parts;
    for (const auto& id : route.segmentIds) {
        const auto& segment = detail::byId(scenario.segments, id);
        // Segments are contiguous, so the segment's own address gives its index.
        parts.push_back({id, static_cast<std::size_t>(&segment - scenario.segments.data()),
                         start, segment.length});
        start += segment.length;
    }
    return parts;
}
ScenarioIndex buildScenarioIndex(const Scenario& scenario) {
    ScenarioIndex index;
    index.parts.reserve(scenario.routes.size());
    for (const auto& route : scenario.routes) {
        auto parts = routeParts(scenario, route);
        // D165: a circuit's lap three times over, so every look-ahead sees across the seam and a
        // vehicle kept in [L, 2L) has its rear on the copy behind (BEHAVIOUR_LAB.md §1.1).
        if (route.circuit && !parts.empty()) {
            const auto lap = parts.size();
            const double length = parts.back().start + parts.back().length;
            for (int copy = 1; copy < 3; ++copy)
                for (std::size_t i = 0; i < lap; ++i) {
                    auto part = parts[i];
                    part.start += copy * length;
                    parts.push_back(std::move(part));
                }
        }
        index.parts.push_back(std::move(parts));
    }
    index.programOfHead.reserve(scenario.signalHeads.size());
    for (const auto& head : scenario.signalHeads) {
        if (std::none_of(scenario.signalPrograms.begin(), scenario.signalPrograms.end(), [&](const auto& p) { return p.id == head.programId; })) {
            index.programOfHead.push_back(SIZE_MAX); // an actuated phase, indexed below
            continue;
        }
        const auto& program = detail::byId(scenario.signalPrograms, head.programId);
        index.programOfHead.push_back(static_cast<std::size_t>(&program - scenario.signalPrograms.data()));
    }
    index.routeHeads.resize(scenario.routes.size());
    for (std::size_t r = 0; r < scenario.routes.size(); ++r)
        // signalHeads order is preserved. A route meets a head once per pass over its segment: a circuit
        // once per copy of its lap (D165), a lap route once per lap (D825); any other route once.
        for (std::size_t h = 0; h < scenario.signalHeads.size(); ++h)
            for (const auto& part : index.parts[r])
                if (part.segmentId == scenario.signalHeads[h].segmentId) index.routeHeads[r].push_back({h, part.start});
    indexTurnsOnRed(scenario, index); // D905
    indexSpeedDecisions(scenario, index); indexSpeedAreas(scenario, index); // B-6 (D223, D225)
    // Rule incidence, resolved once per scenario for the same reason heads are: the per-vehicle
    // loop must not search by id once per tick.
    index.conflictSegmentOfRule.reserve(scenario.priorityRules.size());
    for (const auto& rule : scenario.priorityRules) {
        const auto found = std::find_if(scenario.segments.begin(), scenario.segments.end(),
            [&](const auto& s) { return s.id == rule.conflictSegmentId; });
        index.conflictSegmentOfRule.push_back(found == scenario.segments.end() ? SIZE_MAX :
            static_cast<std::size_t>(found - scenario.segments.begin()));
    }
    indexRuleLookback(scenario, index); // RULE_LOOKBACK §8 (D731)
    // D606: type masks only when some authored marker rule filters, so a merge-only run builds none.
    const auto mask = [&](const std::optional<std::vector<std::string>>& ids) {
        std::vector<bool> row;
        if (!ids) return row;
        for (const auto& type : scenario.vehicleTypes) row.push_back(std::find(ids->begin(), ids->end(), type.id) != ids->end());
        return row;
    };
    if (std::any_of(scenario.priorityRules.begin(), scenario.priorityRules.end(), [](const auto& r) { return r.yieldTypeIds || r.blockTypeIds; }))
        for (const auto& rule : scenario.priorityRules) {
            index.yieldTypesOfRule.push_back(mask(rule.yieldTypeIds)); index.blockTypesOfRule.push_back(mask(rule.blockTypeIds));
        }
    index.behaviourOfType.reserve(scenario.vehicleTypes.size());
    for (const auto& type : scenario.vehicleTypes) {
        const auto& behaviour = detail::byId(scenario.behaviours, type.behaviourId);
        index.behaviourOfType.push_back(static_cast<std::size_t>(&behaviour - scenario.behaviours.data()));
    }
    // M3.3.2b: built only when something is assigned, so an unassigned run never takes the lookup.
    if (!scenario.segmentBehaviours.empty()) {
        const auto types = scenario.vehicleTypes.size();
        index.behaviourOfSegmentType.reserve(scenario.segments.size() * types);
        for (std::size_t s = 0; s < scenario.segments.size(); ++s)
            index.behaviourOfSegmentType.insert(index.behaviourOfSegmentType.end(),
                                                index.behaviourOfType.begin(), index.behaviourOfType.end());
        for (const auto& entry : scenario.segmentBehaviours) {
            const auto& segment = detail::byId(scenario.segments, entry.segmentId);
            const auto& type = detail::byId(scenario.vehicleTypes, entry.vehicleTypeId);
            const auto& behaviour = detail::byId(scenario.behaviours, entry.behaviourId);
            index.behaviourOfSegmentType[static_cast<std::size_t>(&segment - scenario.segments.data()) * types +
                                         static_cast<std::size_t>(&type - scenario.vehicleTypes.data())] =
                static_cast<std::size_t>(&behaviour - scenario.behaviours.data());
        }
    }
    // Through byId, so a slot names the element the id named -- its first occurrence.
    index.routeOfInput.reserve(scenario.inputs.size());
    index.typeOfInput.reserve(scenario.inputs.size());
    for (const auto& input : scenario.inputs) {
        const auto& route = detail::byId(scenario.routes, input.routeId);
        const auto& type = detail::byId(scenario.vehicleTypes, input.vehicleTypeId);
        index.routeOfInput.push_back(static_cast<std::uint32_t>(&route - scenario.routes.data()));
        index.typeOfInput.push_back(static_cast<std::uint32_t>(&type - scenario.vehicleTypes.data()));
    }
    if (scenario.randomStreams == RandomStreams::perInput) { // INPUT_STREAMS §4: by id, never by slot
        for (const auto& input : scenario.inputs) index.keyOfInput.push_back(detail::streamKey(detail::kInputStream, input.id));
        for (const auto& lot : scenario.parkingLots) index.keyOfLot.push_back(detail::streamKey(detail::kLotStream, lot.id));
    }
    index.routeRules.resize(scenario.routes.size());
    std::map<std::string, std::vector<std::size_t>> rulesOn; // by yield segment (D882)
    for (std::size_t k = 0; k < scenario.priorityRules.size(); ++k) rulesOn[scenario.priorityRules[k].yieldSegmentId].push_back(k);
    for (std::size_t r = 0; r < scenario.routes.size(); ++r) { // D826: a line on every pass over its segment
        auto& rules = index.routeRules[r];
        for (const auto& part : index.parts[r])
            if (const auto at = rulesOn.find(part.segmentId); at != rulesOn.end())
                for (const auto k : at->second) rules.push_back({k, part.start});
        std::stable_sort(rules.begin(), rules.end(), [](const auto& a, const auto& b) { return a.ruleIndex < b.ruleIndex; });
    }
    // Zone incidence (M3.2.3a/b): every route through either side, in route distances, so a
    // major vehicle is seen on its whole approach and a chain is followed across section cuts.
    const auto onSegment = zonesOnSegment(scenario);
    index.routeZones.reserve(scenario.routes.size());
    for (std::size_t r = 0; r < scenario.routes.size(); ++r) index.routeZones.push_back(zoneIncidence(scenario, index.parts[r], onSegment));
    index.stopZones = std::any_of(scenario.conflictZones.begin(), scenario.conflictZones.end(),
                                  [](const auto& z) { return z.control == ZoneControl::stop; }) ||
        std::any_of(scenario.priorityRules.begin(), scenario.priorityRules.end(), [](const auto& r) { return r.stop; }) || !scenario.turnsOnRed.empty(); // D615, D905
    index.w74 = std::any_of(scenario.behaviours.begin(), scenario.behaviours.end(),
                            [](const auto& b) { return b.w74.has_value(); });
    index.w99 = std::any_of(scenario.behaviours.begin(), scenario.behaviours.end(),
                            [](const auto& b) { return b.w99.has_value(); });
    index.w99Cc1Curve = std::any_of(scenario.behaviours.begin(), scenario.behaviours.end(),
                                    [](const auto& b) { return b.w99 && !b.w99->cc1Curve.empty(); });
    indexLaneChanges(scenario, index);
    indexPermittedHeads(scenario, index); // PERMITTED_TURNS §2 (D869)
    indexActuation(scenario, index); // SIGNAL_ACTUATION §3 (M4.1): after the feeders, which carry a rear too
    indexRouteDecisions(scenario, index); // D824
    if (!scenario.parkingLots.empty()) { // M8.4a: which lot each gate route ends at
        index.lotOfRoute.assign(scenario.routes.size(), SIZE_MAX);
        for (std::size_t k = 0; k < scenario.parkingLots.size(); ++k)
            for (const auto& id : scenario.parkingLots[k].gateRouteIds)
                index.lotOfRoute[static_cast<std::size_t>(&detail::byId(scenario.routes, id) - scenario.routes.data())] = k;
    }
    index.lateral = buildLateralIndex(scenario); // M3.7 (D188): off and empty without a lateral key
    // D623: each compiled branching, both ways round. Off, with no per-span lookup, without a diverge.
    if (!scenario.branchings.empty()) {
        index.siblingsOfSegment.resize(scenario.segments.size());
        const auto slot = [&](const std::string& id) { return static_cast<std::size_t>(&detail::byId(scenario.segments, id) - scenario.segments.data()); };
        for (const auto& b : scenario.branchings) {
            const auto first = slot(b.firstSegmentId), second = slot(b.secondSegmentId);
            index.siblingsOfSegment[first].push_back({second, b.firstLength, -b.secondStart});
            index.siblingsOfSegment[second].push_back({first, b.secondLength, b.secondStart});
        }
        index.branchings = true;
    }
    indexJoins(scenario, index); // JOIN_ANTICIPATION §2 (D255): empty unless clampRules.joinAnticipation
    return index;
}
const std::vector<RoutePart>& partsFor(const ScenarioIndex& index, const Scenario& scenario, const Route& route) {
    const auto offset = static_cast<std::size_t>(&route - scenario.routes.data());
    if (offset >= index.parts.size()) throw std::logic_error("Route does not belong to this scenario");
    return index.parts[offset];
}
VehicleLocation locateOnParts(const std::vector<RoutePart>& parts, const Vehicle& vehicle) {
    return locate(parts, vehicle);
}
std::vector<VehicleRefs> resolveRefs(const Scenario& scenario, const std::vector<Vehicle>& vehicles,
                                     const ScenarioIndex& index) {
    (void)scenario; // A vehicle carries its own slots; only the behaviour is still derived.
    std::vector<VehicleRefs> refs;
    refs.reserve(vehicles.size());
    for (const auto& vehicle : vehicles)
        refs.push_back({vehicle.routeIndex, vehicle.typeIndex, effectiveBehaviour(index, vehicle)});
    return refs;
}
std::vector<OccupiedSpan> occupiedSpans(const Scenario& scenario, const std::vector<Vehicle>& vehicles,
                                        const ScenarioIndex& index, const std::vector<VehicleRefs>& refs) {
    std::vector<OccupiedSpan> spans;
    // Most vehicles sit inside one segment, so this is the whole answer for most ticks and a
    // couple of growth steps for the rest. The vector is rebuilt from empty every tick.
    spans.reserve(vehicles.size());
    for (std::size_t i = 0; i < vehicles.size(); ++i)
        appendVehicleSpans(spans, scenario, index, vehicles[i], refs[i]);
    return spans;
}
namespace {
// D623 (M3_CONTRACT, branching): a body whose rear is still inside its branching area occupies the
// sibling branch too, at the same metres from the split, so a follower there keeps its order behind
// it. `own = false`, as D210's covered lanes: the body is on a lane its route does not run on.
void appendBranchSpans(std::vector<OccupiedSpan>& spans, std::size_t first, const Scenario& scenario, const ScenarioIndex& index) {
    const auto end = spans.size();
    for (auto i = first; i < end; ++i) {
        if (!spans[i].own) continue;
        for (const auto& sibling : index.siblingsOfSegment[spans[i].segmentIndex]) {
            if (!(spans[i].rear < sibling.ownTouch) || spans[i].front + sibling.shift < 0) continue;
            auto copy = spans[i]; // a copy: push_back may move the vector
            copy.segmentIndex = sibling.segment;
            copy.rear = std::max(0.0, copy.rear + sibling.shift);
            copy.front = std::min(copy.front + sibling.shift, scenario.segments[sibling.segment].length);
            copy.own = false;
            spans.push_back(copy);
        }
    }
}
}
void appendVehicleSpans(std::vector<OccupiedSpan>& spans, const Scenario& scenario,
                        const ScenarioIndex& index, const Vehicle& vehicle, const VehicleRefs& refs) {
    const auto first = spans.size();
    const auto& type = scenario.vehicleTypes[refs.type];
    appendSpans(spans, index.parts[refs.route], vehicle, type.length);
    // LATERAL §5 (D188): the one producer every indexed span list goes through, D108 included.
    if (index.lateral.on) appendLateralSpans(spans, first, scenario, index.lateral, type.width, vehicle.lateral);
    if (index.branchings) appendBranchSpans(spans, first, scenario, index);
}
VehicleLocation locateVehicle(const Scenario& scenario, const Vehicle& vehicle) {
    return locate(routeParts(scenario, scenario.routes[vehicle.routeIndex]), vehicle);
}
VehicleLocation locateVehicle(const Scenario& scenario, const Vehicle& vehicle, const ScenarioIndex& index) {
    return locate(partsFor(index, scenario, scenario.routes[vehicle.routeIndex]), vehicle);
}
SpanBuckets bucketSpans(const std::vector<OccupiedSpan>& spans, std::size_t segmentCount) {
    SpanBuckets buckets;
    buckets.start.assign(segmentCount + 1, 0);
    for (const auto& span : spans) ++buckets.start[span.segmentIndex + 1];
    for (std::size_t i = 0; i < segmentCount; ++i) buckets.start[i + 1] += buckets.start[i];
    buckets.items.resize(spans.size());
    auto cursor = buckets.start;
    for (std::uint32_t i = 0; i < spans.size(); ++i) buckets.items[cursor[spans[i].segmentIndex]++] = i;
    return buckets;
}
std::vector<OccupiedSpan> occupiedSpans(const Scenario& scenario, const std::vector<Vehicle>& vehicles) {
    std::vector<OccupiedSpan> spans;
    for (const auto& vehicle : vehicles)
        appendSpans(spans, routeParts(scenario, scenario.routes[vehicle.routeIndex]), vehicle,
                    scenario.vehicleTypes[vehicle.typeIndex].length);
    return spans;
}
std::vector<OccupiedSpan> occupiedSpans(const Scenario& scenario, const std::vector<Vehicle>& vehicles,
                                        const ScenarioIndex& index) {
    std::vector<OccupiedSpan> spans;
    for (const auto& vehicle : vehicles)
        appendVehicleSpans(spans, scenario, index, vehicle, {vehicle.routeIndex, vehicle.typeIndex, 0});
    return spans;
}
}
