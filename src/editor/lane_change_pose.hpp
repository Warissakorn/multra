#pragma once
#include "rear_axle_pose.hpp"

namespace multra {
// D834: a drawn lane change lasts this long at the speed before it (floor 5 m/s, D102). The mean of single lane
// changes in NHTSA DOT HS 809 702 (Lee, Olsen and Wierwille 2004), first lateral movement to settled; owner's choice.
inline constexpr double kDisplayLaneChangeSeconds = 6.28;
// A complete display journey from the first change, including overlapping changes
// and the subsequent settling of body heading. Progress is longitudinal travel,
// not elapsed time; the second pose() adds the time (D889). Engine lane occupancy
// remains instantaneous. Missing/inconsistent traces or geometry have no pose.
class LaneChangePath {
public:
    LaneChangePath(const Scenario&, const Vehicle&,
        const std::map<std::string,std::vector<Point>>& geometry,
        const std::map<std::string,ConnectorEquation>& equations, double maxStep=.1);
    bool matches(const Vehicle&) const;
    std::optional<AxleVehiclePose> pose(const Vehicle&) const;
    // D889: each change is also over after kDisplayLaneChangeSeconds, so a vehicle that slows or stops in the middle is
    // still drawn into its lane. `settled` is its pose on that lane alone. A vehicle that keeps its speed is drawn as above.
    std::optional<AxleVehiclePose> pose(const Vehicle&, std::uint64_t tick, double timeStep, const AxleVehiclePose& settled,
        const std::map<std::string,std::vector<Point>>& geometry, const std::map<std::string,ConnectorEquation>& equations) const;
private:
    struct Sample {double travel, arc;Point front;};
    std::vector<LaneChangeTrace> trace_;
    std::vector<RouteRemapTrace> remaps_;
    std::uint32_t destination_{};
    std::uint32_t type_{};
    double offset_{};
    std::vector<double> starts_; // travel at each change
    std::vector<std::vector<RoutePart>> lanes_; // the source route, then each change's target
    std::vector<Sample> samples_;
    std::optional<RearAxlePath> rolling_;
};
}
