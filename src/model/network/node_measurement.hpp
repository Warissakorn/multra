#pragma once
// M5.1 R1 (docs/reference/NODE_REPORT.md §3, D900): where a Node's in-legs are measured, so that the
// figures do not depend on how its polygon was drawn. Pure; derived on every read, never stored.
#include "node_membership.hpp"

namespace multra {
struct NodeLegMeasure {
    // Where the approach starts: from the in-leg upstream while exactly one Link feeds it, ending at a
    // source, at another Node or at a merge.
    SectionLine start;
    // Where its queue is counted: the first signal heads each turn meets, or its placed waiting lines. Both
    // empty: the polygon's edge. A turn that meets neither adds no line beside the others': the edge moves
    // with the polygon.
    std::vector<std::string> signalHeads, waitingLines;
    bool operator==(const NodeLegMeasure&) const = default;
};
// One per in-leg of `memberships[node]`; `memberships` holds every Node's, in any order. A Node
// refused by nodeMembership has no leg and stops no walk.
std::vector<NodeLegMeasure> nodeLegMeasures(const Network&, const std::vector<NodeMembership>& memberships, std::size_t node);
}
