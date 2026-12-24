#pragma once
// The urban corridor example's measurements (D878), and the whole example: tools/urban_corridor_network.hpp's roads,
// tools/urban_corridor_traffic.hpp's signals and traffic, and what a user reads after a run.
// - Travel-time sections along the main road, the parallel road and Street B, each way.
// - A queue counter on every approach that a signal, a Stop or a Yield can hold.
// - Turning volumes on the four signalised Nodes for *Analyse* (HCM 7), summed from the same routes that the run drives.
#include "urban_corridor_traffic.hpp"
#include "../src/commands/node_analysis_commands.hpp"

namespace multra::fixture {
// The share of the "urban-diverse" composition with more than four tyres on the road: bus, rigid truck, heavy vehicle.
inline constexpr double kUrbanHeavyPercent = 12;

inline void urbanSections(ProjectDocument& d) {
    const auto [entry, exit] = urbanEnds(d.network);
    const auto& gates = urbanGates();
    const auto add = [&](const char* name, const char* from, const char* to) {
        const auto at = [&](const char* gate) { return static_cast<std::size_t>(std::find_if(gates.begin(), gates.end(), [&](const auto& g) { return std::string(g.name) == gate; }) - gates.begin()); };
        const auto &a = entry[at(from)], &b = exit[at(to)];
        putTravelTimeSection(d, {"", name, {a, 20}, {b, std::floor(urbanLength(urbanLink(d.network, b))) - 20}, std::nullopt});
    };
    add("Main road eastbound", "Main road west", "Main road east");
    add("Main road westbound", "Main road east", "Main road west");
    add("Parallel road eastbound", "Parallel road west", "Parallel road east");
    add("Parallel road westbound", "Parallel road east", "Parallel road west");
    add("Street B northbound", "Street B south", "Street B north");
    add("Street B southbound", "Street B north", "Street B south");
}

inline void urbanCounters(ProjectDocument& d) {
    for (const auto& node : std::vector<Node>(d.network.nodes)) {
        const auto& r = *node.junction;
        for (const auto& leg : nodeMembership(d.network, node).inLegs) {
            const auto& link = urbanLink(d.network, leg.linkId);
            const bool major = std::find(r.major.begin(), r.major.end(), *link.streetSegmentId) != r.major.end();
            if (!r.signal && major) continue;
            AuthoredQueueCounter counter{"", node.name + ", from " + urbanSide(link), {}};
            // Half a metre before the stop line, on every lane.
            const double station = std::floor(urbanLength(link) * 10) / 10 - 0.5;
            for (const auto& lane : link.lanes) counter.lines.push_back({"", ControlPoint{{link.id, lane.id}, station}});
            putQueueCounter(d, counter);
        }
    }
}

inline void urbanAnalysis(ProjectDocument& d) {
    std::map<std::string, std::vector<std::string>> routes;
    for (const auto& r : d.definition->routes) routes[r.id] = r.segmentIds;
    std::map<std::pair<std::string, std::string>, double> volume; // by the two Links a turn joins
    for (const auto& decision : d.definition->routingDecisions) {
        const auto input = std::find_if(d.definition->inputs.begin(), d.definition->inputs.end(), [&](const auto& i) { return i.linkId == decision.linkId; });
        double total = 0, hour = 0; // the counted hour: every period after the first
        for (const auto& e : decision.routes) total += e.relativeFlow;
        for (std::size_t q = 1; q < input->intervals.size(); ++q) hour += input->intervals[q].vehiclesPerHour / 4;
        for (const auto& e : decision.routes) {
            const auto& links = routes.at(e.routeId);
            for (std::size_t i = 1; i < links.size(); ++i) volume[{links[i - 1], links[i]}] += e.relativeFlow / total * hour;
        }
    }
    for (const auto& node : std::vector<Node>(d.network.nodes)) {
        if (!node.junction->signal) continue;
        const auto m = nodeMembership(d.network, node);
        NodeAnalysis a;
        a.analysisPeriod = 0.25;
        a.peakHourFactor = 0.91; // the profile's mean over its highest quarter: 1.0 / 1.1
        for (const auto& t : m.turns) {
            const auto &in = m.inLegs[t.in].linkId, &out = m.outLegs[t.out].linkId;
            const auto v = volume.find({in, out});
            a.turns.push_back({in, out, v == volume.end() ? 0 : std::round(v->second), kUrbanHeavyPercent});
        }
        setNodeAnalysis(d, node.id, a);
    }
}

inline ProjectDocument urbanCorridor(const std::filesystem::path& data) {
    auto d = urbanNetwork(data);
    urbanPhaseNames(d);
    urbanCoordination(d);
    urbanActuation(d);
    urbanYields(d);
    urbanTraffic(d);
    urbanSections(d);
    urbanCounters(d);
    urbanAnalysis(d);
    validateDocument(d);
    return d;
}
}
