#pragma once
// SIGNAL_RINGS row RNG15 (D861): the four-leg (fixture::shippedFourLeg) under an actuated eight-phase, two-ring plan,
// data/projects/four-leg-eight-phase.traffic.json. Not a study: roads, demand and cool-down are the four-leg's, so the two
// files compare one junction under two controls, and every time below is a round number, not a timing sheet's.
//   ring 1: 1 West right | 2 East through || 3 South right | 4 North through
//   ring 2: 5 East right | 6 West through || 7 North right | 8 South through
// A right turn runs in its own phase, before the through movement it crosses. Left turns share the kerb lane, so they
// run with their through phase. Regenerate with multra-eight-phase-fixture, never by hand; `signalrings` checks the file.
#include "four_leg_network.hpp"
#include "../src/commands/detector_commands.hpp"
#include <map>

namespace multra::fixture {
inline ProjectDocument eightPhaseFourLeg() {
    auto d = shippedFourLeg();
    d.network.id = "four-leg-eight-phase";
    auto controller = d.definition->signalControllers.at(0);
    struct Pair { int through, right; };
    const std::map<int, Pair> phases{{1, {6, 1}}, {2, {2, 5}}, {3, {8, 3}}, {4, {4, 7}}}; // by the fixed plan's group: West, East, South, North
    std::map<int, SignalGroup> groups;
    for (const auto& approach : controller.groups) {
        const auto [through, right] = phases.at(approach.number);
        for (const int n : {through, right}) {
            // The fixed plan's own times stay with the approach's phases: Fixed time still runs the split phasing.
            auto g = approach; g.number = n; g.name = approach.name + (n == right ? " right" : " through");
            PhaseActuation a{5, n == right ? 15. : 30., 2, 2, PhaseRecall::none, true, {}};
            a.dualEntry = n % 2 == 0; g.actuation = a; groups[n] = g;
        }
    }
    for (auto& h : d.network.signalHeads) {
        const auto [through, right] = phases.at(h.groupNumber);
        h.groupNumber = detail::link(d, h.lane.linkId).lanes.back().id == h.lane.laneId ? right : through;
        // One zone a lane, 11.5 m long, ending half a metre before the stop line.
        groups[h.groupNumber].actuation->detectorIds.push_back(putDetector(d, {"", h.name + " detector", h.lane, "", h.position - 12, 11.5}));
    }
    controller.actuated = true; controller.rings = 2; controller.groups.clear();
    for (const auto& [n, g] : groups) controller.groups.push_back(g);
    putSignalController(d, controller);
    validateDocument(d);
    return d;
}
}
