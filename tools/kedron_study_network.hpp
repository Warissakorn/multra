#pragma once
// US 31 x Kedron Road, Spring Hill, Tennessee (studies/spring-hill-kedron, D904): the M5.7 rehearsal drawn over its aerial image.
// Counts come from counts.csv; timing, lanes and phases from the 2008 study named in that folder's README. The road axes, stop
// lines and pocket lengths below were read off aerial.png by eye, to about a metre. Regenerate with multra-kedron-study.
//
// Right-hand traffic: lane 0 of a Link is its kerb (right) lane. Metres, east and north from the image's centre.
#include "../src/commands/connector_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/detector_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "../src/model/network/node_membership.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <map>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace multra::fixture {
namespace kedron {
constexpr double kLane = 3.6; // 12 ft, as the lanes measure on the image
struct Leg {
    std::string name, road;
    std::vector<Point> axis;  // the yellow line, outward from the stop line
    int approach, upstream;   // lanes at the stop line and before the pockets
    double pocket, taper;     // metres from the stop line: pockets begin, upstream Link ends
    int exit; double exitStart;
};
inline Point along(const std::vector<Point>& line, double station) {
    for (std::size_t i = 0;; ++i) {
        const double length = std::hypot(line[i + 1].x - line[i].x, line[i + 1].y - line[i].y);
        if (station <= length || i + 2 == line.size()) {
            const double t = station / length;
            return {line[i].x + (line[i + 1].x - line[i].x) * t, line[i].y + (line[i + 1].y - line[i].y) * t};
        }
        station -= length;
    }
}
// The axis from `from` to `to`, moved `across` metres to the left of its outward direction.
inline std::vector<Point> beside(const std::vector<Point>& axis, double from, double to, double across) {
    constexpr double step = 15; // short pieces, so a bend of the axis stays a bend
    std::vector<Point> out;
    const int n = std::max(1, static_cast<int>((to - from) / step));
    for (int i = 0; i <= n; ++i) {
        const double s = from + (to - from) * i / n;
        const auto p = along(axis, s), a = along(axis, std::max(0.0, s - 8)), b = along(axis, s + 8);
        const double length = std::hypot(b.x - a.x, b.y - a.y);
        out.push_back({p.x - (b.y - a.y) / length * across, p.y + (b.x - a.x) / length * across});
    }
    return out;
}
inline std::vector<Point> reversed(std::vector<Point> line) { std::reverse(line.begin(), line.end()); return line; }
inline std::string base64(const std::string& bytes) {
    static const char* const digits = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string out;
    for (std::size_t i = 0; i < bytes.size(); i += 3) {
        unsigned block = 0;
        for (std::size_t k = 0; k < 3; ++k) block = block << 8 | (i + k < bytes.size() ? static_cast<unsigned char>(bytes[i + k]) : 0U);
        for (std::size_t k = 0; k < 4; ++k) out += i + k > bytes.size() ? '=' : digits[block >> (18 - 6 * k) & 63];
    }
    return out;
}
// Vehicles per 15 minutes of the five intervals 16:15-17:30, by approach (S, N, W, E bound) then left, through, right.
inline std::vector<std::array<double, 12>> counts(const std::filesystem::path& file) {
    std::ifstream in(file); std::string line; std::vector<std::array<double, 12>> rows;
    if (!in) throw std::runtime_error("Cannot read " + file.string());
    while (std::getline(in, line)) {
        if (line.substr(0, 5) < "16:15" || line.substr(0, 5) >= "17:30") continue;
        std::stringstream cells(line); std::string cell; std::getline(cells, cell, ',');
        std::array<double, 12> row{};
        for (auto& v : row) { if (!std::getline(cells, cell, ',')) throw std::runtime_error("COUNTS"); v = std::stod(cell); }
        rows.push_back(row);
    }
    if (rows.size() != 5) throw std::runtime_error("COUNTS: expected five intervals");
    return rows;
}
}

inline ProjectDocument kedronStudy(const std::filesystem::path& folder) {
    using namespace kedron;
    // In the counts' order, by the way traffic travels INTO the junction.
    const std::array<Leg, 4> legs{{
        {"Southbound", "US 31", {{4, -8}, {13, 0}, {30, 14}, {40, 22}, {60, 39}, {100, 74}, {150, 119}, {250, 209}}, 3, 1, 62, 76, 1, 16},
        {"Northbound", "US 31", {{-24, -28}, {-60, -60}, {-75, -73}, {-100, -94}, {-150, -134}, {-190, -166}, {-260, -222}}, 3, 2, 70, 84, 2, 18},
        {"Westbound", "Kedron Rd", {{14, -25.5}, {20, -28.5}, {30, -34}, {45, -42.5}, {70, -54.5}, {100, -69.5}, {150, -97}, {250, -152}}, 2, 1, 40, 54, 1, 4},
        {"Eastbound", "Kedron Pkwy", {{-28, -2.5}, {-45, 6}, {-60, 12.5}, {-79, 22.5}, {-100, 35}, {-120, 47.5}, {-150, 68}, {-180, 100}, {-215, 150}, {-240, 200}}, 3, 2, 48, 62, 2, 7}}};
    constexpr double far = 290;
    const std::array<std::size_t, 4> left{2, 3, 1, 0}, through{1, 0, 3, 2}, right{3, 2, 0, 1}; // the leg each movement leaves by

    ProjectDocument d;
    d.network.id = "spring-hill-kedron";
    d.network.drivingSide = DrivingSide::right;
    d.definition = AuthoringDefinition{};
    std::ifstream image(folder / "aerial.png", std::ios::binary);
    if (!image) throw std::runtime_error("Cannot read aerial.png");
    const std::string bytes{std::istreambuf_iterator<char>(image), {}};
    d.background.pngBase64 = std::make_shared<const std::string>(base64(bytes));
    d.background.x = -200; d.background.y = 200; d.background.metresPerPixel = 0.4; d.background.opacity = 0.8;

    const auto lane = [&](const std::string& link, std::size_t index) { return LaneReference{link, editableLink(d, link).lanes.at(index).id, std::nullopt}; };
    std::array<std::string, 4> upstream, stop, exit;
    for (std::size_t k = 0; k < 4; ++k) {
        const auto& l = legs[k];
        // The left-turn lane lies against the yellow line; before the pocket the lanes stand where the through lane does.
        stop[k] = addLink(d, reversed(beside(l.axis, 0, l.pocket, l.approach * kLane / 2)), l.approach, kLane);
        upstream[k] = addLink(d, reversed(beside(l.axis, l.taper, far, kLane * (k == 2 ? 0.5 : 1 + l.upstream / 2.0))), l.upstream, kLane);
        exit[k] = addLink(d, beside(l.axis, l.exitStart, far, -l.exit * kLane / 2), l.exit, kLane);
        editableLink(d, upstream[k]).name = l.name + " approach, " + l.road;
        editableLink(d, stop[k]).name = l.name + " stop line, " + l.road;
        editableLink(d, exit[k]).name = l.name + " leg, exit";
    }
    for (std::size_t k = 0; k < 4; ++k) {
        const auto& l = legs[k];
        // Every stop-line lane is fed by the upstream lane beside it; the left-turn lane by the innermost one.
        if (l.upstream == 2) addConnectorRange(d, lane(upstream[k], 0), lane(stop[k], 0), 2, 2);
        else for (int i = 0; i + 1 < l.approach; ++i) addConnector(d, lane(upstream[k], 0), lane(stop[k], static_cast<std::size_t>(i)));
        addConnector(d, lane(upstream[k], static_cast<std::size_t>(l.upstream - 1)), lane(stop[k], static_cast<std::size_t>(l.approach - 1)));
    }
    // The left turns last: where two turns join one lane, the one drawn first goes first, and a left turn gives way.
    const auto turn = [&](std::size_t k, std::size_t from, std::size_t leg, std::size_t to, const char* name) {
        editableConnector(d, addConnector(d, lane(stop[k], from), lane(exit[leg], to))).name = legs[k].name + name;
    };
    for (std::size_t k = 0; k < 4; ++k) turn(k, k == 2 ? 0 : 1, through[k], 0, " through");
    for (std::size_t k = 0; k < 4; ++k) turn(k, 0, right[k], 0, " right");
    for (std::size_t k = 0; k < 4; ++k) turn(k, static_cast<std::size_t>(legs[k].approach - 1), left[k], static_cast<std::size_t>(legs[left[k]].exit - 1), " left");

    // The timing sheet, page B-4: the phase of each approach's left turn and of its other lanes.
    struct Sheet { int number; const char* name; double minimum, passage, first, second, allRed; bool recall, lock, dual; };
    const std::array<Sheet, 8> sheet{{{1, "SB left", 5, 3, 15, 15, 1, false, false, false}, {2, "NB", 10, 6, 40, 80, 2, true, true, true},
                                      {3, "EB left", 5, 3, 15, 15, 1, false, false, false}, {4, "WB", 8, 3, 40, 20, 2, false, false, true},
                                      {5, "NB left", 5, 3, 15, 15, 1, false, false, false}, {6, "SB", 10, 6, 40, 80, 2, true, true, true},
                                      {7, "WB left", 5, 3, 15, 15, 1, false, false, false}, {8, "EB", 8, 3, 25, 20, 2, false, false, true}}};
    const std::array<int, 4> leftPhase{1, 5, 7, 3}, mainPhase{6, 2, 4, 8};
    std::map<int, std::vector<std::string>> zones;
    for (std::size_t k = 0; k < 4; ++k) for (std::size_t i = 0; i < static_cast<std::size_t>(legs[k].approach); ++i) {
        const bool turning = i + 1 == static_cast<std::size_t>(legs[k].approach), mainRoad = k < 2;
        if (!turning && k != 2 && i == 0) continue; // the right-turn lanes have no detector
        const double end = polylineLength(editableLink(d, stop[k]).geometry) - 1;
        // Page C-4, by its lane width: 14 m zones at the stop line; on US 31's through lanes a small loop 25 m before it.
        const bool loop = mainRoad && !turning;
        const int phase = turning ? leftPhase[k] : mainPhase[k];
        NetworkDetector zone{"", legs[k].name + (turning ? " left detector" : " detector"), lane(stop[k], i), "", loop ? end - 27 : end - 14.5, loop ? 2. : 14.};
        zone.delay = phase == 1 || phase == 5 ? 5 : phase == 7 ? 10 : 0;
        zones[phase].push_back(putDetector(d, zone));
    }
    SignalController controller{"", "US 31 and Kedron (#3)", 110, 0, {}};
    controller.actuated = true; controller.rings = 2;
    controller.secondMaxTimes = {{6 * 3600., 8 * 3600.}, {16 * 3600., 18 * 3600.}};
    // The editor keeps a fixed plan beside the actuated one. It is the study's recommended 110 s AM plan (PDF p. 96), unused here.
    const std::map<int, std::pair<double, double>> fixed{{1, {0, 12}}, {5, {0, 12}}, {2, {17, 63}}, {6, {17, 63}}, {3, {69, 79}}, {7, {69, 79}}, {4, {84, 104}}, {8, {84, 104}}};
    for (const auto& s : sheet) {
        SignalGroup g{s.number, s.name, fixed.at(s.number).first, fixed.at(s.number).second, 4};
        PhaseActuation a{s.minimum, s.first, s.passage, s.allRed, s.recall ? PhaseRecall::minimum : PhaseRecall::none, s.lock, zones[s.number]};
        a.dualEntry = s.dual; a.secondMaxGreen = s.second; g.actuation = a; controller.groups.push_back(g);
    }
    const auto controllerId = putSignalController(d, controller);
    std::vector<std::string> permitted;
    for (std::size_t k = 0; k < 4; ++k) for (std::size_t i = 0; i < static_cast<std::size_t>(legs[k].approach); ++i) {
        const bool turning = i + 1 == static_cast<std::size_t>(legs[k].approach);
        NetworkSignalHead head;
        head.lane = lane(stop[k], i); head.controllerId = controllerId;
        head.position = polylineLength(laneGeometry(editableLink(d, stop[k]), head.lane.laneId, d.network.drivingSide)) - 1;
        head.groupNumber = turning ? leftPhase[k] : mainPhase[k];
        if (turning) head.permittedGroup = mainPhase[k]; // protected-permitted, page C-4
        // Right turn on red (D905), into the HCM's gap for the lanes of the road it joins: 6.9 s with two each way, else 6.2 s.
        else if (i == 0) head.turnOnRed = legs[right[k]].exit == 2 ? 6.9 : 6.2;
        head.name = legs[k].name + (turning ? " left signal" : " signal, lane " + std::to_string(i + 1));
        const auto id = putSignalHead(d, head);
        if (turning) permitted.push_back(id);
    }
    // Once every head stands: a turn gives way only to traffic whose head is there.
    for (const auto& id : permitted) yieldPermittedTurn(d, id, PriorityDefaults{3, 7});

    // 16:15-16:30 warms the run up with its own count; 16:30-17:30 is the PM peak hour.
    const auto rows = counts(folder / "counts.csv");
    std::vector<DecisionInterval> slots;
    for (std::size_t i = 0; i < rows.size(); ++i) slots.push_back({900. * static_cast<double>(i), 900. * static_cast<double>(i + 1)});
    const double duration = slots.back().endTime;
    for (std::size_t k = 0; k < 4; ++k) {
        RoutingDecision decision{"", legs[k].name + " turning counts", {}, upstream[k], slots};
        decision.entryLanes = "serving";
        VehicleInput input{"", "", "car", 0, 0, duration, {}};
        for (const auto& s : slots) input.intervals.push_back({s.startTime, s.endTime, 0});
        const std::array<std::size_t, 3> to{left[k], through[k], right[k]};
        for (std::size_t m = 0; m < 3; ++m) {
            DecisionRoute route{"", 0, exit[to[m]], {}};
            for (std::size_t i = 0; i < rows.size(); ++i) {
                const double hourly = rows[i][3 * k + m] * 4;
                route.intervalFlows.push_back(hourly); route.relativeFlow += hourly / static_cast<double>(rows.size());
                input.intervals[i].vehiclesPerHour += hourly;
            }
            input.vehiclesPerHour += route.relativeFlow;
            decision.routes.push_back(route);
        }
        putRoutingDecision(d, decision);
        input.compositionId = "urban-mixed"; // 5 % heavy vehicles: an assumption, the count has no classes
        input.linkId = upstream[k];
        putInput(d, input);
    }
    d.definition->clockStart = 16.25 * 3600;
    changeRunSettings(d, duration, 0.1);
    changeEvaluationPeriod(d, 900, std::nullopt, 900);
    for (const auto& id : suggestNodes(d)) {
        auto node = *std::find_if(d.network.nodes.begin(), d.network.nodes.end(), [&](const auto& n) { return n.id == id; });
        // Westbound's pocket opens where the two lanes' tapers overlap, and is suggested too: it is no junction.
        if (nodeMembership(d.network, node).turns.size() != 12) { deleteNode(d, id); continue; }
        node.name = "US 31 and Kedron Rd"; node.generated = false;
        const std::array<ApproachDirection, 4> compass{ApproachDirection::south, ApproachDirection::north, ApproachDirection::west, ApproachDirection::east};
        for (std::size_t k = 0; k < 4; ++k) node.approachDirections[stop[k]] = compass[k];
        putNode(d, node);
    }
    validateDocument(d);
    return d;
}
}
