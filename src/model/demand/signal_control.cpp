#include "signal_control.hpp"
#include "../../core/text.hpp"
#include <algorithm>
#include <cmath>
#include <set>

namespace multra {
namespace {
double wrap(double value, double cycle) {
    double r = std::fmod(value, cycle);
    if (r < 0) r += cycle;
    // A value a rounding error short of the cycle is the cycle's start.
    return cycle - r < 1e-9 ? 0 : r;
}
bool onGrid(double value, double step) {
    if (!(step > 0)) return true;
    const double k = value / step;
    return std::abs(k - std::round(k)) < 1e-6;
}
// SIGNAL_ACTUATION §10.3. A phase nothing calls is left to Run: deleting a Link takes its detectors along.
void actuationIssues(const SignalController& c, const std::string& p, const Network& network, double step,
                     std::vector<ValidationIssue>& issues) {
    const auto add = [&](const char* code, std::string path) { issues.push_back({code, std::move(path)}); };
    if (c.groups.empty()) add("EMPTY_SIGNAL_CONTROLLER", p + ".groups");
    std::set<int> numbers;
    for (std::size_t j = 0; j < c.groups.size(); ++j) {
        const auto& g = c.groups[j];
        const auto q = p + ".groups[" + std::to_string(j) + "]";
        if (g.number <= 0 || !numbers.insert(g.number).second) add("DUPLICATE_SIGNAL_GROUP", q + ".number");
        else if (c.rings == 2 && g.number > 8) add("INVALID_SIGNAL_RING", q + ".number");
        const auto seconds = [&](double v, double least, const std::string& path) {
            if (!std::isfinite(v) || v < least || !onGrid(v, step)) add("INVALID_SIGNAL_TIMING", path);
        };
        seconds(g.amber, 0, q + ".amber");
        const auto r = q + ".actuation";
        if (!g.actuation) { add("INVALID_SIGNAL_TIMING", r); continue; }
        const auto& a = *g.actuation;
        seconds(a.minGreen, step, r + ".minGreen"); seconds(a.maxGreen, a.minGreen, r + ".maxGreen");
        if (a.secondMaxGreen != 0) seconds(a.secondMaxGreen, a.minGreen, r + ".secondMaxGreen");
        seconds(a.passage, 0, r + ".passage"); seconds(a.allRed, 0, r + ".allRed");
        std::set<std::string> own;
        for (const auto& id : a.detectorIds) {
            if (std::none_of(network.detectors.begin(), network.detectors.end(), [&](const auto& x) { return x.id == id; }))
                add("UNKNOWN_DETECTOR", r + ".detectorIds");
            if (!own.insert(id).second) add("DUPLICATE_ID", r + ".detectorIds");
        }
    }
}
}
double signalGroupGreen(const SignalController& c, const SignalGroup& g) {
    return wrap(g.greenEnd - g.greenStart, c.cycle);
}
PhaseSeed phaseSeed(const SignalController& c, std::size_t group) {
    const auto& g = c.groups.at(group);
    PhaseSeed seed{signalGroupGreen(c, g), {}};
    const double end = g.greenEnd + g.amber;
    for (std::size_t j = 0; j < c.groups.size(); ++j) {
        if (j == group) continue;
        const auto& other = c.groups[j];
        const double since = wrap(end - other.greenStart, c.cycle);
        if (since > 1e-9 && since < signalGroupGreen(c, other) + other.amber - 1e-9) return {seed.maxGreen, {}};
        const double gap = std::round(wrap(other.greenStart - end, c.cycle) * 1e6) / 1e6; // 1 us: subtraction's rounding
        if (!seed.allRed || gap < *seed.allRed) seed.allRed = gap;
    }
    return seed;
}
bool plansOverlap(const SignalController& c) {
    for (const auto& a : c.groups) for (const auto& b : c.groups)
        if (&a != &b && signalGroupGreen(c, b) > 0 && wrap(b.greenStart - a.greenStart, c.cycle) < signalGroupGreen(c, a) - 1e-9) return true;
    return false;
}
std::vector<PhaseRef> phasesAtDetector(const Network& n, const AuthoringDefinition& d, const NetworkDetector& x) {
    std::set<PhaseRef> found;
    const auto collect = [&](const auto& stands) {
        for (const auto& h : n.signalHeads) if (!h.controllerId.empty() && stands(h)) found.insert({h.controllerId, h.groupNumber});
    };
    if (!x.connectorId.empty()) collect([&](const auto& h) { return h.connectorId == x.connectorId; });
    else {
        collect([&](const auto& h) { return h.connectorId.empty() && h.lane.laneId == x.lane.laneId && h.position >= x.position; });
        if (found.empty()) {
            std::set<std::string> paths;
            for (const auto& c : n.connectors) if (c.from.linkId == x.lane.linkId)
                for (const auto& path : connectorPaths(n, c)) if (path.from.laneId == x.lane.laneId) paths.insert(path.id);
            collect([&](const auto& h) { return paths.contains(h.connectorId); });
        }
    }
    std::vector<PhaseRef> out;
    for (const auto& c : d.signalControllers) for (const auto& g : c.groups)
        if (found.contains({c.id, g.number})) out.push_back({c.id, g.number});
    return out;
}
SignalProgram signalGroupProgram(const SignalController& c, const SignalGroup& g) {
    SignalProgram program{signalGroupProgramId(c.id, g.number), wrap(c.offset - g.greenStart, c.cycle), {}};
    const double green = signalGroupGreen(c, g);
    const double red = c.cycle - green - g.amber;
    if (green > 0) program.phases.push_back({green, SignalColor::green});
    if (g.amber > 0) program.phases.push_back({g.amber, SignalColor::amber});
    if (red > 1e-9) program.phases.push_back({red, SignalColor::red});
    return program;
}
std::vector<SignalProgram> signalGroupPrograms(const std::vector<SignalController>& controllers) {
    std::vector<SignalProgram> programs;
    for (const auto& c : controllers) if (!c.actuated) for (const auto& g : c.groups) programs.push_back(signalGroupProgram(c, g));
    return programs;
}
ActuatedController actuatedController(const SignalController& c, double clockStart) {
    ActuatedController out{c.id, {}, c.secondMaxTimes, c.secondMaxTimes.empty() ? 0 : clockStart};
    for (const auto& g : c.groups) {
        const auto a = g.actuation.value_or(PhaseActuation{}); // a missing one is refused by signalControlIssues
        out.phases.push_back({signalGroupProgramId(c.id, g.number), a.minGreen, a.maxGreen, a.passage, g.amber, a.allRed,
                              a.recall, a.detectorIds, a.lockCalls});
        out.phases.back().secondMaxGreen = a.secondMaxGreen;
        if (c.rings != 2) continue; // one ring has no barrier: the engine's defaults
        auto& phase = out.phases.back(); // SIGNAL_RINGS §2: 1-4 | 5-8 are the rings, 1 2 5 6 | 3 4 7 8 the sides
        phase.ring = static_cast<std::uint8_t>((g.number - 1) / 4); phase.side = static_cast<std::uint8_t>((g.number - 1) % 4 / 2);
        phase.dualEntry = a.dualEntry; phase.simultaneousGapOut = a.simultaneousGapOut;
    }
    return out;
}
void appendSignalControl(const std::vector<SignalController>& controllers, ScenarioDefinition& definition, double clockStart) {
    for (auto& program : signalGroupPrograms(controllers)) definition.signalPrograms.push_back(std::move(program));
    for (const auto& c : controllers) if (c.actuated) definition.actuatedControllers.push_back(actuatedController(c, clockStart));
}
void pruneDetectorReferences(std::vector<SignalController>& controllers, const Network& network) {
    std::set<std::string> known;
    for (const auto& d : network.detectors) known.insert(d.id);
    for (auto& c : controllers) for (auto& g : c.groups)
        if (g.actuation) std::erase_if(g.actuation->detectorIds, [&](const auto& id) { return !known.contains(id); });
}
std::vector<std::size_t> shownActuatedControllers(const Network& network, const std::vector<SignalController>& controllers) {
    std::vector<std::size_t> shown;
    for (std::size_t i = 0; i < controllers.size(); ++i)
        if (controllers[i].actuated && std::any_of(network.signalHeads.begin(), network.signalHeads.end(),
                                                   [&](const auto& h) { return h.controllerId == controllers[i].id; }))
            shown.push_back(i);
    return shown;
}
SignalColor signalGroupColorAt(const SignalController& c, const SignalGroup& g, double t) {
    const double since = wrap(wrap(t + c.offset, c.cycle) - g.greenStart, c.cycle);
    const double green = signalGroupGreen(c, g);
    if (since < green - 1e-9) return SignalColor::green;
    if (since < green + g.amber - 1e-9) return SignalColor::amber;
    return SignalColor::red;
}
std::vector<ValidationIssue> signalControlIssues(const Network& network, const AuthoringDefinition& d) {
    std::vector<ValidationIssue> issues;
    const auto add = [&](const char* code, std::string path) { issues.push_back({code, std::move(path)}); };
    for (std::size_t i = 0; i < network.detectors.size(); ++i) // §13; below 0 is validateNetwork's
        if (const double delay = network.detectors[i].delay; delay > 0 && !onGrid(delay, d.timeStep))
            add("INVALID_SIGNAL_TIMING", "detectors[" + std::to_string(i) + "].delay");
    std::set<std::string> ids;
    for (std::size_t i = 0; i < d.signalControllers.size(); ++i) {
        const auto& c = d.signalControllers[i];
        const auto p = "signalControllers[" + std::to_string(i) + "]";
        if (isBlank(c.id) || !ids.insert(c.id).second) add("INVALID_ID", p + ".id");
        if (c.rings != 1 && c.rings != 2) add("INVALID_SIGNAL_RING", p + ".rings");
        for (std::size_t k = 0; k < c.secondMaxTimes.size(); ++k)
            if (const auto& t = c.secondMaxTimes[k]; !(t.from >= 0 && t.from < t.to && t.to <= 86400)) add("INVALID_SIGNAL_TIMING", p + ".secondMaxTimes[" + std::to_string(k) + "]");
        if (c.actuated) { actuationIssues(c, p, network, d.timeStep, issues); continue; }
        const bool cycleOk = std::isfinite(c.cycle) && c.cycle > 0 && onGrid(c.cycle, d.timeStep);
        if (!cycleOk) { add("INVALID_SIGNAL_TIMING", p + ".cycle"); continue; }
        if (!std::isfinite(c.offset) || c.offset < 0 || c.offset >= c.cycle || !onGrid(c.offset, d.timeStep))
            add("INVALID_SIGNAL_TIMING", p + ".offset");
        if (c.groups.empty()) add("EMPTY_SIGNAL_CONTROLLER", p + ".groups");
        std::set<int> numbers;
        for (std::size_t j = 0; j < c.groups.size(); ++j) {
            const auto& g = c.groups[j];
            const auto q = p + ".groups[" + std::to_string(j) + "]";
            if (g.number <= 0 || !numbers.insert(g.number).second) add("DUPLICATE_SIGNAL_GROUP", q + ".number");
            const auto second = [&](double v) { return std::isfinite(v) && v >= 0 && v < c.cycle && onGrid(v, d.timeStep); };
            if (!second(g.greenStart)) add("INVALID_SIGNAL_TIMING", q + ".greenStart");
            if (!second(g.greenEnd) || g.greenEnd == g.greenStart) add("INVALID_SIGNAL_TIMING", q + ".greenEnd");
            else if (!std::isfinite(g.amber) || g.amber < 0 || !onGrid(g.amber, d.timeStep) ||
                     signalGroupGreen(c, g) + g.amber > c.cycle + 1e-9)
                add("INVALID_SIGNAL_TIMING", q + ".amber");
        }
    }
    for (std::size_t k = 0; k < network.signalHeads.size(); ++k) {
        const auto& h = network.signalHeads[k];
        if (h.controllerId.empty()) continue;
        const auto p = "signalHeads[" + std::to_string(k) + "]";
        const auto known = [&](int number) {
            return std::any_of(d.signalControllers.begin(), d.signalControllers.end(), [&](const auto& c) {
                return c.id == h.controllerId && std::any_of(c.groups.begin(), c.groups.end(), [&](const auto& g) { return g.number == number; }); });
        };
        if (!known(h.groupNumber)) add("UNKNOWN_SIGNAL_GROUP", p + ".groupNumber");
        if (h.permittedGroup && !known(h.permittedGroup)) add("UNKNOWN_SIGNAL_GROUP", p + ".permittedGroup");
    }
    return issues;
}
}
