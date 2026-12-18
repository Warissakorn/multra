#include "test.hpp"
#include "../src/core/following.hpp"
#include "../src/core/w74.hpp"
#include "../src/core/w99.hpp"
#include "../src/project/document.hpp"
#include "../src/project/json.hpp"
#include "../src/project/run.hpp"
#include "../src/core/validate.hpp"
#include <fstream>

using namespace multra;
// LINE_APPROACH §7 (D257/D258): on by default, a behaviour with amberDeceleration brakes behind a
// standing obstacle at least at the deceleration that stops it there. Each engine row first runs
// with the switch off and asserts today's tick.
namespace {
bool clamped(const SimState& s, std::uint64_t id) {
    return std::any_of(s.events.begin(), s.events.end(), [&](const auto& e) {
        const auto* c = std::get_if<SafetyClampEvent>(&e); return c && c->vehicleId == id; });
}
const Vehicle& vehicleOf(const SimState& s, std::uint64_t id) {
    return *std::find_if(s.vehicles.begin(), s.vehicles.end(), [&](const auto& v) { return v.id == id; });
}
// One road, a red head 100 m along it; MERGE_CLAMPS' Q off so only the floor can relieve the line.
Scenario redHead(std::optional<double> amber, bool floor) {
    auto s = test::straight();
    s.signalPrograms = {{"p", 0, {{60, SignalColor::red}}}};
    s.signalHeads = {{"h", "road", 100, "p"}};
    for (auto& b : s.behaviours) b.amberDeceleration = amber;
    s.clampRules.redLineStop = false; s.clampRules.standingStopFloor = floor;
    s.clampRules.lineRest = false; // D258's floor alone; LINE_STOP's line law (D652) is linestop's
    return s;
}
SimState tick(std::optional<double> amber, bool floor, const std::vector<test::Placement>& vehicles) {
    return stepSimulation(test::withVehicles(redHead(amber, floor), vehicles));
}
bool sameTick(std::optional<double> amber, const std::vector<test::Placement>& vehicles) {
    const auto off = tick(amber, false, vehicles), on = tick(amber, true, vehicles);
    return off.vehicles == on.vehicles && off.events == on.events;
}
}
TEST(stopfloor, ba173_a_creep_at_a_standing_obstacle_stops_at_it) { // BA173
    // D227's case: 1 m/s, 0.08 m short of a red line; stopping there needs 6.25 m/s², within the car's 8.
    const std::vector<test::Placement> creep{test::vehicle(1, 99.92, 1)};
    CHECK(clamped(tick(3, false, creep), 1)); // forcing: the law's soft braking overshoots
    const auto next = tick(3, true, creep);
    CHECK(!clamped(next, 1));
    test::near(vehicleOf(next, 1).acceleration, -1.0 / (2 * 0.08), 1e-9);
    CHECK(vehicleOf(next, 1).distance <= 100 + 1e-9);
}
TEST(stopfloor, ba174_without_amber_deceleration_nothing_changes) { // BA174
    CHECK(clamped(tick(std::nullopt, true, {test::vehicle(1, 99.92, 1)}), 1));
    CHECK(sameTick(std::nullopt, {test::vehicle(1, 99.92, 1)}));
    // The compiled flag: on only with both the switch and the key.
    CHECK(!createSimulation(redHead(std::nullopt, true), 42).scenario->behaviours.front().stopFloor);
    CHECK(!createSimulation(redHead(3, false), 42).scenario->behaviours.front().stopFloor);
    CHECK(createSimulation(redHead(3, true), 42).scenario->behaviours.front().stopFloor);
}
TEST(stopfloor, ba175_a_moving_leader_or_another_mode_is_unchanged) { // BA175
    // Behind a slow moving leader 1 m ahead: the floor reads only a standing one.
    CHECK(sameTick(3, {test::vehicle(1, 60, 0.5), test::vehicle(2, 60 - 4.5 - 1, 2)}));
    // A red line 40 m off at 10 m/s: approaching, not braking.
    CHECK(sameTick(3, {test::vehicle(1, 60, 10)}));
    // The law itself over a grid: only braking behind a standing leader moves, and only downward.
    const auto source = test::straight();
    auto on = source.behaviours.front(); on.stopFloor = true;
    const auto off = source.behaviours.front();
    const auto& type = source.vehicleTypes.front();
    int floored = 0;
    for (double v : {0.5, 1.0, 2.0, 5.0, 10.0, 15.0}) for (double gap : {0.05, 0.3, 1.0, 3.0, 8.0, 20.0, 40.0}) for (double lv : {0.0, 0.2, 1.0}) {
        const auto a = followingAcceleration(v, 15, 0.5, type, on, Leader{gap, lv, 0});
        const auto b = followingAcceleration(v, 15, 0.5, type, off, Leader{gap, lv, 0});
        if (lv > 0 || b.mode != FollowingMode::braking) CHECK(a == b);
        else { CHECK(a.acceleration <= b.acceleration); floored += a.acceleration < b.acceleration; }
    }
    CHECK(floored > 0); // forcing: the grid holds cases the floor binds
}
TEST(stopfloor, ba176_the_floor_is_capped_at_the_maximum) { // BA176
    const auto source = test::straight();
    auto behaviour = source.behaviours.front(); behaviour.stopFloor = true;
    const auto& type = source.vehicleTypes.front();
    // 1.5 m/s, 0.06 m short: 18.75 m/s² asked, the type's maximum given.
    const auto r = followingAcceleration(1.5, 15, 0.5, type, behaviour, Leader{0.06, 0, 0});
    CHECK(r.mode == FollowingMode::braking); // forcing
    test::near(r.acceleration, -type.maxDeceleration, 1e-12);
    behaviour.stopFloor = false;
    CHECK(followingAcceleration(1.5, 15, 0.5, type, behaviour, Leader{0.06, 0, 0}).acceleration >= -type.maxDeceleration);
}
TEST(stopfloor, ba177_switched_off_the_run_is_todays) { // BA177
    // A queue forming at the red head: every tick with the switch off equals a behaviour without the
    // flag, which is what the law ran before D258.
    auto off = test::withVehicles(redHead(3, false), {test::vehicle(1, 40, 12), test::vehicle(2, 20, 12)});
    auto bare = off;
    bare.scenario = std::make_shared<const Scenario>([&] { auto s = *off.scenario; for (auto& b : s.behaviours) b.stopFloor = false; return s; }());
    for (int t = 0; t < 300; ++t) { off = stepSimulation(std::move(off)); bare = stepSimulation(std::move(bare)); CHECK(off.events == bare.events); }
    CHECK(off.vehicles == bare.vehicles);
}
namespace {
ProjectDocument fourLeg() {
    std::ifstream file(test::root() / "data/projects/four-leg-signalised.traffic.json"); Json j; file >> j;
    return parseDocument(j);
}
bool refused(const Json& doc, const std::string& code, const std::string& path) {
    try { parseDocument(doc); } catch (const ValidationError& e) {
        return std::any_of(e.issues.begin(), e.issues.end(), [&](const auto& i) { return i.code == code && i.path == path; });
    }
    return false;
}
}
TEST(stopfloor, ba178_on_by_default_and_round_trips_at_schema_47) { // BA178
    CHECK(ClampRules{}.standingStopFloor);
    auto d = fourLeg();
    const auto owned = documentJson(d);
    CHECK(owned["schemaVersion"] < 45);
    d.definition->clampRules.standingStopFloor = false;
    const auto j = documentJson(d);
    CHECK(j["schemaVersion"] == 47);
    CHECK(j["definition"]["clampRules"] == Json{{"standingStopFloor", false}});
    CHECK(parseDocument(Json::parse(j.dump())) == d);
    auto older = j; older["schemaVersion"] = 46;
    CHECK(refused(older, "EDIT_UNSUPPORTED_FIELD", "definition.clampRules.standingStopFloor"));
    auto notBool = j; notBool["definition"]["clampRules"]["standingStopFloor"] = 0;
    CHECK(refused(notBool, "INVALID_CLAMP_RULE", "definition.clampRules.standingStopFloor"));
    auto explicitOn = j; explicitOn["definition"]["clampRules"]["standingStopFloor"] = true;
    CHECK(parseDocument(explicitOn).definition->clampRules.standingStopFloor);
    d.definition->clampRules = {};
    CHECK(documentJson(d) == owned);
}
// LINE_APPROACH §8 (D583): behind a standing VEHICLE the hard cap is the standstill distance short
// of its rear; the floor stops there, and a cap hit a stop within the maximum resolves is braking.
namespace {
std::vector<test::Placement> behindStanding(double room, double speed) {
    const auto s = test::straight();
    const double length = s.vehicleTypes.front().length, s0 = s.behaviours.front().standstillDistance;
    return {test::vehicle(2, 60, 0), test::vehicle(1, 60 - length - s0 - room, speed)};
}
}
TEST(stopfloor, ba209_behind_a_standing_vehicle_the_floor_stops_at_the_standstill_gap) { // BA209
    const auto creep = behindStanding(0.08, 1); // stopping in 0.08 m needs 6.25 m/s², within the car's 8
    CHECK(clamped(tick(3, false, creep), 1));   // forcing: the law alone overshoots the cap
    const auto next = tick(3, true, creep);
    CHECK(!clamped(next, 1));
    test::near(vehicleOf(next, 1).acceleration, -1.0 / (2 * 0.08), 1e-9);
    CHECK(sameTick(std::nullopt, creep)); // without amberDeceleration: unchanged (BA174's scope)
}
TEST(stopfloor, ba210_a_cap_hit_behind_a_standing_vehicle_within_the_maximum_is_braking) { // BA210
    // 0.17 m/s, 5 mm short: the floor's 0.01 m guard under-brakes; stopping in 5 mm needs 2.89 m/s².
    const auto creep = behindStanding(0.005, 0.17);
    CHECK(clamped(tick(3, false, creep), 1)); // forcing
    const auto next = tick(3, true, creep);
    CHECK(!clamped(next, 1) && vehicleOf(next, 1).speed == 0);
    CHECK(vehicleOf(next, 1).mode == FollowingMode::braking);
    // Beyond the maximum (1.5 m/s, 5 mm: 225 m/s²) it still clamps.
    CHECK(clamped(tick(3, true, behindStanding(0.005, 1.5)), 1));
}
namespace {
// LINE_APPROACH §10 (D722): the weaving lab's clamp (seed 52, ×1.0) one tick before it: 1.26 m/s, 0.13 m beyond the
// standstill gap, behind a vehicle creeping at 0.37 m/s.
std::vector<test::Placement> behindCreeping(double room, double speed, double leaderSpeed) {
    const auto s = test::straight();
    const double length = s.vehicleTypes.front().length, s0 = s.behaviours.front().standstillDistance;
    return {test::vehicle(2, 60, leaderSpeed), test::vehicle(1, 60 - length - s0 - room, speed)};
}
bool clampsWithin(bool floor, const std::vector<test::Placement>& vehicles, int ticks) {
    auto s = test::withVehicles(redHead(3, floor), vehicles);
    for (int t = 0; t < ticks; ++t) { s = stepSimulation(std::move(s)); if (clamped(s, 1)) return true; }
    return false;
}
}
TEST(stopfloor, ba278_behind_a_creeping_vehicle_a_certain_clamp_is_braked_instead) { // BA278
    const auto creep = behindCreeping(0.13, 1.26, 0.37);
    CHECK(clampsWithin(false, creep, 20)); // forcing: today's law meets the cap
    CHECK(!clampsWithin(true, creep, 20));
    const auto next = tick(3, true, creep);
    CHECK(vehicleOf(next, 1).acceleration >= -test::straight().vehicleTypes.front().maxDeceleration - 1e-12);
    CHECK(sameTick(std::nullopt, creep)); // without amberDeceleration: unchanged (BA174's scope)
}
TEST(stopfloor, ba279_the_moving_floor_binds_only_where_the_next_tick_cannot_stop) { // BA279
    // Room enough for the law's own braking: unchanged.
    CHECK(sameTick(3, behindCreeping(1.0, 1.08, 0.36)));
    // A leader as fast or faster: unchanged.
    CHECK(sameTick(3, behindCreeping(0.05, 0.36, 0.36)));
    CHECK(sameTick(3, behindCreeping(0.05, 0.36, 1.0)));
    // Beyond the maximum even now (3 m/s closing in 0.02 m): it still clamps.
    CHECK(clamped(tick(3, true, behindCreeping(0.02, 3.4, 0.4)), 1));
}
TEST(stopfloor, ba280_behind_a_leader_at_speed_the_moving_floor_does_not_bind) { // BA280
    // M2.6's case (D724): 14.3 m/s, 2.51 m beyond the standstill gap, behind a leader at 13.0 m/s. The cap credits
    // the leader one tick of the maximum braking, so the law's own braking keeps clear of it: no clamp, no floor.
    const auto atSpeed = behindCreeping(2.513, 14.302, 13.015);
    CHECK(!clampsWithin(true, atSpeed, 20));
    CHECK(sameTick(3, atSpeed));
    CHECK(sameTick(3, behindCreeping(1.527, 14.508, 13.712)));
}
TEST(stopfloor, ba281_a_cap_hit_behind_a_creeping_vehicle_within_the_maximum_is_braking) { // BA281
    // The weaving case two ticks on (D724): 0.575 m/s, 0.042 m beyond the standstill gap, behind 0.36 m/s. The law's
    // own move passes this tick's cap, though the maximum fits inside it.
    const auto late = behindCreeping(0.042, 0.575, 0.36);
    CHECK(clamped(tick(3, false, late), 1)); // forcing
    CHECK(!clamped(tick(3, true, late), 1));
    CHECK(!clampsWithin(true, late, 20));
}
namespace {
// LINE_APPROACH §11 (D725): §10's floor for a W99 behaviour under lineRest. W99 §5's fixture values.
Scenario w99Head(bool lineRest, bool w74 = false) {
    auto s = test::straight();
    s.signalPrograms = {{"p", 0, {{60, SignalColor::red}}}};
    s.signalHeads = {{"h", "road", 100, "p"}};
    for (auto& b : s.behaviours) {
        if (w74) b.w74 = W74Parameters{.ax = 2, .bxAdd = 2, .bxMult = 1, .exAdd = 2, .exMult = 0, .cxAdd = 16, .cxMult = 0,
            .opdvAdd = 0.5, .opdvMult = 0, .dMax = 20, .bMaxAdd = 1, .bMaxMult = 1, .bMaxSpeedRoot = 3, .bNullAdd = 0.25,
            .bNullMult = 0, .bMinAdd = -1, .leaderAccelerationWeight = 0.5, .emergencyLeaderWeight = 0.25};
        else b.w99 = W99Parameters{1.5, 1.3, 4, -12, -0.25, 0.35, 6, 0.25, 2, 1.5};
    }
    s.clampRules.lineRest = lineRest;
    return s;
}
SimState w99Placed(bool lineRest, double room, double speed, double leaderSpeed, bool w74 = false) {
    const auto s = w99Head(lineRest, w74);
    const double length = s.vehicleTypes.front().length, gap = w74 ? 2.0 : 1.5; // cc0, or W74's ax
    auto state = test::withVehicles(s, {test::vehicle(2, 60, leaderSpeed), test::vehicle(1, 60 - length - gap - room, speed)});
    for (auto& v : state.vehicles) {
        if (w74) v.w74Traits = w74Traits(state.seed, v.id, v.driverFactor); else v.w99Trait = w99Trait(state.seed, v.id);
    }
    return state;
}
bool w99ClampsWithin(SimState s, int ticks) {
    for (int t = 0; t < ticks; ++t) { s = stepSimulation(std::move(s)); if (clamped(s, 1)) return true; }
    return false;
}
}
TEST(stopfloor, ba282_w99_behind_a_creeping_vehicle_a_certain_clamp_is_braked_instead) { // BA282
    // The law's own move passes this tick's cap, though the maximum fits: 0.8 m/s, 0.05 m beyond CC0, behind 0.37.
    CHECK(w99ClampsWithin(w99Placed(false, 0.05, 0.8, 0.37), 1)); // forcing: today's W99 clamps (lineRest off)
    CHECK(!w99ClampsWithin(w99Placed(true, 0.05, 0.8, 0.37), 20));
    // The clamp a tick later: 1.0 m/s, 0.1 m beyond CC0, behind 0.05.
    CHECK(!w99ClampsWithin(w99Placed(true, 0.1, 1.0, 0.05), 20));
}
TEST(stopfloor, ba283_w99_scope_is_line_rest) { // BA283
    // W99 with lineRest off: the floor stays out (a forcing of BA282 above).
    CHECK(w99ClampsWithin(w99Placed(false, 0.1, 1.0, 0.05), 20));
    // W74 joined the scope by D734 (BA286): with lineRest off, BA282's first case still clamps under W74.
    CHECK(clamped(stepSimulation(w99Placed(false, 0.05, 0.8, 0.37, true)), 1));
}
TEST(stopfloor, ba284_the_final_millimetres_behind_a_creeping_vehicle_are_braking) { // BA284
    // D728, the cases left after D727 (four-leg, W99): 0.255 m/s, 6.7 mm beyond the standstill gap, behind 0.003 m/s.
    // §10 fires, but stopping over its 0.01 m guard passes this tick's cap; landing at the cap fits the maximum.
    CHECK(w99ClampsWithin(w99Placed(false, 0.0067, 0.255, 0.003), 1)); // forcing (lineRest off)
    CHECK(!w99ClampsWithin(w99Placed(true, 0.0067, 0.255, 0.003), 20));
    // The prototype, the same case.
    CHECK(clamped(tick(3, false, behindCreeping(0.0067, 0.255, 0.003)), 1)); // forcing
    CHECK(!clampsWithin(true, behindCreeping(0.0067, 0.255, 0.003), 20));
    // Beyond the maximum (3 m/s in 5 mm) it still clamps.
    CHECK(w99ClampsWithin(w99Placed(true, 0.005, 3.0, 0.003), 1));
}
namespace {
// D729: W99 placed at an arbitrary position, the follower of `followerMax` braking and the leader a car.
SimState w99At(double at, double room, double speed, double leaderSpeed, double followerMax) {
    auto s = w99Head(true);
    auto soft = s.vehicleTypes.front(); soft.id = "soft"; soft.maxDeceleration = followerMax;
    s.vehicleTypes.push_back(soft);
    const double length = s.vehicleTypes.front().length;
    auto follower = test::vehicle(1, at - length - 1.5 - room, speed); follower.vehicleTypeId = "soft";
    auto state = test::withVehicles(s, {test::vehicle(2, at, leaderSpeed), follower});
    for (auto& v : state.vehicles) v.w99Trait = w99Trait(state.seed, v.id);
    return state;
}
}
TEST(stopfloor, ba285_the_final_millimetres_land_inside_the_engines_own_cap) { // BA285
    // D729, M2.6's cases left after D728: the landing missed the cap by 1e-18 to 2e-5 m. The cap credits the leader its
    // own type's maximum, not the follower's, and is summed in another order.
    const double rows[][3] = {{0.0268754, 0.557017, 3.18469e-05}, {0.0125774, 0.323514, 0.000388354}, {0.0138157, 0.285314, 6.08159e-05},
        {0.0210359, 0.496057, 0.000170718}, {0.0146535, 0.307059, 0.0246311}, {0.0110887, 0.303609, 0.0196597}, {0.0130752, 0.334931, 0.00483589},
        {0.0234922, 0.528771, 0.00416213}, {0.00776997, 0.275269, 0.00181846}, {0.0216896, 0.581111, 0.000146516}, {0.0127115, 0.292428, 0.00231416},
        {0.0142043, 0.298364, 0.0306574}};
    const double positions[] = {60, 61.237, 73.71828, 87.31415926, 99.9};
    int clamps = 0, cases = 0;
    for (const double max : {test::straight().vehicleTypes.front().maxDeceleration, 6.0})
        for (const double at : positions)
            for (const auto& r : rows) {
                if (r[1] * r[1] / (2 * max) > r[0]) continue; // beyond this follower's maximum: a clamp stays a clamp
                ++cases; clamps += w99ClampsWithin(w99At(at, r[0], r[1], r[2], max), 1);
            }
    CHECK(cases > 100);
    CHECK(clamps == 0);
}
TEST(stopfloor, ba286_w74_behind_a_creeping_vehicle_a_certain_clamp_is_braked_instead) { // BA286
    // D734: LINE_APPROACH §10–§12 for W74 under lineRest, as §11 for W99. BA282's cases at W74's ax (2 m).
    CHECK(w99ClampsWithin(w99Placed(false, 0.05, 0.8, 0.37, true), 1)); // forcing: lineRest off, it clamps
    CHECK(!w99ClampsWithin(w99Placed(true, 0.05, 0.8, 0.37, true), 20));
    CHECK(!w99ClampsWithin(w99Placed(true, 0.1, 1.0, 0.05, true), 20));
    // BA284's final millimetres (D728), and beyond the maximum it still clamps.
    CHECK(!w99ClampsWithin(w99Placed(true, 0.0067, 0.255, 0.003, true), 20));
    CHECK(w99ClampsWithin(w99Placed(true, 0.005, 3.0, 0.003, true), 1));
}
namespace {
// D736: W99 at dt 0.5, the leader faster than the follower (a queue restarting).
SimState w99AtHalfSecond(bool lineRest, double room, double speed, double leaderSpeed) {
    auto s = w99Head(lineRest); s.timeStep = 0.5;
    const double length = s.vehicleTypes.front().length;
    auto state = test::withVehicles(s, {test::vehicle(2, 60, leaderSpeed), test::vehicle(1, 60 - length - 1.5 - room, speed)});
    for (auto& v : state.vehicles) v.w99Trait = w99Trait(state.seed, v.id);
    return state;
}
}
TEST(stopfloor, ba287_a_certain_clamp_behind_a_faster_vehicle_is_braked_instead) { // BA287
    // D735's M2.6 case at dt 0.5: 0.29 m/s, 0.03 m beyond CC0, behind 0.32 m/s. Over half a second the follower's
    // acceleration passes the cap, which credits the leader one tick of maximum braking. §10's speed gate hid it.
    CHECK(w99ClampsWithin(w99AtHalfSecond(false, 0.03, 0.29, 0.32), 6)); // forcing: lineRest off
    CHECK(!w99ClampsWithin(w99AtHalfSecond(true, 0.03, 0.29, 0.32), 20));
    CHECK(!w99ClampsWithin(w99AtHalfSecond(true, 0.03, 0.8, 0.85), 20));
    CHECK(!w99ClampsWithin(w99AtHalfSecond(true, 0.03, 0.1, 0.2), 20));
}
