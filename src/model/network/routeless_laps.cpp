#include "routeless_laps.hpp"
#include <algorithm>
#include <cmath>
#include <deque>
#include <limits>
#include <map>
#include <optional>
#include <tuple>

namespace multra {
namespace {
// Where a vehicle is in the walk: on `lane`, having come onto it by path `via` (empty: it entered there) at
// `arrived` (absent: the lane's start). Two states with the same lane and arrival walk on alike.
struct State { std::string via, lane; std::optional<double> arrived; };
bool same(const State& a, const State& b) {
    return a.lane == b.lane && std::abs(a.arrived.value_or(0) - b.arrived.value_or(0)) < 1e-9;
}
// A state and the path taken from it (null at a lane end); `others` were reached together with it.
struct Step { State state; const ConnectorPath* taken{}; std::vector<const ConnectorPath*> others; };
struct Walked { std::vector<Step> steps; std::optional<std::size_t> lapFrom; bool failed{}; };
using Key = std::tuple<std::vector<std::tuple<std::string, std::string, double, std::string>>, std::string, std::string, double, std::string>;
constexpr int kCopies = 4; // the lap's copies: jumps in the third, the fourth keeps every look-ahead and sink on the route

struct Builder {
    const Network& network;
    const RuntimeSections& table;
    const std::set<std::string>& decisionLinks;
    double reach;
    RoutelessLaps out;
    std::map<std::string, double> length;
    std::map<Key, std::string> exits;
    struct Pending { std::size_t route; Walked walked; double entryAt; };
    std::deque<Pending> pending;

    std::string linkOf(const std::string& lane) const {
        for (const auto& l : network.links) for (const auto& ln : l.lanes) if (ln.id == lane) return l.id;
        return {};
    }
    double laneEnd(const std::string& lane) const {
        for (const auto& l : network.links) for (const auto& ln : l.lanes) if (ln.id == lane) return polylineLength(l.geometry);
        return 0;
    }
    // From `prefix`, then `state`, taking `forced` there when given: the first Connector reached at every
    // state after, until a lane end or a state the walk had (a lap).
    Walked walk(std::vector<Step> prefix, State state, const ConnectorPath* forced) const {
        Walked w{std::move(prefix), {}, false};
        for (;;) {
            if (decisionLinks.contains(linkOf(state.lane))) { w.failed = true; return w; }
            const auto ways = routelessWaysOut(network, table.paths, state.lane, state.arrived);
            Step step{state, nullptr, {}};
            if (!ways.empty()) {
                step.taken = forced ? forced : ways.front();
                for (const auto* p : ways) if (p != step.taken) step.others.push_back(p);
            }
            forced = nullptr;
            w.steps.push_back(step);
            if (!step.taken) return w;
            const State next{step.taken->id, step.taken->to.laneId, step.taken->to.station};
            for (std::size_t j = 0; j < w.steps.size(); ++j)
                if (same(w.steps[j].state, next)) { w.lapFrom = j; return w; }
            state = next;
        }
    }
    std::vector<std::string> segments(const Step& s) const {
        std::vector<std::string> ids;
        if (!s.state.via.empty()) ids.push_back(s.state.via);
        ids.push_back(s.state.lane);
        if (s.taken) ids.push_back(s.taken->id);
        auto result = expandRouteSegments(table, ids);
        if (!s.state.via.empty() && !result.empty()) result.erase(result.begin());
        return result;
    }
    double lengthOf(const std::vector<std::string>& ids) const {
        double sum = 0;
        for (const auto& id : ids) if (const auto it = length.find(id); it != length.end()) sum += it->second;
        return sum;
    }
    // Along the lane, from where the state came on to where its path leaves (the lane end without one).
    double stretch(const Step& s) const {
        const double from = s.state.arrived.value_or(0);
        const double to = s.taken && s.taken->from.station ? *s.taken->from.station : laneEnd(s.state.lane);
        return std::max(0.0, to - from);
    }
    std::string add(std::string id, Walked walked, double entryAt) {
        if (out.routes.size() >= kMaxRoutelessPaths) {
            if (out.issues.empty()) out.issues.push_back({"ROUTELESS_TOO_MANY_PATHS", {}});
            return {};
        }
        out.routes.push_back({id, {}});
        pending.push_back({out.routes.size() - 1, std::move(walked), entryAt});
        return id;
    }
    void build(const Pending& p, const std::string& exitPrefix) {
        const auto& w = p.walked;
        const auto lead = w.lapFrom ? *w.lapFrom : w.steps.size();
        const auto lapSize = w.steps.size() - lead;
        // The steps as the route drives them: the lead-in, then the lap kCopies times.
        std::vector<const Step*> unrolled;
        for (std::size_t i = 0; i < lead; ++i) unrolled.push_back(&w.steps[i]);
        for (int copy = 0; lapSize && copy < kCopies; ++copy)
            for (std::size_t i = lead; i < w.steps.size(); ++i) unrolled.push_back(&w.steps[i]);
        std::vector<double> at;
        std::vector<std::string> ids;
        for (const auto* s : unrolled) {
            at.push_back(lengthOf(ids));
            for (auto& id : segments(*s)) ids.push_back(std::move(id));
        }
        const std::string routeId = out.routes[p.route].id;
        out.routes[p.route].segmentIds = ids;
        double wall = std::numeric_limits<double>::infinity(), leadLength = lead < at.size() ? at[lead] : lengthOf(ids);
        if (lapSize) {
            const double lap = at[lead + lapSize] - at[lead];
            // The jump stands a third of the way along the lap's longest stretch, clear of a draw (halfway).
            std::size_t longest = lead;
            for (std::size_t i = lead; i < lead + lapSize; ++i) if (stretch(*unrolled[i]) > stretch(*unrolled[longest])) longest = i;
            wall = at[longest] + 2 * lap + stretch(*unrolled[longest]) / 3;
            RouteDecision jump{routeId + "/lap", routeId, wall, {}, {{routeId, 1, {}, wall - lap}}};
            jump.repeats = true;
            out.decisions.push_back(std::move(jump));
        }
        int ties = 0;
        for (std::size_t u = 0; u < unrolled.size(); ++u) {
            const auto& step = *unrolled[u];
            if (step.others.empty()) continue;
            const double point = at[u] + stretch(step) / 2;
            if (point <= p.entryAt + 1e-9 || point >= wall - 1e-9) continue;
            RouteDecision d{routeId + "/tie-" + std::to_string(++ties), routeId, point, {}, {{routeId, 1, {}, std::nullopt}}};
            d.repeats = u >= lead;
            // An exit route starts far enough back to hold the longest vehicle behind the draw.
            std::size_t from = 0;
            for (std::size_t s = u + 1; s-- > 0;) if (point - at[s] >= reach) { from = s; break; }
            std::vector<Step> prefix;
            std::vector<std::tuple<std::string, std::string, double, std::string>> key;
            for (std::size_t s = from; s < u; ++s) {
                prefix.push_back(*unrolled[s]); // its draws lie behind the landing; a lap of the exit route meets them again
                key.push_back({unrolled[s]->state.via, unrolled[s]->state.lane, unrolled[s]->state.arrived.value_or(0), unrolled[s]->taken->id});
            }
            const double toAt = point - at[from];
            for (const auto* c : step.others) {
                Key k{key, step.state.via, step.state.lane, step.state.arrived.value_or(0), c->id};
                auto found = exits.find(k);
                if (found == exits.end()) {
                    auto walked = walk(prefix, step.state, c);
                    if (walked.failed) { fail(); return; }
                    const auto id = add(exitPrefix + "/exit-" + std::to_string(exits.size() + 1), std::move(walked), toAt);
                    if (id.empty()) return;
                    found = exits.emplace(k, id).first;
                }
                d.choices.push_back({found->second, 1, {}, toAt});
            }
            out.decisions.push_back(std::move(d));
        }
    }
    void fail() {
        if (std::none_of(out.issues.begin(), out.issues.end(), [](const auto& i) { return i.code == "ROUTELESS_CYCLE"; }))
            out.issues.push_back({"ROUTELESS_CYCLE", {}});
    }
};
}
RoutelessLaps routelessLaps(const Network& network, const RuntimeSections& table, const std::string& linkId,
                            const std::set<std::string>& decisionLinks, double reach, const std::vector<std::string>& entryIds,
                            const std::string& exitPrefix) {
    Builder b{network, table, decisionLinks, reach, {}, {}, {}, {}};
    for (const auto& s : table.sections) b.length[s.id] = s.end - s.start;
    for (const auto& p : table.paths) b.length[p.id] = connectorPathLength(p);
    const Link* link = nullptr;
    for (const auto& l : network.links) if (l.id == linkId) link = &l;
    if (!link) { b.out.issues.push_back({"UNKNOWN_LINK", {}}); return b.out; }
    for (std::size_t k = 0; k < link->lanes.size() && k < entryIds.size(); ++k) {
        auto walked = b.walk({}, State{{}, link->lanes[k].id, std::nullopt}, nullptr);
        if (walked.failed) { b.fail(); return b.out; }
        if (b.add(entryIds[k], std::move(walked), 0).empty()) return b.out;
    }
    while (!b.pending.empty() && b.out.issues.empty()) {
        const auto next = b.pending.front();
        b.pending.pop_front();
        b.build(next, exitPrefix);
    }
    return b.out;
}
}
