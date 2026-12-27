#include "canvas.hpp"
#include "../model/network/path_owner.hpp"
#include <string_view>
#include <unordered_set>
namespace multra {
namespace {
// A Connector whose Link is gone still has to compare equal to itself from one frame to the
// next, so a missing Link is a value like any other rather than a special case.
const Link kNoLink{};
const Link& linkOf(const Network& network,const std::string& id,std::size_t& at) {
    if(at<network.links.size() && network.links[at].id==id)return network.links[at];
    for(at=0;at<network.links.size();++at)if(network.links[at].id==id)return network.links[at];
    return kNoLink;
}
}
EditorCanvas::CachedConnector& EditorCanvas::connectorEntry(const Connector& c) const {
    const auto& network=document_->network;
    auto& entry=connectorCache_[c.id];
    const Link& from=linkOf(network,c.from.linkId,entry.fromAt);
    const Link& to=linkOf(network,c.to.linkId,entry.toAt);
    if(entry.connector==c && entry.side==network.drivingSide && entry.from==from && entry.to==to)
        return entry;
    entry={c,from,to,network.drivingSide,{},{},{},{},entry.fromAt,entry.toAt,{}};
    return entry;
}
// Deleted Connectors would otherwise keep their entries for the life of the window. This is the
// ONLY place an entry is erased, and redraw() calls it before it draws anything: callers hold
// references into the map across several cached calls, and an erase in the middle of a frame
// would dangle one. std::map nodes are stable, so inserting during a frame is safe.
void EditorCanvas::pruneConnectorCache() {
    if(!document_)  { connectorCache_.clear(); return; }
    std::unordered_set<std::string_view> live;
    for(const auto& c:document_->network.connectors)live.insert(c.id);
    std::erase_if(connectorCache_,[&](const auto& entry){return !live.contains(entry.first);});
}
const std::vector<ConnectorPath>& EditorCanvas::cachedPaths(const Connector& c) const {
    auto& entry=connectorEntry(c);
    // connectorPaths throws on a range that no longer fits its Link, and every caller already
    // handles that. Filling the optional only on success keeps a failed frame from caching an
    // answer, and leaves the next frame to throw identically.
    if(!entry.paths)entry.paths=connectorPaths(document_->network,c);
    return *entry.paths;
}
const std::vector<std::vector<Point>>& EditorCanvas::cachedBoundaries(const Connector& c) const {
    auto& entry=connectorEntry(c);
    if(!entry.boundaries)entry.boundaries=connectorBoundaries(document_->network,c);
    return *entry.boundaries;
}
std::optional<RoadCrossbar> EditorCanvas::cachedHeadBar(const NetworkSignalHead& head) const {
    const auto& network=document_->network;
    if(!head.connectorId.empty())for(const auto& c:network.connectors)if(connectorMayOwnPath(c,head.connectorId)) {
        auto& heads=connectorEntry(c).heads;
        const auto at=heads.find(head.id);
        if(at!=heads.end() && at->second.first==head)return at->second.second;
        return heads.insert_or_assign(head.id,std::pair{head,signalCrossbar(network,head)}).first->second.second;
    }
    return signalCrossbar(network,head); // on a Link lane: one Link, measured cheaply
}
const std::vector<ConflictGroup>& EditorCanvas::measuredConflictGroups() {
    const auto& n=document_->network;
    if(!conflictGroupKey_ || conflictGroupKey_->side!=n.drivingSide || conflictGroupKey_->connectors!=n.connectors || conflictGroupKey_->links!=n.links ||
       conflictGroupKey_->areas!=n.rightOfWay.conflictAreas || conflictGroupKey_->automatic!=automatic_) {
        conflictGroups_=conflictGroups(n,automatic_);
        conflictGroupKey_=ConflictGroupKey{n.links,n.connectors,n.drivingSide,n.rightOfWay.conflictAreas,automatic_};
    }
    return conflictGroups_;
}
const ConnectorSurface& EditorCanvas::cachedSurface(const Connector& c) const {
    auto& entry=connectorEntry(c);
    if(!entry.surface)entry.surface=connectorSurface(document_->network,c);
    return *entry.surface;
}
const ConnectorLaneWidths& EditorCanvas::cachedLaneWidths(const Connector& c) const {
    auto& entry=connectorEntry(c);
    if(!entry.widths)entry.widths=connectorLaneWidths(document_->network,c);
    return *entry.widths;
}
}
