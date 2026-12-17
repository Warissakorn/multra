#pragma once
#include "types.hpp"

namespace multra {
// D824 (ROUTELESS_CHANGES §3): a lap route drives a section more than once. It runs while nothing on its
// sections is read once per route rather than once per pass; anything that is reports UNSUPPORTED_ROUTE_CYCLE.
// Signal heads, speed decisions and areas (D825), priority rules (D826) and conflict zones (D827) are read
// once per pass.
std::vector<ValidationIssue> lapRouteIssues(const Scenario&);
bool drivesASectionTwice(const Route&);
}
