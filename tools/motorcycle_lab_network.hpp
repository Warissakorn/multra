#pragma once
// The motorcycle lab (D751, docs/reference/MOTORCYCLE_LAB.md): three small scenes for watching
// MOTORCYCLES §4 -- filtering to the line, passing inside a wide lane, and keeping the kerb. A
// development bed, not a study and not an acceptance fixture for any gate, like the lateral lab
// (D457): built through the editor's own commands, committed as
// data/projects/motorcycle-lab.traffic.json, and `motorcyclelab` checks the file is this builder's
// output. Regenerate with multra-motorcycle-fixture, never by hand.
//
// Left-hand traffic, travel along +x, lane 0 the kerb lane (+y), scenes 60 m apart:
//   Signal queue  2 lanes of 3.5 m to a fixed-time head (30 s green, 3 s amber, 27 s red).
//   Wide lane     1 lane of 4.5 m to the same kind of head.
//   Kerb riding   1 lane of 3.5 m, no head.
// Every key value here is a lab placeholder: uncited, not a preset, not yet validated (rule 4;
// D178 waived for the lab, MOTORCYCLES §7). Volumes are plausible round numbers, not counts.
#include "lateral_lab_keys.hpp"
#include "../src/commands/behaviour_commands.hpp"
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/commands/connector_commands.hpp"
#include <filesystem>
#include <stdexcept>

namespace multra::fixture {
struct MotorcycleLab {
    ProjectDocument document;
    std::string queueRoute, wideRoute, kerbRoute; // one authored route per scene
};
inline constexpr auto kRiderBehaviour = "motorcycle-lab-rider";
// The rider behaviour's lane-sharing keys (MOTORCYCLES §6), lab placeholders.
inline LaneSharingParameters labLaneSharing() {
    LaneSharingParameters p;
    p.filterBelowSpeed = 5; p.filterStartGap = 30; p.desiredLateralPosition = LateralPosition::kerb;
    return p;
}

// `data` is the installed data directory: the catalogs are captured from it, so the project owns them.
inline MotorcycleLab motorcycleLab(const std::filesystem::path& data) {
    constexpr double gap = 60, length = 400, line = 350, exitLength = 200;
    const auto lane = [](const ProjectDocument& d, const std::string& id, std::size_t k) {
        for (const auto& l : d.network.links) if (l.id == id) return l.lanes.at(k).id;
        throw std::invalid_argument("UNKNOWN_LINK");
    };
    MotorcycleLab t;
    auto& d = t.document;
    d.network.id = "motorcycle-lab";
    d.network.drivingSide = DrivingSide::left;
    d.definition = AuthoringDefinition{};
    // A signalised approach of `lanes` lanes of `width` at y, with its own controller and a head per lane.
    const auto approach = [&](double y, int lanes, double width, const std::string& name) {
        const auto in = addLink(d, {{0, y}, {length, y}}, lanes, width);
        const auto out = addLink(d, {{length + 20, y}, {length + 20 + exitLength, y}}, lanes, width);
        editableLink(d, in).name = name;
        editableLink(d, out).name = name + " exit";
        const auto through = addConnectorRange(d, {in, lane(d, in, 0)}, {out, lane(d, out, 0)}, lanes, lanes);
        editableConnector(d, through).name = name + " through";
        SignalController controller{"", name + " signal", 60, 0, {}};
        controller.groups.push_back({1, "Through", 0, 30, 3});
        const auto controllerId = putSignalController(d, controller);
        for (int k = 0; k < lanes; ++k) {
            NetworkSignalHead head;
            head.lane = {in, lane(d, in, static_cast<std::size_t>(k))};
            head.position = line; head.controllerId = controllerId; head.groupNumber = 1;
            head.name = name + " stop line " + std::to_string(k + 1);
            putSignalHead(d, head);
        }
        return putRoute(d, {"", {in, through, out}});
    };
    // 1. Signal queue.
    t.queueRoute = approach(0, 2, 3.5, "Signal queue");
    putInput(d, {"", t.queueRoute, "car", 900, 0, 600, {}});
    putInput(d, {"", t.queueRoute, "motorcycle", 600, 0, 600, {}});
    // 2. Wide lane.
    t.wideRoute = approach(-gap, 1, 4.5, "Wide lane");
    putInput(d, {"", t.wideRoute, "car", 400, 0, 600, {}});
    putInput(d, {"", t.wideRoute, "motorcycle", 300, 0, 600, {}});
    // 3. Kerb riding.
    {
        const double y = -2 * gap;
        const auto road = addLink(d, {{0, y}, {1000, y}}, 1, 3.5);
        editableLink(d, road).name = "Kerb riding";
        t.kerbRoute = putRoute(d, {"", {road}});
        putInput(d, {"", t.kerbRoute, "car", 400, 0, 600, {}});
        putInput(d, {"", t.kerbRoute, "motorcycle", 300, 0, 600, {}});
    }
    changeRunSettings(d, 900, 0.1);

    // Behaviours: the project owns the installed catalogs and every behaviour carries the lab lateral keys.
    // The motorcycle type runs a copy that also carries the lane-sharing keys and D95's pair: without a
    // discretionary span a rider is clamped inside its lane and cannot pass a car in a 3.5 m lane.
    auto catalog = resolveDemandCatalog(*d.definition, data);
    for (auto& b : catalog.behaviours) b.lateral = labLateralKeys();
    auto rider = catalog.behaviours.front();
    rider.id = kRiderBehaviour;
    rider.lateral.lateralMinDistanceStanding = 0.2; rider.lateral.lateralMinDistanceAt50 = 0.5; // a rider's own, smaller
    rider.lateral.sharing = labLaneSharing();
    rider.discretionaryLaneChangeThreshold = 0.5; rider.acceptedDecelerationTrailingVehicle = 1;
    rider.speedGainEagerness.reset(); // D841: D95's pair in place of the default's LC2013 incentive
    for (auto& type : catalog.vehicleTypes) if (type.id == "motorcycle") type.behaviourId = kRiderBehaviour;
    catalog.behaviours.push_back(rider);
    putDemandCatalog(d, std::move(catalog));
    return t;
}
}
