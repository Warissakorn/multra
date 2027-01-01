#pragma once
#include "network.hpp"
namespace multra {
// Whether a path id can be one of this Connector's, by the id alone: a head or detector names one path, and working
// out every Connector's paths to find it made a check grow with the square of the network (D881).
bool connectorMayOwnPath(const Connector&, const std::string& pathId);
}
