#include "node_output.hpp"
#include "batch_output.hpp"
#include "csv_format.hpp"
#include "los_output.hpp"
#include "../model/network/node_measurement.hpp"
#include "../model/network/polygon.hpp"
#include "../model/network/travel_time.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <ostream>

namespace multra {
namespace {
constexpr const char* kMarker = "# Nodes from simulated section delay, not HCM control delay; not validated (M6)";
Json value(const std::optional<double>& v) { return v ? Json(*v) : Json(nullptr); }
Json letter(const std::optional<double>& delay, const std::optional<std::string>& type, const std::optional<LosPack>& los) {
    const auto cell = losCell(delay, type, los);
    return cell.empty() ? Json(nullptr) : Json(cell);
}
Json common(const std::string& name, const std::optional<std::string>& type, const std::vector<NodeConflictRow>& conflicts,
            const std::vector<std::string>& issues) {
    Json j{{"name", name}, {"controlType", type ? Json(*type) : Json(nullptr)}, {"conflicts", Json::array()}, {"issues", issues}};
    for (const auto& c : conflicts)
        j["conflicts"].push_back({{"conflictArea", c.conflictArea}, {"first", c.first}, {"second", c.second},
                                  {"kind", c.kind}, {"priority", c.priority}});
    return j;
}
}
std::vector<NodeSpec> nodeSpecs(const Network& network, const RuntimeSections& table, const std::map<std::string, CounterLine>& headLines) {
    std::vector<NodeSpec> specs;
    std::vector<NodeMembership> memberships; // an invalid polygon's is empty, so its place is kept
    for (const auto& node : network.nodes) memberships.push_back(nodeMembership(network, node));
    const auto lines = [&](const std::string& link, double station) {
        std::vector<CounterLine> result;
        for (const auto& at : locateSectionLine(network, table, {link, station})) result.push_back({at.segment, at.position});
        return result;
    };
    const auto queueLines = [&](const NodeLeg& leg, const NodeLegMeasure& measure) {
        std::vector<CounterLine> result;
        for (const auto& id : measure.signalHeads) if (const auto h = headLines.find(id); h != headLines.end()) result.push_back(h->second);
        for (const auto& w : network.rightOfWay.waitingLines)
            if (std::find(measure.waitingLines.begin(), measure.waitingLines.end(), w.id) != measure.waitingLines.end())
                if (const auto at = locateControlPoint(network, table, w.point)) result.push_back({at->segment, at->position});
        return result.empty() ? lines(leg.linkId, leg.station) : result;
    };
    for (std::size_t k = 0; k < network.nodes.size(); ++k) {
        const auto& node = network.nodes[k];
        if (!simplePolygon(node.polygon)) continue;
        const auto& m = memberships[k];
        const auto measures = nodeLegMeasures(network, memberships, k);
        NodeSpec spec{node.name.empty() ? node.id : node.name, {}, {}, {}, {}, m.issues};
        if (m.control) spec.controlType = sectionControlName(*m.control);
        for (std::size_t i = 0; i < m.inLegs.size(); ++i) spec.legs.push_back({m.inLegs[i].name, queueLines(m.inLegs[i], measures[i])});
        for (const auto& turn : m.turns) {
            const auto& in = m.inLegs[turn.in];
            const auto& out = m.outLegs[turn.out];
            spec.turns.push_back({{turn.name, lines(measures[turn.in].start.linkId, measures[turn.in].start.station), lines(out.linkId, out.station), spec.controlType, in.name}, turn.in});
        }
        for (const auto& c : m.conflicts)
            spec.conflicts.push_back({c.conflictAreaId, m.turns[c.first].name, m.turns[c.second].name,
                                      conflictKindName(c.kind), conflictPriorityName(c.priority)});
        specs.push_back(std::move(spec));
    }
    return specs;
}
void addNodesJson(Json& j, const MovementReport& r) {
    if (r.nodes.empty()) return;
    j["nodes"] = Json::array();
    for (const auto& n : r.nodes) {
        Json row = common(n.name, n.controlType, n.conflicts, n.issues);
        row["vehicles"] = n.vehicles; row["delay"] = value(n.delay); row["unfinished"] = n.unfinished;
        row["los"] = letter(n.delay, n.controlType, r.los);
        row["legs"] = Json::array(); row["turns"] = Json::array();
        for (const auto& l : n.legs)
            row["legs"].push_back({{"leg", l.name}, {"vehicles", l.vehicles}, {"delay", value(l.delay)}, {"unfinished", l.unfinished},
                                   {"queueMean", l.queueMean}, {"queueMax", l.queueMax}, {"los", letter(l.delay, n.controlType, r.los)}});
        for (const auto& t : n.turns)
            row["turns"].push_back({{"turn", t.name}, {"vehicles", t.vehicles}, {"delay", value(t.delay)},
                                    {"travelTime", value(t.travelTime)}, {"unfinished", t.unfinished},
                                    {"los", letter(t.delay, n.controlType, r.los)}});
        j["nodes"].push_back(std::move(row));
    }
}
void writeNodesCsv(std::ostream& out, const MovementReport& r) {
    if (r.nodes.empty()) return;
    out << '\n' << kMarker << "\nlevel,node,name,controlType,vehicles,delay_s,unfinished,queueMean_m,queueMax_m,los\n";
    for (const auto& n : r.nodes) {
        const auto type = n.controlType.value_or("");
        const auto line = [&](const char* level, const std::string& name, std::uint64_t vehicles, const std::optional<double>& delay,
                              std::uint64_t unfinished, const std::string& mean, const std::string& max) {
            out << level << ',' << csvQuoted(n.name) << ',' << csvQuoted(name) << ',' << type << ',' << vehicles << ','
                << csvNumber(delay) << ',' << unfinished << ',' << mean << ',' << max << ',' << losCell(delay, n.controlType, r.los) << '\n';
        };
        line("node", n.name, n.vehicles, n.delay, n.unfinished, "", "");
        for (const auto& l : n.legs) line("leg", l.name, l.vehicles, l.delay, l.unfinished, csvNumber(l.queueMean), csvNumber(l.queueMax));
        for (const auto& t : n.turns) line("turn", t.name, t.vehicles, t.delay, t.unfinished, "", "");
    }
}
void addBatchNodesJson(Json& j, const BatchReport& r) {
    if (r.nodes.empty()) return;
    j["nodes"] = Json::array();
    for (const auto& n : r.nodes) {
        Json row = common(n.name, n.controlType, n.conflicts, n.issues);
        row["vehicles"] = estimateJson(n.vehicles); row["delay"] = estimateJson(n.delay); row["unfinished"] = estimateJson(n.unfinished);
        row["los"] = letter(n.delay.mean, n.controlType, r.los); // the mean over seeds, never a bound (LOS §3)
        row["legs"] = Json::array(); row["turns"] = Json::array();
        for (const auto& l : n.legs)
            row["legs"].push_back({{"leg", l.name}, {"vehicles", estimateJson(l.vehicles)}, {"delay", estimateJson(l.delay)},
                                   {"unfinished", estimateJson(l.unfinished)}, {"queueMean", estimateJson(l.queueMean)},
                                   {"queueMax", estimateJson(l.queueMax)}, {"los", letter(l.delay.mean, n.controlType, r.los)}});
        for (const auto& t : n.turns)
            row["turns"].push_back({{"turn", t.name}, {"vehicles", estimateJson(t.vehicles)}, {"delay", estimateJson(t.meanDelay)},
                                    {"travelTime", estimateJson(t.meanTravelTime)}, {"unfinished", estimateJson(t.unfinished)},
                                    {"los", letter(t.meanDelay.mean, n.controlType, r.los)}});
        j["nodes"].push_back(std::move(row));
    }
}
void writeBatchNodesCsv(std::ostream& out, const BatchReport& r) {
    if (r.nodes.empty()) return;
    out << '\n' << kMarker << "\nlevel,node,name,controlType,n,delay_s,ci95_s,sd_s,vehicles_mean,unfinished_mean,queueMean_m,queueMax_m,los\n";
    for (const auto& n : r.nodes) {
        const auto type = n.controlType.value_or("");
        const auto line = [&](const char* level, const std::string& name, const Estimate& vehicles, const Estimate& delay,
                              const Estimate& unfinished, const std::string& mean, const std::string& max) {
            out << level << ',' << csvQuoted(n.name) << ',' << csvQuoted(name) << ',' << type << ',' << delay.n << ','
                << csvNumber(delay.mean) << ',' << csvNumber(delay.halfWidth95) << ',' << csvNumber(delay.sd) << ','
                << csvNumber(vehicles.mean) << ',' << csvNumber(unfinished.mean) << ',' << mean << ',' << max << ','
                << losCell(delay.mean, n.controlType, r.los) << '\n';
        };
        line("node", n.name, n.vehicles, n.delay, n.unfinished, "", "");
        for (const auto& l : n.legs)
            line("leg", l.name, l.vehicles, l.delay, l.unfinished, csvNumber(l.queueMean.mean), csvNumber(l.queueMax.mean));
        for (const auto& t : n.turns) line("turn", t.name, t.vehicles, t.meanDelay, t.unfinished, "", "");
    }
}
}
