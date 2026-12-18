#pragma once
// D823: the draw among a routeless path's continuations when a vehicle changes lanes onto it
// (M3_8_CONTRACT, routeless changes). Scenario::routeTies lists each group; a change onto a member
// lands on a member drawn by weight, hashed from who the vehicle is and the tick of the change (D830).
#include "types.hpp"

namespace multra {
// UNKNOWN_ROUTE, INVALID_SHARE (a weight not finite and positive, or a count unlike the ids) and
// DUPLICATE_ID (a route in two groups), at `routeTies[i]`.
std::vector<ValidationIssue> routeTieIssues(const Scenario&);
// Fills index.tieOfRoute; needs the routes' slots only.
void indexRouteTies(const Scenario&, ScenarioIndex&);
// The member a change onto `route` lands on: `route` itself when it is in no group.
std::uint32_t drawRouteTie(const Scenario&, const ScenarioIndex&, const Vehicle&, std::uint32_t route, std::uint64_t tick, std::uint32_t seed);
}
