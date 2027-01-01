// D870 (docs/reference/SIGNAL_ACTUATION.md §14): a second maximum green by time of day, rows ACT51-ACT54.
#include "test.hpp"
#include "../src/core/signal_actuation.hpp"
#include "../src/model/demand/signal_control.hpp"
#include "../src/project/json.hpp"
#include "../src/project/run.hpp"
#include "../tools/eight_phase_network.hpp"
#include <algorithm>
#include <limits>
#include <string>
#include <tuple>
#include <vector>

using namespace multra;
namespace {
bool has(const std::vector<ValidationIssue>& issues, const std::string& code, const std::string& path) {
    return std::any_of(issues.begin(), issues.end(), [&](const auto& i) { return i.code == code && i.path == path; });
}
// Two phases, both always occupied: each green runs to its maximum. a: 10 s, 25 s at the second-maximum times; b: 5 s always.
// Amber 3 s, all-red 1 s. The clock is `clock` at run time 0.
ActuatedController busy(std::vector<ClockSpan> times, double clock = 0, double second = 25) {
    ActuatedController c{"c", {{"a", 5, 10, 2, 3, 1}, {"b", 5, 5, 2, 3, 1}}, std::move(times), clock};
    c.phases[0].secondMaxGreen = second;
    return c;
}
// The lengths of a's greens that end by `until`, in seconds.
std::vector<double> greens(const ActuatedController& c, double until) {
    std::vector<double> out; auto s = startActuated(c); double began = 0; bool on = true;
    for (std::uint64_t tick = 1; tick <= static_cast<std::uint64_t>(until * 10 + .5); ++tick) {
        advanceActuated(c, .1, {1, 1}, tick, s); const bool now = phaseColor(s, 0) == SignalColor::green; const double t = static_cast<double>(tick) * .1;
        if (now && !on) began = t;
        if (!now && on) out.push_back(t - began);
        on = now;
    }
    return out;
}
void same(const std::vector<double>& got, const std::vector<double>& want) {
    CHECK(got.size() == want.size()); for (std::size_t i = 0; i < want.size(); ++i) test::near(got[i], want[i]);
}
}
TEST(secondmaximum, act51_the_second_maximum_holds_at_its_times_alone) { // ACT51
    // The first conflict is seen in the first tick, 0.1 s; a returns 13 s after it ends (3 + 1 + 5 + 3 + 1).
    same(greens(busy({}), 60), {10.1, 10, 10}); same(greens(busy({{0, 86400}}, 0, 0), 60), {10.1, 10, 10}); // no times; no second value
    same(greens(busy({{0, 86400}}), 90), {25.1, 25});
    same(greens(busy({{21600, 28800}}, 21600), 90), {25.1, 25}); same(greens(busy({{21600, 28800}}, 28800), 60), {10.1, 10, 10}); // the end is outside
    same(greens(busy({{0, 3600}}, 86380), 60), {10.1, 25}); // over midnight, 20 s into the run
}
TEST(secondmaximum, act52_a_change_takes_effect_in_the_running_green) { // ACT52
    same(greens(busy({{5, 100}}), 70), {25.1, 25}); // begun under the first, ended under the second
    same(greens(busy({{0, 20}}), 70), {20, 10, 10});  // past the first when the span ends: over at once
    test::near(maxGreenAt(busy({{5, 20}}), busy({}).phases[0], 5), 25); test::near(maxGreenAt(busy({{5, 20}}), busy({}).phases[0], 20), 10);
}
TEST(secondmaximum, act53_the_projects_clock_compile_and_faults) { // ACT53
    auto d = fixture::eightPhaseFourLeg(); auto& c = d.definition->signalControllers[0]; d.definition->clockStart = 7 * 3600;
    c.secondMaxTimes = {{6 * 3600., 8 * 3600.}, {16 * 3600., 18 * 3600.}}; for (auto& g : c.groups) if (g.number % 4 == 2) g.actuation->secondMaxGreen = 80;
    const auto scenario = compileDocument(d, test::root() / "data").scenario; const auto& run = scenario.actuatedControllers[0];
    CHECK(run.clockStart == 25200 && run.secondMaxTimes == c.secondMaxTimes && validateScenario(scenario).empty());
    for (std::size_t p = 0; p < 8; ++p) test::near(maxGreenAt(run, run.phases[p], 0), c.groups[p].number % 4 == 2 ? 80 : c.groups[p].actuation->maxGreen);
    test::near(maxGreenAt(run, run.phases[1], 3600), 30);
    const auto told = [&](auto change) { auto x = d; change(x.definition->signalControllers[0]); return signalControlIssues(x.network, *x.definition); };
    CHECK(told([](auto&) {}).empty());
    const std::string at = "signalControllers[0]";
    CHECK(has(told([](auto& x) { x.groups[1].actuation->secondMaxGreen = 4; }), "INVALID_SIGNAL_TIMING", at + ".groups[1].actuation.secondMaxGreen")); // under the minimum, 5 s
    CHECK(has(told([](auto& x) { x.groups[1].actuation->secondMaxGreen = 80.05; }), "INVALID_SIGNAL_TIMING", at + ".groups[1].actuation.secondMaxGreen"));
    for (const ClockSpan bad : {ClockSpan{10, 10}, ClockSpan{-1, 10}, ClockSpan{0, 86401}, ClockSpan{0, std::numeric_limits<double>::quiet_NaN()}}) {
        CHECK(has(told([&](auto& x) { x.secondMaxTimes[1] = bad; }), "INVALID_SIGNAL_TIMING", at + ".secondMaxTimes[1]"));
        auto s = scenario; s.actuatedControllers[0].secondMaxTimes[1] = bad; CHECK(has(validateScenario(s), "INVALID_SIGNAL_TIMING", "actuatedControllers[0].secondMaxTimes[1]"));
    }
}
TEST(secondmaximum, act54_the_file) { // ACT54
    auto d = fixture::eightPhaseFourLeg(); const auto plain = documentJson(d); CHECK(plain["schemaVersion"] == 92 && plain.dump().find("secondMax") == std::string::npos);
    auto& c = d.definition->signalControllers[0]; c.groups[1].actuation->secondMaxGreen = 80;
    CHECK(documentJson(d)["schemaVersion"] == 95 && parseDocument(documentJson(d)) == d); // each alone needs the version
    c.groups[1].actuation->secondMaxGreen = 0; c.secondMaxTimes = {{21600, 28800}, {57600, 64800}};
    CHECK(documentJson(d)["schemaVersion"] == 95 && parseDocument(documentJson(d)) == d);
    const std::string at = "/definition/signalControllers/0";
    for (const auto& [pointer, path, value] : std::vector<std::tuple<std::string, std::string, Json>>{
             {at + "/secondMaxTimes", "definition.signalControllers[0].secondMaxTimes", Json::array({Json::array({0, 10})})},
             {at + "/groups/1/actuation/secondMaxGreen", "definition.signalControllers[0].groups[1].actuation.secondMaxGreen", 80}})
        for (const auto& written : {value, Json(nullptr)}) for (const int version : {92, 94}) {
            auto j = plain; j["schemaVersion"] = version; j[Json::json_pointer(pointer)] = written;
            try { (void)parseDocument(j); CHECK(false); }
            catch (const ValidationError& error) { CHECK(has(error.issues, "EDIT_UNSUPPORTED_FIELD", path)); }
        }
    auto j = documentJson(d); j["definition"]["signalControllers"][0]["secondMaxTimes"][1] = Json::array({1, 2, 3}); test::throws([&] { (void)parseDocument(j); }, "INVALID_SIGNAL_TIMING");
    // Files of every older step still refuse the keys of the steps between.
    j = plain; j["schemaVersion"] = 94; CHECK(parseDocument(j) == fixture::eightPhaseFourLeg());
}
