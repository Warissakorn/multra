#pragma once
#include "types.hpp"

namespace multra {
// D824 (ROUTELESS_CHANGES §3): a lap route drives a section more than once. It runs while nothing on its
// sections is read once per route rather than once per pass; anything that is reports UNSUPPORTED_ROUTE_CYCLE.
// Each later D-row moves one such item into the per-pass list (signals, rules, zones, lane changes).
std::vector<ValidationIssue> lapRouteIssues(const Scenario&);
bool drivesASectionTwice(const Route&);
}
