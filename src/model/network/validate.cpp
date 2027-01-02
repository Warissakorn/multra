#include "network.hpp"
#include "../../core/text.hpp"
#include "connector_attachment.hpp"
#include "right_of_way.hpp"
#include "travel_time.hpp"
#include "turn_on_red.hpp"
#include "nodes.hpp"
#include "street_segments.hpp"
#include "coarse_nodes.hpp"
#include "detectors.hpp"
#include "../../core/validate.hpp"
#include "path_owner.hpp"
#include <algorithm>
#include <cmath>
#include <set>
#include <utility>
#include <tuple>

namespace multra {
std::vector<ValidationIssue> validateNetwork(const Network& network) {
    std::vector<ValidationIssue> issues;
    const auto add = [&](const std::string& code, const std::string& path) { issues.push_back({code, path}); };
    std::set<std::string> ids;
    const auto id = [&](const std::string& value, const std::string& path) {
        if (value.find_first_not_of(" \t\n\r") == std::string::npos) add("INVALID_ID", path);
        else if (!ids.insert(value).second) add("DUPLICATE_ID", path);
    };
    const auto geometry = [&](const std::vector<Point>& points, const std::string& path) {
        bool valid = points.size() >= 2 && std::isfinite(polylineLength(points)) && polylineLength(points) > 0;
        for (std::size_t i = 0; i < points.size(); ++i)
            if (!std::isfinite(points[i].x) || !std::isfinite(points[i].y) ||
                (i > 0 && points[i] == points[i - 1])) valid = false;
        if (!valid) add("INVALID_GEOMETRY", path);
    };
    const auto resolve = [&](const LaneReference& ref, const std::string& path) -> const Link* {
        for (const auto& link : network.links)
            if (link.id == ref.linkId && std::any_of(link.lanes.begin(), link.lanes.end(),
                [&](const auto& lane) { return lane.id == ref.laneId; })) {
                // A station is bounded by the link it names, so this check follows the lookup.
                if(ref.station && (!std::isfinite(*ref.station) || *ref.station<0 ||
                                   *ref.station>polylineLength(link.geometry))) {
                    add("EDIT_CONNECTOR_POSITION",path+".station");return nullptr;
                }
                return &link;
            }
        add("UNKNOWN_LANE", path);
        return nullptr;
    };
    id(network.id, "id");
    const bool validSide = network.drivingSide == DrivingSide::left || network.drivingSide == DrivingSide::right;
    if (!validSide) add("INVALID_DRIVING_SIDE", "drivingSide");
    if (network.links.empty()) add("EMPTY_NETWORK", "links");
    for (std::size_t i = 0; i < network.links.size(); ++i) {
        const auto& link = network.links[i];
        const auto p = "links[" + std::to_string(i) + "]";
        id(link.id, p + ".id"); geometry(link.geometry, p + ".geometry");
        if(link.level < -1000 || link.level > 1000 || link.displayType.empty())add("EDIT_DISPLAY_VALUE",p+".displayType");
        if(!std::isfinite(link.laneOffset))add("INVALID_GEOMETRY",p+".laneOffset");
        if(validSide) {
            const auto centre=linkCentreline(link,network.drivingSide);
            if(!std::isfinite(polylineLength(centre)) || polylineLength(centre)<=0)
                add("INVALID_GEOMETRY",p+".laneOffset");
        }
        if (link.lanes.empty()) add("NO_LANES", p + ".lanes");
        if(link.lanes.size()>12)add("EDIT_LANES",p+".lanes");
        if(!link.boundaryMarkings.empty() && link.boundaryMarkings.size()!=link.lanes.size()+1)
            add("EDIT_LANES",p+".boundaryMarkings");
        for(std::size_t j=0;j<link.boundaryMarkings.size();++j)
            if(!validMarking(link.boundaryMarkings[j]))add("INVALID_MARKING",p+".boundaryMarkings["+std::to_string(j)+"]");
        for (std::size_t j = 0; j < link.lanes.size(); ++j) {
            const auto q = p + ".lanes[" + std::to_string(j) + "]";
            id(link.lanes[j].id, q + ".id");
            if (!std::isfinite(link.lanes[j].width) || link.lanes[j].width <= 0) add("INVALID_WIDTH", q + ".width");
            // A valid reference polyline can offset into a zero-length lane at a tight bend.
            // Reject that document before canvas picking, attachment or runtime sampling calls
            // pointAlong. Duplicate vertices on an otherwise usable offset remain permissible.
            if(validSide) {
                const auto derived=laneGeometry(link,link.lanes[j].id,network.drivingSide);
                const auto length=polylineLength(derived);
                if(derived.size()<2 || !std::isfinite(length) || length<=0 ||
                   std::any_of(derived.begin(),derived.end(),[](Point p){return !std::isfinite(p.x) || !std::isfinite(p.y);}))
                    add("INVALID_GEOMETRY",q+".geometry");
            }
        }
    }
    std::set<std::tuple<std::string,double,std::string,double>> connections;
    for (std::size_t i = 0; i < network.connectors.size(); ++i) {
        const auto& c = network.connectors[i];
        const auto p = "connectors[" + std::to_string(i) + "]";
        id(c.id, p + ".id"); geometry(c.geometry, p + ".geometry");
        const auto count=static_cast<std::size_t>(std::max(0,std::max(c.fromLaneCount,c.toLaneCount)));
        if(!c.laneWidths.empty() && c.laneWidths.size()!=count)add("EDIT_LANES",p+".laneWidths");
        if(!c.laneMarkings.empty() && c.laneMarkings.size()+1!=count)add("EDIT_LANES",p+".laneMarkings");
        for(std::size_t j=0;j<c.laneWidths.size();++j)
            if(!std::isfinite(c.laneWidths[j]) || c.laneWidths[j]<=0)
                add("INVALID_WIDTH",p+".laneWidths["+std::to_string(j)+"]");
        for(std::size_t j=0;j<c.laneMarkings.size();++j)
            if(!validMarking(c.laneMarkings[j]))add("INVALID_MARKING",p+".laneMarkings["+std::to_string(j)+"]");
        if(c.level < -1000 || c.level > 1000 || c.displayType.empty())add("EDIT_DISPLAY_VALUE",p+".displayType");
        const auto* from = resolve(c.from, p + ".from"); const auto* to = resolve(c.to, p + ".to");
        if(from && to && validSide) try {
            for(const auto& path:connectorPaths(network,c)) {
                if(path.id!=c.id)id(path.id,p+".id");
                geometry(path.geometry,p+".geometry");
                if(!connections.emplace(path.from.laneId,attachmentStation(network,path.from,true),
                                        path.to.laneId,attachmentStation(network,path.to,false)).second)
                    add("DUPLICATE_CONNECTION",p);
            }
        }catch(const std::exception&){add("EDIT_LANE_RANGE",p);}
        const auto check = [&](const Link* link, const LaneReference& ref, bool end) {
            if (!link || link->geometry.size() < 2 || c.geometry.empty() || !validSide) return;
            try {
                const auto endpoint = end ? c.geometry.front() : c.geometry.back();
                if (measureConnectorAttachment(network,ref,end,endpoint).distance > connectorAttachmentTolerance)
                    add("DISCONNECTED_GEOMETRY", p + (end ? ".from" : ".to"));
            } catch(const std::exception&) { add("INVALID_GEOMETRY",p+(end?".from":".to")); }
        };
        check(from, c.from, true); check(to, c.to, false);
    }
    // The length of the lane or Connector path a head or detector stands on; -1 when it cannot be told.
    const auto placeLength = [&](const LaneReference& lane, const std::string& connectorId, const std::string& p) {
        double length=-1;
        if (connectorId.empty()) {
            const auto* link = resolve(lane, p + ".lane");
            if(link && validSide) length=polylineLength(laneGeometry(*link,lane.laneId,network.drivingSide));
        } else {
            for(const auto& c:network.connectors)if(connectorMayOwnPath(c,connectorId))try {
                for(const auto& path:connectorPaths(network,c))if(path.id==connectorId)length=connectorPathLength(path);
            }catch(const std::exception&){ /* Range errors are already reported above. */ }
            if(length<0) add("UNKNOWN_SEGMENT",p+".connectorId");
            if(!lane.linkId.empty() || !lane.laneId.empty())add("EDIT_HEAD_REFERENCE",p+".lane");
        }
        return length;
    };
    for (std::size_t i = 0; i < network.signalHeads.size(); ++i) {
        const auto& head = network.signalHeads[i];
        const auto p = "signalHeads[" + std::to_string(i) + "]";
        id(head.id, p + ".id");
        const double length=placeLength(head.lane,head.connectorId,p);
        // A head shows a legacy program or a signal group (M2.7b), exactly one of them.
        if (!head.controllerId.empty()) { if (!head.programId.empty()) add("EDIT_HEAD_REFERENCE", p + ".programId"); }
        else if (isBlank(head.programId)) add("INVALID_ID", p + ".programId");
        if (head.permittedGroup && (head.permittedGroup < 0 || head.controllerId.empty() || head.permittedGroup == head.groupNumber)) // PERMITTED_TURNS §2
            add("INVALID_PERMITTED_GROUP", p + ".permittedGroup");
        if (!std::isfinite(head.turnOnRed) || head.turnOnRed < 0 || head.turnOnRed > kMaxTurnOnRedGap) add("INVALID_TURN_ON_RED", p + ".turnOnRed");
        if (!std::isfinite(head.position) || head.position < 0 || (length>=0 && head.position > length))
            add("INVALID_POSITION", p + ".position");
    }
    for (std::size_t i = 0; i < network.detectors.size(); ++i) { // SIGNAL_ACTUATION §10.3
        const auto& d = network.detectors[i];
        const auto p = "detectors[" + std::to_string(i) + "]";
        id(d.id, p + ".id");
        const double length=placeLength(d.lane,d.connectorId,p);
        if (!std::isfinite(d.position) || d.position < 0) add("INVALID_POSITION", p + ".position");
        else if (!std::isfinite(d.length) || d.length <= 0 || (length>=0 && d.position + d.length > length + detectorTolerance))
            add("INVALID_POSITION", p + ".length");
        if (!std::isfinite(d.delay) || d.delay < 0) add("INVALID_SIGNAL_TIMING", p + ".delay"); // its grid needs a time step: signal_control.cpp
    }
    // M3.2.2: authored controls. Structural only; what cannot run yet is a runtime issue.
    for (auto& issue : rightOfWayStructuralIssues(network)) issues.push_back(std::move(issue));
    for (auto& issue : travelTimeSectionIssues(network)) issues.push_back(std::move(issue)); // M5.4
    for (auto& issue : nodeIssues(network)) issues.push_back(std::move(issue)); // S0 (NODES §2)
    for (auto& issue : streetSegmentIssues(network)) issues.push_back(std::move(issue)); // S3.3 (STREET_SEGMENTS §3)
    for (auto& issue : coarseNodeIssues(network)) issues.push_back(std::move(issue)); // S3.6a (STREET_SEGMENTS §6)
    return issues;
}
void assertValidNetwork(const Network& network) {
    auto issues = validateNetwork(network);
    if (!issues.empty()) throw ValidationError(std::move(issues));
}
}
