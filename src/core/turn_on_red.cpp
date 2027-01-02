#include "turn_on_red.hpp"
#include "conflicts.hpp"
#include <algorithm>
#include <cmath>
#include <map>

namespace multra {
namespace {
constexpr double kOnLine = 1e-9; // metres: a front this far past a line is still at it, as at the head itself
}
std::vector<ValidationIssue> turnOnRedIssues(const Scenario& s) {
    std::vector<ValidationIssue> issues;
    const auto segment = [&](const std::string& id) -> const Segment* {
        const auto at = std::find_if(s.segments.begin(), s.segments.end(), [&](const auto& x) { return x.id == id; });
        return at == s.segments.end() ? nullptr : &*at;
    };
    for (std::size_t i = 0; i < s.turnsOnRed.size(); ++i) {
        const auto& turn = s.turnsOnRed[i];
        const auto p = "turnsOnRed[" + std::to_string(i) + "]";
        if (std::none_of(s.signalHeads.begin(), s.signalHeads.end(), [&](const auto& h) { return h.id == turn.headId; }))
            issues.push_back({"UNKNOWN_SIGNAL_HEAD", p + ".headId"});
        if (!std::isfinite(turn.gapTime) || turn.gapTime <= 0) issues.push_back({"INVALID_TURN_ON_RED", p + ".gapTime"});
        for (std::size_t k = 0; k < turn.path.size(); ++k)
            if (!segment(turn.path[k])) issues.push_back({"UNKNOWN_SEGMENT", p + ".path[" + std::to_string(k) + "]"});
        for (std::size_t k = 0; k < turn.foes.size(); ++k) {
            const auto& foe = turn.foes[k]; const auto q = p + ".foes[" + std::to_string(k) + "]";
            const auto* on = segment(foe.segmentId);
            if (!on) issues.push_back({"UNKNOWN_SEGMENT", q + ".segmentId"});
            else if (!(foe.entry >= 0 && foe.entry <= foe.exit && foe.exit <= on->length + 1e-6)) issues.push_back({"INVALID_POSITION", q});
        }
    }
    return issues;
}
void indexTurnsOnRed(const Scenario& s, ScenarioIndex& index) {
    if (s.turnsOnRed.empty()) return;
    std::map<std::string, std::vector<std::size_t>> turnsOf;
    std::map<std::string, std::vector<std::pair<std::size_t, const RedTurnFoe*>>> foesOn;
    for (std::size_t t = 0; t < s.turnsOnRed.size(); ++t) {
        turnsOf[s.turnsOnRed[t].headId].push_back(t);
        for (const auto& foe : s.turnsOnRed[t].foes) foesOn[foe.segmentId].emplace_back(t, &foe);
    }
    index.foesOfRedTurn.resize(s.turnsOnRed.size());
    for (std::size_t r = 0; r < index.parts.size(); ++r) {
        const auto& parts = index.parts[r];
        for (auto& at : index.routeHeads[r]) {
            const auto turns = turnsOf.find(s.signalHeads[at.headIndex].id);
            if (turns == turnsOf.end()) continue;
            const auto on = std::find_if(parts.begin(), parts.end(), [&](const auto& part) { return part.start == at.partStart; });
            for (const auto t : turns->second) {
                const auto& path = s.turnsOnRed[t].path;
                if (static_cast<std::size_t>(parts.end() - on) <= path.size()) continue;
                if (std::equal(path.begin(), path.end(), on + 1, [](const auto& id, const auto& part) { return part.segmentId == id; })) at.redTurn = t;
            }
        }
        for (const auto& part : parts)
            if (const auto foes = foesOn.find(part.segmentId); foes != foesOn.end())
                for (const auto& [t, foe] : foes->second) index.foesOfRedTurn[t].push_back({r, part.start + foe->entry, part.start + foe->exit});
    }
}
std::optional<double> redTurnLine(const Scenario& s, const ScenarioIndex& index, const Vehicle& vehicle, const VehicleRefs& ref,
                                  const std::vector<SignalColor>& headColors) {
    std::optional<double> line;
    for (const auto& at : index.routeHeads[ref.route]) {
        if (at.redTurn == SIZE_MAX || headColors[at.headIndex] != SignalColor::red) continue;
        const double head = at.partStart + s.signalHeads[at.headIndex].position;
        if (head - vehicle.distance >= -kOnLine && (!line || head < *line)) line = head;
    }
    return line;
}
bool redTurnClear(const Scenario& s, const ScenarioIndex& index, std::size_t turn, const std::vector<Vehicle>& vehicles,
                  const std::vector<VehicleRefs>& refs, const std::vector<SignalColor>& headColors, std::uint64_t self) {
    const auto& foes = index.foesOfRedTurn[turn]; // by route
    const double gap = s.turnsOnRed[turn].gapTime;
    for (std::size_t v = 0; v < vehicles.size(); ++v) {
        if (vehicles[v].id == self) continue;
        const auto& type = s.vehicleTypes[refs[v].type];
        const double front = vehicles[v].distance, speed = vehicles[v].speed;
        // It may speed up on the way, so a queue that has just been given green is already coming.
        const double reach = speed * gap + type.maxAcceleration * gap * gap / 2;
        for (auto foe = std::lower_bound(foes.begin(), foes.end(), refs[v].route, [](const auto& f, std::size_t r) { return f.route < r; });
             foe != foes.end() && foe->route == refs[v].route; ++foe) {
            if (front - type.length >= foe->exitAt) continue; // gone
            if (front >= foe->entryAt) return false;          // its body is there
            if (foe->entryAt - front > reach) continue;
            const auto& heads = index.routeHeads[refs[v].route];
            if (std::none_of(heads.begin(), heads.end(), [&](const auto& at) {
                    const double line = at.partStart + s.signalHeads[at.headIndex].position;
                    return line >= front - kOnLine && line <= foe->entryAt && headColors[at.headIndex] == SignalColor::red &&
                           !committed(speed, std::max(0.0, line - front), type); })) return false;
        }
    }
    return true;
}
}
