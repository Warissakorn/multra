#pragma once
#include "routes.hpp"
#include "types.hpp"
#include <vector>

namespace multra {
// RULE_LOOKBACK §8 (D731, G1R-1): a priority rule also tests the major vehicles one segment upstream of its conflict
// segment. Resolved once per scenario into ScenarioIndex::lookbackOfRule.
void indexRuleLookback(const Scenario& scenario, ScenarioIndex& index);
// Whether a vehicle on a segment whose `next` includes rule `k`'s conflict segment blocks: its distance to the marker
// is within the headway (with maxSpeed), or it reaches the marker sooner than `needGap` at its speed. It counts only if
// its route reaches the conflict segment, its type blocks (`blocks`, D606's mask, or null), and no signal head that is
// not green lies between its front and the marker. `self` is the minor vehicle's id.
bool upstreamBlocks(const Scenario& scenario, const ScenarioIndex& index, std::size_t k, const std::vector<OccupiedSpan>& spans,
                    const SpanBuckets& buckets, const std::vector<Vehicle>& vehicles, const std::vector<VehicleRefs>& refs,
                    const std::vector<SignalColor>& headColors, std::uint64_t self, const std::vector<bool>* blocks, double needGap);
}
