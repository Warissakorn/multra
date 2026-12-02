#include "rule_lookback.hpp"
#include <algorithm>

namespace multra {
void indexRuleLookback(const Scenario& scenario, ScenarioIndex& index) {
    const auto segments = scenario.segments.size();
    std::vector<std::vector<std::size_t>> headsOn(segments);
    for (std::size_t h = 0; h < scenario.signalHeads.size(); ++h)
        for (std::size_t s = 0; s < segments; ++s)
            if (scenario.segments[s].id == scenario.signalHeads[h].segmentId) headsOn[s].push_back(h);
    index.lookbackOfRule.reserve(scenario.priorityRules.size());
    for (std::size_t k = 0; k < scenario.priorityRules.size(); ++k) {
        RuleLookback look;
        const auto conflict = index.conflictSegmentOfRule[k];
        if (conflict != SIZE_MAX) {
            const auto& rule = scenario.priorityRules[k];
            for (std::size_t s = 0; s < segments; ++s) {
                const auto& next = scenario.segments[s].next;
                if (std::find(next.begin(), next.end(), scenario.segments[conflict].id) == next.end()) continue;
                look.upstream.push_back({s, scenario.segments[s].length + rule.conflictPosition, headsOn[s]});
            }
            for (const auto h : headsOn[conflict])
                if (scenario.signalHeads[h].position <= rule.conflictPosition + 1e-9) look.headsBeforeMarker.push_back(h);
            look.routeReaches.reserve(index.parts.size());
            for (const auto& parts : index.parts)
                look.routeReaches.push_back(std::any_of(parts.begin(), parts.end(), [&](const RoutePart& p) { return p.segmentIndex == conflict; }));
        }
        index.lookbackOfRule.push_back(std::move(look));
    }
}
bool upstreamBlocks(const Scenario& scenario, const ScenarioIndex& index, std::size_t k, const std::vector<OccupiedSpan>& spans,
                    const SpanBuckets& buckets, const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs,
                    const std::vector<SignalColor>& headColors, std::uint64_t self, const std::vector<bool>* blocks, double needGap) {
    const auto& rule = scenario.priorityRules[k];
    const auto& look = index.lookbackOfRule[k];
    const auto notGreen = [&](std::size_t h) { return headColors[h] != SignalColor::green; };
    if (std::any_of(look.headsBeforeMarker.begin(), look.headsBeforeMarker.end(), notGreen)) return false; // §8 rule 2
    for (const auto& up : look.upstream)
        for (auto i = buckets.start[up.segment]; i < buckets.start[up.segment + 1]; ++i) {
            const auto& span = spans[buckets.items[i]];
            if (span.vehicleId == self) continue;
            // The gap tests first: they reject most spans without a lookup.
            const double reach = up.toMarker - span.front;
            const bool near = reach <= rule.headway && (!rule.maxSpeed || span.speed <= *rule.maxSpeed);
            if (!near && !(span.speed > 0 && reach / span.speed < needGap)) continue;
            const auto at = std::lower_bound(vehicles.begin(), vehicles.end(), span.vehicleId,
                                             [](const Vehicle& x, std::uint64_t id) { return x.id < id; });
            if (at == vehicles.end() || at->id != span.vehicleId) continue;
            const auto& ref = refs[static_cast<std::size_t>(at - vehicles.begin())];
            if (!look.routeReaches[ref.route] || (blocks && !(*blocks)[ref.type])) continue;
            if (std::any_of(up.heads.begin(), up.heads.end(), [&](std::size_t h) {
                    return scenario.signalHeads[h].position >= span.front - 1e-9 && notGreen(h); })) continue;
            return true;
        }
    return false;
}
}
