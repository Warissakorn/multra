#include "lateral_test_support.hpp"
#include "../src/core/leaders.hpp"
#include <algorithm>
#include <cmath>
#include <random>
using namespace multra;
using namespace lateral_test;
// BA55 (D210, docs/reference/LATERAL.md §6): a body over a lane line follows the leaders of the lane it
// covers, not only those of its own route. A two-lane Link, keys 0.5/1.0. The straddler is held at a
// lateral offset with no target (so it never moves sideways) on the right lane; a slower car is ahead
// on the left lane, offset toward the line, so the two bodies would overlap in two dimensions.
namespace {
const Vehicle* byId(const SimState& state, std::uint64_t id) {
    for (const auto& v : state.vehicles) if (v.id == id) return &v;
    throw std::runtime_error("vehicle " + std::to_string(id) + " left the road");
}
// The same road cut in two at 150 m: each lane runs on through a Connector lane path to the next Link.
Scenario cutRoad(const LateralParameters& p) {
    ProjectDocument d;
    const auto link = addLink(d, {{0, 0}, {300, 0}}, 2, 3.5);
    const auto child = splitLink(d, link, 150, false);
    const auto route = putRoute(d, {"route", {link, child}}); changeRunSettings(d, 60, .1);
    auto catalog = resolveDemandCatalog(AuthoringDefinition{}, test::root() / "data");
    for (auto& b : catalog.behaviours) { b.amberDeceleration.reset(); b.speedGainEagerness.reset(); b.acceptedDecelerationTrailingVehicle.reset(); b.lateral = p; }
    putDemandCatalog(d, catalog);
    putInput(d, {"in", route, "car", 600, 0, 60});
    validateDocument(d);
    auto s = compileDocument(d, test::root() / "data").scenario;
    s.inputs.clear();
    return s;
}
// The lane-k section of the first Link: the k-th by centre, left first, among segments starting at 0.
std::string firstLane(const Scenario& s, std::size_t k) {
    std::vector<std::pair<double, std::string>> starts;
    for (const auto& route : s.routes) {
        const auto& first = route.segmentIds.front();
        const auto at = slot(s.segments, first);
        if (std::none_of(starts.begin(), starts.end(), [&](const auto& x) { return x.second == first; }))
            starts.emplace_back(-s.segmentCrossSections[at].centre, first);
    }
    std::sort(starts.begin(), starts.end());
    return starts.at(k).second;
}
struct Run { bool overlap{}; int clamps{}; };
// Steps `seconds`, recording any 2D overlap and clamp.
Run run(SimState& state, double seconds) {
    Run r;
    for (int t = 0; t < static_cast<int>(seconds * 10); ++t) {
        state = stepSimulation(std::move(state));
        for (const auto& e : state.events) if (std::holds_alternative<SafetyClampEvent>(e)) ++r.clamps;
        r.overlap = r.overlap || overlap2d(state);
    }
    return r;
}
// Vehicle 1 straddles at `lateral` on the right lane at 50 m, 12 m/s; vehicle 2 drives 5 m/s on the left
// lane at `ahead`, 0.3 m toward the line.
SimState pair(const Scenario& s, double lateral, double ahead) {
    auto state = place(s, {{firstLane(s, 1), 50, 12, lateral}, {firstLane(s, 0), ahead, 5, -0.3}});
    for (auto& v : state.vehicles) if (v.id == 2) v.desiredSpeed = 5;
    return state;
}
// The forcing: vehicle 1 casts a lateral copy on the left lane, and nothing is ahead of it on its own.
void forcing(const SimState& state) {
    const auto spans = spansOf(state);
    const auto left = slot(state.scenario->segments, firstLane(*state.scenario, 0));
    CHECK(std::any_of(spans.begin(), spans.end(), [&](const auto& x) { return x.vehicleId == 1 && !x.own && x.segmentIndex == left; }));
    CHECK(std::none_of(spans.begin(), spans.end(), [&](const auto& x) { return x.vehicleId == 2 && x.own && x.segmentIndex != left && x.front > 50; }));
    CHECK(!byId(state, 1)->lateralTarget);
}
double carLength(const SimState& state) { return state.scenario->vehicleTypes[slot(state.scenario->vehicleTypes, "car")].length; }
}

TEST(straddlerleader, a_straddler_follows_the_slower_car_on_the_lane_it_covers) { // BA55
    const auto s = road(2, 3.5, keys(0.5, 1.0));
    CHECK(slot(s.segments, firstLane(s, 0)) == laneSegment(s, 0)); // the helper agrees on lane order
    auto state = pair(s, 1.6, 90);
    forcing(state);
    const auto r = run(state, 30);
    CHECK(!r.overlap);
    CHECK(r.clamps == 0);
    CHECK(byId(state, 1)->distance < byId(state, 2)->distance - carLength(state)); // still behind
    CHECK(std::abs(byId(state, 1)->speed - 5) < 0.5);
    test::near(byId(state, 1)->lateral, 1.6); // held: never moved sideways
}

TEST(straddlerleader, a_centred_car_passes_the_slower_car_on_the_next_lane) { // BA55, control
    const auto s = road(2, 3.5, keys(0.5, 1.0));
    auto state = pair(s, 0, 90);
    const auto r = run(state, 15); // both still on the 300 m road
    CHECK(!r.overlap);
    CHECK(r.clamps == 0);
    CHECK(byId(state, 1)->distance > byId(state, 2)->distance); // passed: not its leader
}

TEST(straddlerleader, the_covered_lane_is_followed_past_its_segment_end) { // BA55
    const auto s = cutRoad(keys(0.5, 1.0));
    // Vehicle 2 starts past the first Link's 150 m end, on the left lane's successors.
    auto state = pair(s, 1.6, 165);
    forcing(state);
    const auto& parts = state.index->parts[byId(state, 2)->routeIndex];
    CHECK(frontPart(parts, byId(state, 2)->distance - carLength(state)).segmentIndex != slot(s.segments, firstLane(s, 0)));
    // From the start, its leader is vehicle 2, found along the covered lane's successors at the gap
    // between the two bodies (the lanes run side by side, so route distances compare).
    {
        const auto& sc = *state.scenario; const auto& index = *state.index;
        const auto refs = resolveRefs(sc, state.vehicles, index);
        const auto spans = spansOf(state);
        const auto buckets = bucketSpans(spans, sc.segments.size());
        const auto& v = *byId(state, 1);
        const auto filter = followerFilter(sc, index, index.parts[refs[0].route], v.distance, sc.vehicleTypes[refs[0].type].width,
                                           v.lateral, sc.behaviours[refs[0].behaviour], v.speed);
        std::uint64_t id = 0;
        const auto leader = closestVehicle(v, index.parts[refs[0].route], spans, buckets, &id, &filter);
        CHECK(leader && id == 2);
        CHECK(std::abs(leader->gap - (165 - carLength(state) - 50)) < 0.5);
    }
    const auto r = run(state, 20); // vehicle 2 still on the road
    CHECK(!r.overlap);
    CHECK(r.clamps == 0);
    CHECK(byId(state, 1)->distance < byId(state, 2)->distance - carLength(state));
}

TEST(straddlerleader, perceived_leaders_include_the_covered_lane) { // BA55 with PERCEPTION §2
    auto s = road(2, 3.5, keys(0.5, 1.0));
    for (auto& b : s.behaviours) b.perception.observedVehiclesAhead = 2;
    auto state = pair(s, 1.6, 90);
    forcing(state);
    // The acceleration reads the perceived leaders; without the covered lane among them it would run
    // into the hard cap of the physical leader and clamp.
    const auto r = run(state, 30);
    CHECK(!r.overlap);
    CHECK(r.clamps == 0);
    CHECK(std::abs(byId(state, 1)->speed - 5) < 0.5);
}

// D445 (BA213): a covered lane is searched only on the section the front is level with. The left lane
// is cut into two sections at 150 m; both neighbour the right lane's single section, but a straddler at
// 100 m is level only with the first. A car standing at the start of the second is 50 m ahead, not 0
// (m2.6 seed 42, vehicle 1133: 13 clamps behind a car 28 m ahead).
TEST(straddlerleader, a_covered_lane_section_ahead_of_the_front_is_not_searched_from_its_start) { // BA213
    auto s = road(2, 3.5, keys(0, 0));
    const auto left = laneSegment(s, 0), right = laneSegment(s, 1);
    const auto leftId = s.segments[left].id;
    s.segments[left].length = 150; s.segments[left].next = {"left-2"};
    s.segments.push_back({"left-2", 150, {}});
    auto section = s.segmentCrossSections[left];
    s.segmentCrossSections[left].referenceEnd = 150;
    section.linkStationStart += 150; section.referenceStart = 150;
    s.segmentCrossSections.push_back(section);
    for (auto& route : s.routes) if (route.segmentIds.front() == leftId) route.segmentIds.push_back("left-2");
    CHECK(validateScenario(s).empty());
    const double length = s.vehicleTypes[slot(s.vehicleTypes, "car")].length;
    // Both toward the line, so the car's band overlaps the straddler's and it counts as a leader.
    auto state = place(s, {{s.segments[right].id, 100, 0, 1.6}, {leftId, 150 + length, 0, -0.6}});
    for (auto& v : state.vehicles) v.desiredSpeed = v.id == 1 ? 10 : 0;
    const auto& sc = *state.scenario; const auto& index = *state.index;
    const auto second = slot(sc.segments, "left-2"), own = slot(sc.segments, s.segments[right].id);
    const auto& near = index.lateral.neighbours[own];
    CHECK(std::find(near.begin(), near.end(), second) != near.end()); // the forcing: the section ahead neighbours it
    const auto refs = resolveRefs(sc, state.vehicles, index);
    const auto spans = occupiedSpans(sc, state.vehicles, index, refs);
    CHECK(std::any_of(spans.begin(), spans.end(), [&](const auto& x) { // and the body is over the line
        return x.vehicleId == 1 && !x.own && x.segmentIndex == slot(sc.segments, leftId); }));
    const auto buckets = bucketSpans(spans, sc.segments.size());
    const auto& straddler = state.vehicles[0];
    const auto filter = followerFilter(sc, index, index.parts[refs[0].route], straddler.distance,
                                       sc.vehicleTypes[refs[0].type].width, straddler.lateral, sc.behaviours[refs[0].behaviour], 0);
    std::uint64_t id = 0;
    const auto leader = closestVehicle(straddler, index.parts[refs[0].route], spans, buckets, &id, &filter);
    CHECK(leader && id == 2);
    CHECK(leader && std::abs(leader->gap - 50) < 1e-9);
    const auto r = run(state, 1);
    CHECK(r.clamps == 0);
    CHECK(byId(state, 1)->distance > 100);
}
// D626: on a route of more than 8 parts closestVehicle bisects to the first part not wholly behind the
// vehicle. It must pick the leader (gap and id) the scan of every part picks, at a join, inside a part
// and past the last leader. Twelve 10 m parts, one span on every third, none on the follower's own id.
TEST(straddlerleader, a_long_route_bisects_to_the_same_leader_as_the_full_scan) {
    std::vector<RoutePart> parts;
    for (std::size_t i = 0; i < 12; ++i) parts.push_back({"s" + std::to_string(i), i, 10.0 * static_cast<double>(i), 10});
    CHECK(parts.size() > 8); // the forcing: the bisecting branch is the one taken
    std::vector<OccupiedSpan> spans;
    for (std::size_t i = 0; i < 12; i += 3) spans.push_back({100 + i, i, 4.0, 8.5, 3.0});
    const auto buckets = bucketSpans(spans, parts.size());
    const auto scan = [&](double distance) { // the pre-D626 search, every part from the first
        std::optional<std::pair<double, std::uint64_t>> best;
        for (const auto& part : parts)
            for (const auto& span : spans)
                if (span.segmentIndex == part.segmentIndex && part.start + span.front >= distance - 1e-9) {
                    const double gap = part.start + span.rear - distance;
                    if (!best || gap < best->first) best = std::pair{gap, span.vehicleId};
                }
        return best;
    };
    int compared = 0;
    for (double distance = 0; distance <= 125; distance += 0.25) {
        Vehicle vehicle; vehicle.id = 1; vehicle.distance = distance;
        std::uint64_t id = 0;
        const auto leader = closestVehicle(vehicle, parts, spans, buckets, &id);
        const auto expected = scan(distance);
        CHECK(leader.has_value() == expected.has_value());
        if (leader && expected) { CHECK(leader->gap == expected->first); CHECK(id == expected->second); ++compared; }
    }
    CHECK(compared > 300); // most positions have a leader ahead; the last ones none
}
// D738: on a tick with a long bucket the search bisects each bucket by rear (closestByRear). It must pick
// the leader the scan picks (gap, speed and id), with ties on rear going to the lower span index, spans
// that overlap the follower, the follower's own span, and short and long routes.
TEST(straddlerleader, the_search_by_rear_picks_the_scans_leader) {
    std::mt19937 random(738);
    std::uniform_real_distribution<double> at(0, 40), length(0.5, 12);
    int compared = 0, ties = 0;
    for (std::size_t partCount : {3u, 12u}) {
        std::vector<RoutePart> parts;
        for (std::size_t i = 0; i < partCount; ++i) parts.push_back({"s" + std::to_string(i), i, 40.0 * static_cast<double>(i), 40});
        for (int round = 0; round < 40; ++round) {
            std::vector<OccupiedSpan> spans;
            for (std::uint64_t id = 1; id <= 60; ++id) {
                const double rear = id % 7 == 0 ? 20.0 : std::round(at(random) * 4) / 4; // repeated rears: ties
                spans.push_back({id, static_cast<std::size_t>(id % partCount), rear, rear + length(random), static_cast<double>(id)});
            }
            auto ordered = bucketSpans(spans, partCount);
            const auto plain = ordered;
            orderByRear(spans, ordered, 0);
            CHECK(!ordered.byRear.empty()); // the forcing: the order closestByRear reads is filled
            CHECK(plain.byRear.empty());
            for (double distance = 0; distance <= 40.0 * static_cast<double>(partCount); distance += 0.25) {
                Vehicle vehicle; vehicle.id = 1 + static_cast<std::uint64_t>(distance * 4) % 60; vehicle.distance = distance;
                std::uint64_t idScan = 0, idByRear = 0;
                const auto scan = closestVehicle(vehicle, parts, spans, plain, &idScan);
                const auto byRear = closestByRear(vehicle, parts, spans, ordered, &idByRear, nullptr);
                CHECK(scan.has_value() == byRear.has_value());
                if (scan && byRear) {
                    CHECK(scan->gap == byRear->gap); CHECK(scan->speed == byRear->speed); CHECK(idScan == idByRear);
                    ++compared;
                    if (std::count_if(spans.begin(), spans.end(), [&](const OccupiedSpan& s) { return s.vehicleId != vehicle.id && s.vehicleId != idScan && s.rear == spans[idScan - 1].rear && s.segmentIndex == spans[idScan - 1].segmentIndex; }) > 0) ++ties;
                }
            }
        }
    }
    CHECK(compared > 10000);
    CHECK(ties > 100); // ties on rear were exercised
}
// D738: below the threshold the buckets carry no order, and stepSimulation keeps the scan.
TEST(straddlerleader, short_buckets_keep_the_scan) {
    std::vector<OccupiedSpan> spans;
    for (std::uint64_t id = 1; id <= byRearLongest; ++id) spans.push_back({id, 0, static_cast<double>(id) * 5, static_cast<double>(id) * 5 + 4, 1});
    auto buckets = bucketSpans(spans, 2);
    orderByRear(spans, buckets, byRearLongest);
    CHECK(buckets.byRear.empty());
    spans.push_back({99, 0, 200, 204, 1});
    buckets = bucketSpans(spans, 2);
    orderByRear(spans, buckets, byRearLongest);
    CHECK(buckets.byRear.size() == spans.size());
}
// D738: two rears that differ but round to the same gap far along a route. The scan keeps the lower span
// index; the search by rear meets the lower rear first and must still hand the tie to the lower index.
TEST(straddlerleader, the_search_by_rear_breaks_a_rounded_tie_as_the_scan) {
    const double far = 1099511627776.0; // 2^40 m: one ulp of a gap is about 1e-4 m here
    const std::vector<RoutePart> parts{{"s0", 0, far, 100}};
    const std::vector<OccupiedSpan> spans{{7, 0, 10.00003, 14, 2}, {8, 0, 10.00001, 14, 3}};
    Vehicle vehicle; vehicle.id = 1; vehicle.distance = far + 1;
    CHECK(far + spans[0].rear - vehicle.distance == far + spans[1].rear - vehicle.distance); // the forcing: equal gaps
    CHECK(spans[1].rear < spans[0].rear);                                                  // and the lower rear second
    auto ordered = bucketSpans(spans, 1);
    const auto plain = ordered;
    orderByRear(spans, ordered, 0);
    std::uint64_t idScan = 0, idByRear = 0;
    const auto scan = closestVehicle(vehicle, parts, spans, plain, &idScan);
    const auto byRear = closestByRear(vehicle, parts, spans, ordered, &idByRear, nullptr);
    CHECK(idScan == 7);
    CHECK(idByRear == 7);
    CHECK(scan && byRear && scan->speed == byRear->speed);
}
