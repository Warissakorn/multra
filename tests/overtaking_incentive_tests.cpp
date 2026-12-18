#include "test.hpp"
#include "../src/project/latest_schema.hpp"
#include "lane_fixture.hpp"
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/core/validate.hpp"
#include "../src/project/demand_catalog.hpp"
#include "../src/project/run.hpp"
#include <algorithm>
#include <map>
#include <cmath>
#include <fstream>
#include "../src/core/speed_gain.hpp"
using namespace multra;
// Route (i), docs/reference/OVERTAKING_INCENTIVE.md (D815): rows BA322-BA327, SUMO LC2013's speed-gain
// and keep-right desires in place of D95's one-tick threshold.
namespace {
using test::on;
// A hand-built two-lane road (as tests/kerb_bias_tests.cpp): L1 is the kerb lane, so L2 -> L1 goes
// toward the kerb. Every behaviour carries LC2013's key and D95's trailing safety key, never D95's threshold.
Scenario road(double kerbLength, double outLength, std::optional<double> remainTime = std::nullopt) {
    const auto source = test::demo().scenario;
    Scenario s;
    s.duration = 240; s.timeStep = 0.1;
    s.segments = {{"l1", kerbLength, {}}, {"l2", outLength, {}}};
    s.routes = {{"L1", {"l1"}}, {"L2", {"l2"}}};
    s.vehicleTypes = source.vehicleTypes; s.behaviours = source.behaviours;
    for (auto& b : s.behaviours) {
        b.speedGainEagerness = 1; b.acceptedDecelerationTrailingVehicle = 1; b.speedGainRemainTime = remainTime;
    }
    const double shared = std::min(kerbLength, outLength);
    s.laneChanges = {{"L1", "L2", 0, shared, 0, shared}, {"L2", "L1", 0, shared, 0, shared, true}};
    return s;
}
const Vehicle* find(const SimState& s, std::uint64_t id) {
    const auto it = std::find_if(s.vehicles.begin(), s.vehicles.end(), [&](const auto& v) { return v.id == id; });
    return it == s.vehicles.end() ? nullptr : &*it;
}
// A fast car (2, 20 m/s) 60 m behind a car held at 8 m/s (1), both on the kerb lane.
SimState behindSlow(Scenario scenario) {
    auto s = test::withVehicles(std::move(scenario), {on(1, "L1", 160, 8), on(2, "L1", 100, 20)});
    for (auto& v : s.vehicles) v.desiredSpeed = v.id == 1 ? 8 : 20;
    return s;
}
struct Change { double time{}; std::string to; SpeedGainDesire after; };
// Runs to the end, or `until` s, recording vehicle 2's changes and when its front first passes vehicle 1's.
// `building`: when its keep-kerb desire first falls below 0.
std::vector<Change> run(SimState s, double until, double* passed = nullptr, std::vector<double>* outBefore = nullptr,
                        double* building = nullptr) {
    std::vector<Change> changes;
    while (!s.vehicles.empty() && s.time < until - 1e-9) {
        const auto* two = find(s, 2);
        const double out = two ? two->speedGain.out : 0;
        s = stepSimulation(s);
        for (const auto& e : s.events)
            if (const auto* c = std::get_if<LaneChangeEvent>(&e); c && c->vehicleId == 2) {
                changes.push_back({c->time, c->toRouteId, find(s, 2)->speedGain});
                if (outBefore) outBefore->push_back(out);
            }
        if (building && *building < 0 && find(s, 2) && find(s, 2)->speedGain.keep < 0) *building = s.time;
        if (passed && *passed < 0 && find(s, 1) && find(s, 2) && find(s, 2)->distance > find(s, 1)->distance) *passed = s.time;
    }
    return changes;
}
bool hasIssue(const std::vector<ValidationIssue>& issues, const std::string& code, const std::string& path) {
    return std::any_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code && i.path == path; });
}
}

TEST(overtakingincentive, ba324_a_desire_builds_before_a_change_for_speed) { // BA324
    std::vector<double> outBefore;
    const auto changes = run(behindSlow(road(1000, 1000)), 20, nullptr, &outBefore);
    CHECK(!changes.empty()); // the forcing: the free outer lane is taken
    if (changes.empty()) return;
    CHECK(changes.front().to == "L2");
    CHECK(changes.front().time > 0.1 + 1e-9); // not on the first tick its gain is positive
    // The desire carried into the changing tick had built up: one tick adds at most Δt·1 = 0.1.
    CHECK(outBefore.front() > 0.2 - 0.1 - 1e-9);
}

TEST(overtakingincentive, ba325_no_change_for_speed_onto_a_lane_it_cannot_stay_on) { // BA325
    // The forcing: with no remain time the same short outer lane is taken.
    CHECK(!run(behindSlow(road(1000, 300, 0.0)), 10).empty());
    CHECK(run(behindSlow(road(1000, 300)), 10).empty()); // 20 s: 200 m left at 8-20 m/s never suffices
}

TEST(overtakingincentive, ba326_it_passes_and_keeps_to_the_kerb_again) { // BA326
    double passed = -1, building = -1;
    const auto changes = run(behindSlow(road(3000, 3000)), 200, &passed, nullptr, &building);
    CHECK(changes.size() >= 2);
    if (changes.size() < 2) return;
    CHECK(changes[0].to == "L2" && changes[1].to == "L1");
    CHECK(passed > 0 && passed < changes[1].time); // back only once ahead of the slow car
    // Keep-kerb builds over KEEP_RIGHT_TIME, 5 s, from when it starts (alongside, once the slow car is no leader).
    CHECK(building > 0 && changes[1].time - building >= 5 - 1e-9);
    for (const auto& c : changes) CHECK(c.after == SpeedGainDesire{}); // changed() resets every desire
}

TEST(overtakingincentive, ba327_a_steady_stream_rarely_changes_back) { // BA327
    int changes = 0, returns = 0, clamps = 0;
    for (std::uint64_t seed = 42; seed <= 81; ++seed) {
        auto scenario = road(200, 200);
        scenario.inputs = {{"in1", "L1", "car", 1100, 0, 240}, {"in2", "L2", "car", 700, 0, 240}};
        scenario.duration = 300;
        auto s = createSimulation(scenario, seed);
        std::map<std::uint64_t, std::pair<double, std::string>> last; // vehicle -> (time, route left)
        while (s.tick < totalTicks(*s.scenario)) {
            s = stepSimulation(s);
            for (const auto& e : s.events) {
                clamps += std::holds_alternative<SafetyClampEvent>(e);
                const auto* c = std::get_if<LaneChangeEvent>(&e);
                if (!c) continue;
                ++changes;
                if (const auto it = last.find(c->vehicleId); it != last.end() && c->time - it->second.first <= 10 + 1e-9 &&
                    c->toRouteId == it->second.second) ++returns;
                last[c->vehicleId] = {c->time, c->fromRouteId};
            }
        }
    }
    CHECK(changes > 0); // the forcing: the stream changes lanes by choice
    CHECK(returns * 100 <= changes); // A53's cap, 1 %
    CHECK(clamps == 0);
}

TEST(overtakingincentive, ba323_the_keys_need_the_incentive_and_their_ranges) { // BA323
    CHECK(validateScenario(road(1000, 1000)).empty());
    const auto issues = [](auto&& edit) { auto s = road(1000, 1000); edit(s.behaviours.front()); return validateScenario(s); };
    for (const double bad : {-1.0, std::nan(""), double(INFINITY)}) {
        CHECK(hasIssue(issues([&](auto& b) { b.speedGainEagerness = bad; }), "INVALID_BEHAVIOUR_PARAMETER", "behaviours[0].speedGainEagerness"));
        CHECK(hasIssue(issues([&](auto& b) { b.kerbEagerness = bad; }), "INVALID_BEHAVIOUR_PARAMETER", "behaviours[0].kerbEagerness"));
        CHECK(hasIssue(issues([&](auto& b) { b.speedGainRemainTime = bad; }), "INVALID_BEHAVIOUR_PARAMETER", "behaviours[0].speedGainRemainTime"));
    }
    for (const double bad : {0.0, -1.0, std::nan("")})
        CHECK(hasIssue(issues([&](auto& b) { b.speedGainKerbFactor = bad; }), "INVALID_BEHAVIOUR_PARAMETER", "behaviours[0].speedGainKerbFactor"));
    CHECK(issues([](auto& b) { b.speedGainEagerness = 0; b.kerbEagerness = 0; b.speedGainKerbFactor = 1; b.speedGainRemainTime = 0; }).empty());
    CHECK(hasIssue(issues([](auto& b) { b.speedGainEagerness.reset(); b.kerbEagerness = 1; }),
                   "INCOMPLETE_DISCRETIONARY_BEHAVIOUR", "behaviours[0].kerbEagerness"));
    CHECK(hasIssue(issues([](auto& b) { b.acceptedDecelerationTrailingVehicle.reset(); }),
                   "INCOMPLETE_DISCRETIONARY_BEHAVIOUR", "behaviours[0].speedGainEagerness"));
    CHECK(hasIssue(issues([](auto& b) { b.discretionaryLaneChangeThreshold = 0.5; }),
                   "CONFLICTING_DISCRETIONARY_INCENTIVE", "behaviours[0].discretionaryLaneChangeThreshold"));
    CHECK(hasIssue(issues([](auto& b) { b.discretionaryLaneChangeThreshold = 0.5; b.kerbLaneBias = 1; }),
                   "CONFLICTING_DISCRETIONARY_INCENTIVE", "behaviours[0].kerbLaneBias"));
    // D843: since D841 a copy of the default meets this conflict in the editor; both locales word it.
    for (const auto* language : {"en", "th"}) {
        std::ifstream file(test::root() / "data/locales" / (std::string(language) + ".json"));
        Json locale; file >> locale;
        CHECK(locale.contains("CONFLICTING_DISCRETIONARY_INCENTIVE") && locale["CONFLICTING_DISCRETIONARY_INCENTIVE"].is_string());
    }
}

TEST(overtakingincentive, ba322_the_keys_round_trip_at_schema_90_and_are_refused_before) { // BA322
    const auto keyed = [](bool keys) {
        ProjectDocument d;
        const auto link = addLink(d, {{0, 0}, {300, 0}}, 2, 3.5);
        const auto route = putRoute(d, {"route", {link}}); changeRunSettings(d, 60, .1);
        auto catalog = test::withoutOvertaking(resolveDemandCatalog(AuthoringDefinition{}, test::root() / "data"));
        for (auto& b : catalog.behaviours) {
            b.amberDeceleration.reset();
            if (!keys || b.w74 || b.w99) continue;
            b.acceptedDecelerationTrailingVehicle = 1; b.speedGainEagerness = 1.5; b.kerbEagerness = 0.5;
            b.speedGainKerbFactor = 0.2; b.speedGainRemainTime = 15;
        }
        putDemandCatalog(d, catalog);
        putInput(d, {"in", route, "car", 600, 0, 60});
        validateDocument(d);
        return d;
    };
    CHECK(documentJson(keyed(false))["schemaVersion"] < 90);
    const auto d = keyed(true);
    const auto j = documentJson(d);
    CHECK(j["schemaVersion"] == 90);
    const auto reopened = parseDocument(Json::parse(j.dump()));
    CHECK(reopened == d);
    CHECK(reopened.definition->behaviours.front().speedGainRemainTime == 15);
    for (const auto* key : {"speedGainEagerness", "kerbEagerness", "speedGainKerbFactor", "speedGainRemainTime"}) {
        auto older = j; older["schemaVersion"] = 89; // only `key` left, so the refusal names it
        for (auto& b : older["definition"]["behaviours"])
            for (const auto* other : {"speedGainEagerness", "kerbEagerness", "speedGainKerbFactor", "speedGainRemainTime"})
                if (std::string(other) != key) b.erase(other);
        bool refused = false;
        try { parseDocument(older); } catch (const ValidationError& e) {
            refused = std::any_of(e.issues.begin(), e.issues.end(), [&](const auto& i) {
                return i.code == "EDIT_UNSUPPORTED_FIELD" && i.path.ends_with(std::string(".") + key); });
        }
        CHECK(refused);
    }
}

TEST(overtakingincentive, ba329_the_anticipated_speed_is_lc2013s_safe_speed) { // BA329 (D819)
    const Anticipation a{20, 3, 1, 2}; // desired 20 m/s, decel 3 m/s², headway 1 s, minGap 2 m
    const auto safe = [](double g) { return -3.0 + std::sqrt(9.0 + 2 * 3.0 * g); }; // -bτ + sqrt((bτ)² + 2bg)
    const auto near = [](double x, double y) { return std::abs(x - y) < 1e-9; };
    CHECK(near(anticipatedSpeed(a, 19, INFINITY, Leader{42, 0, 0}, false), safe(40)));           // a stopped queue 42 m ahead
    CHECK(near(anticipatedSpeed(a, 19, INFINITY, Leader{22, 10, 0}, false), safe(20 + 100.0 / 6))); // plus its braking distance
    CHECK(anticipatedSpeed(a, 19, INFINITY, Leader{500, 0, 0}, false) == 20);                    // far: the desired speed
    CHECK(near(anticipatedSpeed(a, 19, 30, std::nullopt, false), safe(30)));                     // no leader: stop within the lane
    CHECK(anticipatedSpeed(a, 19, INFINITY, std::nullopt, false) == 20);
    CHECK(anticipatedSpeed(a, 25, INFINITY, Leader{42, 0, 0}, true) == 20); // accelerating: one second ahead, capped
    CHECK(anticipatedSpeed(a, 5, INFINITY, Leader{42, 0, 0}, true) == 5);
}

TEST(overtakingincentive, ba330_no_keep_kerb_change_onto_a_much_slower_lane) { // BA330 (D819)
    // LC2013 l. 1711-1820: the keep-right request sits in the branch where the kerb lane is not slower by more
    // than 5 km/h, so a desire built earlier does not move the vehicle onto a lane that has since slowed.
    DriverBehaviour b; b.speedGainEagerness = 1;
    const SpeedGainSide slowKerb{5, 1000, std::nullopt, false, 20}, freeKerb{20, 1000, std::nullopt, false, 20};
    const SpeedGainDesire built{0, 0, -10}; // keep-kerb far past its threshold
    CHECK(!stepSpeedGain(built, b, 3, 20, 20, std::nullopt, slowKerb, 0.1).kerb);
    CHECK(stepSpeedGain(built, b, 3, 20, 20, std::nullopt, freeKerb, 0.1).kerb); // the forcing
}

TEST(overtakingincentive, ba331_a_change_at_a_lanes_start_sees_a_vehicle_still_on_its_feeder) { // BA331 (D840)
    // M2.6 (D840): a change by choice a few metres into a Link landed just ahead of a car still on the Connector
    // feeding that lane, and the car was clamped. D459 looked onto feeders only for joined routes; SUMO looks for
    // the target lane's follower on every lane leading into it (MSLane::getFollowersOnConsecutive).
    auto s = road(300, 300);
    s.segments.push_back({"c", 20, {"l1"}});
    s.routes.push_back({"C", {"c", "l1"}});
    auto state = test::withVehicles(std::move(s), {on(2, "L2", 5, 14), on(3, "C", 18, 14)});
    for (auto& v : state.vehicles) {
        v.desiredSpeed = 14;
        if (v.id == 2) v.speedGain.keep = -10; // keep-kerb far past its threshold: it wants L1 now
    }
    auto alone = state; // the control: with the feeder empty the same change is taken
    alone.vehicles.erase(std::remove_if(alone.vehicles.begin(), alone.vehicles.end(), [](const auto& v) { return v.id == 3; }),
                         alone.vehicles.end());
    CHECK(!run(alone, 0.15).empty());
    CHECK(run(state, 0.15).empty());
    // As on M2.6: the target lane lies part way along its route (after u), where a Connector from elsewhere joins.
    auto merge = road(300, 300);
    merge.segments.push_back({"u", 50, {"l1"}});
    merge.segments.push_back({"c", 20, {"l1"}});
    merge.routes[0].segmentIds = {"u", "l1"};
    merge.routes.push_back({"C", {"c", "l1"}});
    merge.laneChanges = {{"L2", "L1", 0, 300, 50, 350, true}};
    merge.priorityRules = {{"m", "c", 19.9, "u", 49.9, 0, 0}}; // c gives way to u, which makes the merge runnable
    auto joined = test::withVehicles(std::move(merge), {on(2, "L2", 5, 14), on(3, "C", 18, 14)});
    for (auto& v : joined.vehicles) {
        v.desiredSpeed = 14;
        if (v.id == 2) v.speedGain.keep = -10;
    }
    CHECK(run(joined, 0.15).empty());
}
