#include "routeless.hpp"
#include <algorithm>
#include <map>
#include <optional>
#include <set>

namespace multra {
namespace {
using Fixed = std::set<std::pair<std::string, std::size_t>>; // (family, lane on its decision Link)
// A destination's chain from `laneId`: full if the lane reaches it, else its stub; null if neither.
const FamilyChain* legFrom(const std::vector<std::vector<FamilyChain>>& families, const std::string& laneId, bool stub) {
    for (const auto& family : families)
        for (const auto& chain : family)
            if (chain.stub == stub && !chain.ids.empty() && chain.ids.front() == laneId) return &chain;
    return nullptr;
}
std::string familyName(const PlacedDecision& d, const PlacedDecision::Destination& destination) {
    if(d.position)return d.id+">route-"+std::to_string(&destination-d.destinations.data());
    const auto& objects = destination.chains.front();
    return d.id + ">" + (objects.empty() ? std::string{} : objects.back());
}
struct Walk {
    const Network& network;
    const ConnectorPathTable& table;
    const std::vector<PlacedDecision>& decisions;
    const std::vector<ConnectorPath>& paths; // every connector path in the drawing, in connector order
    std::string start;                       // the Link the walk enters on
    const Fixed& fixed;                      // D93 rule 4: downstream stubs not kept
    RoutelessResult result;
    bool stopped{};
    std::vector<FamilyTag> families;               // the families being walked (M3.2.8b, D93)
    bool joining{};                                // D809: walking a destination's joined chain
    std::vector<std::size_t> steps;                // D812: the entry leg's route steps, while walking it
    std::map<std::string, std::string> decisionOf; // family -> its decision's path
    const Link* link(const std::string& id) const {
        for (const auto& l : network.links) if (l.id == id) return &l;
        return nullptr;
    }
    const ConnectorPath* path(const std::string& id) const {
        for (const auto& p : paths) if (p.id == id) return &p;
        return nullptr;
    }
    std::string linkOfLane(const std::string& laneId) const {
        for (const auto& l : network.links) for (const auto& ln : l.lanes) if (ln.id == laneId) return l.id;
        return {};
    }
    const PlacedDecision* decisionOn(const std::string& linkId) const {
        for (const auto& d : decisions) if (d.linkId == linkId) return &d;
        return nullptr;
    }
    void finish(std::vector<std::string> chain, std::size_t lane, double share, bool stub = false) {
        if (result.chains.size() >= kMaxRoutelessPaths) {
            if (!stopped) result.issues.push_back({"ROUTELESS_TOO_MANY_PATHS", {}});
            stopped = true; return;
        }
        result.chains.push_back({std::move(chain), lane, share, stub, families, joining, steps});
    }
    void cycle() {
        if (std::none_of(result.issues.begin(), result.issues.end(), [](const auto& i) { return i.code == "ROUTELESS_CYCLE"; }))
            result.issues.push_back({"ROUTELESS_CYCLE", {}});
    }
    // The vehicle is on `laneId` of `linkId`, having arrived at `arrived` (absent: the lane
    // start). `entered` is true when it has just come onto the Link, which is where a placed
    // decision acts (its station along the Link is not modelled, M2.1).
    void at(std::vector<std::string> chain, const std::string& linkId, const std::string& laneId,
            std::optional<double> arrived, bool entered, std::size_t lane, double share) {
        if (stopped) return;
        if (entered) if (const auto* d = decisionOn(linkId)) if ((!d->position || !arrived || *arrived<=*d->position) && decide(*d, chain, laneId, lane, share)) return;
        free(std::move(chain), laneId, arrived, lane, share);
    }
    // D93 (contract §2, "Downstream routing decisions"): a decision past the entry Link draws
    // among the destinations the arrival lane serves -- with its full chain, or with a stub its
    // vehicles change lanes from on this Link -- by relative flow, as an entry decision does.
    bool decideDownstream(const PlacedDecision& d, const std::vector<std::string>& chain, const std::string& laneId,
                          std::size_t lane, double share) {
        const auto* on = link(d.linkId);
        std::size_t k = 0;
        while (on && k < on->lanes.size() && on->lanes[k].id != laneId) ++k;
        struct Leg { FamilyChain chain; double weight; std::string name; };
        std::vector<Leg> legs;
        double sum = 0;
        for (const auto& destination : d.destinations) {
            std::vector<std::vector<FamilyChain>> family;
            for (const auto& objects : destination.chains) family.push_back(routeLaneFamily(network, table, objects, nullptr, false));
            const auto name = familyName(d, destination);
            decisionOf[name] = d.path;
            const auto* leg = legFrom(family, laneId, false);
            if (!leg && !fixed.contains({name, k})) leg = legFrom(family, laneId, true);
            if (leg) { legs.push_back({*leg, destination.weight, name}); sum += destination.weight; }
        }
        if (legs.empty() || !(sum > 0)) {
            if (std::none_of(result.advisories.begin(), result.advisories.end(),
                             [&](const auto& i) { return i.path == d.path; }))
                result.advisories.push_back({"ROUTING_DECISION_LANE_UNSERVED", d.path});
            return false; // it carries on as if the decision were not there
        }
        for (const auto& leg : legs) {
            families.push_back({leg.name, d.linkId, k});
            const double each = share * leg.weight / sum;
            if (!leg.chain.stub) follow(chain, leg.chain.ids, d.linkId, lane, each);
            else {
                auto stub = chain;
                bool looped = false;
                for (std::size_t i = 1; i < leg.chain.ids.size() && !looped; ++i) {
                    looped = std::find(chain.begin(), chain.end(), leg.chain.ids[i]) != chain.end(); // D814
                    stub.push_back(leg.chain.ids[i]);
                }
                if (looped) cycle(); else finish(std::move(stub), lane, each, true);
            }
            families.pop_back();
        }
        return true;
    }
    bool decide(const PlacedDecision& d, const std::vector<std::string>& chain, const std::string& laneId,
                std::size_t lane, double share) {
        if (d.linkId != start) return decideDownstream(d, chain, laneId, lane, share);
        // On the entry Link, reached only when entryDecision served nothing: only the
        // destinations this lane can reach, as before M3.2.8b.
        std::vector<std::pair<std::vector<std::string>, double>> legs;
        double sum = 0;
        for (const auto& destination : d.destinations) {
            bool served = false;
            for (const auto& objects : destination.chains) {
                for (auto& leg : routeLaneChains(network, table, objects, false))
                    if (!leg.empty() && leg.front() == laneId) {
                        legs.push_back({std::move(leg), destination.weight}); sum += destination.weight; served = true; break;
                    }
                if (served) break;
            }
        }
        if (legs.empty() || !(sum > 0)) {
            if (std::none_of(result.advisories.begin(), result.advisories.end(),
                             [&](const auto& i) { return i.path == d.path; }))
                result.advisories.push_back({"ROUTING_DECISION_LANE_UNSERVED", d.path});
            return false; // it carries on as if the decision were not there
        }
        for (auto& [leg, weight] : legs) follow(chain, leg, d.linkId, lane, share * weight / sum);
        return true;
    }
    // Drive a decision's leg to its destination, then carry on without a route from there.
    void follow(std::vector<std::string> chain, const std::vector<std::string>& leg, const std::string& decisionLink,
                std::size_t lane, double share) {
        // D814: only a lane walked before the leg is a cycle; the leg is the route's own finite chain,
        // which may pass a lane twice (D795).
        const auto before = static_cast<std::ptrdiff_t>(chain.size());
        for (std::size_t k = 1; k < leg.size(); ++k) {
            if (std::find(chain.begin(), chain.begin() + before, leg[k]) != chain.begin() + before) { cycle(); return; }
            chain.push_back(leg[k]);
        }
        // The leg ends on a lane of the destination Link; where it arrived is the arriving path's.
        std::optional<double> arrived;
        std::string arrivedLink = decisionLink;
        if (leg.size() >= 2) if (const auto* p = path(leg[leg.size() - 2])) { arrived = p->to.station; arrivedLink = p->to.linkId; }
        at(std::move(chain), arrivedLink, leg.back(), arrived, leg.size() >= 2, lane, share);
    }
    // The entry Link carries the decision: each destination's share goes equally to every lane of
    // the Link. A lane that reaches it takes its full chain; one that does not takes the stub its
    // vehicles change lanes from (M3.2.8b). A lane with neither -- no neighbouring chain leads to a
    // full one -- takes no share, as before.
    bool entryDecision(const Link& start) {
        const auto* d = decisionOn(start.id);
        if (!d) return false;
        struct Leg { std::size_t lane; FamilyChain chain; };
        struct Served { double weight; std::string family; std::vector<Leg> legs; std::vector<FamilyChain> joined; };
        std::vector<Served> served;
        double sum = 0;
        for (const auto& destination : d->destinations) {
            Served s{destination.weight, familyName(*d, destination), {}};
            std::vector<std::vector<FamilyChain>> family;
            const auto legs = [&](bool joining) {
                family.clear();
                for (const auto& objects : destination.chains) family.push_back(routeLaneFamily(network, table, objects, nullptr, joining));
                for (std::size_t k = 0; k < start.lanes.size(); ++k) {
                    const auto* leg = legFrom(family, start.lanes[k].id, false);
                    if (!leg) leg = legFrom(family, start.lanes[k].id, true);
                    if (leg) s.legs.push_back({k, *leg});
                }
            };
            legs(false);
            // D809: no lane served without a change on a later Link -- then with the joined chains (D459),
            // as a route on an input is: its vehicles change lanes there.
            if (s.legs.empty()) legs(true);
            // D580: "serving" entry lanes -- where some lane reaches the destination, its stubs take nothing.
            if (d->serving && std::any_of(s.legs.begin(), s.legs.end(), [](const Leg& l) { return !l.chain.stub; }))
                std::erase_if(s.legs, [](const Leg& l) { return l.chain.stub; });
            // The joined chains of the family the legs came from.
            for (const auto& f : family)
                if (!s.legs.empty() && std::any_of(f.begin(), f.end(), [&](const auto& c) { return c.ids == s.legs.front().chain.ids; })) {
                    for (const auto& c : f) if (c.joined) s.joined.push_back(c);
                    break;
                }
            if (!s.legs.empty() && destination.weight > 0) { sum += destination.weight; served.push_back(std::move(s)); }
            // D501: objects that connect while no lane path does. Named, never dropped in silence.
            else if (s.legs.empty() && destination.weight > 0 &&
                     std::none_of(result.advisories.begin(), result.advisories.end(), [&](const auto& i) {
                         return i.code == "ROUTING_DECISION_UNREACHABLE" && i.path == d->path; }))
                result.advisories.push_back({"ROUTING_DECISION_UNREACHABLE", d->path});
        }
        if (!(sum > 0)) return false;
        result.byDestination = true;
        for (const auto& s : served) {
            for (const auto& leg : s.legs) {
                families.push_back({s.family, start.id, leg.lane});
                const double share = s.weight / sum / static_cast<double>(s.legs.size());
                steps = leg.chain.steps;
                if (leg.chain.stub) finish(leg.chain.ids, leg.lane, share, true);
                else follow({start.lanes[leg.lane].id}, leg.chain.ids, start.id, leg.lane, share);
                families.pop_back();
            }
            // D809: each joined chain is a path of the family with no share of its own.
            families.push_back({s.family, start.id, std::size_t(-1)});
            joining = true;
            for (const auto& chain : s.joined) {
                steps = chain.steps;
                if (chain.stub) finish(chain.ids, std::size_t(-1), 0, true);
                else follow({chain.ids.front()}, chain.ids, linkOfLane(chain.ids.front()), std::size_t(-1), 0);
            }
            joining = false; steps.clear();
            families.pop_back();
        }
        return true;
    }
    void free(std::vector<std::string> chain, const std::string& laneId, std::optional<double> arrived,
              std::size_t lane, double share) {
        const auto out = routelessWaysOut(network, paths, laneId, arrived);
        if (out.empty()) { finish(std::move(chain), lane, share); return; }
        const double each = share / static_cast<double>(out.size());
        for (const auto* p : out) {
            if (std::find(chain.begin(), chain.end(), p->to.laneId) != chain.end()) { cycle(); continue; }
            auto next = chain; next.push_back(p->id); next.push_back(p->to.laneId);
            at(std::move(next), p->to.linkId, p->to.laneId, p->to.station, true, lane, each);
        }
    }
};
// D93 rule 4: a downstream stub is kept only when a run of adjacent lanes of its decision Link,
// each with a path of its family, leads from its lane to one with a full path of the family.
Fixed unkeptStubs(const RoutelessResult& r, const std::string& start) {
    std::map<std::string, std::pair<std::set<std::size_t>, std::set<std::size_t>>> lanes; // any, full
    for (const auto& c : r.chains)
        for (std::size_t i = 0; i < c.families.size(); ++i) {
            const auto& tag = c.families[i];
            if (tag.linkId == start) continue;
            lanes[tag.name].first.insert(tag.lane);
            if (!(c.stub && i + 1 == c.families.size())) lanes[tag.name].second.insert(tag.lane);
        }
    Fixed unkept;
    for (const auto& c : r.chains) {
        if (!c.stub || c.families.empty() || c.families.back().linkId == start) continue;
        const auto& tag = c.families.back();
        const auto& [any, full] = lanes[tag.name];
        bool kept = false;
        for (std::size_t k = tag.lane; !kept && any.contains(k); ++k) kept = full.contains(k);
        for (std::size_t k = tag.lane; !kept && k > 0 && any.contains(k - 1); --k) kept = full.contains(k - 1);
        if (!kept) unkept.insert({tag.name, tag.lane});
    }
    return unkept;
}
}
std::vector<const ConnectorPath*> routelessWaysOut(const Network& network, const std::vector<ConnectorPath>& paths,
                                                   const std::string& laneId, std::optional<double> arrived) {
    // D822 (Vissim, D821): the vehicle takes the first Connector path it reaches along its lane;
    // paths leaving at the same station share equally (owner). With none, it leaves the network
    // at the lane end.
    double end = 0;
    for (const auto& l : network.links)
        for (const auto& ln : l.lanes) if (ln.id == laneId) end = polylineLength(l.geometry);
    // D44: a path leaving within kRoutelessStubLength of the end leaves "from the end".
    const auto station = [&](const ConnectorPath& p) {
        return !p.from.station || *p.from.station >= end - kRoutelessStubLength ? end : *p.from.station;
    };
    // A way out upstream of where the vehicle came onto the lane is behind it.
    const auto behind = [&](const ConnectorPath& p) { return p.from.station && arrived && *p.from.station < *arrived - 1e-9; };
    std::optional<double> first;
    for (const auto& p : paths)
        if (p.from.laneId == laneId && !behind(p) && (!first || station(p) < *first)) first = station(p);
    std::vector<const ConnectorPath*> out;
    for (const auto& p : paths)
        if (p.from.laneId == laneId && !behind(p) && station(p) <= *first + 1e-9) out.push_back(&p);
    return out;
}
RoutelessResult routelessFrom(const Network& network, const ConnectorPathTable& table, const std::string& laneId,
                              double arrived) {
    std::vector<ConnectorPath> paths;
    for (std::size_t c = 0; c < network.connectors.size(); ++c)
        paths.insert(paths.end(), table.at(c).begin(), table.at(c).end());
    const std::vector<PlacedDecision> none;
    const Fixed fixed;
    Walk walk{network, table, none, paths, {}, fixed, {}, false, {}, {}};
    walk.free({laneId}, laneId, arrived, 0, 1.0);
    return walk.result;
}
RoutelessResult routelessChains(const Network& network, const std::string& linkId,
                                const std::vector<PlacedDecision>& decisions) {
    return routelessChains(network, ConnectorPathTable(network), linkId, decisions);
}
RoutelessResult routelessChains(const Network& network, const ConnectorPathTable& table, const std::string& linkId,
                                const std::vector<PlacedDecision>& decisions) {
    std::vector<ConnectorPath> paths;
    // A broken Connector has no paths in the table; its own diagnostics report it.
    for (std::size_t c = 0; c < network.connectors.size(); ++c)
        paths.insert(paths.end(), table.at(c).begin(), table.at(c).end());
    // Walk, drop the downstream stubs rule 4 does not keep, and walk again until none is dropped.
    // Each pass drops at least one, so this ends; with no downstream decision it is one pass.
    Fixed fixed;
    for (;;) {
        Walk walk{network, table, decisions, paths, linkId, fixed, {}, false, {}, {}};
        const auto* start = walk.link(linkId);
        if (!start) { walk.result.issues.push_back({"UNKNOWN_LINK", {}}); return walk.result; }
        if (!walk.entryDecision(*start))
            for (std::size_t k = 0; k < start->lanes.size(); ++k)
                walk.at({start->lanes[k].id}, linkId, start->lanes[k].id, std::nullopt, true, k, 1.0);
        const auto unkept = walk.result.issues.empty() ? unkeptStubs(walk.result, linkId) : Fixed{};
        if (unkept.empty()) {
            for (const auto& [name, lane] : fixed) {
                const auto& path = walk.decisionOf[name];
                if (std::none_of(walk.result.advisories.begin(), walk.result.advisories.end(), [&](const auto& i) {
                        return i.code == "ROUTING_DECISION_LANE_FIXED" && i.path == path; }))
                    walk.result.advisories.push_back({"ROUTING_DECISION_LANE_FIXED", path});
            }
            return walk.result;
        }
        fixed.insert(unkept.begin(), unkept.end());
    }
}
}
