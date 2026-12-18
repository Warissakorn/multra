#pragma once
#include "network.hpp"

namespace multra {
// D715: functions the files of src/model/network/ share with each other and no other module calls.
// Include it only from src/model/network/*.cpp; what other modules may use is network.hpp.

// The equation's second derivative in its parameter, for the curvature compile.cpp samples.
Point equationSecondDerivative(const ConnectorEquation&, double parameter);
// Lane correspondence (M3.2.9a, D73). The narrower end's lanes pair one to one with a contiguous
// run of the wider end's; at most one lane is added or dropped on each side, so the two counts
// differ by at most 2. Returns how many wider-end lanes lie beyond that run on the index-0 (kerb)
// side: path i uses wide lane i and narrow lane clamp(i-shift). Throws EDIT_LANE_RANGE when the
// counts differ by more than 2, or when laneChangeSide is set for a difference other than 1.
int connectorLaneShift(const Network&, const Connector&);
// Advisory: a route that DOES run but lost a lane at an implied Link-to-Link step, because that
// lane reaches the next Link by two Connectors. Naming the one meant brings the lane back.
std::vector<ValidationIssue> routeAmbiguityIssues(const Network&, const ScenarioDefinition&);
// D810: what routeLaneFamily's keep rules see of a chain -- whether it stops, whether it joined on a
// later Link, and each Link lane it covers in travel order.
// D812: one Link lane a chain covers -- the Link, the lane's index and the route step of that pass,
// so a Link the route passes twice is two places.
struct LaneVisit { std::string link; std::size_t lane{}, step{}; };
struct KeepChain { bool stub{}, joined{}; const std::vector<LaneVisit>* visited{}; };
// D810: lane changes on successive Links. A stub is kept when a run of neighbouring lanes on the Link
// it stops on, each covered by a chain, leads to a chain that goes on past that Link and is itself
// kept this way -- a full chain, or a stub that changes again later. Only adds: `keep` (first-Link
// chains) and `used` (joined chains) gain the chains a kept stub's run reaches.
void keepSuccessiveChanges(const Network&, const std::vector<KeepChain>&, std::vector<char>& keep, std::vector<char>& used);
}
