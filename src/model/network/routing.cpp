#include "network.hpp"
#include "network_internal.hpp"
#include <algorithm>
#include <cmath>
#include <deque>
#include <optional>
#include <stdexcept>

namespace multra {
ConnectorPathTable::ConnectorPathTable(const Network& network)
    : network_(network), paths_(network.connectors.size()) {
    for (const auto& c : network.connectors) leaving_[c.from.linkId].push_back(&c);
}
const std::vector<const Connector*>& ConnectorPathTable::leaving(const std::string& linkId) const {
    static const std::vector<const Connector*> none;
    const auto at = leaving_.find(linkId);
    return at == leaving_.end() ? none : at->second;
}
const std::vector<ConnectorPath>& ConnectorPathTable::at(std::size_t index) const {
    auto& slot = paths_.at(index);
    if (!slot) {
        slot.emplace();
        try { *slot = connectorPaths(network_, network_.connectors[index]); } catch (const std::exception&) {}
    }
    return *slot;
}
const std::vector<ConnectorPath>& ConnectorPathTable::of(const Connector& connector) const {
    const auto* first = network_.connectors.data();
    if (&connector < first || &connector >= first + network_.connectors.size())
        throw std::logic_error("ConnectorPathTable: a Connector of another Network");
    return at(static_cast<std::size_t>(&connector - first));
}
namespace {
// What an author names in a route: Links and Connectors, never a lane and never a path. A
// Connector's lane count is a drawing decision the author keeps changing, so a route that named
// one would stop meaning anything the moment the Connector was narrowed.
struct RouteObject {
    std::string id; std::vector<std::string> next;
    // D795: where a Connector leaves its Link and arrives on the next (stations along each), and a
    // Link's length, so a route never takes a Connector behind the vehicle and passes a Link twice
    // only over stretches it has not driven.
    bool connector{}; std::string fromLink; double depart{}, arrive{}, length{};
};
std::vector<RouteObject> routeObjects(const Network& network, const ConnectorPathTable& table) {
    std::vector<RouteObject> objects;
    for (const auto& link : network.links) objects.push_back({link.id, {}, false, {}, 0, 0, polylineLength(link.geometry)});
    for (const auto& connector : network.connectors) {
        double length = 0;
        for (const auto& link : network.links) if (link.id == connector.from.linkId) length = polylineLength(link.geometry);
        objects.push_back({connector.id, {}, true, connector.from.linkId, connector.from.station.value_or(length),
                           connector.to.station.value_or(0.0), 0});
    }
    const auto add = [&](const std::string& from, const std::string& to) {
        for (auto& object : objects) if (object.id == from)
            if (std::find(object.next.begin(), object.next.end(), to) == object.next.end())
                object.next.push_back(to);
    };
    // Two Links are joined only through a Connector, which is the whole point of the object:
    // Vissim's Link is one carriageway and every turn between two of them is a Connector.
    for (const auto& connector : network.connectors) {
        for (const auto& path : table.of(connector)) {
            add(path.from.linkId, connector.id);
            add(connector.id, path.to.linkId);
        }
    }
    return objects;
}
const RouteObject* objectById(const std::vector<RouteObject>& objects, const std::string& id) {
    const RouteObject* found = nullptr;
    for (const auto& object : objects) if (object.id == id) found = &object; // the last match, as before
    return found;
}
// D795: the stretch [entry, exit] of each pass the route makes over `linkId`. A pass enters where
// the Connector before it arrives (the start for the route's first object) and leaves where the
// Connector after it departs; one still open (the tail) leaves at the Link's end for now.
struct Pass { double entry{}, exit{}; };
std::vector<Pass> passesOver(const std::vector<RouteObject>& objects, const std::vector<std::string>& authored,
                             const std::string& linkId) {
    std::vector<Pass> passes;
    const auto* link = objectById(objects, linkId);
    for (std::size_t i = 0; i < authored.size(); ++i) {
        if (authored[i] != linkId) continue;
        Pass pass{0, link ? link->length : 0};
        if (i > 0) if (const auto* before = objectById(objects, authored[i - 1]); before && before->connector) pass.entry = before->arrive;
        if (i + 1 < authored.size()) if (const auto* after = objectById(objects, authored[i + 1]); after && after->connector) pass.exit = after->depart;
        passes.push_back(pass);
    }
    return passes;
}
constexpr double kStationTolerance = 1e-6;
bool overlaps(const Pass& a, const Pass& b) {
    return a.entry < b.exit - kStationTolerance && b.entry < a.exit - kStationTolerance;
}
std::vector<std::string> continuations(const std::vector<RouteObject>& objects,
                                       const std::vector<std::string>& authored) {
    std::vector<std::string> result;
    // The tail's object, found once rather than per candidate: that rescan was 43 % of validating
    // the M2.6 study template. The last match wins, as it did when each candidate rescanned.
    const RouteObject* tail = authored.empty() ? nullptr : objectById(objects, authored.back());
    // D795: the tail Link's passes; the last is the one the vehicle is on.
    std::vector<Pass> passes;
    if (tail && !tail->connector) passes = passesOver(objects, authored, tail->id);
    for (const auto& object : objects) {
        // An empty route may start anywhere; otherwise only where the tail leads.
        const bool allowed = authored.empty()
            || (tail && std::find(tail->next.begin(), tail->next.end(), object.id) != tail->next.end());
        if (!allowed) continue;
        const bool seen = std::find(authored.begin(), authored.end(), object.id) != authored.end();
        if (object.connector) {
            // A Connector is never passed twice, and one leaving behind the vehicle is not a way on.
            if (seen) continue;
            if (!passes.empty()) {
                Pass on = passes.back(); on.exit = object.depart;
                if (on.exit < on.entry - kStationTolerance) continue;
                if (std::any_of(passes.begin(), passes.end() - 1, [&](const Pass& p) { return overlaps(p, on); })) continue;
            }
        } else if (seen) {
            // D795: a Link again, entered where no earlier pass ran. The Connector it leaves by is
            // checked on the next step, so the new pass must also end before an earlier one starts.
            if (!tail || !tail->connector) continue;
            const Pass from{tail->arrive, tail->arrive};
            const auto earlier = passesOver(objects, authored, object.id);
            if (std::any_of(earlier.begin(), earlier.end(), [&](const Pass& p) {
                    return from.entry > p.entry - kStationTolerance && from.entry < p.exit - kStationTolerance; })) continue;
        }
        result.push_back(object.id);
    }
    return result;
}
const Connector* connectorById(const Network& network, const std::string& id) {
    for (const auto& connector : network.connectors) if (connector.id == id) return &connector;
    return nullptr;
}
const Link* linkById(const Network& network, const std::string& id) {
    for (const auto& link : network.links) if (link.id == id) return &link;
    return nullptr;
}
}
std::vector<std::string> routeContinuations(const Network& network,
                                            const std::vector<std::string>& authored) {
    return continuations(routeObjects(network, ConnectorPathTable(network)), authored);
}
std::vector<std::string> routeChainTo(const Network& network,
                                      const std::vector<std::string>& authored,
                                      const std::string& target) {
    if (target.empty()) return {};
    const auto objects = routeObjects(network, ConnectorPathTable(network));
    // Breadth first over the same continuation rule, so the shortest chain wins and a longer
    // detour never hides it. Bounded: one click must not walk a large network forever.
    constexpr std::size_t kMaxChain = 20;
    std::deque<std::vector<std::string>> level{{}};
    for (std::size_t depth = 0; depth < kMaxChain && !level.empty(); ++depth) {
        std::deque<std::vector<std::string>> next;
        std::vector<std::string> found;
        for (const auto& chain : level) {
            auto path = authored; path.insert(path.end(), chain.begin(), chain.end());
            for (const auto& candidate : continuations(objects, path)) {
                auto extended = chain; extended.push_back(candidate);
                // D798: a Link passed a second time may be the destination too; the route then
                // stops before the stretch its first pass drove (expandRouteSegments).
                if (candidate != target) { next.push_back(std::move(extended)); continue; }
                // Two ways to reach the target at the same depth is an ambiguity only the author
                // can settle, by clicking an intermediate object. Guessing one of them would
                // author a route they never chose.
                if (!found.empty() && found != extended) return {};
                found = std::move(extended);
            }
        }
        if (!found.empty()) return found;
        level = std::move(next);
    }
    return {};
}
std::vector<std::vector<std::string>> routeShortestChains(const Network& network, const std::string& from,
                                                          const std::string& target) {
    return routeShortestChains(network, ConnectorPathTable(network), from, target);
}
std::vector<std::vector<std::string>> routeShortestChains(const Network& network, const ConnectorPathTable& table,
                                                          const std::string& from, const std::string& target) {
    // The object graph is built once per search: rebuilding it per chain, through
    // routeContinuations, was 9% of an M2.6 Run.
    const auto objects = routeObjects(network, table);
    const auto locate = [&](const std::string& id) {
        return static_cast<std::size_t>(std::find_if(objects.begin(), objects.end(),
            [&](const auto& x) { return x.id == id; }) - objects.begin());
    };
    const auto source = locate(from), sink = locate(target), missing = objects.size();
    if (source == missing || sink == missing) return {};
    std::vector<std::vector<std::size_t>> next(objects.size()), previous(objects.size());
    for (std::size_t i = 0; i < objects.size(); ++i) {
        for (const auto& id : objects[i].next) {
            const auto j = locate(id); if (j != missing) next[i].push_back(j);
        }
        std::sort(next[i].begin(), next[i].end()); // legacy continuation order
    }
    std::vector<std::size_t> distance(objects.size(), missing);
    distance[source] = 0;
    std::deque<std::size_t> queue{source};
    while (!queue.empty()) {
        const auto i = queue.front(); queue.pop_front();
        for (const auto j : next[i]) {
            if (distance[j] == missing) { distance[j] = distance[i] + 1; queue.push_back(j); }
            if (distance[j] == distance[i] + 1) previous[j].push_back(i);
        }
    }
    if (distance[sink] == missing) return {};
    // Keep only shortest-path edges that can reach the sink. No arbitrary path-depth cutoff.
    std::vector<bool> reaches(objects.size()); reaches[sink] = true; queue.push_back(sink);
    while (!queue.empty()) {
        const auto j = queue.front(); queue.pop_front();
        for (const auto i : previous[j]) if (!reaches[i]) { reaches[i] = true; queue.push_back(i); }
    }
    for (std::size_t i = 0; i < next.size(); ++i)
        std::erase_if(next[i], [&](auto j) { return !reaches[j] || distance[j] != distance[i] + 1; });
    std::vector<std::vector<std::string>> result;
    std::vector<std::size_t> path{source}, cursor{0};
    while (!path.empty()) {
        const auto i = path.back();
        if (i == sink) {
            if (result.size() == 4096) throw std::length_error("ROUTE_SEARCH_LIMIT: more than 4096 shortest paths");
            std::vector<std::string> chain;
            for (const auto j : path) chain.push_back(objects[j].id);
            result.push_back(std::move(chain));
        } else if (cursor.back() < next[i].size()) {
            const auto j = next[i][cursor.back()++]; path.push_back(j); cursor.push_back(0); continue;
        }
        path.pop_back(); cursor.pop_back();
    }
    return result;
}
std::vector<FamilyChain> routeLaneFamily(const Network& network, const std::vector<std::string>& objectIds,
                                         std::vector<std::string>* ambiguous) {
    if (objectIds.empty()) return {};
    return routeLaneFamily(network, ConnectorPathTable(network), objectIds, ambiguous);
}
std::vector<FamilyChain> routeLaneFamily(const Network& network, const ConnectorPathTable& table,
                                         const std::vector<std::string>& objectIds,
                                         std::vector<std::string>* ambiguous, bool joining) {
    if (objectIds.empty()) return {};
    // A chain in progress: the lane-level ids so far, where the vehicle currently is, the lane it
    // started on, and whether it has stopped on a lane the next object does not leave (M3.2.8b).
    // D459: a joining chain starts on a later Link's lane that no chain enters (lane npos), and
    // `visited` lists each Link lane a chain covers, by Link id, lane index and route step (D812).
    struct Chain { std::vector<std::string> ids; LaneReference at; bool onConnector{}; std::size_t lane{}; bool stub{};
                   bool joined{}; std::vector<LaneVisit> visited; };
    const auto laneIndex = [&](const std::string& linkId, const std::string& laneId) {
        if (const auto* l = linkById(network, linkId))
            for (std::size_t k = 0; k < l->lanes.size(); ++k) if (l->lanes[k].id == laneId) return k;
        return std::size_t(-1);
    };
    std::vector<Chain> chains;
    const auto* firstLink = linkById(network, objectIds.front());
    const auto pathsOf = [&](const Connector& connector) -> const std::vector<ConnectorPath>& { return table.of(connector); };
    // The route covers EVERY lane of the Link it starts on. That is the authored meaning: a
    // routing decision belongs to the carriageway, not to one lane of it.
    if (firstLink) {
        for (std::size_t k = 0; k < firstLink->lanes.size(); ++k)
            chains.push_back({{firstLink->lanes[k].id}, {firstLink->id, firstLink->lanes[k].id}, false, k, false, false, {{firstLink->id, k, 0}}});
    } else if (const auto* connector = connectorById(network, objectIds.front())) {
        const auto paths = pathsOf(*connector);
        for (std::size_t k = 0; k < paths.size(); ++k) chains.push_back({{paths[k].id}, paths[k].to, true, k});
    } else return {};
    // A chain on a lane that the next object does not leave stops there as a stub, when the route
    // starts on a Link: its vehicles change lanes to a chain that goes on (contract §2). On a
    // Connector, or at an ambiguous step, it is dropped as it always was.
    const auto stop = [&](std::vector<Chain>& carried, Chain& chain) {
        if (firstLink && !chain.onConnector) { chain.stub = true; carried.push_back(std::move(chain)); }
    };
    for (std::size_t i = 1; i < objectIds.size(); ++i) {
        std::vector<Chain> carried;
        for (auto& chain : chains) {
            if (chain.stub) { carried.push_back(std::move(chain)); continue; }
            if (const auto* connector = connectorById(network, objectIds[i])) {
                // A lane with no path onward contributes no full chain. The route itself is
                // untouched: narrowing a Connector changes how many lanes reach its end, nothing else.
                if (chain.onConnector) continue;
                bool found = false;
                for (const auto& path : pathsOf(*connector)) if (path.from.laneId == chain.at.laneId) {
                    auto ids = chain.ids; ids.push_back(path.id);
                    carried.push_back({std::move(ids), path.to, true, chain.lane, false, chain.joined, chain.visited});
                    found = true;
                    // One path may leave a given lane; the first is the one drawn. A decision's
                    // chain (joining false) cannot change lanes on a later Link, so it tries every
                    // path and the first that reaches the end is kept below (D501).
                    if (joining) break;
                }
                if (!found) stop(carried, chain);
            } else if (const auto* link = linkById(network, objectIds[i])) {
                if (chain.onConnector) {
                    if (chain.at.linkId != link->id) continue;
                    auto ids = chain.ids; ids.push_back(chain.at.laneId);
                    auto visited = chain.visited; visited.push_back({link->id, laneIndex(link->id, chain.at.laneId), i});
                    carried.push_back({std::move(ids), chain.at, false, chain.lane, false, chain.joined, std::move(visited)});
                    continue;
                }
                // Two Links named one after the other: the Connector between them is implied,
                // and each lane finds its own. That is what lets a Link be split -- the split
                // makes one bridging Connector per lane, and no single one of them could stand
                // in a route. Ambiguity is refused rather than guessed: where two Connectors
                // serve the same lane pair, the author has to name the one they mean.
                std::optional<ConnectorPath> bridge;
                bool twoWays = false;
                for (const auto* leaving : table.leaving(chain.at.linkId)) {
                    const auto& connector = *leaving;
                    if (connector.to.linkId != link->id) continue;
                    const auto& paths = pathsOf(connector);
                    std::optional<ConnectorLaneWidths> widths;
                    if (!paths.empty() && connector.generated && connector.fromLaneCount == 1 && connector.toLaneCount == 2)
                        widths = connectorLaneWidths(network,connector);
                    for (std::size_t p = 0; p < paths.size(); ++p) {
                        const auto& path = paths[p];
                        // J2: only addTurnPocket's generated 1->2 taper continues along its
                        // ordinary lane. Hand-drawn widenings and separate ordinary bridges
                        // keep their ambiguity and require an authored choice.
                        if (widths && widths->source[p] == 0) continue;
                        if (path.from.laneId == chain.at.laneId && path.to.linkId == link->id) {
                            if (bridge && bridge->id != path.id) twoWays = true;
                            if (!bridge) bridge = path;
                        }
                    }
                }
                if (twoWays && ambiguous) ambiguous->push_back(chain.at.laneId);
                if (twoWays) continue;
                if (!bridge) { stop(carried, chain); continue; }
                auto ids = chain.ids; ids.push_back(bridge->id); ids.push_back(bridge->to.laneId);
                auto visited = chain.visited; visited.push_back({link->id, laneIndex(link->id, bridge->to.laneId), i});
                carried.push_back({std::move(ids), bridge->to, false, chain.lane, false, chain.joined, std::move(visited)});
            }
        }
        chains = std::move(carried);
        // D459: on a later Link, each lane no chain enters starts a joining chain there.
        if (const auto* link = joining && firstLink ? linkById(network, objectIds[i]) : nullptr)
            for (std::size_t k = 0; k < link->lanes.size(); ++k)
                if (std::none_of(chains.begin(), chains.end(), [&](const auto& c) {
                        return !c.stub && !c.onConnector && c.at.linkId == link->id && c.at.laneId == link->lanes[k].id; }))
                    chains.push_back({{link->lanes[k].id}, {link->id, link->lanes[k].id}, false, std::size_t(-1), false, true, {{link->id, k, i}}});
        if (std::all_of(chains.begin(), chains.end(), [](const auto& c) { return c.stub || c.joined; }) &&
            std::none_of(chains.begin(), chains.end(), [](const auto& c) { return c.joined; })) return {};
    }
    // A stub is kept only when a run of neighbouring lanes, each with a chain, leads from it to a
    // full chain on the first Link. Every chain covers that Link from its start, so each step of the
    // run is a change a vehicle can make there. Anything else could only wait at its dead end.
    std::vector<int> kind(firstLink ? firstLink->lanes.size() : 0, 0); // 0 none, 1 stub, 2 full
    if (firstLink) for (const auto& chain : chains) if (!chain.joined) kind[chain.lane] = std::max(kind[chain.lane], chain.stub ? 1 : 2);
    const auto reaches = [&](std::size_t k) {
        for (const std::ptrdiff_t step : {-1, 1})
            for (auto j = static_cast<std::ptrdiff_t>(k) + step; j >= 0 && j < static_cast<std::ptrdiff_t>(kind.size()); j += step) {
                if (kind[static_cast<std::size_t>(j)] == 0) break;
                if (kind[static_cast<std::size_t>(j)] == 2) return true;
            }
        return false;
    };
    // D459: failing that, a stub that stopped on a later Link is kept when a run of neighbouring
    // lanes of that Link, each covered by a chain, leads to a full chain on it. A joining chain is
    // kept only when such a run passes through it or ends on it.
    std::vector<char> keep(chains.size(), 0), used(chains.size(), 0);
    for (std::size_t c = 0; c < chains.size(); ++c) {
        auto& chain = chains[c];
        if (chain.joined) continue;
        if (!chain.stub || reaches(chain.lane)) { keep[c] = 1; continue; }
        if (!joining || chain.visited.empty() || chain.visited.back().step == 0) continue;
        const auto& [linkId, own, pass] = chain.visited.back();
        const auto* link = linkById(network, linkId);
        if (!link || own >= link->lanes.size()) continue;
        std::vector<std::ptrdiff_t> on(link->lanes.size(), -1); // the chain covering each lane, full first
        for (std::size_t d = 0; d < chains.size(); ++d)
            for (const auto& [l, k, p] : chains[d].visited)
                if (l == linkId && p == pass && k < on.size() && (on[k] < 0 || (chains[on[k]].stub && !chains[d].stub))) on[k] = static_cast<std::ptrdiff_t>(d);
        for (const std::ptrdiff_t step : {-1, 1}) {
            std::vector<std::size_t> run;
            for (auto j = static_cast<std::ptrdiff_t>(own) + step; j >= 0 && j < static_cast<std::ptrdiff_t>(on.size()); j += step) {
                const auto d = on[static_cast<std::size_t>(j)];
                if (d < 0) break;
                run.push_back(static_cast<std::size_t>(d));
                if (!chains[static_cast<std::size_t>(d)].stub) {
                    keep[c] = 1;
                    for (const auto r : run) used[r] = 1;
                    break;
                }
            }
            if (keep[c]) break;
        }
    }
    if (joining) { // D810: changes on successive Links (lane_family.cpp)
        std::vector<KeepChain> seen;
        for (const auto& chain : chains) seen.push_back({chain.stub, chain.joined, &chain.visited});
        keepSuccessiveChanges(network, seen, keep, used);
    }
    // D794 (owner, #172): vehicles that arrive on a later Link may use its other lanes too, as in
    // Vissim. A joining chain that reaches the route's end is kept when a run of neighbouring lanes,
    // each covered by a chain, leads from it to a full chain the route already drives on that Link;
    // the discretionary changes between full chains (D95) then let vehicles move onto it.
    if (joining) for (std::size_t c = 0; c < chains.size(); ++c) {
        const auto& chain = chains[c];
        if (!chain.joined || chain.stub || used[c] || chain.visited.empty()) continue;
        const auto& [linkId, own, pass] = chain.visited.front();
        const auto* link = linkById(network, linkId);
        if (!link || own >= link->lanes.size()) continue;
        std::vector<std::ptrdiff_t> on(link->lanes.size(), -1);
        for (std::size_t d = 0; d < chains.size(); ++d) {
            if (chains[d].stub || (chains[d].joined ? false : !keep[d])) continue;
            for (const auto& [l, k, p] : chains[d].visited)
                if (l == linkId && p == pass && k < on.size() && (on[k] < 0 || chains[on[k]].joined)) on[k] = static_cast<std::ptrdiff_t>(d);
        }
        for (const std::ptrdiff_t step : {-1, 1}) {
            std::vector<std::size_t> run{c};
            for (auto j = static_cast<std::ptrdiff_t>(own) + step; j >= 0 && j < static_cast<std::ptrdiff_t>(on.size()); j += step) {
                const auto d = on[static_cast<std::size_t>(j)];
                if (d < 0) break;
                if (!chains[static_cast<std::size_t>(d)].joined) { for (const auto r : run) used[r] = 1; break; }
                run.push_back(static_cast<std::size_t>(d));
            }
            if (used[c]) break;
        }
    }
    // D797 (owner, #174): a joining chain that stops before the route's end -- a lane vehicles may
    // use for a while and must leave again -- is kept when a run of neighbouring lanes leads from its
    // first Link to a full chain the route drives there (they move onto it by choice, D95) and from
    // the Link it stops on to a full chain there (they change back by §2's rule before its dead end).
    if (joining) for (std::size_t c = 0; c < chains.size(); ++c) {
        const auto& chain = chains[c];
        if (!chain.joined || !chain.stub || used[c] || chain.visited.empty()) continue;
        const auto runTo = [&](const LaneVisit& where, bool entering) {
            std::vector<std::size_t> found;
            const auto* link = linkById(network, where.link);
            if (!link || where.lane >= link->lanes.size()) return found;
            std::vector<std::ptrdiff_t> on(link->lanes.size(), -1);
            const auto full = [&](std::size_t d) { return !chains[d].stub && (chains[d].joined ? used[d] != 0 : keep[d] != 0) && (!entering || !chains[d].joined); };
            for (std::size_t d = 0; d < chains.size(); ++d) {
                if (d == c || (chains[d].joined && !used[d] && !chains[d].stub) || (!chains[d].joined && !keep[d])) continue;
                for (const auto& [l, k, p] : chains[d].visited)
                    if (l == where.link && p == where.step && k < on.size() && (on[k] < 0 || (!full(static_cast<std::size_t>(on[k])) && full(d)))) on[k] = static_cast<std::ptrdiff_t>(d);
            }
            for (const std::ptrdiff_t step : {-1, 1}) {
                std::vector<std::size_t> run;
                for (auto j = static_cast<std::ptrdiff_t>(where.lane) + step; j >= 0 && j < static_cast<std::ptrdiff_t>(on.size()); j += step) {
                    const auto d = on[static_cast<std::size_t>(j)];
                    if (d < 0 || (entering && !full(static_cast<std::size_t>(d)))) break; // a choice starts on a full chain
                    run.push_back(static_cast<std::size_t>(d));
                    if (full(static_cast<std::size_t>(d))) return run;
                }
            }
            return std::vector<std::size_t>{};
        };
        const auto in = runTo(chain.visited.front(), true), out = runTo(chain.visited.back(), false);
        if (in.empty() || out.empty()) continue;
        used[c] = 1;
        for (const auto r : in) if (chains[r].joined) used[r] = 1;
        for (const auto r : out) if (chains[r].joined) used[r] = 1;
    }
    // D501: still one chain per first-Link lane; of a lane's forks, the first full one, else its first stub.
    if (!joining && firstLink) {
        std::vector<std::ptrdiff_t> chosen(kind.size(), -1);
        for (std::size_t c = 0; c < chains.size(); ++c) {
            if (!keep[c]) continue;
            auto& best = chosen[chains[c].lane];
            if (best < 0 || (chains[static_cast<std::size_t>(best)].stub && !chains[c].stub)) best = static_cast<std::ptrdiff_t>(c);
        }
        for (std::size_t c = 0; c < chains.size(); ++c) keep[c] = chosen[chains[c].lane] == static_cast<std::ptrdiff_t>(c);
    }
    std::vector<FamilyChain> result, joined;
    for (std::size_t c = 0; c < chains.size(); ++c) {
        auto& chain = chains[c];
        if (!(chain.joined ? used[c] : keep[c])) continue;
        std::vector<std::size_t> steps;
        for (const auto& visit : chain.visited) steps.push_back(visit.step);
        (chain.joined ? joined : result).push_back({std::move(chain.ids), chain.lane, chain.stub, chain.joined, std::move(steps)});
    }
    if (std::none_of(result.begin(), result.end(), [](const auto& f) { return !f.stub; }) && joined.empty()) return {};
    for (auto& j : joined) result.push_back(std::move(j));
    return result;
}
std::vector<std::vector<std::string>> routeLaneChains(const Network& network,
                                                      const std::vector<std::string>& objectIds,
                                                      std::vector<std::string>* ambiguous) {
    std::vector<std::vector<std::string>> result;
    for (auto& chain : routeLaneFamily(network, objectIds, ambiguous))
        if (!chain.stub) result.push_back(std::move(chain.ids));
    return result;
}
std::vector<std::vector<std::string>> routeLaneChains(const Network& network, const ConnectorPathTable& table,
                                                      const std::vector<std::string>& objectIds, bool joining) {
    std::vector<std::vector<std::string>> result;
    for (auto& chain : routeLaneFamily(network, table, objectIds, nullptr, joining))
        if (!chain.stub) result.push_back(std::move(chain.ids));
    return result;
}
std::vector<Point> objectGeometry(const Network& network, const std::string& objectId) {
    if (const auto* link = linkById(network, objectId))
        try { return linkCentreline(*link, network.drivingSide); } catch (const std::exception&) { return {}; }
    if (const auto* connector = connectorById(network, objectId))
        try { return connectorCentreline(network, *connector); } catch (const std::exception&) { return {}; }
    return {};
}
}
