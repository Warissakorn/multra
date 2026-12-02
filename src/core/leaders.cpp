#include "leaders.hpp"
#include <algorithm>

namespace multra {
void coveredLeader(const Vehicle& vehicle, const std::vector<OccupiedSpan>& spans, const SpanBuckets& buckets,
                   const LateralFilter& lateral, std::optional<Leader>& nearest, std::uint64_t* id) {
    forCoveredSpans(vehicle, spans, buckets, &lateral, [&](double least) { return nearest && least >= nearest->gap; },
                    [&](double gap, const OccupiedSpan& span) {
                        if (!nearest || gap < nearest->gap) { nearest = Leader{gap, span.speed, span.acceleration}; if (id) *id = span.vehicleId; }
                    });
}
void orderByRear(const std::vector<OccupiedSpan>& spans, SpanBuckets& buckets, std::size_t longest) {
    buckets.byRear.clear();
    const auto count = buckets.start.size() - 1;
    std::uint32_t most = 0;
    for (std::size_t s = 0; s < count; ++s) most = std::max(most, buckets.start[s + 1] - buckets.start[s]);
    if (most <= longest) return;
    buckets.byRear.resize(buckets.items.size());
    buckets.reach.assign(count, 0.0);
    const auto before = [&](std::uint32_t a, std::uint32_t b) { return spans[a].rear < spans[b].rear || (spans[a].rear == spans[b].rear && a < b); };
    for (std::size_t s = 0; s < count; ++s) {
        const auto lo = buckets.start[s], hi = buckets.start[s + 1];
        double reach = 0;
        // Filled back to front: the fleet is in id order, and older vehicles are further along.
        for (auto j = lo; j < hi; ++j) {
            const auto k = buckets.items[hi - 1 - (j - lo)];
            reach = std::max(reach, spans[k].front - spans[k].rear);
            auto at = j;
            while (at > lo && before(k, buckets.byRear[at - 1])) { buckets.byRear[at] = buckets.byRear[at - 1]; --at; }
            buckets.byRear[at] = k;
        }
        buckets.reach[s] = reach;
    }
}
std::optional<Leader> closestByRear(const Vehicle& vehicle, const std::vector<RoutePart>& parts, const std::vector<OccupiedSpan>& spans,
                                    const SpanBuckets& buckets, std::uint64_t* id, const LateralFilter* lateral) {
    std::optional<Leader> nearest;
    std::uint32_t chosen = 0;
    const RoutePart* chosenPart = nullptr;
    auto first = parts.begin();
    if (parts.size() > 8) first = std::partition_point(parts.begin(), parts.end(), [&](const RoutePart& p) { return p.start + p.length < vehicle.distance; });
    for (auto it = first; it != parts.end(); ++it) {
        const auto& part = *it;
        if (part.start + part.length < vehicle.distance) continue;
        if (nearest && part.start - vehicle.distance >= nearest->gap) break;
        const auto segment = part.segmentIndex;
        const auto begin = buckets.byRear.begin() + buckets.start[segment], end = buckets.byRear.begin() + buckets.start[segment + 1];
        // No span whose rear is below this can reach the vehicle's front (the scan's second skip); 1e-6 m spare.
        const double from = vehicle.distance - 1e-9 - part.start - buckets.reach[segment] - 1e-6;
        for (auto i = std::lower_bound(begin, end, from, [&](std::uint32_t k, double v) { return spans[k].rear < v; }); i != end; ++i) {
            const auto& span = spans[*i];
            const double gap = part.start + span.rear - vehicle.distance;
            if (nearest && gap > nearest->gap) break;
            if (span.vehicleId == vehicle.id || part.start + span.front < vehicle.distance - 1e-9 || !lateralCounts(lateral, span)) continue;
            // A tie within this part goes to the lower span index, as the scan in span order.
            if (!nearest || gap < nearest->gap || (chosenPart == &part && *i < chosen)) {
                nearest = Leader{gap, span.speed, span.acceleration};
                chosen = *i; chosenPart = &part;
                if (id) *id = span.vehicleId;
            }
        }
    }
    if (lateral && !lateral->covered.empty()) coveredLeader(vehicle, spans, buckets, *lateral, nearest, id);
    return nearest;
}
}
