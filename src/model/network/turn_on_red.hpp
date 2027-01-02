#pragma once
#include "network.hpp"
#include <vector>

namespace multra {
// TURN_ON_RED (D905). The turns a head's `turnOnRed` lets go on red: the Connector paths that leave its lane (or its own
// path) towards the kerb side, 45 to 135 degrees, by the directions of the two Links. Left in left-hand traffic.
std::vector<ConnectorPath> kerbTurns(const Network&, const NetworkSignalHead&);
// Each such turn of each such head into Scenario::turnsOnRed, with the places where other movements cross or join it.
void appendTurnsOnRed(const Network&, const RuntimeSections&, Scenario&);
inline constexpr double kMaxTurnOnRedGap = 60; // s
}
