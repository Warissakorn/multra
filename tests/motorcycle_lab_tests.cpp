#include "test.hpp"
#include "../src/core/lane_sharing.hpp"
#include "../tools/motorcycle_lab_network.hpp"
#include "../tools/weaving_sweep.hpp"
#include <filesystem>
#include <fstream>
using namespace multra;
// D751: the motorcycle lab (tools/motorcycle_lab_network.hpp; docs/reference/MOTORCYCLE_LAB.md, rows
// BA300-BA302). Three scenes, the one shipped project whose behaviours carry a lane-sharing key.
namespace {
const auto kFile = "data/projects/motorcycle-lab.traffic.json";
const auto kData = test::root() / "data";
Json committed() { std::ifstream f(test::root() / kFile); Json j; f >> j; return j; }
// Structure and strings exactly, numbers to 1e-9 m (as `laterallab` compares its file).
bool same(const Json& a, const Json& b) {
    if (a.is_number() && b.is_number()) return std::abs(a.get<double>() - b.get<double>()) <= 1e-9;
    if (a.type() != b.type() || a.size() != b.size()) return false;
    if (a.is_object()) {
        for (auto it = a.begin(); it != a.end(); ++it) if (!b.contains(it.key()) || !same(it.value(), b.at(it.key()))) return false;
        return true;
    }
    if (a.is_array()) { for (std::size_t i = 0; i < a.size(); ++i) if (!same(a[i], b[i])) return false; return true; }
    return a == b;
}
struct SceneRun {
    std::uint64_t departed{}, arrived{}, clamps{}, removed{};
    std::uint64_t riderTicks{}, sharingTicks{}, kerbTicks{}; // rider-ticks: all, beside a car in one lane, kerb side
    bool overlap{};
};
// One scene alone (its authored route's inputs), for `seconds`; `sharing` false removes the rider
// behaviour's lane-sharing keys (the lateral keys stay).
SceneRun run(ProjectDocument document, const std::string& route, double seconds, std::uint32_t seed = 42, bool sharing = true) {
    if (!sharing)
        for (auto& b : document.definition->behaviours) if (b.id == fixture::kRiderBehaviour) b.lateral.sharing = {};
    auto snapshot = compileDocument(document, kData);
    auto& inputs = snapshot.scenario.inputs;
    std::erase_if(inputs, [&](const auto& i) { return sweep::authoredRoute(i.routeId) != route; });
    snapshot.scenario.duration = seconds;
    for (auto& i : inputs) i.endTime = std::min(i.endTime, seconds);
    SceneRun r;
    auto s = createSimulation(snapshot.scenario, seed);
    while (s.tick < totalTicks(snapshot.scenario)) {
        const auto before = s.vehicles.size();
        s = stepSimulation(std::move(s));
        std::uint64_t in = 0, out = 0;
        for (const auto& e : s.events) {
            if (std::holds_alternative<DepartedEvent>(e)) ++in;
            if (std::holds_alternative<ArrivedEvent>(e)) ++out;
            r.clamps += std::holds_alternative<SafetyClampEvent>(e);
        }
        r.departed += in; r.arrived += out;
        if (s.vehicles.size() + out != before + in) ++r.removed;
        r.overlap = r.overlap || sweep::overlaps2d(s);
        const auto rider = [&](std::uint64_t id) {
            for (const auto& v : s.vehicles) if (v.id == id) return s.scenario->vehicleTypes[v.typeIndex].id == "motorcycle";
            return false;
        };
        const auto spans = occupiedSpans(*s.scenario, s.vehicles, *s.index, resolveRefs(*s.scenario, s.vehicles, *s.index));
        for (const auto& v : s.vehicles) {
            if (s.scenario->vehicleTypes[v.typeIndex].id != "motorcycle") continue;
            ++r.riderTicks;
            if (v.lateral > 0.2) ++r.kerbTicks; // left-hand traffic: the kerb is +y
            // Beside a car in one lane: a span of the rider and one of a car on the same lane, overlapping along it.
            const bool beside = std::any_of(spans.begin(), spans.end(), [&](const auto& a) {
                return a.vehicleId == v.id && std::any_of(spans.begin(), spans.end(), [&](const auto& b) {
                    return !rider(b.vehicleId) && b.segmentIndex == a.segmentIndex && a.rear < b.front && b.rear < a.front;
                });
            });
            if (beside) ++r.sharingTicks;
        }
    }
    return r;
}
}

TEST(motorcyclelab, ba300_committed_file_is_the_builder_output_and_the_only_one_sharing) { // BA300
    const auto built = documentJson(fixture::motorcycleLab(kData).document);
    CHECK(same(committed(), built));
    CHECK(documentJson(parseDocument(committed())) == committed()); // and the file reopens exactly
    CHECK(createSimulation(compileDocument(parseDocument(committed()), kData).scenario, 42).index->lateral.sharing);
    for (const auto& entry : std::filesystem::directory_iterator(test::root() / "data/projects")) {
        if (entry.path().extension() != ".json") continue;
        std::ifstream f(entry.path()); Json j; f >> j;
        const auto text = j.dump();
        const bool sharing = text.find("filterBelowSpeed") != std::string::npos || text.find("filterStartGap") != std::string::npos ||
                             text.find("desiredLateralPosition") != std::string::npos;
        CHECK(sharing == (entry.path().filename() == "motorcycle-lab.traffic.json"));
    }
}

TEST(motorcyclelab, ba301_every_scene_runs_without_overlap_or_removal) { // BA301
    // Seeds 42-51, the whole 900 s run: every vehicle that departs arrives, no 2D overlap, none removed.
    // Scene 3 has no safety clamp; scenes 1-2 count theirs (MOTORCYCLE_LAB §4's stated limit: a body
    // beside a rider enters its band as dLat grows with speed).
    const auto lab = fixture::motorcycleLab(kData);
    for (const auto& route : {lab.queueRoute, lab.wideRoute, lab.kerbRoute})
        for (std::uint32_t seed = 42; seed <= 51; ++seed) {
            const auto r = run(lab.document, route, 900, seed);
            CHECK(r.arrived > 0); CHECK(r.arrived == r.departed); CHECK(r.riderTicks > 0);
            CHECK(!r.overlap); CHECK(r.removed == 0);
            if (route == lab.kerbRoute) CHECK(r.clamps == 0);
        }
}

TEST(motorcyclelab, ba302_riders_share_the_lane_at_the_line_and_keep_the_kerb_only_with_the_keys) { // BA302
    const auto lab = fixture::motorcycleLab(kData);
    for (const auto& route : {lab.queueRoute, lab.wideRoute}) {
        CHECK(run(lab.document, route, 300).sharingTicks > 0);
        CHECK(run(lab.document, route, 300, 42, false).sharingTicks == 0);
    }
    const auto kerb = run(lab.document, lab.kerbRoute, 300);
    CHECK(2 * kerb.kerbTicks > kerb.riderTicks);
    CHECK(run(lab.document, lab.kerbRoute, 300, 42, false).kerbTicks == 0);
}
