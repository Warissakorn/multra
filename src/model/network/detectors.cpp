#include "detectors.hpp"
#include <algorithm>
#include <map>
#include <vector>

namespace multra {
void appendDetectors(const Network& network, const RuntimeSections& table, Scenario& scenario) {
    std::map<std::string, std::vector<std::string>> parts; // authored id -> every compiled id
    for (const auto& d : network.detectors) {
        auto& ids = parts[d.id];
        const auto add = [&](const std::string& segment, double from, double to) {
            ids.push_back(ids.empty() ? d.id : d.id + "/part-" + std::to_string(ids.size() + 1));
            scenario.detectors.push_back({ids.back(), segment, from, to});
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
}
