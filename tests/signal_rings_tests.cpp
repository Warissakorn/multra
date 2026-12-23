#include "test.hpp"
#include "../src/core/signal_actuation.hpp"
#include "../src/eval/signal_phases.hpp"
#include <cstdio>
#include <functional>
#include <map>
#include <random>
#include <set>

using namespace multra;
// M4.1 slice B1.1 (docs/reference/SIGNAL_RINGS.md §5): rows RNG1-RNG11. Times are worked by hand from §3 with
// minimum 5 s, maximum 20 s, passage 2 s, amber 3 s, all-red 1 s and dual entry on the even phases.
namespace {
ActuatedPhase phase(int number) {
    ActuatedPhase p{std::to_string(number), 5, 20, 2, 3, 1, PhaseRecall::none, {"d" + std::to_string(number)}};
    p.ring = static_cast<std::uint8_t>((number - 1) / 4); p.side = static_cast<std::uint8_t>((number - 1) % 4 / 2);
    p.dualEntry = number % 2 == 0;
    return p;
}
ActuatedController plan(const std::vector<int>& numbers) {
    ActuatedController c{"c", {}}; for (const int n : numbers) c.phases.push_back(phase(n)); return c;
}
const std::vector<int> eight{1, 2, 3, 4, 5, 6, 7, 8}, throughs{2, 4, 6, 8};
ActuatedPhase& of(ActuatedController& c, int number) {
    for (auto& p : c.phases) if (p.id == std::to_string(number)) return p;
    throw std::logic_error("no such phase");
}
using Spans = std::map<int, std::vector<std::pair<double, double>>>; // phase number -> times a vehicle is on its zone
using Log = std::vector<std::string>;
bool on(const Spans& s, const std::string& id, double t) {
    const auto at = s.find(std::stoi(id)); if (at == s.end()) return false;
    for (const auto& [from, to] : at->second) if (t > from + 1e-6 && t < to + 1e-6) return true;
    return false;
}
const char* name(SignalColor c) { return c == SignalColor::green ? "green" : c == SignalColor::amber ? "amber" : "red"; }
// Every colour change of `run` seconds after `from` as "time phase colour".
Log changes(const ActuatedController& c, double run, const Spans& spans, double from = 0) {
    auto state = startActuated(c); Log out;
    for (std::uint64_t tick = 1; tick <= static_cast<std::uint64_t>(std::llround(run / 0.1)); ++tick) {
        const auto before = state; const double t = static_cast<double>(tick) * 0.1;
        std::vector<char> present; for (const auto& p : c.phases) present.push_back(on(spans, p.id, t));
        advanceActuated(c, 0.1, present, tick, state);
        for (std::size_t p = 0; p < c.phases.size(); ++p) if (const auto now = phaseColor(state, p); now != phaseColor(before, p) && t > from) {
            char text[64]; std::snprintf(text, sizeof text, "%.1f %s %s", t, c.phases[p].id.c_str(), name(now)); out.push_back(text);
        }
    }
    return out;
}
const std::pair<double, double> brief{0, 0.1};
}
TEST(signalrings, rng2_each_ring_times_its_own_phase_inside_a_side) { // RNG2
    CHECK((changes(plan(eight), 14, {{1, {{0, 7.3}}}, {2, {brief}}, {6, {brief}}}) ==
           Log{"5.0 5 amber", "8.0 5 red", "9.0 6 green", "9.3 1 amber", "12.3 1 red", "13.3 2 green"}));
    CHECK(changes(plan(eight), 60, {{1, {{0, 60}}}, {5, {{3, 9}}}}).empty()); // the other ring's phase is no conflict
}
TEST(signalrings, rng3_the_barrier_waits_for_both_and_a_new_vehicle_counts_again) { // RNG3
    const Spans spans{{4, {brief}}, {6, {{0, 12}}}, {2, {{13, 13.5}}}};
    auto c = plan(throughs);
    CHECK((changes(c, 20, spans) == Log{"15.5 2 amber", "15.5 6 amber", "18.5 2 red", "18.5 6 red", "19.5 4 green", "19.5 8 green"}));
    of(c, 2).simultaneousGapOut = of(c, 6).simultaneousGapOut = false; // 2 committed at 5.0 and stays so
    CHECK((changes(c, 15, spans) == Log{"14.0 2 amber", "14.0 6 amber"}));
    auto state = startActuated(c); // how it ended is how it was committed: by its gap, though a vehicle came since
    for (std::uint64_t tick = 1; tick <= 140; ++tick) {
        const double t = static_cast<double>(tick) * 0.1;
        advanceActuated(c, 0.1, {on(spans, "2", t), on(spans, "4", t), on(spans, "6", t), 0}, tick, state);
    }
    CHECK(state.crossing && !state.rings[0].maxedOut && !state.rings[1].maxedOut);
    // It ended with a vehicle inside its passage time, which may stand short of the line: the call is kept.
    CHECK((changes(c, 40, spans, 20) == Log{"23.0 4 amber", "23.0 8 amber", "26.0 4 red", "26.0 8 red", "27.0 2 green", "27.0 6 green"}));
}
TEST(signalrings, rng4_a_green_at_its_maximum_waits_for_the_other_ring) { // RNG4
    auto c = plan(throughs); of(c, 2).maxGreen = 10;
    const Spans spans{{2, {{0, 99}}}, {6, {{0, 99}}}, {4, {{29.9, 30}}}};
    CHECK((changes(c, 51, spans) == Log{"50.0 2 amber", "50.0 6 amber"}));
}
TEST(signalrings, rng5_the_other_side_opens_when_both_clearances_are_over) { // RNG5
    auto c = plan(throughs); of(c, 6).amber = 4; of(c, 6).allRed = 2;
    CHECK((changes(c, 22, {{4, {brief}}, {6, {{0, 12}}}}) ==
           Log{"14.0 2 amber", "14.0 6 amber", "17.0 2 red", "18.0 6 red", "20.0 4 green", "20.0 8 green"}));
}
TEST(signalrings, rng6_dual_entry_shows_a_phase_nobody_called) { // RNG6
    auto c = plan(throughs); const Spans spans{{4, {brief, {10, 30}}}, {8, {{13, 13.1}}}};
    CHECK((changes(c, 20, spans, 8.5) == Log{"9.0 4 green", "9.0 8 green"}));
    of(c, 8).dualEntry = false; // its ring stands red until 8 has its own call
    CHECK((changes(c, 20, spans, 8.5) == Log{"9.0 4 green", "13.1 8 green"}));
    // A ring with nothing on the side at all does not hold the barrier.
    CHECK((changes(plan({2, 4, 6}), 20, {{4, {brief}}, {6, {{12, 12.1}}}}, 8.5) == Log{"9.0 4 green", "14.0 4 amber", "17.0 4 red", "18.0 2 green", "18.0 6 green"}));
}
TEST(signalrings, rng7_the_listed_order_is_the_order_served) { // RNG7
    CHECK((changes(plan({2, 1, 3, 4, 5, 6, 7, 8}), 18, {{1, {brief}}, {3, {brief}}}) ==
           Log{"5.0 2 amber", "8.0 2 red", "9.0 1 green", "14.0 1 amber", "14.0 5 amber", "17.0 1 red", "17.0 5 red", "18.0 3 green", "18.0 8 green"}));
    auto c = plan(eight); of(c, 7).dualEntry = true; // 7 and 8 both: the first in the sequence
    CHECK((changes(c, 9, {{4, {brief}}}, 8.5) == Log{"9.0 4 green", "9.0 7 green"}));
}
TEST(signalrings, rng8_back_inside_a_side_only_when_nobody_waits_across) { // RNG8
    Spans spans{{2, {brief}}, {6, {brief}}, {1, {{30, 30.1}}}};
    CHECK((changes(plan(eight), 60, spans, 10) == Log{"30.1 2 amber", "33.1 2 red", "34.1 1 green"})); // 6 stays green
    spans[4] = {{30, 30.1}};
    CHECK((changes(plan(eight), 44, spans, 10) == Log{"30.1 2 amber", "30.1 6 amber", "33.1 2 red", "33.1 6 red", "34.1 4 green", "34.1 8 green",
                                                     "39.1 4 amber", "39.1 8 amber", "42.1 4 red", "42.1 8 red", "43.1 1 green", "43.1 6 green"}));
}
TEST(signalrings, rng9_a_call_that_leaves_during_the_amber_is_still_served) { // RNG9
    auto c = plan(throughs); of(c, 4).lockCalls = false;
    CHECK((changes(c, 60, {{4, {{0, 6}}}}) == Log{"5.0 2 amber", "5.0 6 amber", "8.0 2 red", "8.0 6 red", "9.0 4 green", "9.0 8 green"}));
    of(c, 4).dualEntry = of(c, 8).dualEntry = false; // chosen when the greens end, not when the clearance does
    CHECK((changes(c, 60, {{4, {{0, 6}}}}, 8.5) == Log{"9.0 4 green"}));
}
TEST(signalrings, rng10_maximum_recall_on_all_eight_is_the_fixed_program) { // RNG10
    // HCM 7 Ch. 19: "using maximum recall on all phases yields an equivalent pretimed operation."
    auto c = plan(eight); const double greens[]{10, 30, 8, 22, 15, 25, 12, 18}; // each side equal in both rings
    for (std::size_t i = 0; i < 8; ++i) { c.phases[i].maxGreen = greens[i]; c.phases[i].recall = PhaseRecall::maximum; }
    std::vector<SignalProgram> programs; const double cycle = 10 + 30 + 8 + 22 + 4 * 4;
    for (std::size_t i = 0; i < 8; ++i) {
        double from = 0; for (std::size_t j = i / 4 * 4; j < i; ++j) from += greens[j] + 4;
        SignalProgram p{c.phases[i].id, 0, {}};
        if (from > 0) p.phases.push_back({from, SignalColor::red});
        p.phases.push_back({greens[i], SignalColor::green}); p.phases.push_back({3, SignalColor::amber});
        p.phases.push_back({cycle - from - greens[i] - 3, SignalColor::red}); programs.push_back(p);
    }
    auto state = startActuated(c); int different = 0;
    for (std::uint64_t tick = 1; tick <= 3000; ++tick) {
        advanceActuated(c, 0.1, std::vector<char>(8, tick % 3 == 0), tick, state);
        for (std::size_t p = 0; p < 8; ++p) different += phaseColor(state, p) != signalColorAt(programs[p], static_cast<double>(tick) * 0.1);
    }
    CHECK(different == 0);
}
TEST(signalrings, rng11_random_plans_never_conflict_and_never_starve) { // RNG11
    int lit = 0, conflicts = 0, late = 0, waits = 0, twice = 0;
    for (unsigned seed = 1; seed <= 200; ++seed) {
        std::mt19937 random(seed); const auto pick = [&](int n) { return static_cast<int>(random() % static_cast<unsigned>(n)); };
        auto numbers = eight; for (std::size_t i = 7; i > 0; --i) std::swap(numbers[i], numbers[random() % (i + 1)]);
        numbers.resize(static_cast<std::size_t>(2 + pick(7)));
        auto c = plan(numbers); double bound = 0;
        for (auto& p : c.phases) {
            p.minGreen = std::vector{0.1, 5., 10.}[random() % 3]; p.maxGreen = std::vector{10., 20., 30.}[random() % 3];
            p.passage = pick(4); p.amber = pick(4); p.allRed = pick(3); p.lockCalls = pick(5) > 0;
            p.recall = std::vector{PhaseRecall::none, PhaseRecall::none, PhaseRecall::none, PhaseRecall::minimum, PhaseRecall::maximum}[random() % 5];
            p.dualEntry = pick(2); p.simultaneousGapOut = pick(2);
            bound += p.maxGreen + p.amber + p.allRed;
        }
        bound = 2 * bound + 1; // every phase to its maximum, then the clearance, twice round
        auto state = startActuated(c); std::vector<char> present(c.phases.size()); std::vector<std::uint64_t> since(c.phases.size(), 0);
        for (std::uint64_t tick = 1; tick <= 6000; ++tick) {
            for (auto& v : present) if (pick(100) == 0) v = !v;
            advanceActuated(c, 0.1, present, tick, state);
            std::vector<std::size_t> shown;
            for (std::size_t p = 0; p < c.phases.size(); ++p) {
                const bool red = phaseColor(state, p) == SignalColor::red;
                if (!red) shown.push_back(p);
                if (red && (state.calls[p] || c.phases[p].recall != PhaseRecall::none)) {
                    if (!since[p]) { since[p] = tick; ++waits; }
                    if (static_cast<double>(tick - since[p]) * 0.1 > bound) ++late;
                } else since[p] = 0;
            }
            lit += static_cast<int>(shown.size()); twice += shown.size() == 2;
            for (const auto a : shown) for (const auto b : shown)
                conflicts += a < b && (c.phases[a].ring == c.phases[b].ring || c.phases[a].side != c.phases[b].side);
        }
    }
    CHECK(conflicts == 0); CHECK(late == 0);
    CHECK(lit > 100000 && waits > 1000 && twice > 10000); // forcing: the plans do run, wait and show two phases
}
TEST(signalrings, rng11_a_run_replays_and_its_checkpoint_carries_both_rings) { // RNG11, RNG1
    auto s = test::straight(); s.segments.clear(); s.routes.clear(); s.inputs.clear(); s.signalHeads.clear(); s.detectors.clear();
    auto c = plan(eight);
    for (const int n : eight) {
        const auto id = std::to_string(n);
        s.segments.push_back({"s" + id, 150, {}}); s.routes.push_back({"r" + id, {"s" + id}});
        s.detectors.push_back({"d" + id, "s" + id, 90, 100}); s.signalHeads.push_back({"h" + id, "s" + id, 100, id});
        s.inputs.push_back({"i" + id, "r" + id, "car", 200. + 40 * n, 0, 200});
    }
    s.actuatedControllers = {c}; s.duration = 200; CHECK(validateScenario(s).empty());
    auto one = createSimulation(s, 42), half = one; bool both = false; std::set<std::size_t> served;
    for (int t = 0; t < 2000; ++t) {
        one = stepSimulation(std::move(one)); if (t == 999) half = one;
        std::vector<std::size_t> green;
        for (std::size_t h = 0; h < 8; ++h) if (headColorNow(one, h) == SignalColor::green) green.push_back(h);
        served.insert(green.begin(), green.end()); both = both || green.size() == 2; CHECK(green.size() <= 2);
    }
    for (int t = 0; t < 1000; ++t) half = stepSimulation(std::move(half));
    CHECK(served.size() == 8 && both); CHECK(one.vehicles == half.vehicles && one.actuated == half.actuated);
    const auto j = checkpointJson(one)["actuated"][0];
    CHECK(j["rings"].size() == 2 && j.contains("side") && !j.contains("phase")); CHECK(checkpointJson(one) == checkpointJson(half));
    auto single = s; for (auto& p : single.actuatedControllers[0].phases) p.ring = p.side = 0;
    const auto flat = checkpointJson(createSimulation(single, 42))["actuated"][0];
    CHECK(flat.size() == 10 && flat["phase"] == 0 && !flat.contains("rings")); // the ten keys of one ring, D856
    s.actuatedControllers[0].phases[1].side = 2; bool told = false;
    for (const auto& i : validateScenario(s)) told = told || (i.code == "INVALID_SIGNAL_RING" && i.path == "actuatedControllers[0].phases[1]");
    CHECK(told);
}
TEST(signalrings, rng14_what_each_ring_did_worked_by_hand) { // RNG14
    const auto rows = [](const ActuatedController& c, double run, const Spans& spans) {
        auto scenario = test::straight(); scenario.actuatedControllers = {c};
        SimState s; s.scenario = std::make_shared<const Scenario>(scenario); s.actuated = {startActuated(c)};
        SignalPhaseSpec spec{"c", "Junction", {}}; for (const auto& p : c.phases) spec.phases.push_back(p.id);
        SignalPhaseAccumulator counted(std::vector<SignalPhaseSpec>{spec}, 0, std::nullopt); counted.observe(s);
        while (s.tick < static_cast<std::uint64_t>(std::llround(run / 0.1))) {
            ++s.tick; s.time = static_cast<double>(s.tick) * 0.1;
            std::vector<char> present; for (const auto& p : c.phases) present.push_back(on(spans, p.id, s.time));
            advanceActuated(c, 0.1, present, s.tick, s.actuated[0]); counted.observe(s);
        }
        std::map<std::string, SignalPhaseRow> out; for (auto& r : counted.report(s)) out[r.phase] = r;
        return out;
    };
    // RNG8's second case for 44 s: 1 and 5 to 5.0; 2 and 6 from 9.0 to 30.1; 4 and 8 from 34.1 to 39.1, passing 3 and 7;
    // 1 and 6 from 43.1, passing 5.
    for (const double clearance : {1., 0.}) {
        auto c = plan(eight); if (!clearance) for (auto& p : c.phases) p.amber = p.allRed = 0;
        auto r = rows(c, clearance ? 44 : 36, {{2, {brief}}, {6, {brief}}, {1, {{30, 30.1}}}, {4, {{30, 30.1}}}});
        for (const auto& [id, skipped] : std::map<std::string, std::size_t>{{"1", 0}, {"2", 0}, {"3", 1}, {"4", 0}, {"5", 1}, {"6", 0}, {"7", 1}, {"8", 0}})
            CHECK(static_cast<std::size_t>(r[id].skipped) == skipped && static_cast<std::size_t>(r[id].greens) == (id == "3" || id == "7" ? 0u : 1u));
        if (!clearance) continue;
        test::near(*r["2"].greenMean, 21.1); test::near(*r["8"].greenMean, 5); test::near(*r["6"].greenShare, (21.1 + 0.9) / 44); // both rings' shares
    }
    auto c = plan(throughs); of(c, 8).dualEntry = false; // its ring enters nothing: 8 is passed
    CHECK(rows(c, 12, {{4, {brief}}})["8"].skipped == 1);
    c = plan({1, 2, 5, 6, 7, 8, 3, 4}); of(c, 2).dualEntry = false; // 2 is left behind at the barrier
    CHECK(rows(c, 12, {{4, {brief}}})["2"].skipped == 1);
}
