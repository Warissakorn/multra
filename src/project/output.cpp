#include "json.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <type_traits>

namespace multra {
namespace {
const char* colorName(SignalColor color) {
    switch (color) { case SignalColor::red: return "red"; case SignalColor::amber: return "amber";
                     case SignalColor::green: return "green"; }
    return "invalid";
}
const char* modeName(FollowingMode mode) {
    switch (mode) { case FollowingMode::free: return "free"; case FollowingMode::approaching: return "approaching";
                   case FollowingMode::following: return "following"; case FollowingMode::braking: return "braking"; }
    return "invalid";
}
// A vehicle carries scenario SLOTS, not names; a checkpoint carries the names, because it is
// read by people and by the frozen fixtures and a slot means nothing outside one Scenario.
Json pendingJson(const Scenario& scenario, const PendingVehicle& v) {
    const std::string inputId = v.inputIndex == PendingVehicle::kNoInput ? std::string{}
                                                                        : scenario.inputs[v.inputIndex].id;
    Json j{{"id", v.id}, {"inputId", inputId}, {"routeId", scenario.routes[v.routeIndex].id},
            {"vehicleTypeId", scenario.vehicleTypes[v.typeIndex].id},
            {"scheduledTime", v.scheduledTime}, {"desiredSpeed", v.desiredSpeed}, {"driverFactor", v.driverFactor}};
    // Only when present (W74.md §9), so prototype checkpoints keep their bytes.
    if (const auto& t = v.w74Traits)
        j["w74Traits"] = {{"zBx", t->zBx}, {"zEx", t->zEx}, {"zCx", t->zCx}, {"zOp", t->zOp}, {"zOsc", t->zOsc}};
    if (v.w99Trait) j["w99Trait"] = *v.w99Trait; // W99 §5 (D641), only when present
    if (v.w99Cc1Share) j["w99Cc1Share"] = *v.w99Cc1Share; // §5a (D647), only when present
    if (scenario.randomStreams == RandomStreams::perInput) j["ordinal"] = v.ordinal; // INPUT_STREAMS §4
    return j;
}
Json optionalNumber(const std::optional<double>& value) { return value ? Json(*value) : Json(nullptr); }
}
Json eventJson(const SimEvent& event) {
    return std::visit([](const auto& e) -> Json {
        using T = std::decay_t<decltype(e)>;
        Json j{{"time", e.time}};
        if constexpr (std::is_same_v<T, SignalEvent>) {
            j["kind"] = "signal"; j["signalId"] = e.signalId; j["color"] = colorName(e.color);
        } else {
            j["vehicleId"] = e.vehicleId;
            if constexpr (std::is_same_v<T, DepartedEvent>) {
                j["kind"] = "departed"; j["routeId"] = e.routeId;
                j["scheduledTime"] = e.scheduledTime; j["desiredSpeed"] = e.desiredSpeed;
            } else if constexpr (std::is_same_v<T, MovedEvent>) {
                j["kind"] = "moved"; j["segmentId"] = e.segmentId; j["position"] = e.position;
                j["speed"] = e.speed; j["acceleration"] = e.acceleration;
            } else if constexpr (std::is_same_v<T, SegmentEnteredEvent>) {
                j["kind"] = "segment-entered"; j["segmentId"] = e.segmentId;
            } else if constexpr (std::is_same_v<T, SafetyClampEvent>) j["kind"] = "safety-clamp";
            else if constexpr (std::is_same_v<T, RoutingEvent>) {
                j["kind"]="routing";j["decisionId"]=e.decisionId;j["fromRouteId"]=e.fromRouteId;j["toRouteId"]=e.toRouteId;
            }
            else if constexpr (std::is_same_v<T, RedRunningEvent>) { j["kind"] = "red-running"; j["headId"] = e.headId; } // B-9 (D238)
            else if constexpr (std::is_same_v<T, MissedExitEvent>) { // D581
                j["kind"] = "missed-exit"; j["fromRouteId"] = e.fromRouteId; j["toRouteId"] = e.toRouteId;
            }
            else if constexpr (std::is_same_v<T, DiffusedEvent>) { j["kind"] = "diffused"; j["routeId"] = e.routeId; } // D613
            else if constexpr (std::is_same_v<T, LaneChangeEvent>) {
                j["kind"] = "lane-change"; j["fromRouteId"] = e.fromRouteId; j["toRouteId"] = e.toRouteId;
            } else {
                j["kind"] = "arrived"; j["routeId"] = e.routeId; j["travelTime"] = e.travelTime;
                j["departureDelay"] = e.departureDelay; j["freeFlowTime"] = e.freeFlowTime;
            }
        }
        return j;
    }, event);
}
Json checkpointJson(const SimState& state) {
    // Every slot in the state is a position in this scenario, so there is nothing to serialise
    // without it. Say that, rather than dereferencing a null.
    if (!state.scenario) throw std::invalid_argument("Checkpoint requires a scenario");
    const auto& scenario = *state.scenario;
    const bool perInput = scenario.randomStreams == RandomStreams::perInput;
    Json vehicles = Json::array(), inputs = Json::array();
    for (const auto& vehicle : state.vehicles) {
        auto j = pendingJson(scenario, vehicle);
        if(!vehicle.passedDecisions.empty())j["passedDecisions"]=vehicle.passedDecisions;
        j["enteredTime"] = vehicle.enteredTime; j["distance"] = vehicle.distance;
        j["speed"] = vehicle.speed; j["acceleration"] = vehicle.acceleration; j["mode"] = modeName(vehicle.mode);
        // Only on a w74 road (W74.md §9), so prototype checkpoints keep their bytes.
        if (const auto& w = vehicle.w74State) {
            static constexpr const char* regimes[] = {"free", "approaching", "following", "emergency"};
            j["w74State"] = {{"regime", regimes[static_cast<int>(w->regime)]}, {"sign", w->sign}};
        }
        // B-6 (SPEED_DECISIONS §5, D223): only once a decision was passed, so other checkpoints keep their bytes.
        if (vehicle.desiredQuantile >= 0) {
            j["desiredQuantile"] = vehicle.desiredQuantile;
            j["freeFlowSoFar"] = vehicle.freeFlowSoFar; j["freeFlowFrom"] = vehicle.freeFlowFrom;
        }
        if (vehicle.areaSpeed > 0) j["areaSpeed"] = vehicle.areaSpeed; // B-6 §7 (D225): only inside an area
        vehicles.push_back(std::move(j));
    }
    for (std::size_t i = 0; i < state.inputs.size(); ++i) {
        Json queue = Json::array();
        for (const auto& pending : state.inputs[i].queue) queue.push_back(pendingJson(scenario, pending));
        inputs.push_back({{"id", scenario.inputs[i].id},
                          {"nextArrival", optionalNumber(state.inputs[i].nextArrival)}, {"queue", queue}});
        // INPUT_STREAMS §4: only under perInput, so shared checkpoints keep their bytes.
        if (perInput) { inputs.back()["stream"] = state.inputs[i].stream; inputs.back()["generated"] = state.inputs[i].generated; }
    }
    Json result{{"tick", state.tick}, {"randomState", state.randomState}, {"nextVehicleId", state.nextVehicleId},
                {"completed", state.completed}, {"vehicles", vehicles}, {"inputs", inputs}};
    // M8.5 (D160): a parked vehicle is in no list above; only with a lot, so other checkpoints keep their bytes.
    if (!state.lots.empty()) {
        Json lots = Json::array();
        for (std::size_t i = 0; i < state.lots.size(); ++i) {
            const auto& lot = state.lots[i];
            Json parked = Json::array(), gate = Json::array();
            for (const auto& p : lot.parked) {
                auto j = pendingJson(scenario, p.vehicle); j["admitted"] = p.admitted; j["dwellEnd"] = p.dwellEnd;
                parked.push_back(std::move(j));
            }
            for (const auto& g : lot.gate) gate.push_back({{"vehicleId", g.vehicleId}, {"since", g.since}});
            lots.push_back({{"id", scenario.parkingLots[i].id}, {"parked", parked}, {"leaving", lot.leaving}, {"gate", gate}});
            if (perInput) { lots.back()["stream"] = lot.stream; lots.back()["generated"] = lot.generated; }
        }
        result["lots"] = std::move(lots);
    }
    // SIGNAL_ACTUATION §5: only with an actuated controller, so other checkpoints keep their bytes.
    if (!state.actuated.empty()) {
        static constexpr const char* intervals[] = {"green", "amber", "allRed", "red"};
        const auto phase = [](std::size_t p) { return p == noPhase ? Json(nullptr) : Json(p); };
        const auto ticks = [](const std::optional<std::uint64_t>& t) { return t ? Json(*t) : Json(nullptr); };
        Json controllers = Json::array();
        for (std::size_t i = 0; i < state.actuated.size(); ++i) {
            const auto& a = state.actuated[i];
            Json calls = Json::array(), redSince = Json::array();
            for (const char call : a.calls) calls.push_back(call != 0);
            for (const auto& since : a.redSince) redSince.push_back(ticks(since));
            const auto ringJson = [&](const RingState& r) {
                return Json{{"phase", phase(r.phase)}, {"next", phase(r.next)}, {"interval", intervals[static_cast<int>(r.interval)]},
                    {"since", r.since}, {"lastPresence", r.lastPresence}, {"conflictSince", ticks(r.conflictSince)}, {"maxedOut", r.maxedOut}};
            };
            // One ring on one side is written flat, as before two rings existed (SIGNAL_RINGS §4).
            const auto& phases = scenario.actuatedControllers[i].phases;
            const bool flat = std::all_of(phases.begin(), phases.end(), [](const auto& p) { return p.ring == 0 && p.side == 0; });
            Json controller = flat ? ringJson(a.rings.front()) : Json::object();
            controller["id"] = scenario.actuatedControllers[i].id; controller["calls"] = calls; controller["redSince"] = redSince;
            if (!flat) {
                controller["side"] = a.side; controller["crossing"] = a.crossing;
                for (const auto& r : a.rings) { controller["rings"].push_back(ringJson(r)); controller["rings"].back()["ready"] = r.ready; }
            }
            controllers.push_back(std::move(controller));
        }
        result["actuated"] = std::move(controllers);
        for (std::size_t d = 0; d < state.detectorSince.size(); ++d) // §13: only where a detector has a delay
            if (state.detectorSince[d]) result["detectorSince"][scenario.detectors[d].id] = *state.detectorSince[d];
    }
    return result;
}
Json summaryJson(const RunSummary& summary) {
    Json j{{"validation", "not-yet-validated"}, {"completed", summary.completed}, {"safetyClamps", summary.safetyClamps},
           {"meanTravelTime", optionalNumber(summary.meanTravelTime)}, {"meanDelay", optionalNumber(summary.meanDelay)}};
    if (summary.removed) j["removed"] = summary.removed; // D613: only when some vehicle was, so other runs keep their bytes
    return j;
}
}
