#include "detectors.hpp"
#include "../../core/signal_actuation.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <vector>

namespace multra {
void appendDetectors(const Network& network, const RuntimeSections& table, Scenario& scenario) {
    std::map<std::string, std::vector<std::string>> parts; // authored id -> every compiled id
    for (const auto& d : network.detectors) {
        auto& ids = parts[d.id];
        const auto add = [&](const std::string& segment, double from, double to) {
            ids.push_back(ids.empty() ? d.id : d.id + "/part-" + std::to_string(ids.size() + 1));
            scenario.detectors.push_back({ids.back(), segment, from, to, d.delay, ids.size() > 1 ? d.id : std::string{}});
        };
        const double end = d.position + d.length;
        if (!d.connectorId.empty()) { // a path is never sectioned
            for (const auto& path : table.paths)
                if (path.id == d.connectorId) add(path.id, d.position, std::min(end, connectorPathLength(path)));
            continue;
        }
        for (const auto& s : table.sections) {
            if (s.laneId != d.lane.laneId) continue;
            const double from = std::max(d.position, s.start), to = std::min(end, s.end);
            if (to - from > detectorTolerance) add(s.id, from - s.start, std::min(to - s.start, s.end - s.start));
        }
    }
    for (auto& controller : scenario.actuatedControllers)
        for (auto& phase : controller.phases) {
            std::vector<std::string> named;
            const auto name = [&](const std::string& id) {
                if (std::find(named.begin(), named.end(), id) == named.end()) named.push_back(id);
            };
            for (const auto& id : phase.detectorIds) {
                const auto own = parts.find(id);
                if (own == parts.end()) name(id); // unknown, or a part already named: validateScenario's to judge
                else for (const auto& part : own->second) name(part);
            }
            phase.detectorIds = std::move(named);
        }
}
bool detectorOn(const NetworkDetector& d, const std::set<std::string>& links, const std::set<std::string>& paths) {
    return d.connectorId.empty() ? links.contains(d.lane.linkId) : paths.contains(d.connectorId);
}
std::optional<HeadSlot> detectorSlot(const Network& n, const NetworkDetector& d) {
    NetworkSignalHead probe; probe.lane = d.lane; probe.connectorId = d.connectorId;
    return headSlot(n, probe);
}
std::set<std::string> occupiedDetectorIds(const SimState& state) {
    const auto occupied = occupiedDetectors(state);
    std::set<std::string> known, out;
    if (!occupied.empty()) for (const auto& d : state.scenario->detectors) known.insert(d.id);
    for (std::size_t i = 0; i < occupied.size(); ++i) if (occupied[i]) {
        const auto& id = state.scenario->detectors[i].id;
        const auto whole = id.substr(0, id.rfind("/part-"));
        out.insert(known.contains(whole) ? whole : id);
    }
    return out;
}
double slotLength(const HeadSlot& slot) { return slot.equation ? slot.equation->arcStations.back() : polylineLength(slot.geometry); }
std::vector<Point> zoneOutline(const HeadSlot& slot, double from, double to) {
    from = std::max(0., from); to = std::min(slotLength(slot), to);
    if (!(to > from) || slot.geometry.size() < 2) return {};
    const auto at = [&](double s) {
        return slot.equation ? equationPoint(*slot.equation, equationParameter(*slot.equation, s)) : pointAlong(slot.geometry, s);
    };
    // One point a metre, so a bend keeps its shape; the two edges are offset square to the travel there.
    const auto steps = static_cast<std::size_t>(std::clamp(std::ceil(to - from), 1., 2000.));
    std::vector<Point> centre;
    for (std::size_t i = 0; i <= steps; ++i) centre.push_back(at(from + (to - from) * static_cast<double>(i) / static_cast<double>(steps)));
    const double half = std::max(slot.width / 2 - .15, slot.width / 4);
    std::vector<Point> left, right;
    for (std::size_t i = 0; i < centre.size(); ++i) {
        const auto& a = centre[i ? i - 1 : 0]; const auto& b = centre[std::min(i + 1, centre.size() - 1)];
        const double length = std::hypot(b.x - a.x, b.y - a.y);
        if (!(length > 0)) continue;
        const Point side{-(b.y - a.y) / length * half, (b.x - a.x) / length * half};
        left.push_back({centre[i].x + side.x, centre[i].y + side.y});
        right.push_back({centre[i].x - side.x, centre[i].y - side.y});
    }
    left.insert(left.end(), right.rbegin(), right.rend());
    return left;
}
}
