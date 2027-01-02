#pragma once
#include "types.hpp"
#include <optional>
#include <string>
#include <vector>

namespace multra {
// TURN_ON_RED (D905): a turn that may pass its red head after a full stop, when nothing is coming that it would meet.
std::vector<ValidationIssue> turnOnRedIssues(const Scenario&);
// Resolves Scenario::turnsOnRed into RouteHead::redTurn and ScenarioIndex::foesOfRedTurn. After indexing route heads.
void indexTurnsOnRed(const Scenario&, ScenarioIndex&);
// The line this vehicle must stop at before it may turn on red, as a route distance: the first head ahead of it whose
// turn on red its route takes, while that head shows red. What refreshStops serves, as it serves a Stop line.
std::optional<double> redTurnLine(const Scenario&, const ScenarioIndex&, const Vehicle&, const VehicleRefs&,
                                  const std::vector<SignalColor>& headColors);
// Whether `self`, stopped at the head of turn `turn`, may go: at every place where the turn meets another movement no
// body stands, and no vehicle could come within the turn's gap time. One that a red head will stop first is not coming.
bool redTurnClear(const Scenario&, const ScenarioIndex&, std::size_t turn, const std::vector<Vehicle>&,
                  const std::vector<VehicleRefs>&, const std::vector<SignalColor>& headColors, std::uint64_t self);
}
