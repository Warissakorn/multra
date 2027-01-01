#pragma once
#include "tick.hpp"
#include "types.hpp"
#include <vector>

// The actuated controller's rules (docs/reference/SIGNAL_ACTUATION.md §3-§4, SIGNAL_RINGS.md §3). Every function is free
// of cost and effect in a scenario without an actuated controller.
namespace multra {
std::vector<ValidationIssue> actuationIssues(const Scenario&);
void indexActuation(const Scenario&, ScenarioIndex&);
// The first phase of each ring green, every other red, at tick 0.
ActuatedState startActuated(const ActuatedController&);
// What follows the ring's green on the calls of now: its next phase, the one it would enter across the barrier
// (noPhase: none), or the green phase itself when it rests.
std::size_t nextCalled(const ActuatedController&, const ActuatedState&, std::size_t ring);
// One controller at the end of tick `tick`: `present[p]` is whether a vehicle was in a zone of phase p
// at any moment of that tick. Changes the state to the colours the next tick runs under.
void advanceActuated(const ActuatedController&, double timeStep, const std::vector<char>& present,
                     std::uint64_t tick, ActuatedState&);
// The same where detectors have a delay (§13): `calling[p]` is whether a zone of phase p has been occupied for its delay.
void advanceActuated(const ActuatedController&, double timeStep, const std::vector<char>& present,
                     const std::vector<char>& calling, std::uint64_t tick, ActuatedState&);
// Every controller: presence from this tick's swept moves, then advanceActuated. `since` is SimState::detectorSince.
void advanceControllers(const Scenario&, const ScenarioIndex&, const std::vector<Vehicle>&,
                        const std::vector<VehicleRefs>&, const std::vector<detail::Move>&,
                        std::uint64_t tick, std::vector<ActuatedState>&, std::vector<std::optional<std::uint64_t>>& since);
// Per Scenario::detectors: whether a vehicle stands in the zone at the state's own time. For showing a
// run; the controllers use the whole tick's movement instead (§3). Empty without an actuated controller.
std::vector<char> occupiedDetectors(const SimState&);
// The maximum green in effect at run time `time` (SIGNAL_ACTUATION §14).
double maxGreenAt(const ActuatedController&, const ActuatedPhase&, double time);
SignalColor phaseColor(const ActuatedState&, std::size_t phase);
// D869 (PERMITTED_TURNS §2): what a head with two phases shows: green when either is, else amber when either is.
SignalColor eitherColor(SignalColor, SignalColor);
// Each head's second phase, and the conflict zones where a turn past such a head gives way. After routeHeads and routeZones.
void indexPermittedHeads(const Scenario&, ScenarioIndex&);
// A head's colour during the tick that starts at `time`, when `actuated` is the state at that time.
SignalColor headColor(const Scenario&, const ScenarioIndex&, const std::vector<ActuatedState>& actuated,
                      std::size_t head, double time);
// Seconds since the head turned red, for red running; infinite when it was red before the run.
double headRedElapsed(const Scenario&, const ScenarioIndex&, const std::vector<ActuatedState>& actuated,
                      std::size_t head, std::uint64_t tick, double time);
}
