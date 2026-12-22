#pragma once
#include "../core/types.hpp"
#include <map>
#include <optional>
#include <string>
#include <vector>

// Where measurement lines lie on routes and how a front moves past them (D653, D846). A route may drive a
// section again on a later lap (D824), so a line is met once per pass and never "at the route's place".
namespace multra {
// D653: a front exactly at a line has not passed it. STOP_LINES §2 puts the line where the front stops, and
// LINE_STOP (D652) rests it there. A line at a route's start is passed on insertion: a vehicle is placed there.
inline bool pastLine(double front, double line) { return front > line || (line == 0 && front >= 0); }
// One lane's place of a measured line.
struct CounterLine { std::string segmentId; double position{}; bool operator==(const CounterLine&) const = default; };
// A front as a route holds it.
struct RouteFront { std::size_t route{}; double distance{}; };
// A line's route distances: per route slot, one per meeting, ascending; empty where the route misses it.
class LinePlaces {
public:
    LinePlaces() = default;
    LinePlaces(const ScenarioIndex&, const std::vector<CounterLine>&);
    const std::vector<double>& on(std::size_t route) const { return at_[route]; }
    // The first meeting the front has not passed; none past the last one.
    std::optional<double> ahead(std::size_t route, double front) const;
    // The front a drive ended with before landing, on the side of a line at the jump's own station that the
    // landed front is on: rounding the shift must not pass that line twice or never.
    double beforeLanding(const RouteFront& before, const RouteFront& landed) const;
private:
    std::vector<std::vector<double>> at_;
};
// Whether both fronts have the line ahead over the same segments at the same distance: one physical queue.
bool sameWayToLine(const ScenarioIndex&, const LinePlaces&, const RouteFront&, const RouteFront&);
// D824: the metres a routing event moved the front's route distance by, without driving them (a lap back, or
// onto a way out); 0 for a decision that keeps the distance.
double landingShift(const Scenario&, const RoutingEvent&);
// The vehicles that landed elsewhere at the end of this tick, and where their front was before: the drive
// from the previous state ends there, and the next one starts at the published distance.
std::map<std::uint64_t, RouteFront> frontsBeforeLanding(const SimState&);
// Where a lane change puts a front of a vehicle `length` long, by the index's whole-vehicle spans; none when no
// span holds it or two disagree, which proves nothing. A change of coordinates, never a drive.
std::optional<double> frontAfterLaneChange(const ScenarioIndex&, const RouteFront& before, std::size_t target, double length);
}
