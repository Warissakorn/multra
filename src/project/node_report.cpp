#include "node_report.hpp"
#include "batch_output.hpp"
#include "los_output.hpp"
#include "../model/network/approach_layout.hpp"
#include "../model/network/polygon.hpp"
#include <algorithm>
#include <functional>
#include <iomanip>
#include <locale>
#include <numeric>
#include <sstream>
#include <stdexcept>

namespace multra {
namespace {
std::string number(double value, int decimals) {
    std::ostringstream s; s.imbue(std::locale::classic()); s << std::fixed << std::setprecision(decimals) << value; return s.str();
}
std::string figure(const Estimate& e, std::size_t seeds) {
    if (!e.mean) return "\u2013";
    std::string text = number(*e.mean, 1);
    if (e.halfWidth95) text += " ± " + number(*e.halfWidth95, 1);
    if (e.n != seeds) text += " (n = " + std::to_string(e.n) + ")"; // a seed without a vehicle there
    return text;
}
// 42-51 as a range, otherwise the list.
std::string seedText(const std::vector<std::uint32_t>& seeds) {
    std::string text;
    for (std::size_t i = 0; i < seeds.size();) {
        std::size_t j = i;
        while (j + 1 < seeds.size() && seeds[j + 1] == seeds[j] + 1) ++j;
        if (!text.empty()) text += ", ";
        text += std::to_string(seeds[i]);
        if (j > i) text += (j == i + 1 ? ", " : "\u2013") + std::to_string(seeds[j]);
        i = j + 1;
    }
    return text;
}
std::string plain(const std::string& comment) { return comment.starts_with("# ") ? comment.substr(2) : comment; }
std::string escaped(const std::string& text) {
    std::string out;
    for (const char c : text) switch (c) {
        case '&': out += "&amp;"; break; case '<': out += "&lt;"; break; case '>': out += "&gt;"; break;
        case '"': out += "&quot;"; break; default: out += c;
    }
    return out;
}
std::string oneCell(std::string text) {
    std::replace_if(text.begin(), text.end(), [](char c) { return c == '\t' || c == '\n' || c == '\r'; }, ' '); return text;
}
std::vector<std::size_t> ordered(std::size_t size, const std::function<int(std::size_t)>& key) {
    std::vector<std::size_t> order(size); std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(), [&](auto a, auto b) { return key(a) < key(b); });
    return order;
}
}
std::vector<NodeReportNames> nodeReportNames(const Network& network) {
    std::vector<NodeReportNames> result;
    for (const auto& node : network.nodes) {
        if (!simplePolygon(node.polygon)) continue; // nodeSpecs gives it none either
        const auto layout = approachLayout(network, node);
        const auto& m = layout.membership;
        NodeReportNames names;
        for (const auto& leg : m.inLegs) names.legs.push_back({leg.name, 0});
        for (const auto& turn : m.turns) names.turns.push_back({turn.in, turn.name, 0});
        // With an ambiguous compass direction or a U-turn there is no layout, and Link names stay.
        for (std::size_t i = 0; i < layout.approaches.size(); ++i) {
            const auto d = layout.approaches[i].direction;
            names.legs[i] = d == ApproachDirection::north ? NodeReportNames::Leg{"Northbound", 0} : d == ApproachDirection::south ? NodeReportNames::Leg{"Southbound", 1}
                          : d == ApproachDirection::east ? NodeReportNames::Leg{"Eastbound", 2} : NodeReportNames::Leg{"Westbound", 3};
        }
        for (const auto& movement : layout.movements) {
            auto& turn = names.turns[movement.turn];
            turn.order = static_cast<int>(movement.movement); // left, through, right
            turn.name = movement.movement == JunctionMovement::left ? "Left" : movement.movement == JunctionMovement::through ? "Through" : "Right";
        }
        result.push_back(std::move(names));
    }
    return result;
}
NodeReport nodeReport(const std::vector<NodeReportNames>& names, const BatchReport& r, const std::vector<SeedRun>& runs,
                      const ExportMarking& marking, const std::optional<StudyAreaProvenance>& flows) {
    if (names.size() != r.nodes.size()) throw std::invalid_argument("REPORT_NODES_DIFFER");
    NodeReport report;
    report.columns = {"Approach", "Movement", "Vehicles", "Delay (s)", "LOS", "Mean queue (m)", "Maximum queue (m)"};
    const auto seeds = r.seeds.size();
    for (std::size_t k = 0; k < r.nodes.size(); ++k) {
        const auto& node = r.nodes[k]; const auto& name = names[k];
        if (node.turns.empty()) continue; // refused: nothing was measured
        if (name.legs.size() != node.legs.size() || name.turns.size() != node.turns.size()) throw std::invalid_argument("REPORT_NODES_DIFFER");
        NodeReport::Table table; table.title = node.name;
        if (node.controlType) table.title += " (" + *node.controlType + ")";
        const auto add = [&](NodeReport::Row::Kind kind, const std::string& approach, const std::string& movement, const Estimate& vehicles,
                             const Estimate& delay, const Estimate* mean, const Estimate* max) {
            table.rows.push_back({kind, {approach, movement, vehicles.mean ? number(*vehicles.mean, 0) : "\u2013", figure(delay, seeds),
                                         losCell(delay.mean, node.controlType, r.los), mean ? figure(*mean, seeds) : "", max ? figure(*max, seeds) : ""}});
        };
        for (const auto i : ordered(name.legs.size(), [&](std::size_t x) { return name.legs[x].order; })) {
            const auto& leg = node.legs[i];
            for (const auto t : ordered(name.turns.size(), [&](std::size_t x) { return name.turns[x].order; }))
                if (name.turns[t].leg == i)
                    add(NodeReport::Row::Kind::turn, name.legs[i].name, name.turns[t].name, node.turns[t].vehicles, node.turns[t].meanDelay, nullptr, nullptr);
            add(NodeReport::Row::Kind::approach, name.legs[i].name, "All", leg.vehicles, leg.delay, &leg.queueMean, &leg.queueMax);
        }
        add(NodeReport::Row::Kind::node, "Junction", "All", node.vehicles, node.delay, nullptr, nullptr);
        report.tables.push_back(std::move(table));
    }
    if (report.tables.empty()) throw std::runtime_error("REPORT_NO_NODE");
    report.notes.push_back("Not yet validated (M6). Simulated delay from the start of the approach to the junction's exit, not HCM control delay.");
    // The same lines every other export carries (STUDY_AREA §11): what they mark comes after its first.
    std::istringstream marked(markedCsv("\n", marking, flows)); std::string line; std::getline(marked, line);
    while (std::getline(marked, line)) if (!line.empty()) report.notes.push_back(plain(line));
    report.notes.push_back(std::to_string(seeds) + (seeds == 1 ? " run, seed " : " runs, seeds ") + seedText(r.seeds)
                           + (seeds > 1 ? ": mean ± half-width of the 95 % confidence interval of the mean." : "."));
    if (!runs.empty()) {
        const auto& first = runs.front().report;
        report.notes.push_back("Evaluation period " + number(first.warmup, 0) + " s to " + number(first.evaluationEnd, 0) + " s"
                               + (first.cooldown ? "; cool-down " + number(*first.cooldown, 0) + " s." : "."));
    }
    if (r.los) report.notes.push_back("LOS: the bounds of pack " + r.los->id + " on the mean simulated delay. Queue: from the stop line to the last queued vehicle.");
    if (!r.overloadedSeeds.empty()) report.notes.push_back(plain(kOverloadedWarning) + " " + seedText(r.overloadedSeeds));
    if (const auto stuck = movementsWithUnfinished(r); !stuck.empty()) {
        std::string text = plain(kUnfinishedWarning);
        for (std::size_t i = 0; i < stuck.size(); ++i) text += (i ? "; " : " ") + stuck[i];
        report.notes.push_back(text);
    }
    return report;
}
std::string nodeReportHtml(const NodeReport& r) {
    std::ostringstream out;
    out << "<!DOCTYPE html>\n<html lang=\"en\"><head><meta charset=\"utf-8\"><title>MULTRA junction report</title></head>\n<body>\n";
    for (const auto& note : r.notes) out << "<p>" << escaped(note) << "</p>\n";
    // Attributes and inline styles, because a word processor drops a style sheet on paste.
    const auto cell = [&](const char* tag, const std::string& text, std::size_t column) {
        out << '<' << tag << " style=\"border:1px solid #808080;padding:2px 6px;text-align:" << (column < 2 ? "left" : column == 4 ? "center" : "right")
            << "\">" << escaped(text) << "</" << tag << '>';
    };
    for (const auto& table : r.tables) {
        out << "<p><b>" << escaped(table.title) << "</b></p>\n<table border=\"1\" cellspacing=\"0\" style=\"border-collapse:collapse\">\n<tr>";
        for (std::size_t c = 0; c < r.columns.size(); ++c) cell("th", r.columns[c], c);
        out << "</tr>\n";
        for (const auto& row : table.rows) {
            out << "<tr>";
            for (std::size_t c = 0; c < row.cells.size(); ++c) cell(row.kind == NodeReport::Row::Kind::turn ? "td" : "th", row.cells[c], c);
            out << "</tr>\n";
        }
        out << "</table>\n";
    }
    out << "</body></html>\n";
    return out.str();
}
std::string nodeReportText(const NodeReport& r) {
    std::ostringstream out;
    for (const auto& note : r.notes) out << oneCell(note) << '\n';
    const auto line = [&](const std::vector<std::string>& cells) {
        for (std::size_t c = 0; c < cells.size(); ++c) out << (c ? "\t" : "") << oneCell(cells[c]);
        out << '\n';
    };
    for (const auto& table : r.tables) {
        out << '\n' << oneCell(table.title) << '\n';
        line(r.columns); for (const auto& row : table.rows) line(row.cells);
    }
    return out.str();
}
}
