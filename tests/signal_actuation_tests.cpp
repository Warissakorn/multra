#include "test.hpp"
#include "../src/core/signal_actuation.hpp"
#include "../src/core/red_running.hpp"
#include "../src/eval/arrival_phases.hpp"
#include "../src/eval/signal_phases.hpp"
#include "../src/runner/batch.hpp"
#include <cstdio>
#include <map>

using namespace multra;
// M4.1 slice 1 (docs/reference/SIGNAL_ACTUATION.md §6): rows ACT1-ACT15. The controller rows script the
// presence and read the times of each colour change; the engine rows drive placed vehicles.
namespace {
ActuatedPhase phase(std::string id, double minGreen, double maxGreen, double passage) {
    return {id, minGreen, maxGreen, passage, 3, 1, PhaseRecall::none, {id + "-det"}};
}
using Presence = std::function<bool(std::size_t phase, double time)>; // during the tick that ends at `time`
// Every colour change of `run` seconds as "time phase colour".
std::vector<std::string> changes(const ActuatedController& c, double run, const Presence& at, double dt = 0.1) {
    auto state = startActuated(c);
    std::vector<std::string> out;
    static const std::map<SignalColor, std::string> names{{SignalColor::green, "green"}, {SignalColor::amber, "amber"}, {SignalColor::red, "red"}};
    for (std::uint64_t tick = 1; tick <= static_cast<std::uint64_t>(std::llround(run / dt)); ++tick) {
        const auto before = state;
        std::vector<char> present;
        for (std::size_t p = 0; p < c.phases.size(); ++p) present.push_back(at(p, static_cast<double>(tick) * dt));
        advanceActuated(c, dt, present, tick, state);
        for (std::size_t p = 0; p < c.phases.size(); ++p)
            if (const auto now = phaseColor(state, p); now != phaseColor(before, p)) {
                char text[64];
                std::snprintf(text, sizeof text, "%.1f %s %s", static_cast<double>(tick) * dt, c.phases[p].id.c_str(), names.at(now).c_str());
                out.push_back(text);
            }
    }
    return out;
}
using Log = std::vector<std::string>;
ActuatedController two() { return {"c", {phase("a", 5, 20, 2), phase("b", 5, 20, 2)}}; }
bool within(double t, double from, double to) { return t > from + 1e-6 && t < to + 1e-6; }
// Two separate 150 m roads, a head at 100 m on each and a zone over the 10 m before it.
Scenario crossing() {
    auto s = test::straight();
    s.segments = {{"a", 150, {}}, {"b", 150, {}}};
    s.routes = {{"ra", {"a"}}, {"rb", {"b"}}};
    s.inputs.clear();
    s.detectors = {{"a-det", "a", 90, 100}, {"b-det", "b", 90, 100}};
    s.actuatedControllers = {two()};
    s.signalHeads = {{"ha", "a", 100, "a"}, {"hb", "b", 100, "b"}};
    return s;
}
std::map<std::string, std::vector<std::pair<double, SignalColor>>> headLog(SimState& state, double until) {
    std::map<std::string, std::vector<std::pair<double, SignalColor>>> log;
    while (state.time < until - 1e-9) {
        state = stepSimulation(std::move(state));
        for (const auto& e : state.events) if (const auto* s = std::get_if<SignalEvent>(&e)) log[s->signalId].push_back({s->time, s->color});
    }
    return log;
}
bool has(const Scenario& s, const std::string& code, const std::string& path) {
    for (const auto& i : validateScenario(s)) if (i.code == code && i.path == path) return true;
    return false;
}
}
TEST(signalactuation, act1_without_a_conflicting_call_green_rests) { // ACT1
    CHECK(changes(two(), 100, [](auto, double) { return false; }).empty());
    CHECK(changes(two(), 100, [](std::size_t p, double) { return p == 0; }).empty()); // past max, no conflict
}
TEST(signalactuation, act2_a_call_ends_an_idle_green_at_its_minimum) { // ACT2
    // b waits from the start; a is empty, and its passage (2 s) has run out before the minimum (5 s).
    const auto log = changes(two(), 12, [](std::size_t p, double) { return p == 1; });
    CHECK((log == Log{"5.0 a amber", "8.0 a red", "9.0 b green"}));
}
TEST(signalactuation, act3_green_gaps_out_one_passage_after_the_last_presence) { // ACT3
    // a is occupied until 7.3 s, then its zone is clear: 7.3 + 2 = 9.3.
    const auto log = changes(two(), 14, [](std::size_t p, double t) { return p == 1 || t < 7.35; });
    CHECK((log == Log{"9.3 a amber", "12.3 a red", "13.3 b green"}));
    // A second actuation inside the passage time extends it again.
    const auto extended = changes(two(), 14, [](std::size_t p, double t) { return p == 1 || t < 7.35 || within(t, 9.1, 9.2); });
    CHECK((extended == Log{"11.2 a amber"}));
}
// D864: a passage of 0 s ends the green when the zone clears, never while a vehicle stands on it.
TEST(signalactuation, act3_a_passage_of_zero_holds_while_the_zone_is_occupied) {
    auto c = two(); c.phases[0].passage = 0;
    CHECK((changes(c, 9, [](std::size_t p, double t) { return p == 1 || t < 7.35; }) == Log{"7.4 a amber"}));
    CHECK((changes(c, 21, [](std::size_t, double) { return true; }) == Log{"20.1 a amber"})); // its maximum, from b's call at 0.1
}
TEST(signalactuation, act4_maximum_green_counts_from_the_conflicting_call) { // ACT4
    // a never clears; b is called first at 30.0 s, so a ends at 50.0, not at 20.0.
    const auto log = changes(two(), 80, [](std::size_t p, double t) { return p == 0 || within(t, 29.9, 30.0); });
    // The maxed-out phase keeps its call: b serves its minimum and a returns.
    CHECK((log == Log{"50.0 a amber", "53.0 a red", "54.0 b green", "59.0 b amber", "62.0 b red", "63.0 a green"}));
    // Also when its last vehicle leaves the zone on the tick it maxes out: it may stand short of the line.
    CHECK((changes(two(), 80, [](std::size_t p, double t) { return p == 0 ? t < 50.05 : within(t, 29.9, 30.0); }) == log));
}
TEST(signalactuation, act5_phases_are_served_in_sequence_and_skipped_without_a_call) { // ACT5
    ActuatedController c{"c", {phase("a", 5, 20, 2), phase("b", 5, 20, 2), phase("d", 5, 20, 2)}};
    const auto log = changes(c, 25, [](std::size_t p, double t) { return (p == 2 && within(t, 0, 1)) || (p == 1 && within(t, 10, 11)); });
    CHECK((log == Log{"5.0 a amber", "8.0 a red", "9.0 d green", "14.0 d amber", "17.0 d red", "18.0 b green"}));
}
TEST(signalactuation, act6_a_locked_call_outlives_the_vehicle_and_an_unlocked_one_does_not) { // ACT6
    const auto brief = [](std::size_t p, double t) { return p == 1 && within(t, 1, 2); };
    CHECK((changes(two(), 12, brief) == Log{"5.0 a amber", "8.0 a red", "9.0 b green"}));
    auto c = two(); c.phases[1].lockCalls = false;
    CHECK(changes(c, 100, brief).empty());
    // Served with nobody left on the zone, the passage time runs from the start of green: 9.0 + 8.
    c = two(); c.phases[1].passage = 8; c.phases[0].recall = PhaseRecall::minimum;
    CHECK((changes(c, 18, brief) == Log{"5.0 a amber", "8.0 a red", "9.0 b green", "17.0 b amber"}));
}
TEST(signalactuation, act7_minimum_recall_serves_an_empty_phase_every_cycle) { // ACT7
    auto c = two(); for (auto& p : c.phases) p.recall = PhaseRecall::minimum;
    const auto log = changes(c, 27, [](auto, double) { return false; });
    CHECK((log == Log{"5.0 a amber", "8.0 a red", "9.0 b green", "14.0 b amber", "17.0 b red", "18.0 a green", "23.0 a amber", "26.0 a red", "27.0 b green"}));
}
TEST(signalactuation, act8_maximum_recall_on_every_phase_is_the_fixed_time_program) { // ACT8
    // HCM 7 Ch. 19: "using maximum recall on all phases yields an equivalent pretimed operation."
    ActuatedController c{"c", {phase("a", 5, 20, 2), phase("b", 5, 12, 2)}};
    for (auto& p : c.phases) p.recall = PhaseRecall::maximum;
    const SignalProgram a{"a", 0, {{20, SignalColor::green}, {3, SignalColor::amber}, {17, SignalColor::red}}};
    const SignalProgram b{"b", 0, {{24, SignalColor::red}, {12, SignalColor::green}, {3, SignalColor::amber}, {1, SignalColor::red}}};
    auto state = startActuated(c);
    for (std::uint64_t tick = 1; tick <= 1200; ++tick) {
        advanceActuated(c, 0.1, {static_cast<char>(tick % 3 == 0), 0}, tick, state); // presence changes nothing
        const double t = static_cast<double>(tick) * 0.1;
        CHECK(phaseColor(state, 0) == signalColorAt(a, t)); CHECK(phaseColor(state, 1) == signalColorAt(b, t));
    }
}
TEST(signalactuation, act9_zero_clearances_pass_within_the_tick) { // ACT9
    auto c = two(); for (auto& p : c.phases) p.amber = p.allRed = 0;
    CHECK((changes(c, 8, [](std::size_t p, double) { return p == 1; }) == Log{"5.0 a red", "5.0 b green"}));
}
TEST(signalactuation, act10_a_waiting_vehicle_is_served_and_drives_off) { // ACT10
    auto state = test::withVehicles(crossing(), {{1, "rb", 99.5, 0}});
    CHECK(headColorNow(state, 0) == SignalColor::green); CHECK(headColorNow(state, 1) == SignalColor::red);
    const auto log = headLog(state, 20);
    CHECK(log.at("ha").size() == 2); CHECK(log.at("hb").size() == 1);
    test::near(log.at("ha")[0].first, 5); test::near(log.at("ha")[1].first, 8); test::near(log.at("hb")[0].first, 9);
    CHECK(state.vehicles.empty() || state.vehicles[0].distance > 100);
    CHECK(headColorNow(state, 1) == SignalColor::green); // nobody calls a back
}
TEST(signalactuation, act11_the_headway_that_holds_green_is_the_hcm_maximum_allowable_headway) { // ACT11
    // HCM 7 Eq. 31-10, presence mode: MAH = PT + (Lds + Lv) / Sa. Two parallel lanes on one phase, so the
    // vehicles do not follow each other, at a constant 10 m/s.
    const auto amberAt = [](double headway) {
        auto s = crossing();
        s.segments.push_back({"a2", 150, {}}); s.routes.push_back({"ra2", {"a2"}});
        s.detectors.push_back({"a2-det", "a2", 90, 100});
        s.actuatedControllers[0].phases[0].detectorIds.push_back("a2-det");
        auto state = test::withVehicles(s, {{1, "ra", 60, 10}, {2, "ra2", 60 - 10 * headway, 10}, {3, "rb", 99.5, 0}});
        for (auto& v : state.vehicles) if (v.id != 3) v.desiredSpeed = 10;
        const auto log = headLog(state, 14);
        return log.at("ha").at(0).first;
    };
    const auto s = crossing();
    double length = 0; for (const auto& t : s.vehicleTypes) if (t.id == "car") length = t.length;
    CHECK(length > 0);
    const double mah = 2 + (10 + length) / 10;
    const double cleared = (100 + length - 60) / 10; // the first vehicle's rear leaves the zone
    CHECK(cleared + 2 > 5); // on the zone from 3 s, and the gap ends after the 5 s minimum: only the gap decides
    // Longer than MAH: gap-out one passage after the first vehicle.
    const double alone = amberAt(mah + 0.2);
    CHECK(alone >= cleared + 2 - 1e-9); CHECK(alone <= cleared + 2 + 0.1 + 1e-9);
    // Shorter: the second vehicle extends it by its own headway.
    const double held = amberAt(mah - 0.2);
    CHECK(held >= cleared + 2 + mah - 0.2 - 1e-9); CHECK(held <= cleared + 2 + mah - 0.2 + 0.1 + 1e-9);
}
TEST(signalactuation, act12_presence_is_swept_and_follows_the_rear) { // ACT12
    // dt 0.5 at 15 m/s moves 7.5 m; a 0.1 m zone is still met, though no snapshot has a body over it.
    auto s = crossing();
    s.timeStep = 0.5; s.detectors[1] = {"b-det", "b", 60, 60.1};
    double length = 0; for (const auto& t : s.vehicleTypes) if (t.id == "car") length = t.length;
    auto state = test::withVehicles(s, {{1, "rb", 59, 15}});
    state = stepSimulation(std::move(state));
    CHECK(state.vehicles[0].distance - length > 60.1); CHECK(state.actuated[0].calls[1]);
    // The rear still over a zone on the segment behind the front's.
    auto chain = crossing();
    chain.segments = {{"a", 150, {}}, {"b", 100, {"c"}}, {"c", 50, {}}};
    chain.routes = {{"ra", {"a"}}, {"rb", {"b", "c"}}};
    auto over = test::withVehicles(chain, {{1, "rb", 101, 0}});
    CHECK(stepSimulation(over).actuated[0].calls[1]);
    auto past = test::withVehicles(chain, {{1, "rb", 100 + length, 0}});
    CHECK(!stepSimulation(past).actuated[0].calls[1]);
}
TEST(signalactuation, act13_same_state_same_run_and_the_checkpoint_carries_the_controller) { // ACT13
    auto s = crossing();
    s.inputs = {{"ia", "ra", "car", 900, 0, 60}, {"ib", "rb", "car", 600, 0, 60}};
    auto one = createSimulation(s, 42), other = createSimulation(s, 42);
    for (int t = 0; t < 600; ++t) one = stepSimulation(std::move(one));
    for (int t = 0; t < 300; ++t) other = stepSimulation(std::move(other));
    const auto half = other; // a copied state continues exactly
    for (int t = 0; t < 300; ++t) other = stepSimulation(std::move(other));
    auto resumed = half;
    for (int t = 0; t < 300; ++t) resumed = stepSimulation(std::move(resumed));
    CHECK(one.vehicles == other.vehicles); CHECK(one.actuated == other.actuated);
    CHECK(one.vehicles == resumed.vehicles); CHECK(one.actuated == resumed.actuated);
    CHECK(checkpointJson(one).contains("actuated")); CHECK(checkpointJson(one) == checkpointJson(resumed));
    CHECK(!checkpointJson(createSimulation(test::straight(), 42)).contains("actuated"));
    ArrivalPhaseAccumulator phases({}, 10); phases.observe(createSimulation(s, 42));
    CHECK(phases.report().cycle == 0); // no common cycle, so no phase bins
    auto broken = half; broken.actuated.clear();
    test::throws([&] { stepSimulation(broken); }, "actuated");
}
TEST(signalactuation, act14_red_running_counts_from_the_end_of_amber) { // ACT14
    const auto s = crossing();
    auto state = test::withVehicles(s, {{1, "rb", 99.5, 0}});
    CHECK(std::isinf(headRedElapsed(*state.scenario, *state.index, state.actuated, 1, 0, 0))); // red before the run
    headLog(state, 8.5);
    test::near(headRedElapsed(*state.scenario, *state.index, state.actuated, 0, state.tick, state.time), 0.5);
}
TEST(signalactuation, act15_faults_are_refused_at_their_path) { // ACT15
    CHECK(validateScenario(crossing()).empty());
    const auto with = [](const std::function<void(Scenario&)>& edit) { auto s = crossing(); edit(s); return s; };
    const std::string p = "actuatedControllers[0].phases[1]";
    CHECK(has(with([](auto& s) { s.detectors[0].segmentId = "x"; }), "UNKNOWN_SEGMENT", "detectors[0].segmentId"));
    CHECK(has(with([](auto& s) { s.detectors[0].to = 151; }), "INVALID_POSITION", "detectors[0]"));
    CHECK(has(with([](auto& s) { s.detectors[0].to = 90; }), "INVALID_POSITION", "detectors[0]"));
    CHECK(has(with([](auto& s) { s.detectors[1].id = "a-det"; }), "DUPLICATE_ID", "detectors[1].id"));
    CHECK(has(with([](auto& s) { s.actuatedControllers[0].phases[1].minGreen = 0; }), "INVALID_SIGNAL_TIMING", p + ".minGreen"));
    CHECK(has(with([](auto& s) { s.actuatedControllers[0].phases[1].maxGreen = 4; }), "INVALID_SIGNAL_TIMING", p + ".maxGreen"));
    CHECK(has(with([](auto& s) { s.actuatedControllers[0].phases[1].passage = 0.25; }), "INVALID_SIGNAL_TIMING", p + ".passage"));
    CHECK(has(with([](auto& s) { s.actuatedControllers[0].phases[1].detectorIds = {"x"}; }), "UNKNOWN_DETECTOR", p + ".detectorIds"));
    CHECK(has(with([](auto& s) { s.actuatedControllers[0].phases[1].detectorIds.clear(); }), "UNCALLED_SIGNAL_PHASE", p));
    CHECK(has(with([](auto& s) { s.actuatedControllers[0].phases[1].id = "a"; }), "DUPLICATE_ID", p + ".id"));
    CHECK(has(with([](auto& s) { s.signalPrograms = {{"b", 0, {{60, SignalColor::red}}}}; }), "DUPLICATE_ID", p + ".id"));
    CHECK(has(with([](auto& s) { s.actuatedControllers[0].phases.clear(); }), "EMPTY_SIGNAL_CONTROLLER", "actuatedControllers[0].phases"));
    CHECK(has(with([](auto& s) { s.signalHeads[0].programId = "x"; }), "UNKNOWN_SIGNAL_PROGRAM", "signalHeads[0].programId"));
}
namespace {
// The accumulator's rows for one controller under a scripted presence, tick by tick from 0 to `run`.
std::vector<SignalPhaseRow> phaseRows(const ActuatedController& c, double run, const Presence& at, double warmup = 0,
                                      std::optional<double> end = {}) {
    auto scenario = crossing(); scenario.actuatedControllers = {c};
    SimState s; s.scenario = std::make_shared<const Scenario>(scenario); s.actuated = {startActuated(c)};
    SignalPhaseSpec spec{"c", "Junction", {}};
    for (const auto& p : c.phases) spec.phases.push_back("name " + p.id);
    SignalPhaseAccumulator rows({spec}, warmup, end);
    rows.observe(s);
    while (s.tick < static_cast<std::uint64_t>(std::llround(run / 0.1))) {
        ++s.tick; s.time = static_cast<double>(s.tick) * 0.1;
        std::vector<char> present;
        for (std::size_t p = 0; p < c.phases.size(); ++p) present.push_back(at(p, s.time));
        advanceActuated(c, 0.1, present, s.tick, s.actuated[0]);
        rows.observe(s);
    }
    return rows.report(s);
}
// By hand (§4): a is green 0-5 and gaps out to c, b having no call; c is green from 9, a calls at 9.1 while c is
// still extended, so c maxes out at 29.1; a is green 33.1-38.1; c is green from 42.1 and rests.
ActuatedController three() { return {"c", {phase("a", 5, 20, 2), phase("b", 5, 20, 2), phase("c", 5, 20, 2)}}; }
bool script(std::size_t p, double t) { return p == 2 || (p == 0 && within(t, 9, 12)); }
}
TEST(signalactuation, act40_greens_their_ends_and_skips_worked_by_hand) { // ACT40
    const auto r = phaseRows(three(), 60, script);
    CHECK(r.size() == 3 && r[0].controller == "Junction" && r[1].phase == "name b");
    CHECK(r[0].greens == 2 && r[0].gapOuts == 2 && r[0].maxOuts == 0 && r[0].skipped == 0);
    test::near(*r[0].greenMean, 5); test::near(*r[0].greenShare, 10. / 60);
    CHECK(r[1].greens == 0 && r[1].skipped == 2 && !r[1].greenMean && !r[1].greenMin && !r[1].greenMax); test::near(*r[1].greenShare, 0);
    CHECK(r[2].greens == 1 && r[2].maxOuts == 1 && r[2].gapOuts == 0 && r[2].skipped == 0); // the running one is in no count
    test::near(*r[2].greenMean, 20.1); test::near(*r[2].greenShare, (20.1 + 17.9) / 60);
}
TEST(signalactuation, act41_a_green_belongs_to_the_period_it_ends_in) { // ACT41
    const auto r = phaseRows(three(), 60, script, 28, 40);
    CHECK(r[0].greens == 1 && r[1].skipped == 1 && r[2].greens == 1); // c's 9-29.1 whole; the skip at 5 is before
    test::near(*r[2].greenMean, 20.1); test::near(*r[2].greenShare, 1.1 / 12); test::near(*r[0].greenShare, 5. / 12);
    const auto late = phaseRows(three(), 60, script, 30, 38); // no green ends in it
    CHECK(late[0].greens == 0 && late[2].greens == 0 && !late[0].greenMean); test::near(*late[0].greenShare, 4.9 / 8);
    CHECK(!phaseRows(three(), 20, script, 30)[0].greenShare); // the period has not begun
}
TEST(signalactuation, act42_the_way_a_green_ended_survives_a_change_within_the_tick) { // ACT42
    auto c = two(); for (auto& p : c.phases) p.amber = p.allRed = 0;
    // b calls once at 1.0: a, extended throughout, maxes out at 21; b, empty, gaps out to a's kept call at 26.
    const auto r = phaseRows(c, 30, [](std::size_t p, double t) { return p == 0 ? t < 21.5 : within(t, 0.9, 1); });
    CHECK(r[0].greens == 1 && r[0].maxOuts == 1); test::near(*r[0].greenMax, 21);
    CHECK(r[1].greens == 1 && r[1].gapOuts == 1); test::near(*r[1].greenMin, 5); test::near(*r[1].greenShare, 5. / 30);
    // Under maximum recall every end is a maximum.
    c = two(); for (auto& p : c.phases) { p.recall = PhaseRecall::maximum; p.maxGreen = 10; }
    const auto all = phaseRows(c, 60, [](std::size_t, double) { return false; });
    CHECK(all[0].greens > 0 && all[0].gapOuts == 0 && all[0].maxOuts == all[0].greens); test::near(*all[0].greenMean, 10);
}
