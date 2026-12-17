#pragma once
#include "routeless.hpp"
#include <set>

namespace multra {
// D829 (ROUTELESS_CHANGES §3): routeless vehicles on a loop. The free walk (D822) expands every draw at compile
// time, which a loop cannot hold: a vehicle draws again at every pass. Here each lane of the entry Link gets one
// route that follows the first Connector reached; where several are reached together it takes the first and a
// routing decision draws among them at run time, by equal weights (owner, D822): the route itself, or an exit
// route that takes another. A route whose walk comes back to a state (lane and arrival station) it had is a lap
// route: its lead-in, then the lap four times, and a decision two laps in that lands it one lap back (D824).
// An exit route starts far enough behind the draw to hold the longest vehicle (`reach`), so the draw lands it on
// the same segments; it walks on in turn, and exit routes are shared by their start and Connector.
struct RoutelessLaps {
    std::vector<Route> routes; // the entry Link's lanes first, in lane order; then exit routes
    std::vector<RouteDecision> decisions;
    // D830, with `changes`: changes by choice (ROUTELESS_CHANGES §2) between these routes and the routes they
    // change onto (`<exitPrefix>/change-n`, lap routes in turn), drawn among on the change where Connectors
    // are reached together.
    std::vector<RouteTie> ties;
    std::vector<LaneChangeSpan> spans;
    // ROUTELESS_CYCLE when the walk reaches a Link with a placed decision (laps carry no decision's family);
    // ROUTELESS_TOO_MANY_PATHS past kMaxRoutelessPaths routes. Empty path, as routelessChains.
    std::vector<ValidationIssue> issues;
};
// `entryIds` names the entry Link's lanes' routes; exit routes are `<exitPrefix>/exit-n`.
RoutelessLaps routelessLaps(const Network&, const RuntimeSections&, const std::string& linkId,
                            const std::set<std::string>& decisionLinks, double reach, const std::vector<std::string>& entryIds,
                            const std::string& exitPrefix, bool changes = false);
}
