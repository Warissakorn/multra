#pragma once
// The urban corridor example's signals and traffic (D876, D877), on tools/urban_corridor_network.hpp's roads.
//
// A weekday morning, 06:45 to 08:00, then 5 min without new traffic: 15 min to fill the network, then four counted
// quarter hours with the peak in the second and third. Demand is origin to destination between the twelve road ends:
// one input a road end, and a routing decision there that shares it over whole routes. A route is the quickest of the
// network by a plain estimate (urbanCost), with the second quickest beside it when it is nearly as quick.
//
// Every volume, share, speed and time is an illustration (rule 4).
#include "urban_corridor_network.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/detector_commands.hpp"
#include "../src/model/network/node_membership.hpp"
#include <functional>
#include <numbers>
#include <set>

namespace multra::fixture {
inline constexpr double kUrbanWarmup = 900, kUrbanEnd = 4500, kUrbanCooldown = 300, kUrbanClock = 6.75 * 3600;
inline constexpr std::array<double, 5> kUrbanProfile{0.75, 0.9, 1.1, 1.1, 0.9}; // of the hour's rate, each quarter hour

// A road end: its place, and the vehicles an hour that enter and leave there.
struct UrbanGate { const char* name; Point at; double in, out; };
inline const std::array<UrbanGate, 12>& urbanGates() {
    static const std::array<UrbanGate, 12> g{{
        {"Main road west", {-420, -46}, 850, 560}, {"Main road east", {1240, 38}, 650, 900},
        {"Parallel road west", {-420, 262}, 220, 200}, {"Parallel road east", {1240, 352}, 200, 240},
        {"Street A north", {-44, 560}, 330, 290}, {"Street A south", {-34, -340}, 280, 270},
        {"Street B north", {488, 580}, 360, 330}, {"Street B south", {462, -340}, 300, 350},
        {"Street C north", {810, 560}, 300, 330}, {"Street C south", {808, -360}, 260, 310},
        {"Soi 1", {212, -250}, 90, 70}, {"Soi 2", {676, -270}, 80, 70}}};
    return g;
}
// The road each pair of ends shares: straight on is three times as likely as any other pair of the same size.
inline std::vector<std::vector<double>> urbanTrips() {
    const auto& g = urbanGates();
    const std::size_t n = g.size();
    std::vector<std::vector<double>> t(n, std::vector<double>(n, 0));
    for (std::size_t i = 0; i < n; ++i) for (std::size_t k = 0; k < n; ++k)
        if (i != k) t[i][k] = g[i].in * g[k].out * (i / 2 == k / 2 && i < 10 ? 3 : 1);
    for (int pass = 0; pass < 50; ++pass) { // to both totals in turn
        for (std::size_t k = 0; k < n; ++k) { double s = 0; for (std::size_t i = 0; i < n; ++i) s += t[i][k]; for (std::size_t i = 0; i < n; ++i) t[i][k] *= g[k].out / s; }
        for (std::size_t i = 0; i < n; ++i) { double s = 0; for (const double v : t[i]) s += v; for (double& v : t[i]) v *= g[i].in / s; }
    }
    return t;
}

// Desired speeds by road, km/h, cars and two-wheelers; the long vehicles drive slower.
struct UrbanSpeed { double min, max; };
inline UrbanSpeed urbanSpeed(const std::string& road) {
    return road == "Main road" ? UrbanSpeed{48, 65} : road.starts_with("Soi") ? UrbanSpeed{22, 32} : UrbanSpeed{40, 55};
}

class UrbanRouter {
public:
    explicit UrbanRouter(const Network& n) : net_(n) {
        for (const auto& s : n.streetSegments) road_[s.id] = s.name;
        for (const auto& c : n.connectors) next_[c.from.linkId].insert(c.to.linkId);
        // The stretch before a pocket no longer names its Street segment: it is the one of the only Link it leads to.
        for (const auto& l : n.links) segment_[l.id] = l.streetSegmentId ? *l.streetSegmentId : *find(*next_.at(l.id).begin()).streetSegmentId;
    }
    const std::string& segment(const std::string& link) const { return segment_.at(link); }
    std::string road(const std::string& link) const { return road_.at(segment(link)); }
    struct Path { std::vector<std::string> links; double seconds{}; };
    // Every way from one Link to another that passes no Link twice and costs at most `slack` times the quickest.
    std::vector<Path> quickest(const std::string& from, const std::string& to, double slack) const {
        std::vector<Path> found;
        double best = 1e9;
        Path at{{from}, time(from)};
        std::map<std::string, double> reached; // the quickest arrival at each Link so far, with room for the slack
        std::function<void()> go = [&] {
            const auto here = at.links.back();
            if (here == to) { best = std::min(best, at.seconds); found.push_back(at); return; }
            const auto r = reached.find(here);
            if (at.seconds > best * slack || (r != reached.end() && at.seconds > r->second * slack + 1)) return;
            if (r == reached.end() || at.seconds < r->second) reached[here] = at.seconds;
            const auto n = next_.find(here);
            if (n == next_.end()) return;
            for (const auto& link : n->second) {
                if (std::find(at.links.begin(), at.links.end(), link) != at.links.end()) continue;
                const double before = at.seconds;
                at.links.push_back(link); at.seconds += turn(here, link) + time(link);
                go();
                at.links.pop_back(); at.seconds = before;
            }
        };
        go();
        std::sort(found.begin(), found.end(), [](const auto& a, const auto& b) { return a.seconds != b.seconds ? a.seconds < b.seconds : a.links < b.links; });
        std::erase_if(found, [&](const auto& p) { return p.seconds > best * slack; });
        return found;
    }
private:
    const Link& find(const std::string& id) const {
        return *std::find_if(net_.links.begin(), net_.links.end(), [&](const auto& l) { return l.id == id; });
    }
    double time(const std::string& id) const {
        const auto& g = find(id).geometry; const auto s = urbanSpeed(road(id));
        double length = 0;
        for (std::size_t i = 1; i < g.size(); ++i) length += std::hypot(g[i].x - g[i - 1].x, g[i].y - g[i - 1].y);
        return length / ((s.min + s.max) / 7.2);
    }
    // Seconds at a junction: 15 straight on, 15 to the left, 35 to the right; none where one road only widens.
    double turn(const std::string& from, const std::string& to) const {
        const auto &a = find(from), &b = find(to);
        if (segment(from) == segment(to)) return 0;
        const auto heading = [](const Point& p, const Point& q) { return std::atan2(q.y - p.y, q.x - p.x); };
        const double turned = std::remainder(heading(b.geometry[0], b.geometry[1]) - heading(a.geometry[a.geometry.size() - 2], a.geometry.back()), 2 * std::numbers::pi);
        return turned < -std::numbers::pi / 4 ? 35 : 15;
    }
    const Network& net_;
    std::map<std::string, std::string> road_, segment_;
    std::map<std::string, std::set<std::string>> next_;
};

inline SignalController& urbanController(ProjectDocument& d, const std::string& junction) {
    for (auto& c : d.definition->signalControllers) if (c.name == junction) return c;
    throw std::logic_error("urban corridor: no controller at " + junction);
}

// 1, 3 and 5 share a 100 s cycle; each starts its main-road green later than 1 by the drive from 1 at 58 km/h, so the
// heavier eastbound traffic meets green. (t + offset) mod cycle is a controller's cycle second.
inline void urbanCoordination(ProjectDocument& d) {
    const auto& j = urbanJunctions();
    for (const std::size_t k : {0, 2, 4}) {
        auto c = urbanController(d, j[k].name);
        const double away = std::round((j[k].at.x - j[0].at.x) / (58 / 3.6));
        c.offset = std::fmod(c.cycle - away, c.cycle);
        putSignalController(d, c);
    }
}

// The lanes that each phase of a controller releases. The template's head stands on a lane or on a turn's Connector.
struct UrbanLane { std::string link, lane; };
inline std::map<int, std::vector<UrbanLane>> urbanPhaseLanes(const Network& n, const std::string& controller) {
    std::vector<ConnectorPath> paths;
    for (const auto& c : n.connectors) for (auto& p : connectorPaths(n, c)) paths.push_back(std::move(p));
    std::map<int, std::vector<UrbanLane>> out;
    for (const auto& h : n.signalHeads) {
        if (h.controllerId != controller) continue;
        UrbanLane at{h.lane.linkId, h.lane.laneId};
        if (!h.connectorId.empty()) {
            const auto path = std::find_if(paths.begin(), paths.end(), [&](const auto& p) { return p.id == h.connectorId; });
            if (path == paths.end()) throw std::logic_error("urban corridor: no path for " + h.id);
            at = {path->from.linkId, path->from.laneId};
        }
        auto& lanes = out[h.groupNumber];
        if (std::none_of(lanes.begin(), lanes.end(), [&](const auto& l) { return l.lane == at.lane; })) lanes.push_back(at);
    }
    return out;
}
inline const Link& urbanLink(const Network& n, const std::string& id) {
    return *std::find_if(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == id; });
}

inline double urbanLength(const Link& l) {
    double length = 0;
    for (std::size_t i = 1; i < l.geometry.size(); ++i) length += std::hypot(l.geometry[i].x - l.geometry[i - 1].x, l.geometry[i].y - l.geometry[i - 1].y);
    return length;
}
// A length down to a tenth of a metre. A pocket is 45 m to the last bit or one below it by the platform's own
// arithmetic, so a micrometre is given first: the file is then the same everywhere.
inline double urbanTenths(double length) { return std::floor(length * 10 + 1e-5) / 10; }
// Where a Link that ends at a junction comes from.
inline std::string urbanSide(const Link& l) {
    const auto& g = l.geometry;
    const double x = g.back().x - g[g.size() - 2].x, y = g.back().y - g[g.size() - 2].y;
    return std::abs(x) > std::abs(y) ? (x > 0 ? "West" : "East") : (y > 0 ? "South" : "North");
}

// Phases named by where their traffic comes from: "West through", "West right".
inline void urbanPhaseNames(ProjectDocument& d) {
    for (auto c : std::vector<SignalController>(d.definition->signalControllers)) {
        const auto lanes = urbanPhaseLanes(d.network, c.id);
        for (auto& g : c.groups) {
            g.name = urbanSide(urbanLink(d.network, lanes.at(g.number).at(0).link)) + (g.number % 2 ? " right" : " through");
        }
        putSignalController(d, c);
    }
}

// Junction 7: eight phases in two rings, one detection zone a lane, and longer greens in the peak half hour.
inline void urbanActuation(ProjectDocument& d) {
    auto c = urbanController(d, urbanJunctions()[6].name);
    std::map<int, std::vector<std::string>> zones;
    std::map<std::string, std::string> made; // one zone a lane, whatever phases it calls
    for (const auto& [number, lanes] : urbanPhaseLanes(d.network, c.id)) for (const auto& [link, lane] : lanes) {
        if (!made.contains(lane)) {
            const double length = urbanLength(urbanLink(d.network, link));
            // 11.5 m long, ending half a metre before the stop line.
            made[lane] = putDetector(d, {"", "Junction 7 " + lane, {link, lane}, "", urbanTenths(length) - 12, 11.5});
        }
        zones[number].push_back(made[lane]);
    }
    for (auto& g : c.groups) {
        const bool through = g.number % 2 == 0, street = g.number == 2 || g.number == 6;
        PhaseActuation a{through ? 7. : 5., through ? (street ? 30. : 22.) : 12., 2.5, 1, PhaseRecall::none, true, zones[g.number]};
        a.dualEntry = through;
        a.secondMaxGreen = through ? (street ? 40 : 30) : 16;
        g.actuation = a;
    }
    c.actuated = true; c.rings = 2;
    c.secondMaxTimes = {{7.25 * 3600, 7.75 * 3600}};
    putSignalController(d, c);
}

// A Soi yields: its drivers need not stop when the main road is clear.
inline void urbanYields(ProjectDocument& d) {
    for (const auto& node : d.network.nodes) {
        if (node.junction->templateId != "soi") continue;
        const auto m = nodeMembership(d.network, node);
        const std::set<std::string> areas(m.conflictAreas.begin(), m.conflictAreas.end());
        for (auto s : std::vector<StopControl>(d.network.rightOfWay.stopControls))
            if (std::any_of(s.conflictAreaIds.begin(), s.conflictAreaIds.end(), [&](const auto& a) { return areas.contains(a); })) { s.mode = StopMode::yield; putStopControl(d, s); }
    }
}

// The Links that enter and leave the network, in urbanGates' order.
struct UrbanEnds { std::vector<std::string> entry, exit; };
inline UrbanEnds urbanEnds(const Network& n) {
    const auto& gates = urbanGates();
    UrbanEnds ends{std::vector<std::string>(gates.size()), std::vector<std::string>(gates.size())};
    std::set<std::string> from, to;
    for (const auto& c : n.connectors) { from.insert(c.from.linkId); to.insert(c.to.linkId); }
    const auto nearest = [&](const Point& p) {
        std::size_t best = 0;
        for (std::size_t i = 1; i < gates.size(); ++i)
            if (std::hypot(gates[i].at.x - p.x, gates[i].at.y - p.y) < std::hypot(gates[best].at.x - p.x, gates[best].at.y - p.y)) best = i;
        return best;
    };
    for (const auto& l : n.links) {
        if (!to.contains(l.id)) ends.entry[nearest(l.geometry.front())] = l.id;
        if (!from.contains(l.id)) ends.exit[nearest(l.geometry.back())] = l.id;
    }
    return ends;
}

inline void urbanTraffic(ProjectDocument& d) {
    demand(d).clockStart = kUrbanClock;
    changeRunSettings(d, kUrbanEnd, 0.1);
    changeEvaluationPeriod(d, kUrbanWarmup, kUrbanEnd, kUrbanCooldown);
    const auto network = d.network;
    const UrbanRouter router(network);
    const auto [entry, exit] = urbanEnds(network);
    const auto& gates = urbanGates();
    const auto trips = urbanTrips();
    for (std::size_t i = 0; i < gates.size(); ++i) {
        RoutingDecision decision{"", std::string("From ") + gates[i].name, {}, entry[i]};
        for (std::size_t k = 0; k < gates.size(); ++k) {
            if (i == k) continue;
            auto paths = router.quickest(entry[i], exit[k], 1.12);
            if (paths.size() > 2) paths.resize(2);
            const double volume = std::round(trips[i][k]);
            for (std::size_t p = 0; p < paths.size(); ++p) {
                const double share = paths.size() == 1 ? 1 : p == 0 ? 0.65 : 0.35;
                const auto route = putRoute(d, {"", paths[p].links});
                decision.routes.push_back({route, std::max(1., std::round(volume * share)), "", {}});
            }
        }
        putRoutingDecision(d, decision);
        VehicleInput input{"", "", "car", gates[i].in, 0, kUrbanEnd, {}};
        for (std::size_t q = 0; q < kUrbanProfile.size(); ++q)
            input.intervals.push_back({q * 900., (q + 1) * 900., std::round(gates[i].in * kUrbanProfile[q])});
        input.compositionId = "urban-diverse";
        input.linkId = entry[i];
        putInput(d, input);
    }
    // Each stretch that starts at a road end or a junction sets the road's speeds.
    const std::set<std::string> slow{"bus", "rigid-truck", "heavy-vehicle"};
    std::map<std::string, std::string> before; // a Link that only widens another of the same road keeps its speed
    for (const auto& c : network.connectors) if (router.segment(c.from.linkId) == router.segment(c.to.linkId)) before[c.to.linkId] = c.from.linkId;
    for (const auto& l : network.links) {
        if (before.contains(l.id)) continue;
        const auto road = router.road(l.id); const auto s = urbanSpeed(road);
        SpeedDecisionSpec sign{"", road, l.id, 0.5, {}};
        for (const char* type : {"car", "motorcycle", "pickup", "van", "bus", "rigid-truck", "heavy-vehicle"}) {
            const double factor = slow.contains(type) ? 0.85 : 1;
            sign.speeds.push_back({type, std::round(s.min * factor / 3.6 * 100) / 100, std::round(s.max * factor / 3.6 * 100) / 100});
        }
        putSpeedDecision(d, sign);
    }
}
}
