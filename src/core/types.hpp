#pragma once

#include "branching_types.hpp"
#include "event_types.hpp"
#include "lateral_types.hpp"
#include "line_state_types.hpp"
#include "parking_types.hpp"
#include "random_streams.hpp"
#include "signal_actuation_types.hpp"
#include "speed_decision_types.hpp"
#include "state_types.hpp"
#include "w74_types.hpp"
#include "w99_types.hpp"
#include "yield_types.hpp"
#include <cstdint>
#include <limits>
#include <memory>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace multra {
// Runtime contract: metres, seconds, m/s and m/s². No UI or file-format types.
struct Segment { std::string id; double length{}; std::vector<std::string> next; double curvature{}; }; // 1/m (D212): 0 straight
struct Route {
    std::string id; std::vector<std::string> segmentIds;
    // D165 (BEHAVIOUR_LAB.md §1.1): the route closes on itself and its vehicles never arrive.
    // Last, so every existing brace-initialisation keeps its meaning.
    bool circuit{};
    double leadIn{}; // D459: distance before a joined chain's first Link, for the free-flow time
    bool operator==(const Route&) const = default;
};
struct DriverBehaviour {
    std::string id;
    double standstillDistance{}, additiveSafetyDistance{}, multiplicativeSafetyDistance{};
    double followingTime{}, speedThreshold{};
    // M3.2.8c: Vissim's "Maximum deceleration for cooperative braking" (m/s², positive). Without
    // it the behaviour does not brake cooperatively for a changer that is still moving (D90).
    std::optional<double> maxDecelerationCooperativeBraking;
    // M3.2.8c (D95): a vehicle on a full route changes to an adjacent one by choice when it can
    // accelerate harder there by at least the threshold (m/s², ours; Vissim has none), and the
    // trailing vehicle there brakes at no more than the accepted deceleration (m/s², positive).
    // Both or neither: without them the behaviour makes no discretionary change.
    std::optional<double> discretionaryLaneChangeThreshold, acceptedDecelerationTrailingVehicle;
    // D101: seconds after a vehicle's last lane change (either kind) during which it makes no
    // discretionary change. Ours; Vissim has none. Without it there is no hold.
    std::optional<double> discretionaryLaneChangeHoldTime;
    // Present iff the behaviour's model is `w74` (schema 25, D136); its prototype fields are then
    // unused and never written. Last, so every existing brace-initialisation keeps its meaning.
    std::optional<W74Parameters> w74;
    // M4.2 (D147, docs/reference/AMBER.md): at an amber head the vehicle goes when it cannot stop
    // before the line at this deceleration (m/s², positive). Absent, amber holds like red (D36).
    // After w74, so every existing brace-initialisation keeps its meaning.
    std::optional<double> amberDeceleration;
    PerceptionParameters perception; // M3.5 (PERCEPTION.md §6, D181); each later field last, as above
    LateralParameters lateral; // M3.7 (LATERAL.md §9, D187)
    std::optional<double> curveLateralAcceleration, kerbLaneBias, commitmentDeceleration, mandatoryDecelerationOwn, mandatoryDecelerationTrailingVehicle, stopDwellTime; // m/s²: D212, D215, D219, D221; s: B-8 Stop dwell (D231)
    std::optional<double> driverFactorSpread, redRunningShare, redRunningTime; // B-4 (DRIVER_FACTOR, D236): the factor's deviation; B-9 (RED_RUNNING, D238): a pair
    bool stopFloor{}; // runtime only, never in a file: set by createSimulation from clampRules.standingStopFloor and amberDeceleration (LINE_APPROACH §7, D258)
    bool lineRest{}; // runtime only: clampRules.lineRest for a w74/w99 behaviour or one carrying amberDeceleration (LINE_STOP §5, D652)
    bool standingTarget{}, stopArrival{}; // runtime only, off by default: the M6 sweep's engine levers D and E (M6_SWEEP §4, D546)
    std::optional<double> missedExitAfter; // s at a dead end, then the vehicle gives up its turn (LANE_LOCKS B, D581); absent: never
    std::optional<double> diffusionTime; // s at a dead end, then the vehicle is removed (DIFFUSION, D613); absent: never
    std::optional<double> inattentionDuration, inattentionProbability; // START_UP §3 (D608): a pair; absent: always attentive
    std::optional<double> yieldTime, yieldTimeDeviation, yieldTimeMinimum, yieldTimeMaximum, impatience, timeToImpatience; // s (Aimsun), SUMO: YIELD_IMPATIENCE (D618)
    std::optional<double> lineSetback; // m, LINE_SETBACK (D670): under lineRest, rest this far short of a signal head's line; absent: 1 m (D677)
    std::optional<W99Parameters> w99; // present iff the model is `w99` (W99.md §9, D639); Run refuses it until composition
    std::optional<double> speedGainEagerness, kerbEagerness, speedGainKerbFactor, speedGainRemainTime; // OVERTAKING_INCENTIVE §2 (D815): SUMO LC2013's lcSpeedGain, lcKeepRight, lcSpeedGainRight, lcSpeedGainRemainTime (s)
    bool operator==(const DriverBehaviour&) const = default;
};
struct VehicleAxles { double wheelbase{}, frontOverhang{}, rearOverhang{}; bool operator==(const VehicleAxles&) const = default; };
// S1.2 (STUDY_PERIODS §7, D270): a cited passenger-car unit. Absent is unknown; Micro never reads it.
struct Pcu { double value{}; std::string source; bool operator==(const Pcu&) const = default; };
struct VehicleType {
    std::string id;
    double length{}, width{};
    SpeedRange desiredSpeed;
    double maxAcceleration{}, comfortableDeceleration{}, maxDeceleration{};
    std::string behaviourId; std::optional<int> kerbLanes; // B-7 (LANE_PREFERENCE, D234): enters on lanes 0..N-1
    std::vector<AccelerationPoint> accelerationCurve; // START_UP §2 (D608); empty: maxAcceleration at every speed
    // Display kinematics only; traffic following/reservations still use length.
    std::optional<VehicleAxles> axles; std::optional<Pcu> pcu;
    bool operator==(const VehicleType&) const = default;
};
inline VehicleAxles vehicleAxles(const VehicleType& type) {
    // Nominal proportions for old catalogs, not calibrated vehicle dimensions.
    return type.axles.value_or(VehicleAxles{.6*type.length,.2*type.length,.2*type.length});
}
// One period of an input's volume (M2.2). A counted 15-minute table is a list of these.
struct VolumeInterval {
    double startTime{}, endTime{}, vehiclesPerHour{};
    bool operator==(const VolumeInterval&) const = default;
};
struct VehicleInput {
    std::string id, routeId, vehicleTypeId;
    double vehiclesPerHour{}, startTime{}, endTime{};
    // Relative weights, one per lane `routeLaneChains` currently expands `routeId` into, in that
    // same order (M1.26.1). Empty is the default and means "split equally" -- the M1.26 behaviour
    // -- and a size that no longer matches the route's lane count (the network was edited after
    // the shares were set) is treated the same as empty rather than misapplied to the wrong lane.
    // Normalised by their sum at compile time; the values themselves need not sum to 1.
    std::vector<double> laneShares;
    // Authoring only, like laneShares (M2.2): the volume per period, ordered and non-overlapping.
    // Empty means the one period [startTime, endTime) at vehiclesPerHour -- every input before
    // M2.2. When set it is the source, and startTime/endTime/vehiclesPerHour are DERIVED from it
    // (deriveInputTotals) so tables still read one figure; buildScenario expands it into one core
    // input per period and the core never sees it.
    std::vector<VolumeInterval> intervals;
    // Authoring only (M2.3): a composition from data/compositions/ instead of one vehicle type.
    // Non-empty means vehicleTypeId is unused; resolveCatalogs expands it into one input per type.
    std::string compositionId;
    // Authoring only (M2.4): a static routing decision instead of one route. Non-empty means
    // routeId is unused; the decision's routes and relative flows split the volume.
    std::string routingDecisionId;
    // Authoring only (M2.1.1): no route at all. Vehicles enter on this Link and follow the
    // network -- an equal share at every branch, and a placed routing decision's flows where they
    // meet one. buildScenario expands it into one core input per complete path.
    std::string linkId;
    // Authoring only (D142, schema 26): the volume is the entry decision's turning counts, summed
    // per interval -- a count sheet typed once. `intervals` and the scalars are then DERIVED from
    // that decision (syncCountedVolumes) and never written; off, the input's volume is the
    // authority and the counts are proportions only (D46).
    bool volumeFromCounts{};
    bool operator==(const VehicleInput&) const = default;
};
struct SignalPhase { double duration{}; SignalColor color{}; bool operator==(const SignalPhase&) const = default; };
struct SignalProgram {
    std::string id; double offset{}; std::vector<SignalPhase> phases;
    bool operator==(const SignalProgram&) const = default;
};
struct SignalHead {
    std::string id, segmentId; double position{}; std::string programId;
    std::string permittedProgramId{}; // D869 (PERMITTED_TURNS §2): a second program or phase; green when either is
};
// TURN_ON_RED (D905), compiled from a head's `turnOnRed`: the route that follows `path` after the head may pass it on red,
// after a full stop. `foes` are the places [entry, exit] on other segments where the turn meets other movements.
struct RedTurnFoe { std::string segmentId; double entry{}, exit{}; bool operator==(const RedTurnFoe&) const = default; };
struct TurnOnRed {
    std::string headId; std::vector<std::string> path; double gapTime{}; std::vector<RedTurnFoe> foes;
    bool operator==(const TurnOnRed&) const = default;
};
// A minor approach giving way to a major one, at a point where two segments feed the same place.
// Vissim's priority rule: a stop line on the minor approach, a conflict marker on the major one,
// and the two numbers an engineer tunes -- a gap time in seconds and a headway in metres.
//
// This is a DETERMINISTIC THRESHOLD TEST, not a calibrated critical-gap distribution: a vehicle
// waits while any major vehicle is within `headway` of the conflict point or would reach it
// within `gapTime`, and goes otherwise. It makes a merge expressible and tunable. It does not
// make it validated -- see hard rule 4.
struct PriorityDefaults {
    double gapTime{}, headway{};
    bool operator==(const PriorityDefaults&) const = default;
};
struct PriorityRule {
    std::string id;
    std::string yieldSegmentId; double yieldPosition{};      // where the minor approach waits; <0 is before the segment
    std::string conflictSegmentId; double conflictPosition{}; // the point on the major approach
    double gapTime{};   // seconds: a major vehicle arriving sooner than this is not yielded to
    double headway{};   // metres: a major vehicle closer than this to the point blocks regardless
    // PRIORITY_RULES (D606), only on an authored marker's rule: the headway test counts a major
    // vehicle only at or below this speed (m/s); the vehicle types that wait at the line and that
    // block at the marker. Absent: no limit, every type (every derived merge rule).
    std::optional<double> maxSpeed; std::optional<std::vector<std::string>> yieldTypeIds, blockTypeIds;
    bool stop{}; // D615: a Stop control on the line: a full stop there before the gap test (StopService)
    std::optional<GapReduction> gapReduction; // YIELD_IMPATIENCE §3 (D618); absent: gapTime always
    bool operator==(const PriorityRule&) const = default;
};
// M3.2.3a. One crossing: the minor side gives way to the major side, and the two never occupy
// their areas at once. A side is a chain of consecutive segments (M3.2.3b): `entry` is metres
// along the first, `exit` along the last, so an area may run over a section cut. `waitPosition`
// is on the minor chain's first segment and may be negative -- on the single-predecessor
// approach before it (D56). A minor vehicle holds the crossing from passing its waiting line
// until its rear clears the exit; that grant is read off positions, so it needs no state (D57).
struct ZoneSide {
    std::vector<std::string> segmentIds; double entry{}, exit{};
    bool operator==(const ZoneSide&) const = default;
};
// M3.2.5 (contract §5). `yield` is admission by gap alone: a minor vehicle with a clear gap never
// has to stop. `stop` also requires each minor vehicle to serve the waiting line first -- stand at
// it for one complete tick -- before it may cross, gap or no gap.
enum class ZoneControl { yield, stop };
struct ConflictZone {
    std::string id;
    ZoneSide major, minor;
    double waitPosition{}; // on minor.segmentId: where a minor vehicle waits for admission
    double gapTime{};      // seconds, as PriorityRule
    double headway{};      // metres, as PriorityRule
    ZoneControl control{ZoneControl::yield};
    // VISIBILITY (D607): metres short of its waiting line within which a minor driver judges the gap;
    // farther out the area counts as blocked, so it plans to stop at the line. Infinite: no limit.
    double visibility{std::numeric_limits<double>::infinity()};
    std::optional<GapReduction> gapReduction; // YIELD_IMPATIENCE §3 (D618); absent: gapTime always
    bool operator==(const ConflictZone&) const = default;
};
// M3.2.8b (docs/reference/M3_8_CONTRACT.md §2). A vehicle on route `fromRouteId` whose rear is at or past
// `fromStart` and whose front is at or short of `fromEnd` may change to `toRouteId`; distances map
// linearly between [fromStart, fromEnd] and [toStart, toEnd]. Compiled from the drawing -- two
// chains of one movement on adjacent lanes of a Link -- and never authored: the core sees route
// distances only, never a lane.
struct LaneChangeSpan {
    std::string fromRouteId, toRouteId;
    double fromStart{}, fromEnd{}, toStart{}, toEnd{}; bool towardKerb{}; // D215: onto a lower lane index
    bool operator==(const LaneChangeSpan&) const = default;
};
// A route that cannot reach its movement's end on its own lane (a stub): a vehicle on it is held
// at `at` until it changes lanes, and never arrives on it.
// D823: a routeless path's continuations after Connectors reached together; a change onto a member is
// drawn among them by weight (route_ties.hpp). Compiled, never authored.
struct RouteTie { std::vector<std::string> routeIds; std::vector<double> weights; bool operator==(const RouteTie&) const = default; };
struct RouteDeadEnd { std::string routeId; double at{}; bool operator==(const RouteDeadEnd&) const = default; };
// Compiled station routing. Alternatives share the exact physical prefix through `at`; one with `toAt` lands
// there instead, its body on the same segments (D824, laps). `repeats`: drawn afresh at every passage.
struct RoutingChoice {
    std::string routeId; double weight{}; std::vector<double> intervalWeights; std::optional<double> toAt;
    bool operator==(const RoutingChoice&) const = default;
};
struct RouteDecision {
    std::string id, fromRouteId; double at{};
    std::vector<VolumeInterval> intervals; // only start/end are used
    std::vector<RoutingChoice> choices; bool repeats{};
    bool operator==(const RouteDecision&) const = default;
};
// M3.3.2b (D127), COMPILED from Link/Connector behaviour-type assignments, never authored: the
// behaviour a vehicle type uses while its FRONT is on this segment. Ids, not slots, because
// createSimulation re-sorts segments, types and behaviours; the index resolves them once.
struct SegmentBehaviour {
    std::string segmentId, vehicleTypeId, behaviourId;
    bool operator==(const SegmentBehaviour&) const = default;
};
// MERGE_CLAMPS §2-§3 (D250/D251): three project switches that relieve a cap on a tick that would clamp.
struct ClampRules { bool leaderTravel{true}, sideEntryAtLine{true}, redLineStop{true}, joinAnticipation{false}, standingStopFloor{true}, lineRest{true}; bool operator==(const ClampRules&) const = default; }; // lineRest: engine only since D677, never read from or written to a file // joinAnticipation: JOIN_ANTICIPATION §5 (D254), off by default; standingStopFloor: LINE_APPROACH §7 (D257)
struct ScenarioDefinition {
    double duration{}, timeStep{};
    std::vector<Route> routes;
    std::vector<VehicleType> vehicleTypes;
    std::vector<DriverBehaviour> behaviours;
    std::vector<VehicleInput> inputs;
    std::vector<SignalProgram> signalPrograms;
    // Ordered last so every existing brace-initialisation of a definition keeps meaning what it
    // says. Empty is the normal state: a scenario with no merge needs no rule.
    std::vector<PriorityRule> priorityRules;
    // The two numbers a DERIVED rule is given, read from data/priority-rules/ (content, hard rule 5).
    // Zero on purpose: a zero gap time is an uncontrolled merge, so deriving one unloaded is refused.
    PriorityDefaults priorityDefaults;
    // Last again, for the same reason. Empty for every scenario without an authored crossing,
    // which then runs exactly the code path it always did.
    std::vector<ConflictZone> conflictZones;
    // M3.2.8b, last again. COMPILED, never authored: the step that expands routes into lane chains
    // fills these (buildScenario, expandRouteless). Empty without a stub: the old code path exactly.
    std::vector<LaneChangeSpan> laneChanges;
    std::vector<RouteDeadEnd> routeDeadEnds;
    std::vector<RouteDecision> routeDecisions;
    // M3.3.2b, last again. Empty without an assigned road, which then runs exactly the legacy
    // type-only selection: same slots, same order of operations, same random draws.
    std::vector<SegmentBehaviour> segmentBehaviours;
    // M8.4a, last again. Empty without a parking lot, which then runs exactly the code path it always did.
    std::vector<ParkingLotSpec> parkingLots;
    ClampRules clampRules; // M3.2.8a.1 (MERGE_CLAMPS §3, D250/D251): last again; all on by default
    RandomStreams randomStreams{}; // INPUT_STREAMS §3 (D505): last again; shared unless set
    std::vector<BranchingSpan> branchings; // D623, last again: compiled; empty without a diverge
    std::vector<RouteTie> routeTies; // D823, last again: compiled; empty without routeless changes
    // M4.1 (SIGNAL_ACTUATION §2), last again: empty without an actuated controller. A head names one of
    // its phases by programId, exactly as it names a signal program.
    std::vector<ActuatedController> actuatedControllers;
    // Value equality, so callers can tell "this edit changed nothing" without serialising.
    bool operator==(const ScenarioDefinition&) const = default;
};
struct Scenario : ScenarioDefinition {
    std::vector<Segment> segments;
    std::vector<SignalHead> signalHeads; std::vector<SpeedDecision> speedDecisions; std::vector<ReducedSpeedArea> reducedSpeedAreas; // B-6 (D223, D225): compiled per lane
    std::vector<Detector> detectors; // M4.1 (SIGNAL_ACTUATION §2): zones on compiled segments
    std::vector<TurnOnRed> turnsOnRed; // D905: empty when no head lets its turn go on red
    // M3.7 (LATERAL.md §3, D187): compiled only with the lateral switch on; empty otherwise.
    std::vector<SegmentCrossSection> segmentCrossSections; std::optional<DrivingSide> drivingSide;
};
struct RoutePart { std::string segmentId; std::size_t segmentIndex{}; double start{}, length{}; };
// Route geometry is a pure function of an immutable Scenario, so it is resolved once per run
// instead of per vehicle per tick. parts[i] corresponds to Scenario::routes[i] after
// canonicalisation; nothing here is derived from vehicle state.
// A signal head that lies on a route, with the start station of the FIRST route part
// carrying that head's segment - the part the per-vehicle scan used to search for.
struct RouteHead {
    std::size_t headIndex{}; double partStart{};
    std::size_t redTurn{SIZE_MAX}; // D905: the entry of Scenario::turnsOnRed this route may use at it
};
// The same idea for a priority rule: a rule whose yield segment lies on this route, with the start
// station of the first route part carrying it, so the stop line is a route coordinate.
struct RouteRule { std::size_t ruleIndex{}; double partStart{}; };
// RULE_LOOKBACK §8 (D731): per rule, the segments whose `next` is its conflict segment (with the distance from a
// segment's start to the marker and its heads), the conflict segment's heads at or before the marker, and per route
// whether it reaches the conflict segment.
struct RuleLookback { struct Upstream { std::size_t segment{}; double toMarker{}; std::vector<std::size_t> heads; };
    std::vector<Upstream> upstream; std::vector<std::size_t> headsBeforeMarker; std::vector<char> routeReaches; };
// A conflict zone one of whose sides lies on this route, in route distances resolved once.
// `entryAt`/`exitAt` bound the area along this route: a route joining the chain part way is in
// the area from where it joins, one leaving part way is out where it leaves. For a minor role,
// `waitAt` is where it waits and `clearAt` the exit its receiving space is measured past; a chain
// of zones with no room to wait between them shares the first line and the last exit (A15).
enum class ZoneRole : std::uint8_t { major, minor };
struct RouteZone {
    std::size_t zoneIndex{}; ZoneRole role{};
    double entryAt{}, exitAt{}, waitAt{}, clearAt{};
    bool joinsInside{}; // met the chain after its first segment
};
// A lateral span as the run uses it: the target route's slot and the same four distances.
struct RouteLaneChange { std::size_t target{}; double fromStart{}, fromEnd{}, toStart{}, toEnd{}; bool towardKerb{}; };
struct ScenarioIndex {
    std::vector<std::vector<RoutePart>> parts;
    // M3.2.8b, parallel to Scenario::routes. `remainingOfRoute` is how many changes a vehicle on the
    // route still has to make (0 for a full route); `deadEndOfRoute` is +infinity without one.
    bool laneChanges{};
    std::vector<std::vector<RouteLaneChange>> laneChangesOfRoute;
    std::vector<std::vector<RoutePart>> feedersOfRoute; // D459: a joined route's feeding segments, before 0
    std::vector<double> deadEndOfRoute;
    std::vector<std::uint32_t> remainingOfRoute;
    std::vector<std::uint64_t> missedExitTicks; // D581: per behaviour, ticks before a missed exit; 0 never
    bool missedExits{};                         // some behaviour has one and some route a dead end
    std::vector<std::uint64_t> diffusionTicks;  // D613: per behaviour, ticks before removal; 0 never
    bool diffusions{};                          // some behaviour has one and some route a dead end
    bool yields{};                              // D618: some behaviour has yieldTime or impatience
    // D95: the full-to-full spans, apart from `laneChangesOfRoute` (stub spans only), in target-slot
    // order. `discretionary` is set only when some span exists AND some behaviour has the threshold.
    bool discretionary{};
    std::vector<std::vector<RouteLaneChange>> discretionaryOfRoute;
    std::vector<std::size_t> tieOfRoute; // D823: index into Scenario::routeTies, SIZE_MAX for none
    std::vector<std::vector<std::size_t>> decisionsOfRoute; // D824: Scenario::routeDecisions by route, by `at`
    std::vector<std::vector<RouteZone>> routeZones;  // parallel to Scenario::routes, in conflictZones order
    bool stopZones{};                                // any Stop line, zone or rule (D615): only then is service tracked
    std::vector<std::size_t> programOfHead;          // parallel to Scenario::signalHeads; SIZE_MAX for an actuated phase
    std::vector<ActuatedHead> actuatedOfHead;        // parallel likewise; empty without an actuated controller
    struct PermittedHead { std::size_t program{SIZE_MAX}; ActuatedHead phase; bool shown{}; };
    std::vector<PermittedHead> permittedOfHead;      // D869: a head's second program or phase; empty when no head has one
    std::vector<char> zoneSeesRed;                   // D869: per conflict zone, a turn past such a head gives way there; empty likewise
    struct RouteFoe { std::size_t route{}; double entryAt{}, exitAt{}; };
    std::vector<std::vector<RouteFoe>> foesOfRedTurn; // D905: parallel to Scenario::turnsOnRed, by route, in route distances
    std::vector<std::vector<RouteDetector>> routeDetectors; // parallel to Scenario::routes; empty likewise
    std::vector<std::size_t> detectorWhole;          // the detector whose clock each uses; empty when none has a delay
    std::vector<std::vector<RouteHead>> routeHeads;  // parallel to Scenario::routes, in signalHeads order
    std::vector<std::vector<RouteSpeedDecision>> routeSpeedDecisions; std::vector<std::vector<RouteSpeedArea>> routeSpeedAreas; // by route distance (B-6, D223, D225)
    std::vector<std::vector<RouteRule>> routeRules;  // parallel to Scenario::routes, in priorityRules order
    // The segment index each rule watches, so the per-tick scan is a bucket lookup and never a
    // search by id. SIZE_MAX when the rule names a segment that does not exist; validation
    // rejects that scenario, but a hand-built index must not read out of bounds before it does.
    std::vector<std::size_t> conflictSegmentOfRule;  // parallel to Scenario::priorityRules
    std::vector<RuleLookback> lookbackOfRule;        // parallel to Scenario::priorityRules (D731)
    // D606: per rule, which vehicle types wait at its line and which block at its marker, indexed
    // by Scenario::vehicleTypes; an empty row is every type. Both empty without a filtered rule.
    std::vector<std::vector<bool>> yieldTypesOfRule, blockTypesOfRule;
    // The behaviour a vehicle uses depends only on its TYPE, so it needs no per-vehicle lookup
    // at all once the type is known. The sorted routeOfId/typeOfId tables that used to live here
    // are gone with the string ids they existed to resolve: a vehicle carries its slots.
    std::vector<std::size_t> behaviourOfType;        // parallel to Scenario::vehicleTypes
    // M3.3.2b: segments x types, row-major, a behaviour slot each -- behaviourOfType overridden by
    // Scenario::segmentBehaviours. EMPTY when nothing is assigned: then the type alone decides.
    std::vector<std::size_t> behaviourOfSegmentType;
    bool w74{};                                      // any behaviour is w74: vehicles carry traits
    bool w99{};                                      // any behaviour is w99: vehicles carry zW (D641)
    bool w99Cc1Curve{};                              // any w99 behaviour has cc1Curve: vehicles carry a CC1 share (D647)
    // The slots a released vehicle is stamped with. An input's route and type never change, so
    // resolving them per input per tick -- which is what generateArrivals did once the vehicle
    // stopped carrying ids -- was the same lookup in a new place.
    std::vector<std::uint32_t> routeOfInput, typeOfInput; // parallel to Scenario::inputs
    std::vector<std::uint64_t> keyOfInput, keyOfLot; // INPUT_STREAMS §4: stream keys, perInput only
    // M8.4a: the lot slot whose gate a route ends at, SIZE_MAX for none; empty without a lot.
    std::vector<std::size_t> lotOfRoute;
    LateralIndex lateral; // M3.7 (LATERAL §5, D188): off and empty without a lateral key
    std::vector<std::vector<BranchSibling>> siblingsOfSegment; bool branchings{}; // D623: empty and off without a diverge
    std::vector<char> joinOfSegment; std::vector<std::size_t> yieldSegmentOfRule; // JOIN_ANTICIPATION §2 (D255): empty unless clampRules.joinAnticipation
};
// Scenario lookups for one vehicle, resolved once per tick instead of once per use.
struct VehicleRefs { std::size_t route{}, type{}, behaviour{}; };
struct ValidationIssue {
    std::string code, path;
    bool operator==(const ValidationIssue&) const = default;
};
// Walking pace: a stub vehicle this slow, at its dead end, is waiting for a gap (cooperation).
inline constexpr double kWaitingSpeed = 0.5;
// M3.2.8b, cooperation's "who is waiting" (M3_8_CONTRACT.md §2): a vehicle on a stub route at
// walking pace, as close to its dead end as car-following brings it. Declared with the contract,
// not in lanes.hpp, because evaluation (M3.2.8c step 1) reports the same waits and may see only
// this header: one definition for the engine and for the report. Defined in lanes.cpp.
bool waitingAtDeadEnd(const ScenarioIndex&, std::size_t route, const Vehicle&, const DriverBehaviour&);
// M3.2.8c (D90/D92), for the same reason -- cooperative braking and the wait-cause diagnostic:
// - deadEndGoverns: a stub vehicle's look-ahead -- its dead end, taken as a standing obstacle,
//   already governs its car-following. Cooperative braking helps a moving changer only then.
// - laneChangeTargetOf: the first span target a vehicle with this front and rear may change to,
//   in the index's order (fewest changes left, then the lower slot); null inside no span.
// - mappedOnto: a distance along a span's source, as a distance along its target.
bool deadEndGoverns(const ScenarioIndex&, std::size_t route, const Vehicle&, const VehicleType&, const DriverBehaviour&, double timeStep);
const RouteLaneChange* laneChangeTargetOf(const ScenarioIndex&, std::size_t route, double front, double rear);
double mappedOnto(const RouteLaneChange&, double at);
// M3.3.2b (D127, DRIVING_BEHAVIOUR.md §3): the one behaviour every consumer uses -- following,
// source clearance, own and trailing lane-change checks, courtesy, stop service, receiving space
// and the evaluation diagnostics. Chosen by the FRONT's segment on the vehicle's current route:
// a front exactly at a join belongs to the downstream segment, at or past the route end to the
// last. Without assignments it is behaviourOfType[type], unchanged. Defined in routes.cpp.
std::size_t effectiveBehaviour(const ScenarioIndex&, const Vehicle&);
// The route part a front at `distance` is on, by that same convention.
const RoutePart& frontPart(const std::vector<RoutePart>& parts, double distance);
// M3.3.1b2b2 (D125): the pending vehicles the next step generates at its start, in id order,
// replayed on a scratch copy -- the state is not changed. Lets an observer name the type of a
// vehicle generated, inserted and sunk within one tick. Defined in demand.cpp.
std::vector<PendingVehicle> upcomingArrivals(const SimState&);
}
