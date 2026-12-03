#include "lateral_test_support.hpp"
#include "../src/core/lane_sharing.hpp"
#include <cmath>
#include <functional>
using namespace multra;
using namespace lateral_test;
// M3.8 slice 2 (D749): rows BA290-BA299 of docs/reference/MOTORCYCLES.md §9 -- the filtering target
// (§4 steps 1-4) and the settle (§4 step 5). The numbers are the tests' own (D178): a "moto" type of
// 0.8 x 2 m whose behaviour carries the lane-sharing keys, maxLateralSpeed 1 m/s at dt 0.1.
namespace {
constexpr double kRiderWidth = 0.8, kRiderLength = 2.0;
LaneSharingParameters filtering(double below = 5, double gap = 30) {
    LaneSharingParameters p; p.filterBelowSpeed = below; p.filterStartGap = gap; return p;
}
LaneSharingParameters positioned(LateralPosition at) { LaneSharingParameters p; p.desiredLateralPosition = at; return p; }
// A "moto" type and its own behaviour (a copy of the car's, with `sharing`); left-hand traffic.
void addRider(Scenario& s, const LaneSharingParameters& sharing) {
    auto type = s.vehicleTypes[slot(s.vehicleTypes, "car")];
    auto behaviour = s.behaviours[slot(s.behaviours, type.behaviourId)];
    behaviour.id = "moto-behaviour"; behaviour.lateral.sharing = sharing;
    type.id = "moto"; type.width = kRiderWidth; type.length = kRiderLength; type.behaviourId = behaviour.id; type.axles.reset();
    s.vehicleTypes.push_back(type); s.behaviours.push_back(behaviour);
    s.drivingSide = DrivingSide::left; s.duration = 300; // road() runs 60 s; these rows run past the green
}
std::string routeOn(const Scenario& s, const std::string& segment) {
    for (const auto& route : s.routes) if (route.segmentIds.front() == segment) return route.id;
    throw std::runtime_error("no route on " + segment);
}
// Red for `red` seconds, then green; a head on every lane at `line`.
void redHead(Scenario& s, double line, double red = 60) {
    s.signalPrograms.push_back({"q", 0, {{red, SignalColor::red}, {120, SignalColor::green}}});
    for (const auto& segment : s.segments) s.signalHeads.push_back({"k-" + segment.id, segment.id, line, "q"});
}
// Lane-change spans both ways between lanes 0 and 1 over the whole Link: a dashed line.
void dashed(Scenario& s, double length) {
    const auto a = routeOn(s, s.segments[laneSegment(s, 0)].id), b = routeOn(s, s.segments[laneSegment(s, 1)].id);
    s.laneChanges = {{a, b, 0, length, 0, length}, {b, a, 0, length, 0, length}};
}
const Vehicle* byId(const SimState& state, std::uint64_t id) {
    for (const auto& v : state.vehicles) if (v.id == id) return &v;
    return nullptr;
}
void makeRider(SimState& state, std::uint64_t id, double desired = 8.3333) {
    for (auto& v : state.vehicles)
        if (v.id == id) { v.typeIndex = static_cast<std::uint32_t>(slot(state.scenario->vehicleTypes, "moto")); v.desiredSpeed = desired; }
}
// Each tick: no 2D overlap and no safety clamp; `each` sees the state after the step.
struct Run { int clamps{}; bool overlap{}; };
Run run(SimState& state, double seconds, const std::function<void(const SimState&)>& each = {}) {
    Run r;
    const auto ticks = static_cast<int>(std::lround(seconds / 0.1));
    for (int t = 0; t < ticks; ++t) {
        state = stepSimulation(std::move(state));
        for (const auto& e : state.events) r.clamps += std::holds_alternative<SafetyClampEvent>(e);
        r.overlap = r.overlap || overlap2d(state);
        if (each) each(state);
    }
    return r;
}
double carLength(const Scenario& s) { return s.vehicleTypes[slot(s.vehicleTypes, "car")].length; }
// The queue: five standing cars centred in lane 0, the first just short of the line; ids 1-5, a rider 6.
struct Queue { Scenario s; std::string lane; double line; };
Queue queue(const LaneSharingParameters& sharing, int lanes = 2, double width = 3.5, double dLat = 0.3) {
    Queue q{road(lanes, width, keys(dLat, dLat), {{0, 0}, {500, 0}}), {}, 250};
    addRider(q.s, sharing);
    if (lanes == 2) dashed(q.s, 500);
    redHead(q.s, q.line);
    q.lane = q.s.segments[laneSegment(q.s, 0)].id;
    return q;
}
// `beside`: as many standing cars in lane 1 too (ids after lane 0's), so both lanes queue.
SimState withCars(const Queue& q, int cars, std::vector<std::tuple<double, double, double>> riders, int beside = 0) {
    std::vector<std::tuple<std::string, double, double, double>> at;
    const double length = carLength(q.s);
    for (int i = 0; i < cars; ++i) at.emplace_back(q.lane, q.line - 3 - i * (length + 2.5), 0, 0); // about where the line law stops a car
    const auto other = beside ? q.s.segments[laneSegment(q.s, 1)].id : std::string{};
    for (int i = 0; i < beside; ++i) at.emplace_back(other, q.line - 3 - i * (length + 2.5), 0, 0);
    for (const auto& [distance, speed, lateral] : riders) at.emplace_back(q.lane, distance, speed, lateral);
    auto state = place(q.s, at);
    for (std::size_t r = 0; r < riders.size(); ++r) makeRider(state, cars + beside + 1 + r);
    return state;
}
// Bodies of `a` and `b` overlap along the road (their own route distances, one Link, so comparable).
bool alongside(const SimState& state, const Vehicle& a, const Vehicle& b) {
    const auto length = [&](const Vehicle& v) { return state.scenario->vehicleTypes[v.typeIndex].length; };
    return a.distance - length(a) < b.distance && b.distance - length(b) < a.distance;
}
}

TEST(lanesharingtarget, ba290_a_rider_filters_past_a_standing_queue_to_the_line) { // BA290
    auto q = queue(filtering());
    auto state = withCars(q, 5, {{100, 8.3333, 0}});
    // D749: a filtering target lasts its tick, so the next tick's lane-change checks (D206) never see one.
    bool kept = false, moved = false;
    const auto r = run(state, 55, [&](const SimState& now) {
        kept = kept || byId(now, 6)->lateralTarget.has_value(); moved = moved || byId(now, 6)->lateralSpeed != 0;
    });
    CHECK(moved); CHECK(!kept);
    const auto& rider = *byId(state, 6); const auto& first = *byId(state, 1);
    CHECK(r.clamps == 0); CHECK(!r.overlap);
    CHECK(rider.distance > first.distance - carLength(q.s)); // level with the first car
    CHECK(rider.distance <= q.line + 1e-6);
    CHECK(rider.speed < 0.1);
    CHECK(alongside(state, rider, first)); CHECK(rider.lateral < -1.2); // beside it, on the side away from the kerb
    // The same rider without the filtering keys stops behind the fifth car, as today.
    auto plain = queue(LaneSharingParameters{});
    auto still = withCars(plain, 5, {{100, 8.3333, 0}});
    run(still, 55);
    CHECK(byId(still, 6)->distance < byId(still, 5)->distance - carLength(plain.s));
    CHECK(byId(still, 6)->lateral == 0);
}

TEST(lanesharingtarget, ba304_a_rider_filters_between_two_queued_lanes) { // BA304 (D752)
    // Both lanes queue. The rider straddles the dashed line between them, beside cars of both lanes, at
    // dLat from each: 1.7 m between the queues, a 0.8 m body and 0.3 m each side. D208's "no vehicle of that
    // lane alongside" would refuse every step over the line; a §4 target skips D208, and the 2D overlap and
    // §4's clear test hold.
    // The forcing: the rider stands 2 m behind lane 0's fifth car with lane 1's sixth car beside it, so
    // its first step over the line has a vehicle of that lane alongside.
    auto q = queue(filtering());
    const double length = carLength(q.s), fifthRear = q.line - 3 - 4 * (length + 2.5) - length;
    auto state = withCars(q, 5, {{fifthRear - 2, 0, 0}}, 6);
    const auto r = run(state, 55);
    const auto& rider = *byId(state, 12); const auto& first = *byId(state, 1); const auto& other = *byId(state, 6);
    CHECK(r.clamps == 0); CHECK(!r.overlap);
    CHECK(alongside(state, rider, first)); CHECK(alongside(state, rider, other));
    CHECK(rider.lateral < -1.2);
}

TEST(lanesharingtarget, ba291_no_room_in_a_solid_lane_means_no_pass) { // BA291
    auto q = queue(filtering(), 1, 3.5);
    auto state = withCars(q, 1, {{150, 8.3333, 0}});
    const auto r = run(state, 40);
    const auto& rider = *byId(state, 2);
    CHECK(r.clamps == 0); CHECK(!r.overlap);
    CHECK(rider.distance < byId(state, 1)->distance - carLength(q.s));
    CHECK(rider.lateral == 0);
}

TEST(lanesharingtarget, ba292_a_wide_lane_lets_the_rider_pass_on_the_side_away_from_the_kerb) { // BA292
    auto q = queue(filtering(), 1, 4.5);
    auto state = withCars(q, 1, {{150, 8.3333, 0}});
    const auto r = run(state, 40);
    const auto& rider = *byId(state, 2); const auto& car = *byId(state, 1);
    CHECK(r.clamps == 0); CHECK(!r.overlap);
    CHECK(alongside(state, rider, car));
    CHECK(rider.lateral < -1.2); // left-hand traffic: the kerb is the left, so the right
    CHECK(rider.distance <= q.line + 1e-6);
}

TEST(lanesharingtarget, ba293_two_riders_stand_abreast) { // BA293
    // (a) beside a car in a 4.5 m lane: the first away from the kerb, the second on the kerb side.
    {
        auto q = queue(filtering(), 1, 4.5);
        auto state = withCars(q, 1, {{150, 8.3333, 0}, {141.6667, 8.3333, 0}});
        const auto r = run(state, 45);
        const auto& first = *byId(state, 2); const auto& second = *byId(state, 3);
        CHECK(r.clamps == 0); CHECK(!r.overlap);
        CHECK(first.lateral < -1.2); CHECK(second.lateral > 1.2);
        CHECK(alongside(state, first, *byId(state, 1))); CHECK(alongside(state, second, *byId(state, 1)));
    }
    // (b) a 3.5 m solid lane and no car: the first centred at the line, the second beside it.
    {
        auto q = queue(filtering(), 1, 3.5);
        auto state = withCars(q, 0, {{150, 8.3333, 0}, {141.6667, 8.3333, 0}});
        const auto r = run(state, 45);
        const auto& first = *byId(state, 1); const auto& second = *byId(state, 2);
        CHECK(r.clamps == 0); CHECK(!r.overlap);
        CHECK(first.lateral == 0); CHECK(first.distance > q.line - 3); // at the line, where the line law stops it
        CHECK(alongside(state, first, second));
        CHECK(std::abs(second.lateral) > 0.8); // beside, not behind
        // Neither is the other's leader once abreast: their bodies, widened by 0.3 m, clear each other.
        CHECK(std::abs(second.lateral - first.lateral) > kRiderWidth + 0.3);
    }
}

TEST(lanesharingtarget, ba294_a_fast_leader_is_followed_not_passed) { // BA294
    auto q = queue(filtering(5, 30));
    q.s.signalHeads.clear();
    auto state = place(q.s, {{q.lane, 120, 13.8889, 0}, {q.lane, 100, 13.8889, 0}});
    makeRider(state, 2, 13.8889);
    bool moved = false;
    const auto r = run(state, 15, [&](const SimState& now) { moved = moved || byId(now, 2)->lateral != 0; });
    CHECK(r.clamps == 0); CHECK(!r.overlap);
    CHECK(!moved);
}

TEST(lanesharingtarget, ba295_at_green_the_rider_starts_first_and_returns_only_into_clear_space) { // BA295
    // The test's own numbers: a rider that pulls away faster than a car (twice its acceleration, no
    // curve), at the cars' desired speed once the queue has formed.
    auto q = queue(filtering());
    auto& moto = q.s.vehicleTypes[slot(q.s.vehicleTypes, "moto")];
    moto.maxAcceleration *= 2; moto.accelerationCurve.clear();
    auto state = withCars(q, 5, {{100, 8.3333, 0}});
    run(state, 55);
    for (auto& v : state.vehicles) if (v.id == 6) v.desiredSpeed = 15;
    double riderStart = -1, carStart = -1, previous = byId(state, 6)->lateral;
    bool backTowardAlongside = false, ledFirstCar = false;
    const auto r = run(state, 40, [&](const SimState& now) {
        const auto* rider = byId(now, 6); const auto* first = byId(now, 1);
        if (!rider) return;
        if (riderStart < 0 && rider->speed > 0.1) riderStart = now.time;
        if (first && carStart < 0 && first->speed > 0.1) carStart = now.time;
        if (rider->lateral > previous + 1e-12)
            for (const auto& v : now.vehicles)
                if (v.id != 6 && alongside(now, *rider, v)) backTowardAlongside = true;
        previous = rider->lateral;
        // Back with the whole body inside its lane (any: the nearest such place, 1.35 m off centre), ahead of
        // the first car, whose widened body (0.9 + 0.3 m) then overlaps the rider's: the car follows it.
        if (first && rider->distance - kRiderLength > first->distance && rider->lateral >= -1.35 - 1e-9) ledFirstCar = true;
    });
    CHECK(r.clamps == 0); CHECK(!r.overlap);
    CHECK(riderStart > 0); CHECK(carStart < 0 || riderStart <= carStart);
    CHECK(!backTowardAlongside);
    CHECK(ledFirstCar); // back inside its lane, ahead of the first car
}

TEST(lanesharingtarget, ba296_the_same_seed_gives_the_same_trajectories_and_ids_only_order_the_pass) { // BA296
    const auto trace = [](bool swapped) {
        auto q = queue(filtering(), 1, 4.5);
        auto state = withCars(q, 1, {{150, 8.3333, 0}, {141.6667, 8.3333, 0}});
        if (swapped) std::swap(state.vehicles[1].distance, state.vehicles[2].distance);
        std::vector<double> out;
        run(state, 45, [&](const SimState& now) {
            for (const auto& v : now.vehicles) { out.push_back(v.distance); out.push_back(v.lateral); }
        });
        return std::make_pair(out, state);
    };
    const auto [a, sa] = trace(false); const auto [b, sb] = trace(false);
    CHECK(a == b);
    // Swapped: the rider in front (now id 3) still reaches the car first and takes the far side.
    const auto [c, sc] = trace(true);
    CHECK(byId(sc, 3)->lateral < -1.2); CHECK(byId(sc, 2)->lateral > 1.2);
    (void)sa; (void)sb;
}

TEST(lanesharingtarget, ba297_a_desired_position_settles_on_a_free_road) { // BA297
    const auto settle = [](const std::optional<LateralPosition>& at, double start) {
        auto s = road(1, 3.5, keys(0.3, 0.3), {{0, 0}, {500, 0}});
        addRider(s, at ? positioned(*at) : LaneSharingParameters{});
        auto state = place(s, {{s.segments[0].id, 50, 8, start}});
        makeRider(state, 1, 8);
        double settledAt = -1; bool left = false;
        const auto r = run(state, 20, [&](const SimState& now) {
            const auto lateral = byId(now, 1)->lateral;
            if (settledAt < 0 && std::abs(lateral - 1.05) < 1e-9) settledAt = now.time;
            else if (settledAt >= 0 && std::abs(lateral - 1.05) > 1e-9) left = true;
        });
        CHECK(r.clamps == 0); CHECK(!r.overlap);
        return std::make_tuple(byId(state, 1)->lateral, settledAt, left);
    };
    const auto [kerb, when, leftAgain] = settle(LateralPosition::kerb, 0);
    CHECK(std::abs(kerb - 1.05) < 1e-9); CHECK(when > 0); CHECK(!leftAgain);
    CHECK(std::get<0>(settle(LateralPosition::offside, 0)) + 1.05 < 1e-9);
    CHECK(std::get<0>(settle(LateralPosition::centre, 0.5)) == 0);
    CHECK(std::get<0>(settle(LateralPosition::any, 0.5)) == 0.5);
    CHECK(std::get<0>(settle(std::nullopt, 0.5)) == 0.5);
}

TEST(lanesharingtarget, ba298_a_car_passes_a_kerb_rider_inside_a_wide_lane_only) { // BA298
    const auto pass = [](double width) {
        auto s = road(1, width, keys(0.2, 0.2), {{0, 0}, {800, 0}});
        addRider(s, positioned(LateralPosition::kerb));
        const double kerb = width / 2 - 0.2 - kRiderWidth / 2;
        auto state = place(s, {{s.segments[0].id, 100, 8.3333, kerb}, {s.segments[0].id, 60, 16.6667, 0}});
        makeRider(state, 1, 8.3333);
        state.vehicles[1].desiredSpeed = 16.6667;
        const auto r = run(state, 25);
        CHECK(r.clamps == 0); CHECK(!r.overlap);
        return byId(state, 2)->distance > byId(state, 1)->distance;
    };
    CHECK(pass(4.5));
    CHECK(!pass(3.5));
}

TEST(lanesharingtarget, ba299_a_kerb_rider_returns_to_the_kerb_only_into_clear_space) { // BA299
    auto sharing = filtering(); sharing.desiredLateralPosition = LateralPosition::kerb;
    auto q = queue(sharing);
    auto state = withCars(q, 5, {{100, 8.3333, 0}});
    double previous = 0; bool towardAlongside = false;
    const auto r = run(state, 90, [&](const SimState& now) {
        const auto* rider = byId(now, 6);
        if (!rider) return;
        if (rider->lateral > previous + 1e-12)
            for (const auto& v : now.vehicles)
                if (v.id != 6 && alongside(now, *rider, v) && v.lateral > rider->lateral) towardAlongside = true;
        previous = rider->lateral;
    });
    CHECK(r.clamps == 0); CHECK(!r.overlap);
    CHECK(!towardAlongside);
    const auto* rider = byId(state, 6);
    CHECK(rider && std::abs(rider->lateral - 1.05) < 1e-9); // at the kerb in the end
}

TEST(lanesharingtarget, ba305_a_target_beyond_a_car_beside_is_not_taken_across_it) { // BA305 (D752)
    // One 5 m lane at red: a standing car centred short of the line, a kerb rider standing beside it on the
    // offside with 0.4 m between their bodies (dLat 0.3). The kerb place (lateral 1.8) clears the car by
    // 0.9 m, so the band there alone is clear; the band swept on the way crosses the car. The rider never
    // moves toward the car while beside it, and settles at the kerb once the car has gone.
    auto q = queue(positioned(LateralPosition::kerb), 1, 5.0);
    const double beside = -(0.9 + 0.4 + kRiderWidth / 2);
    auto state = withCars(q, 1, {{q.line - 3, 0, beside}});
    bool towardCar = false;
    const auto r = run(state, 90, [&](const SimState& now) {
        const auto* rider = byId(now, 2); const auto* car = byId(now, 1);
        if (rider && car && alongside(now, *rider, *car) && rider->lateral > beside + 1e-12) towardCar = true;
    });
    CHECK(r.clamps == 0); CHECK(!r.overlap);
    CHECK(!towardCar);
    const auto* rider = byId(state, 2);
    CHECK(rider && std::abs(rider->lateral - 1.8) < 1e-9);
}
