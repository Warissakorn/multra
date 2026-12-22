// D846: a line on a lap route (ROUTELESS_CHANGES §3) is measured at every pass by each observer that reads
// lines: stop lines, sections, queue counters and discharge. The truth is counted from MovedEvents, which name
// the section and the metres along it and so know nothing of route distances, copies of the lap or jumps.
#include "test.hpp"
#include "../src/eval/discharge.hpp"
#include "../src/eval/stop_lines.hpp"
#include <map>
using namespace multra;
namespace {
// lap_routing_tests' ring: "loop" holds the lap (200 m) three times and jumps from 400 back to 200, at the
// start of r1. A signal head stands on r2 at `head`; `red` seconds of each 60 are red.
Scenario ring(double head, double red = 30) {
    auto s = test::straight();
    s.segments = {{"r1", 100, {"r2", "out"}}, {"r2", 100, {"r1"}}, {"out", 100, {}}};
    s.routes = {{"loop", {"r1", "r2", "r1", "r2", "r1", "r2"}}, {"away", {"r2", "r1", "out"}}};
    s.inputs.clear();
    s.duration = 300;
    RouteDecision lap{"lap", "loop", 400, {}, {{"loop", 1, {}, 200.0}}};
    lap.repeats = true;
    s.routeDecisions = {lap};
    s.signalHeads = {{"head", "r2", head, "p"}};
    s.signalPrograms = {{"p", 0, {{60 - red, SignalColor::green}, {red, SignalColor::red}}}};
    return s;
}
// Passages of one cross-section, from MovedEvents: the time a front left the metres at or before it.
struct Watch {
    CounterLine line;
    std::map<std::uint64_t, std::pair<std::string, double>> was{};
    std::vector<std::pair<std::uint64_t, double>> passed{}; // vehicle, end of the tick
    void observe(const SimState& state) {
        for (const auto& e : state.events)
            if (const auto* m = std::get_if<MovedEvent>(&e)) {
                const auto w = was.find(m->vehicleId);
                if (w != was.end() && w->second.first == line.segmentId && w->second.second <= line.position + 1e-9 &&
                    (m->segmentId != line.segmentId || m->position > line.position + 1e-9)) passed.push_back({m->vehicleId, m->time});
                was[m->vehicleId] = {m->segmentId, m->position};
            }
    }
};
EvaluationSpec specOf(const CounterLine& start, const CounterLine& end) {
    EvaluationSpec spec;
    spec.queue = {5 / 3.6, 10 / 3.6, 20};
    spec.sections = {{"s", {start}, {end}, {}, ""}};
    return spec;
}
// Cars released on a 100 m way in, so the jump is from 500 to 300: a section takes a car it first sees as
// entering at distance 0, so one placed part-way round would be credited with metres it never drove.
SimState released(Scenario s, double seconds) {
    s.segments.push_back({"in", 100, {"r1"}});
    s.routes[0].segmentIds.insert(s.routes[0].segmentIds.begin(), "in");
    auto& lap = s.routeDecisions[0];
    lap.at = 500; lap.choices[0].toAt = 300.0;
    s.priorityRules = {{"merge", "in", 95, "r2", 100, 3, 10}}; // the way in gives way to the ring
    s.inputs = {{"feed", "loop", "car", 720, 0, seconds}};
    return createSimulation(s, 42);
}
const std::vector<test::Placement> two{{1, "loop", 390, 13}, {2, "loop", 300, 13}};
// Runs to the end; the report's section row and the trips two watches pair up (start, then end).
struct Trips { std::uint64_t truth{}; double travel{}; SectionRow row; };
Trips trips(SimState state, const CounterLine& start, const CounterLine& end) {
    MovementAccumulator movements(specOf(start, end));
    movements.observe(state);
    Watch a{start}, b{end};
    while (state.tick < totalTicks(*state.scenario)) { state = stepSimulation(std::move(state)); movements.observe(state); a.observe(state); b.observe(state); }
    Trips t;
    for (const auto& [id, at] : b.passed) { // the last start before each end, used once
        double opened = -1, previous = -1;
        for (const auto& [other, time] : a.passed) if (other == id && time <= at) opened = time;
        for (const auto& [other, time] : b.passed) if (other == id && time < at) previous = time;
        if (opened > previous) { ++t.truth; t.travel += at - opened; }
    }
    t.row = movements.report(state).sections.front();
    return t;
}
void checkTrips(const Trips& t, std::uint64_t atLeast) {
    CHECK(t.truth >= atLeast); // forcing: the cars did come round, or did leave
    CHECK(t.row.vehicles == t.truth);
    test::near(*t.row.meanTravelTime, t.travel / static_cast<double>(t.truth), 0.1); // the truth is tick-rounded
}
}
TEST(laprouting, stop_lines_count_every_lap) {
    // The head mid-lap, and one 0.5 m before the jump, which is passed in the tick that jumps.
    for (const double at : {50.0, 99.5}) {
        auto state = test::withVehicles(ring(at), two);
        StopLineAccumulator lines(specOf({}, {}));
        lines.observe(state);
        Watch w{{"r2", at}};
        double stood = 0; // seconds of red spent below the queue speed on r2 or r1: all of it upstream of the head
        while (state.tick < totalTicks(*state.scenario)) {
            state = stepSimulation(std::move(state)); lines.observe(state); w.observe(state);
            for (const auto& v : state.vehicles) stood += v.speed < 5 / 3.6 ? 0.1 : 0;
        }
        const auto row = lines.report().rows.front();
        CHECK(w.passed.size() >= 10); CHECK(stood > 10);
        CHECK(row.crossed == w.passed.size());
        CHECK((row.meanStandRed + row.meanStandGreen) * static_cast<double>(row.crossed) <= stood + 1e-6);
        CHECK(row.meanStandRed * static_cast<double>(row.crossed) > 10);
    }
}
TEST(laprouting, sections_measure_every_lap) {
    checkTrips(trips(released(ring(50), 60), {"r1", 20}, {"r2", 80}), 10);
    // Across the lap's seam and the jump: the end lies before the start on each copy.
    checkTrips(trips(released(ring(50), 60), {"r2", 80}, {"r1", 20}), 10);
    // Lines just either side of the jump: 0.5 m before it, and 2 m past it (a tick's travel is at most 1.5 m, and
    // the watch must see the front on r1 short of the line).
    checkTrips(trips(released(ring(50), 60), {"r2", 99.5}, {"r1", 2}), 10);
}
TEST(laprouting, a_section_from_the_lap_to_the_way_out_is_measured) {
    auto s = ring(50, 1);
    s.routeDecisions[0].choices = {{"loop", 1, {}, 200.0}, {"away", 1, {}, 100.0}};
    checkTrips(trips(released(s, 60), {"r2", 60}, {"out", 50}), 4);
}
TEST(laprouting, a_queue_counter_sees_the_queue_on_every_lap) {
    auto state = test::withVehicles(ring(50), two);
    auto spec = specOf({"r1", 20}, {"r2", 80});
    spec.counters = {{"q", {{"r2", 50}}}};
    spec.warmup = 60; // past the first pass of every copy
    MovementAccumulator movements(spec);
    movements.observe(state);
    double longest = 0;
    while (state.tick < totalTicks(*state.scenario)) {
        state = stepSimulation(std::move(state)); movements.observe(state);
        if (state.time < 60) continue;
        for (const auto& e : state.events)
            if (const auto* m = std::get_if<MovedEvent>(&e); m && m->segmentId == "r2" && m->position <= 50 && m->speed < 5 / 3.6)
                longest = std::max(longest, 50 - m->position + state.scenario->vehicleTypes[state.vehicles[0].typeIndex].length);
    }
    CHECK(longest > 4); // forcing: someone stood at the head after the first minute
    const auto row = movements.report(state).queues.front();
    CHECK(row.maxLength >= longest - 1e-6); CHECK(row.maxLength < 50); CHECK(row.meanLength > 0);
}
TEST(laprouting, discharge_records_every_lap) {
    // At 99.5 a car passes the head in the tick that jumps; at 5 one can be queued across the jump's seam.
    for (const double at : {50.0, 99.5}) {
        auto state = test::withVehicles(ring(at), two);
        DischargeAccumulator discharge({0, 300, 0, 2, 2, 1}, {5 / 3.6, 10 / 3.6, 20});
        discharge.observe(state);
        Watch w{{"r2", at}};
        while (state.tick < totalTicks(*state.scenario)) { state = stepSimulation(std::move(state)); discharge.observe(state); w.observe(state); }
        std::size_t complete = 0;
        for (const auto& c : discharge.report()) {
            CHECK(c.unavailable != "route_or_lane_change"); // a lap's jump is not a change of lane
            std::map<std::uint64_t, int> truth;
            for (const auto& [id, time] : w.passed) if (time > c.go && time < c.end) ++truth[id];
            CHECK(c.crossings.size() == truth.size()); // one per car and green (DISCHARGE: a repeat is marked)
            if (c.complete && !truth.empty()) ++complete;
        }
        CHECK(complete >= 3);
    }
}
