#pragma once
#include "definition.hpp"
#include "../network/network.hpp"

namespace multra {
// M2.7b. The compile-time expansion of Signal Controllers into ordinary core SignalPrograms, and
// the checks an authored controller must pass first. Pure functions: no I/O, no Qt.

// The program a group expands to: green, amber, red, starting at greenStart, with an offset that
// puts the controller's cycle second back where it belongs. Zero-length phases are left out.
SignalProgram signalGroupProgram(const SignalController&, const SignalGroup&);
// Of the fixed-time controllers only.
std::vector<SignalProgram> signalGroupPrograms(const std::vector<SignalController>&);
// M4.1 (SIGNAL_ACTUATION §10.2): an actuated controller as the engine runs it, phase ids as programs'.
ActuatedController actuatedController(const SignalController&);
// Every controller into the definition a run compiles: programs, or an actuated controller.
void appendSignalControl(const std::vector<SignalController>&, ScenarioDefinition&);
// The colour a group shows at simulation time t, straight from the authored numbers. Tests and
// the timing diagram read it; the run uses the expanded program.
SignalColor signalGroupColorAt(const SignalController&, const SignalGroup&, double t);
// Seconds of green, derived: (greenEnd - greenStart) mod cycle.
double signalGroupGreen(const SignalController&, const SignalGroup&);
// Takes detectors the network no longer has out of every phase.
void pruneDetectorReferences(std::vector<SignalController>&, const Network&);
// The actuated controllers a signal head shows, by index: what a reader of fixed greens refuses.
std::vector<std::size_t> shownActuatedControllers(const Network&, const std::vector<SignalController>&);
// Timing, numbering and head references. Paths name the authored field
// (`signalControllers[i].groups[j].greenEnd`, `signalHeads[k].groupNumber`).
std::vector<ValidationIssue> signalControlIssues(const Network&, const AuthoringDefinition&);
}
