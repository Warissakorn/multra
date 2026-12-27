#pragma once
#include "event_types.hpp"
#include "line_state_types.hpp"
#include "signal_actuation_types.hpp"
#include "w74_types.hpp"
#include <cstdint>
#include <memory>
#include <optional>
#include <string>
#include <vector>

// The run's state: everything a tick reads and rewrites. Split from types.hpp by M4.1 slice 1 (D853),
// which includes it; the scenario and its index are only pointed to here.
namespace multra {
struct Scenario;
struct ScenarioIndex;
enum class FollowingMode { free, approaching, following, braking };
// A model decision, also the FIFO entry for PERCEPTION §5. Empty w74 on a prototype decision.
struct FollowingResult {
    double acceleration{}; FollowingMode mode{}; std::optional<W74State> w74;
    bool operator==(const FollowingResult&) const = default;
};
struct PendingVehicle {
    std::uint64_t id{};
    // SLOTS in the canonical Scenario, not ids. A Scenario is immutable and sorted by id from
    // createSimulation onwards, so an index names exactly the object an id named -- and a tick
    // copies, compares and sorts the whole vehicle list, which three std::strings per vehicle
    // made the most expensive thing the engine did. Resolution happens once, where the vehicle
    // is created; nothing downstream looks an id up again.
    //
    // kNoInput marks a vehicle placed directly rather than released by an input. Only tests do
    // that; nothing indexes `inputs` with it, and it serialises as an empty inputId.
    static constexpr std::uint32_t kNoInput = 0xffffffffU;
    std::uint32_t inputIndex{kNoInput}, routeIndex{}, typeIndex{};
    double scheduledTime{}, desiredSpeed{}, driverFactor{};
    // M3.3.3a (D137): hashed at generation, never redrawn; present iff the scenario holds any
    // w74 behaviour (docs/reference/W74.md §5). Last, so brace-initialisation keeps its meaning.
    std::optional<W74Traits> w74Traits;
    // M3.3.3b (D641): zW, hashed at generation and never redrawn; present iff the scenario holds any
    // w99 behaviour (docs/reference/W99.md §5). After w74Traits for the same reason.
    std::optional<double> w99Trait;
    // W99 §5a (D647): the driver's CC1 share u(16), present iff a w99 behaviour has cc1Curve.
    std::optional<double> w99Cc1Share;
    // INPUT_STREAMS §4, set only under perInput: the key of the input or lot that made the vehicle and
    // its ordinal there, which its hashed routing draws use. Zero under shared, so states are unchanged.
    std::uint64_t streamKey{}; std::uint32_t ordinal{};
    bool operator==(const PendingVehicle&) const = default;
};
// D101: a vehicle's last lane change, of either kind -- the tick it started and the route it left.
// Inside SimState, so a copied state replays exactly; read only by the discretionary hold.
struct LastLaneChange {
    std::uint64_t tick{}; std::uint32_t fromRoute{};
    bool operator==(const LastLaneChange&) const = default;
};
// Display reconstruction only. Stations are captured BEFORE the route remap;
// physics, admission and measurements never read this trace. Owned by SimState
// so replay/seek and a second change can reconstruct the same rolling body.
struct LaneChangeTrace {
    std::uint32_t fromRoute{}, toRoute{};
    double fromDistance{}, toDistance{}, speed{}; bool lateral{}; // D203: a lateral crossing, never slid
    std::uint64_t tick{}; // the step it was made in, so a slow or stopped changer is drawn across in time (D889)
    bool operator==(const LaneChangeTrace&) const = default;
};
// Display-only suffix selections made after physical lane changes. Route distance is unchanged.
struct RouteRemapTrace {
    std::uint32_t fromRoute{}, toRoute{};
    double at{};
    std::size_t afterChanges{};
    bool operator==(const RouteRemapTrace&) const = default;
};
struct SpeedGainDesire { double out{}, kerb{}, keep{}; bool operator==(const SpeedGainDesire&) const = default; }; // OVERTAKING_INCENTIVE §3 (D815)
struct Vehicle : PendingVehicle {
    double enteredTime{}, distance{}, speed{}, acceleration{};
    FollowingMode mode{FollowingMode::free};
    std::optional<LastLaneChange> lastLaneChange;
    std::vector<LaneChangeTrace> laneChangeTrace;
    std::vector<std::string> passedDecisions; // one selection per passage; cleared by a lap's jump (D824)
    // W74.md §7 / PERCEPTION §5: the previous applied decision's W74 regime and sign;
    // written only at publish, cleared when an applied decision has no W74 state.
    std::optional<W74State> w74State;
    std::vector<RouteRemapTrace> routeRemapTrace;
    // PERCEPTION §5: oldest first; empty with zero delay. Written only at insertion/publish.
    std::vector<FollowingResult> reactionHistory;
    double lateral{}, lateralSpeed{}; // LATERAL §4 (D188): body offset from its lane centre, and its rate
    std::optional<double> lateralTarget; // LATERAL §7 (D189): yT from the current lane's centre
    // B-6 (SPEED_DECISIONS §3-§4, §7, D223/D225): quantile kept once a decision or area is met (-1 before),
    // the piecewise free-flow time so far up to route distance freeFlowFrom, and the area speed (0: none).
    double desiredQuantile{-1}, freeFlowSoFar{}, freeFlowFrom{}, areaSpeed{};
    std::uint64_t deadEndTicks{}; // D581: consecutive ticks waiting at its dead end; 0 unless missedExitAfter
    std::uint64_t diffusionWait{}; // D613: likewise, toward diffusionTime
    std::uint64_t standstillTicks{}; // D618: consecutive ticks below 0.1 m/s; counted only under index.yields
    SpeedGainDesire speedGain; // OVERTAKING_INCENTIVE §3 (D815): LC2013's accumulated desires; 0 at insertion and after any change
    bool operator==(const Vehicle&) const = default;
};
// Parallel to Scenario::inputs, one entry each and in that order: createSimulation builds it
// that way, and stepSimulation asserts it. There is deliberately no id here -- it would be a
// second copy of Scenario::inputs[i].id, free to disagree with it (hard rule 3).
struct InputState {
    std::optional<double> nextArrival;
    std::vector<PendingVehicle> queue;
    std::uint32_t stream{}, generated{}; // INPUT_STREAMS §4: perInput only; zero under shared
    bool operator==(const InputState&) const = default;
};
// M8.4a (ZONES_AND_PARKING §4). A vehicle in a lot keeps its identity and type for its next trip.
struct ParkedVehicle {
    PendingVehicle vehicle; double admitted{}, dwellEnd{};
    bool operator==(const ParkedVehicle&) const = default;
};
// A vehicle that has come to the gate line: below walking pace, front within stopLineReach.
struct GateArrival {
    std::uint64_t vehicleId{}, since{};
    bool operator==(const GateArrival&) const = default;
};
// Parallel to Scenario::parkingLots. A released vehicle waits in its exit input's queue and is in
// `leaving` until inserted: it holds its space until then, so a blocked exit fills the lot.
struct LotState {
    std::vector<ParkedVehicle> parked; // sorted by (dwellEnd, id)
    std::vector<std::uint64_t> leaving;
    std::vector<GateArrival> gate;     // sorted by (since, id)
    std::uint32_t stream{}, generated{}; // INPUT_STREAMS §4: perInput only; zero under shared
    std::size_t occupied() const { return parked.size() + leaving.size(); }
    bool operator==(const LotState&) const = default;
};
struct SimState {
    // Detached at createSimulation; copies share only this immutable scenario.
    std::shared_ptr<const Scenario> scenario;
    // Derived from scenario alone; shared, never copied per tick.
    std::shared_ptr<const ScenarioIndex> index;
    std::uint32_t seed{}, randomState{};
    std::uint64_t tick{}, nextVehicleId{1}, completed{};
    double time{};
    std::vector<InputState> inputs;
    std::vector<Vehicle> vehicles;
    std::vector<SimEvent> events; // Latest step only.
    std::vector<StopService> stopService; // sorted by vehicle id; empty without a Stop zone
    std::vector<LotState> lots;           // parallel to scenario->parkingLots
    std::vector<RedRelease> redReleases;  // sorted by vehicle id; empty without red-running keys
    std::vector<ActuatedState> actuated;  // parallel to scenario->actuatedControllers (SIGNAL_ACTUATION §3)
    std::vector<std::optional<std::uint64_t>> detectorSince; // §13: occupied since this tick, parallel to scenario->detectors; empty without a delay
};
}
