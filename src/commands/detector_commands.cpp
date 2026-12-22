#include "detector_commands.hpp"
#include "../model/demand/signal_control.hpp"
#include "../model/network/detectors.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace multra {
namespace {
NetworkDetector& editable(ProjectDocument& d, const std::string& id) {
    for (auto& x : d.network.detectors) if (x.id == id) return x;
    throw std::invalid_argument("EDIT_UNKNOWN_OBJECT");
}
void prune(ProjectDocument& d) { if (d.definition) pruneDetectorReferences(d.definition->signalControllers, d.network); }
}
std::string putDetector(ProjectDocument& d, NetworkDetector value) {
    if (value.id.empty()) value.id = allocateId(d, "detector");
    const auto id = value.id;
    for (auto& x : d.network.detectors) if (x.id == id) { x = std::move(value); return id; }
    d.network.detectors.push_back(std::move(value));
    return id;
}
void deleteDetector(ProjectDocument& d, const std::string& id) {
    (void)editable(d, id);
    std::erase_if(d.network.detectors, [&](const auto& x) { return x.id == id; });
    prune(d);
}
void moveDetector(ProjectDocument& d, const std::string& id, double position) {
    if (!std::isfinite(position)) throw std::invalid_argument("INVALID_POSITION");
    editable(d, id).position = position;
}
namespace detail {
void removeDetectorsOn(ProjectDocument& d, const std::set<std::string>& links, const std::set<std::string>& paths) {
    if (std::erase_if(d.network.detectors, [&](const auto& x) { return detectorOn(x, links, paths); })) prune(d);
}
void checkSplitDetectors(const Network& n, const Link& original, double near, double far) {
    for (const auto& x : n.detectors) {
        if (!x.connectorId.empty() || x.lane.linkId != original.id) continue;
        const auto lane = laneGeometry(original, x.lane.laneId, n.drivingSide);
        const auto station = [&](double at) { return matchedStation(lane, original.geometry, at); };
        if (station(x.position + x.length) > near + detectorTolerance && station(x.position) < far - detectorTolerance)
            throw std::invalid_argument("EDIT_SPLIT_CONTROL");
    }
}
void splitDetectors(Network& n, const Link& original, const std::string& downstream, double far, const std::map<std::string, std::string>& lanes) {
    const auto child = std::find_if(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == downstream; });
    for (auto& x : n.detectors) {
        if (!x.connectorId.empty() || x.lane.linkId != original.id) continue;
        const auto lane = laneGeometry(original, x.lane.laneId, n.drivingSide);
        if (matchedStation(lane, original.geometry, x.position) < far - detectorTolerance) continue;
        // Measured back from the lane's end, which the cut does not move: at a vertex the cut
        // shortens or lengthens a curved lane's first metre.
        x.lane = {downstream, lanes.at(x.lane.laneId)};
        x.position = std::max(0., polylineLength(laneGeometry(*child, x.lane.laneId, n.drivingSide)) - (polylineLength(lane) - x.position));
    }
}
void copyDetectors(ProjectDocument& d, const Network& source, const std::map<std::string, std::string>& links,
                   const std::map<std::string, std::string>& lanes, const std::map<std::string, std::string>& paths) {
    for (auto x : source.detectors) {
        if (x.connectorId.empty() && links.contains(x.lane.linkId)) x.lane = {links.at(x.lane.linkId), lanes.at(x.lane.laneId)};
        else if (paths.contains(x.connectorId)) x.connectorId = paths.at(x.connectorId);
        else continue;
        x.id = allocateId(d, "detector");
        d.network.detectors.push_back(std::move(x));
    }
}
}
}
