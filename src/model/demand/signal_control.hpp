#pragma once
#include "definition.hpp"
#include "../network/network.hpp"
#include "../network/right_of_way.hpp"
#include <compare>
#include <optional>
#include <string>
#include <utility>
#include <vector>

namespace multra {
// M2.7b. The compile-time expansion of Signal Controllers into ordinary core SignalPrograms, and
// the checks an authored controller must pass first. Pure functions: no I/O, no Qt.

// The program a group expands to: green, amber, red, starting at greenStart, with an offset that
// puts the controller's cycle second back where it belongs. Zero-length phases are left out.
SignalProgram signalGroupProgram(const SignalController&, const SignalGroup&);
// Of the fixed-time controllers only.
std::vector<SignalProgram> signalGroupPrograms(const std::vector<SignalController>&);
// M4.1 (SIGNAL_ACTUATION §10.2): an actuated controller as the engine runs it, phase ids as programs'.
ActuatedController actuatedController(const SignalController&, double clockStart = 0);
// Every controller into the definition a run compiles: programs, or an actuated controller.
void appendSignalControl(const std::vector<SignalController>&, ScenarioDefinition&, double clockStart = 0);
// The colour a group shows at simulation time t, straight from the authored numbers. Tests and
// the timing diagram read it; the run uses the expanded program.
SignalColor signalGroupColorAt(const SignalController&, const SignalGroup&, double t);
// Seconds of green, derived: (greenEnd - greenStart) mod cycle.
double signalGroupGreen(const SignalController&, const SignalGroup&);
// Takes detectors the network no longer has out of every phase.
void pruneDetectorReferences(std::vector<SignalController>&, const Network&);
// The actuated controllers a signal head shows, by index: what a reader of fixed greens refuses.
std::vector<std::size_t> shownActuatedControllers(const Network&, const std::vector<SignalController>&);
// A3: what the fixed plan can say about a group as a phase. `maxGreen` is its green. `allRed` runs from the end
// of its amber to the next green; unset when another group shows green or amber then, or there is no other
// group. Minimum green and passage are not in a fixed plan.
struct PhaseSeed { double maxGreen{}; std::optional<double> allRed; };
PhaseSeed phaseSeed(const SignalController&, std::size_t group);
// Whether two groups are green at once in the fixed plan: one ring would serve them one after the other.
bool plansOverlap(const SignalController&);
// SIGNAL_RINGS §4.2: the pairs of phases (ring 1's number first) that two rings may show green together though traffic
// behind their `heads` crosses, or merges into one lane. A turn that waits for a gap is a wanted one, so it is told,
// never refused. Empty for one ring and for fixed time.
std::vector<std::pair<int, int>> crossingPhases(const Network&, const SignalController&, const std::vector<NetworkSignalHead>& heads);
// PERMITTED_TURNS §4 (D869): where traffic past a head with a second group crosses traffic past another head of its
// controller that may be green with that group, and is not made to give way there. `authored`: an area holds the place with another
// priority. Fixed time compares the plan's greens, two rings the barrier.
struct UnyieldedCrossing { std::string otherHeadId; ControlPathRef turn, other; SurfaceOverlap overlap; bool authored{}; };
std::vector<UnyieldedCrossing> unyieldedCrossings(const Network&, const std::vector<SignalController>&, const NetworkSignalHead&);
struct PhaseRef { std::string controllerId; int groupNumber{}; auto operator<=>(const PhaseRef&) const = default; };
// The phases the signal heads of a detector's lane show: on that lane or path, else on the Connector
// paths that leave the lane. In controller and group order; empty when no head stands there.
std::vector<PhaseRef> phasesAtDetector(const Network&, const AuthoringDefinition&, const NetworkDetector&);
// Timing, numbering and head references. Paths name the authored field
// (`signalControllers[i].groups[j].greenEnd`, `signalHeads[k].groupNumber`).
std::vector<ValidationIssue> signalControlIssues(const Network&, const AuthoringDefinition&);
}
