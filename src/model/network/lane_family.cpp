#include "network.hpp"
#include "network_internal.hpp"
#include "routeless.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

namespace multra {
namespace {
constexpr std::size_t kNoStep = std::size_t(-1);
// One lane section of a compiled route, with the route distance it starts at and the route step of
// its Link pass (D812; kNoStep when not known).
struct Stretch { const LaneSection* section{}; double at{}; std::size_t step{kNoStep}; };
std::vector<Stretch> stretches(const RuntimeSections& table, const std::map<std::string, const LaneSection*>& sections,
                               const std::vector<std::string>& segments, const std::vector<std::size_t>& steps) {
    std::vector<Stretch> result;
    double at = 0;
    std::size_t pass = 0; bool crossed = false; // a Connector path between sections starts a new pass
    for (const auto& id : segments) {
        if (const auto s = sections.find(id); s != sections.end()) {
            if (crossed && !result.empty()) ++pass;
            crossed = false;
            result.push_back({s->second, at, pass < steps.size() ? steps[pass] : kNoStep});
            at += s->second->end - s->second->start;
            continue;
        }
        // A Connector path: the same length buildScenario gives its segment.
        for (const auto& path : table.paths) if (path.id == id) { at += connectorPathLength(path); crossed = true; break; }
    }
    // More steps than passes is not the chain's list: none is trusted. Fewer leaves the passes past
    // the route's end unknown (a routeless path walks on, D812).
    if (!result.empty() && steps.size() > pass + 1) for (auto& stretch : result) stretch.step = kNoStep;
    return result;
}
double routeLength(const RuntimeSections& table, const std::map<std::string, const LaneSection*>& sections,
                   const std::vector<std::string>& segments) {
    double at = 0;
    for (const auto& id : segments) {
        if (const auto s = sections.find(id); s != sections.end()) { at += s->second->end - s->second->start; continue; }
        for (const auto& path : table.paths) if (path.id == id) { at += connectorPathLength(path); break; }
    }
    return at;
}
struct LaneAt { const Link* link{}; std::size_t index{}; std::vector<Point> geometry; };
// The drawing a span is measured on: lane sections by id, and each lane's Link, index and geometry.
class Lanes {
public:
    Lanes(const Network& network, const RuntimeSections& table) : network_(network), table_(table) {
        for (const auto& section : table.sections) sections_[section.id] = &section;
    }
    std::vector<Stretch> stretchesOf(const std::vector<std::string>& segments, const std::vector<std::size_t>& steps = {}) const {
        return stretches(table_, sections_, segments, steps);
    }
    double lengthOf(const std::vector<std::string>& segments) const { return routeLength(table_, sections_, segments); }
    const LaneAt& laneOf(const std::string& laneId) {
        if (const auto it = lanes_.find(laneId); it != lanes_.end()) return it->second;
        LaneAt found;
        for (const auto& link : network_.links)
            for (std::size_t k = 0; k < link.lanes.size(); ++k)
                if (link.lanes[k].id == laneId) found = {&link, k, laneGeometry(link, laneId, network_.drivingSide)};
        return lanes_.emplace(laneId, std::move(found)).first->second;
    }
    // Where a route first reaches `linkId`, in route distance; 0 for an empty id (D93 rule 5).
    static double reaching(const std::vector<Stretch>& route, const std::string& linkId) {
        if (!linkId.empty())
            for (const auto& stretch : route) if (stretch.section->linkId == linkId) return stretch.at;
        return 0;
    }
    // Spans from route `s` to route `t` wherever they travel adjacent lanes of one Link, at or past
    // `fromS`/`fromT` on each, merged where they continue each other. Appended to `spans`.
    void spansBetween(const std::string& sId, const std::vector<Stretch>& s, double fromS,
                      const std::string& tId, const std::vector<Stretch>& t, double fromT,
                      std::vector<LaneChangeSpan>& spans) {
        const auto first = spans.size();
        std::vector<LaneChangeSpan> pieces;
        for (const auto& a : s)
            for (const auto& b : t) {
                if (a.section->linkId != b.section->linkId) continue;
                if (a.step != kNoStep && b.step != kNoStep && a.step != b.step) continue; // D812: another pass
                if (a.at < fromS - 1e-9 || b.at < fromT - 1e-9) continue; // before the decision
                const auto& la = laneOf(a.section->laneId);
                const auto& lb = laneOf(b.section->laneId);
                if (!la.link || !lb.link || (la.index + 1 != lb.index && lb.index + 1 != la.index)) continue;
                // Both lanes in the Link's reference stations, so a cross-section is square on a curve.
                const auto& reference = la.link->geometry;
                const double r0 = std::max(matchedStation(la.geometry, reference, a.section->start),
                                           matchedStation(lb.geometry, reference, b.section->start));
                const double r1 = std::min(matchedStation(la.geometry, reference, a.section->end),
                                           matchedStation(lb.geometry, reference, b.section->end));
                if (r1 - r0 <= 1e-6) continue;
                pieces.push_back({sId, tId,
                                  a.at + matchedStation(reference, la.geometry, r0) - a.section->start,
                                  a.at + matchedStation(reference, la.geometry, r1) - a.section->start,
                                  b.at + matchedStation(reference, lb.geometry, r0) - b.section->start,
                                  b.at + matchedStation(reference, lb.geometry, r1) - b.section->start,
                                  lb.index < la.index}); // D215: lane 0 is the kerb lane on both driving sides
            }
        // Pieces that continue each other on both routes -- a section cut on either lane -- are
        // one span, so a vehicle straddling the cut is still wholly inside one.
        std::sort(pieces.begin(), pieces.end(), [](const auto& x, const auto& y) { return x.fromStart < y.fromStart; });
        for (const auto& piece : pieces) {
            if (spans.size() > first && spans.back().toRouteId == piece.toRouteId &&
                std::abs(spans.back().fromEnd - piece.fromStart) < 1e-6 && std::abs(spans.back().toEnd - piece.toStart) < 1e-6) {
                spans.back().fromEnd = piece.fromEnd; spans.back().toEnd = piece.toEnd;
            } else spans.push_back(piece);
        }
    }
private:
    const Network& network_;
    const RuntimeSections& table_;
    std::map<std::string, const LaneSection*> sections_;
    std::map<std::string, LaneAt> lanes_;
};
}
std::size_t routeLaneShareCount(const Network& network, const std::vector<std::string>& objectIds) {
    if (!objectIds.empty())
        for (const auto& link : network.links) if (link.id == objectIds.front()) return link.lanes.size();
    return routeLaneFamily(network, objectIds).size();
}
// D806 (LANE_CHANGE_DISTANCE §2): PTV Vissim's connector "Lane change distance", "Standard value:
// 200 m" -- how far before its dead end a stub's vehicles start to change towards the way on.
constexpr double kLaneChangeDistance = 200;
void appendLaneChanges(const Network& network, const RuntimeSections& table, const std::vector<FamilyRoute>& family,
                       std::vector<LaneChangeSpan>& spans, std::vector<RouteDeadEnd>& deadEnds) {
    if (std::none_of(family.begin(), family.end(), [](const auto& r) { return r.stub; })) return;
    Lanes lanes(network, table);
    std::vector<std::vector<Stretch>> routes;
    std::vector<double> from; // where each route reaches its family's decision Link (D93 rule 5)
    for (const auto& route : family) {
        routes.push_back(lanes.stretchesOf(route.segments, route.steps));
        from.push_back(Lanes::reaching(routes.back(), route.after));
    }
    const auto begin = spans.size();
    std::vector<std::pair<std::size_t, std::size_t>> pairs; // (stub, target) of each span appended
    for (std::size_t s = 0; s < family.size(); ++s) {
        if (!family[s].stub) continue;
        for (std::size_t t = 0; t < family.size(); ++t) {
            if (t == s) continue;
            const auto before = spans.size();
            lanes.spansBetween(family[s].id, routes[s], from[s], family[t].id, routes[t], from[t], spans);
            for (auto k = before; k < spans.size(); ++k) pairs.push_back({s, t});
        }
    }
    // D579 (LANE_LOCKS LL1): the dead end is the last metre from which a change still leads to a
    // full chain. A span onto a stub counts only as far as that stub's own dead end, carried back
    // across the span; a span that only leads to stubs which can no longer reach the movement no
    // longer moves the dead end past the point of no return.
    constexpr double none = -1;
    std::vector<double> reach(family.size(), none);
    for (bool moved = true; moved;) {
        moved = false;
        for (std::size_t k = 0; k < pairs.size(); ++k) {
            const auto [s, t] = pairs[k];
            const auto& span = spans[begin + k];
            double end = span.fromEnd;
            if (family[t].stub) {
                if (reach[t] < span.toStart - 1e-9) continue;
                const double length = span.toEnd - span.toStart;
                const double at = length > 1e-12 ? span.fromStart + (std::min(reach[t], span.toEnd) - span.toStart) *
                                                        (span.fromEnd - span.fromStart) / length
                                                 : span.fromEnd;
                end = std::min(end, at);
            }
            if (end > reach[s] + 1e-9) { reach[s] = end; moved = true; }
        }
    }
    std::vector<double> deadEnd(family.size(), none);
    for (std::size_t s = 0; s < family.size(); ++s) {
        if (!family[s].stub) continue;
        double any = none; // before D579: the end of any span, else the route's length
        for (std::size_t k = 0; k < pairs.size(); ++k) if (pairs[k].first == s) any = std::max(any, spans[begin + k].fromEnd);
        deadEnd[s] = reach[s] >= 0 ? reach[s] : any >= 0 ? any : lanes.lengthOf(family[s].segments);
        deadEnds.push_back({family[s].id, deadEnd[s]});
    }
    // A span ends at its stub's dead end: past it no change is offered (cut proportionally on the
    // target), and a span that starts there or later is dropped. D806 (LANE_CHANGE_DISTANCE §3): nor
    // does it open earlier than the lane-change distance before that dead end; one wholly before is dropped.
    std::vector<LaneChangeSpan> kept(spans.begin(), spans.begin() + static_cast<std::ptrdiff_t>(begin));
    for (std::size_t k = 0; k < pairs.size(); ++k) {
        auto span = spans[begin + k];
        const double end = deadEnd[pairs[k].first];
        if (span.fromEnd > end + 1e-9) {
            if (span.fromStart >= end - 1e-9) continue;
            const double length = span.fromEnd - span.fromStart;
            span.toEnd = span.toStart + (end - span.fromStart) * (span.toEnd - span.toStart) / length;
            span.fromEnd = end;
        }
        const double open = end - kLaneChangeDistance;
        if (span.fromStart < open - 1e-9) {
            if (span.fromEnd <= open + 1e-9) continue;
            const double length = span.fromEnd - span.fromStart;
            span.toStart = span.toStart + (open - span.fromStart) * (span.toEnd - span.toStart) / length;
            span.fromStart = open;
        }
        kept.push_back(span);
    }
    spans = std::move(kept);
}
void appendChoicesOntoStubs(const Network& network, const RuntimeSections& table, const std::vector<FamilyRoute>& family,
                            const std::vector<RouteDeadEnd>& deadEnds, std::vector<LaneChangeSpan>& spans) {
    Lanes lanes(network, table);
    for (std::size_t t = 0; t < family.size(); ++t) {
        if (!family[t].joined || !family[t].stub) continue;
        const auto dead = std::find_if(deadEnds.begin(), deadEnds.end(), [&](const auto& d) { return d.routeId == family[t].id; });
        if (dead == deadEnds.end()) continue;
        const auto target = lanes.stretchesOf(family[t].segments, family[t].steps);
        for (std::size_t s = 0; s < family.size(); ++s) {
            if (family[s].stub) continue;
            std::vector<LaneChangeSpan> found;
            lanes.spansBetween(family[s].id, lanes.stretchesOf(family[s].segments, family[s].steps), 0, family[t].id, target, 0, found);
            for (auto span : found) {
                // Only as far as the stub's dead end: past it the lane leads nowhere on this route.
                if (span.toStart >= dead->at - 1e-9) continue;
                if (span.toEnd > dead->at) {
                    const double length = span.toEnd - span.toStart;
                    span.fromEnd = span.fromStart + (dead->at - span.toStart) * (span.fromEnd - span.fromStart) / length;
                    span.toEnd = dead->at;
                }
                spans.push_back(span);
            }
        }
    }
}
double joinedLeadIn(const Network& network, const RuntimeSections& table, const std::vector<FamilyRoute>& family, std::size_t joined) {
    Lanes lanes(network, table);
    const auto own = lanes.stretchesOf(family[joined].segments, family[joined].steps);
    if (own.empty()) return 0;
    const auto& link = own.front().section->linkId;
    const auto step = own.front().step;
    const auto samePass = [&](const Stretch& stretch) {
        return stretch.section->linkId == link && (step == kNoStep || stretch.step == kNoStep || stretch.step == step); };
    for (const auto& member : family) {
        if (member.joined) continue;
        for (const auto& stretch : lanes.stretchesOf(member.segments, member.steps))
            if (samePass(stretch)) return stretch.at;
    }
    // D812: a pass no first-Link chain drives (the route came back onto a Link) is reached along a
    // joined chain that started on an earlier pass: its own lead-in, then its distance to this one.
    if (step != kNoStep)
        for (std::size_t m = 0; m < family.size(); ++m) {
            if (m == joined || !family[m].joined) continue;
            const auto theirs = lanes.stretchesOf(family[m].segments, family[m].steps);
            if (theirs.empty() || theirs.front().step == kNoStep || theirs.front().step >= step) continue;
            for (const auto& stretch : theirs)
                if (samePass(stretch)) return joinedLeadIn(network, table, family, m) + stretch.at;
        }
    return 0;
}
void appendDiscretionaryLaneChanges(const Network& network, const RuntimeSections& table,
                                    const std::vector<DiscretionaryRoute>& routes, std::vector<LaneChangeSpan>& spans) {
    if (routes.size() < 2) return;
    Lanes lanes(network, table);
    std::vector<std::vector<Stretch>> stretched;
    std::vector<std::vector<std::string>> names;
    std::vector<double> from;
    for (const auto& route : routes) {
        stretched.push_back(lanes.stretchesOf(route.segments));
        auto sorted = route.names;
        std::sort(sorted.begin(), sorted.end());
        sorted.erase(std::unique(sorted.begin(), sorted.end()), sorted.end());
        names.push_back(std::move(sorted));
        double at = 0;
        for (const auto& link : route.after) at = std::max(at, Lanes::reaching(stretched.back(), link));
        from.push_back(at);
    }
    const auto lastLink = [&](std::size_t r) { return stretched[r].empty() ? std::string{} : stretched[r].back().section->linkId; };
    for (std::size_t s = 0; s < routes.size(); ++s)
        for (std::size_t t = 0; t < routes.size(); ++t) {
            if (t == s || names[s].empty() || names[s] != names[t] || lastLink(s).empty() || lastLink(s) != lastLink(t)) continue;
            lanes.spansBetween(routes[s].id, stretched[s], from[s], routes[t].id, stretched[t], from[t], spans);
        }
}
// D810 (owner, #178): see network_internal.hpp.
void keepSuccessiveChanges(const Network& network, const std::vector<KeepChain>& chains, std::vector<char>& keep,
                           std::vector<char>& used) {
    const auto n = chains.size();
    std::vector<char> good(n, 0);
    for (std::size_t c = 0; c < n; ++c) good[c] = !chains[c].stub;
    // The run on c's last Link to a good chain that goes on past it; empty when there is none.
    const auto runFrom = [&](std::size_t c) {
        const auto& [linkId, own, pass] = chains[c].visited->back();
        const auto link = std::find_if(network.links.begin(), network.links.end(), [&](const auto& l) { return l.id == linkId; });
        if (link == network.links.end() || own >= link->lanes.size()) return std::vector<std::size_t>{};
        std::vector<std::vector<std::size_t>> on(link->lanes.size());
        for (std::size_t d = 0; d < n; ++d)
            for (const auto& [l, k, p] : *chains[d].visited) if (l == linkId && p == pass && k < on.size()) on[k].push_back(d);
        const auto goesOn = [&](std::size_t d) { return good[d] && (!chains[d].stub || chains[d].visited->back().step != pass); };
        for (const std::ptrdiff_t step : {-1, 1}) {
            std::vector<std::size_t> run;
            for (auto j = static_cast<std::ptrdiff_t>(own) + step; j >= 0 && j < static_cast<std::ptrdiff_t>(on.size()); j += step) {
                const auto& here = on[static_cast<std::size_t>(j)];
                if (here.empty()) break;
                const auto target = std::find_if(here.begin(), here.end(), goesOn);
                run.push_back(target != here.end() ? *target : here.front());
                if (target != here.end()) return run;
            }
        }
        return std::vector<std::size_t>{};
    };
    for (bool changed = true; changed;) {
        changed = false;
        for (std::size_t c = 0; c < n; ++c)
            if (!good[c] && !chains[c].visited->empty() && !runFrom(c).empty()) { good[c] = 1; changed = true; }
    }
    // From the first Link's stubs that only this rule keeps, along each run, to the chains vehicles reach.
    std::vector<std::size_t> work;
    for (std::size_t c = 0; c < n; ++c)
        if (!chains[c].joined && chains[c].stub && !keep[c] && good[c]) { keep[c] = 1; work.push_back(c); }
    while (!work.empty()) {
        const auto c = work.back(); work.pop_back();
        const auto run = runFrom(c);
        for (std::size_t r = 0; r < run.size(); ++r) {
            const auto d = run[r];
            if (!chains[d].joined || used[d]) continue;
            used[d] = 1;
            if (r + 1 == run.size() && chains[d].stub) work.push_back(d);
        }
    }
}
RoutelessChangeSet routelessChanges(const Network& network, const ConnectorPathTable& paths, const RuntimeSections& table,
                                    const std::vector<Route>& routes, const std::string& prefix) {
    // D823: the free walk from the section's start, cut to begin there; Connectors reached together are its tie.
    return routelessChanges(network, table, routes, [&](const LaneSection& b, std::size_t made) {
        ChangeTarget target;
        const auto walk = routelessFrom(network, paths, b.laneId, b.start);
        if (!walk.issues.empty()) return ChangeTarget{};
        for (const auto& chain : walk.chains) {
            auto segments = expandRouteSegments(table, chain.laneChain);
            const auto from = std::find(segments.begin(), segments.end(), b.id);
            if (from == segments.end()) return ChangeTarget{};
            segments.erase(segments.begin(), from);
            target.routes.push_back({prefix + "/change-" + std::to_string(made + target.routes.size() + 1), segments});
            target.weights.push_back(chain.share);
        }
        return target;
    });
}
RoutelessChangeSet routelessChanges(const Network& network, const RuntimeSections& table, const std::vector<Route>& routes,
                                    const ChangeTargetMaker& make) {
    Lanes lanes(network, table);
    std::map<std::string, std::vector<const LaneSection*>> sectionsOf; // lane id -> its sections
    for (const auto& section : table.sections) sectionsOf[section.laneId].push_back(&section);
    RoutelessChangeSet out;
    std::vector<std::pair<std::string, std::vector<std::string>>> queue;
    for (const auto& route : routes) queue.push_back({route.id, route.segmentIds});
    std::map<std::string, std::optional<std::pair<std::string, Stretch>>> target; // section id -> first route there
    for (std::size_t q = 0; q < queue.size(); ++q) {
        const auto id = queue[q].first;
        const auto stretched = lanes.stretchesOf(queue[q].second);
        for (const auto& a : stretched) {
            const auto& here = lanes.laneOf(a.section->laneId);
            if (!here.link) continue;
            for (const std::size_t j : {here.index - 1, here.index + 1}) {
                if (j >= here.link->lanes.size()) continue; // also index 0 - 1
                for (const auto* b : sectionsOf[here.link->lanes[j].id]) {
                    auto [it, fresh] = target.try_emplace(b->id);
                    if (fresh) {
                        auto made = make(*b, out.routes.size());
                        if (made.routes.empty() || made.routes.front().segmentIds.empty() ||
                            made.routes.front().segmentIds.front() != b->id) continue;
                        it->second = {made.routes.front().id, lanes.stretchesOf(made.routes.front().segmentIds).front()};
                        if (made.routes.size() > 1) {
                            RouteTie tie;
                            for (const auto& r : made.routes) tie.routeIds.push_back(r.id);
                            tie.weights = made.weights;
                            out.ties.push_back(std::move(tie));
                        }
                        for (auto* list : {&made.routes, &made.also})
                            for (auto& r : *list) { queue.push_back({r.id, r.segmentIds}); out.routes.push_back(std::move(r)); }
                    }
                    if (it->second) lanes.spansBetween(id, {a}, 0, it->second->first, {it->second->second}, 0, out.spans);
                }
            }
        }
    }
    return out;
}
}
