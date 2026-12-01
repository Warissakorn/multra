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
// D459: a joined member's lead-in -- the route distance at which a non-joined member of its family
// first reaches the Link the joined one starts on (0 when none does).
double joinedLeadIn(const Network&, const RuntimeSections&, const std::vector<FamilyRoute>&, std::size_t joined);
}
