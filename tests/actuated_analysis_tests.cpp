// M13 A8.1 (docs/reference/NODE_ANALYSIS_A8.md §8, D872): average phase durations by HCM 7 Ch. 31 §2, rows NA31-NA34.
// Expected values are worked from the equations outside the code, or are the book's (PDF pages named).
#include "test.hpp"
#include "../src/analysis/actuated.hpp"
#include "../src/analysis/queue.hpp"
#include <cmath>
#include <vector>

using namespace multra;
namespace {
AveragePhaseInput phase(double most, double flow, int ring = 0, int side = 0) {
    AveragePhaseInput p{5, most, 4, 0}; p.callFlow = flow; p.ring = ring; p.side = side; return p;
}
// Eq. 31-9 (PDF p. 2922) for one lane with random arrivals, P = g/C.
double service(double flow, double saturation, double green, double cycle) {
    const double q = flow / 3600; return q * (cycle - green) / (saturation / 3600 - q);
}
}
TEST(nodeanalysis, na31_calls_headways_and_extension) {
    test::near(detectedLength(2), 17.4); test::near(detectedLength(0), 17);
    const double speed = approachSpeed(35); test::near(speed, 37.845);
    test::near(allowableHeadway(2, 40, 2, speed), 3.0317774883767750, 1e-9);
    test::near(turnHeadway(1.05, 1900), .0947368421052632, 1e-9); test::near(turnHeadway(1.18, 1900), .3410526315789472, 1e-9);
    test::near(permittedTurnHeadway(720), 2.5);
    // One lane, 360 veh/h: q 0.1, φ e^-0.09, λ 0.1 φ/0.85.
    const auto one = extensionRate({{360, 1, 3}});
    test::near(one.flow, .1); test::near(one.free, .9139311852712282, 1e-12); test::near(one.rate, .1075213159142621, 1e-12);
    test::near(one.bunched, 1.5); test::near(one.headway, 3);
    // With two lanes at 1440 veh/h: q 0.4, Δ 0.5, b 0.5, φ e^-0.1, λ 0.4 φ/0.8; MAH* and Δ* by λ.
    const auto two = extensionRate({{360, 1, 3}, {1440, 2, 4}});
    test::near(two.flow, .5); test::near(two.free, std::exp(-.19), 1e-12); test::near(two.rate, .5599400249322419, 1e-12);
    test::near(two.headway, 3.8079770848185515, 1e-9); test::near(two.bunched, .6920229151814488, 1e-9);
    test::near(extensionRate({{360, 3, 3}}).free, std::exp(-.04), 1e-12); // three lanes: b 0.8
    // p = 1 - φ e^(-λ (3 - 1.5)); 20 s left after the queue: n 2.
    const auto x = greenExtension(one, 32, 10); const double p = 1 - std::exp(-.09) * std::exp(-.1075213159142621 * 1.5);
    test::near(x.probability, p, 1e-12); test::near(x.duration, p * p * (1 + p) / .1, 1e-9); // (1 - p^2)/(1 - p) = 1 + p
    CHECK(x.maxOut > 0 && x.maxOut < .01);
    // The queue alone fills the green; no flow; a stream with no gap.
    CHECK(greenExtension(one, 32, 30).maxOut == 1 && greenExtension(one, 32, 30).duration == 0);
    CHECK(greenExtension({}, 32, 10).duration == 0 && greenExtension({}, 32, 10).maxOut == 0);
    test::near(greenExtension(extensionRate({{2500, 1, 3}}), 32, 10).duration, 20);
    const auto dense = greenExtension(extensionRate({{2399, 1, 3}}), 32, 10); CHECK(dense.duration > 19.9 && dense.duration <= 20);
    // A headway shorter than the bunched one finds no call: never less than nothing.
    const auto shut = greenExtension(extensionRate({{3000, 1, .1}, {30, 1, .1}}), 32, 10); CHECK(shut.probability <= 1 && shut.duration <= 20);
    CHECK(greenExtension(extensionRate({{36, 1, 0}}), 32, 10).duration >= 0);
    test::near(callProbability(.05, 60), 1 - std::exp(-3.), 1e-12);
}
TEST(nodeanalysis, na32_example_problem_1) { // PDF p. 3132-3145; Exhibits 31-72, 31-76, 31-77, 31-79
    const double speed = approachSpeed(35), base = 1900;
    const double heavy = allowableHeadway(2, 40, 5, speed), light = allowableHeadway(2, 40, 2, speed);
    const auto kerb = [&](double through, double share, double pedestrians) { return through + share * turnHeadway(1.18 / pedestrians, base); };
    // Phases 2 3 4 / 6 7 8; the east-west street has one phase a ring.
    std::vector<AveragePhaseInput> in{phase(30, 495, 0, 0), phase(25, 133, 0, 1), phase(50, 1010, 0, 1), phase(30, 742, 1, 0), phase(25, 194, 1, 1), phase(50, 1733, 1, 1)};
    for (const int i : {0, 2, 3, 5}) in[static_cast<std::size_t>(i)].dualEntry = true;
    const std::vector<std::vector<ExtensionGroup>> groups{
        {{71, 1, heavy + permittedTurnHeadway(702)}, {239, 1, heavy}, {185, 1, kerb(heavy, 106. / 186, .88)}},
        {{133, 1, light + turnHeadway(1.05, base)}}, {{513, 1, light}, {497, 1, kerb(light, 78. / 497, .98)}},
        {{118, 1, heavy + permittedTurnHeadway(825)}, {337, 1, heavy}, {287, 1, kerb(heavy, 24. / 287, .88)}},
        {{194, 1, light + turnHeadway(1.05, base)}}, {{870, 1, light}, {863, 1, kerb(light, 89. / 863, .98)}}};
    // The turns' polygons are the book's g_s (permitted turns are A8.3); the northbound queue does not clear.
    const std::vector<double> queues{28.7, 4.1, 0, 27.2, 7.6, 50};
    const auto plan = averagePlan(in, true, [&](std::size_t i, const AveragePlan& p) {
        const double green = p.phases[i].green;
        return PhaseLoad{i == 2 ? service(513, 1683, green, p.cycle) : queues[i], groups[i]};
    });
    CHECK(plan.converged); test::near(plan.cycle, 101.8, .1);
    const double duration[]{34.0, 10.2, 57.6, 34.0, 13.8, 54.0}, headway[]{3.4, 3.1, 3.1, 3.4, 3.1, 3.1}, extension[]{0, .2, 7.8, .4, .3, 0};
    const double called[]{1, .98, 1, 1, 1, 1}, maxOut[]{1, 0, .18, 1, 0, 1};
    // 0.15 s: the exhibit rounds two g_s that go in and the duration that comes out, 0.05 s each.
    for (std::size_t i = 0; i < 6; ++i) {
        const auto& p = plan.phases[i];
        test::near(p.duration, duration[i], .15); test::near(p.headway, headway[i], .1);
        test::near(p.extension, extension[i], .1); test::near(p.called, called[i], .01); test::near(p.maxOut, maxOut[i], .02);
    }
    test::near(plan.phases[2].serviceTime, 21.2, .1);
    test::near(plan.phases[2].start, plan.phases[1].duration + 34, 1e-9); test::near(plan.phases[5].start, plan.phases[4].duration + 34, 1e-9);
}
TEST(nodeanalysis, na33_the_delay_factor) {
    test::near(actuatedDelayFactor(2, .5), .04012, 1e-9); // -0.375 + 0.708 - 0.364 + 0.07112
    test::near(actuatedDelayFactor(2, .2), .04012, 1e-9); // never under k_min
    test::near(actuatedDelayFactor(2, .75), .27006, 1e-9); test::near(actuatedDelayFactor(2, 1), .5, 1e-12); CHECK(actuatedDelayFactor(2, 1.2) == .5);
    test::near(actuatedDelayFactor(0, .5), .04, 1e-12); test::near(actuatedDelayFactor(4, .5), .15396, 1e-9);
    test::near(availableGreen(30), 30);
}
TEST(nodeanalysis, na34_recalls_rings_and_limits) {
    const auto quiet = [](std::size_t, const AveragePlan&) { return PhaseLoad{}; };
    // One ring: every phase its own length. Maximum recall, minimum recall, never called.
    std::vector<AveragePhaseInput> in{phase(30, 0), phase(20, 0), phase(20, 0)}; in[0].recall = AverageRecall::maximum; in[1].recall = AverageRecall::minimum;
    auto plan = averagePlan(in, false, quiet);
    CHECK(plan.converged); test::near(plan.phases[0].green, 30); test::near(plan.phases[1].green, 5); CHECK(plan.phases[2].duration == 0 && plan.phases[2].called == 0);
    test::near(plan.phases[1].start, 34); test::near(plan.cycle, 43); CHECK(plan.phases[0].maxOut == 1 && plan.phases[1].called == 1);
    // Seldom called: its green is the called one times the share of cycles that have it (Step M).
    in = {phase(30, 0), phase(20, 36)}; in[0].recall = AverageRecall::maximum;
    plan = averagePlan(in, false, [](std::size_t i, const AveragePlan&) { return i ? PhaseLoad{0, {{36, 1, 3}}} : PhaseLoad{}; });
    test::near(plan.phases[1].green, 5 * plan.phases[1].called); CHECK(plan.phases[1].called > .2 && plan.phases[1].called < .4);
    // Over capacity: at its maximum.
    plan = averagePlan({phase(20, 1500), phase(20, 1500)}, false, [](std::size_t, const AveragePlan& p) { return PhaseLoad{p.phases[0].green, {{1500, 1, 3}}}; });
    test::near(plan.phases[0].green, 20); test::near(plan.cycle, 48, .01); CHECK(plan.phases[0].maxOut == 1);
    // Two rings, all on maximum recall: 1 2 | 4 over 5 6 | 8; the second of a pair takes what is left; one ring alone on a side.
    in = {phase(10, 0, 0, 0), phase(30, 0, 0, 0), phase(20, 0, 0, 1), phase(15, 0, 1, 0), phase(20, 0, 1, 0)};
    for (auto& p : in) p.recall = AverageRecall::maximum;
    in[4].allRed = 3; // phases 2 and 6 end together: both change in 7 s
    plan = averagePlan(in, true, quiet);
    test::near(plan.phases[1].green, 30); test::near(plan.phases[1].duration, 37); test::near(plan.phases[3].duration, 19);
    test::near(plan.phases[4].duration, 32); test::near(plan.phases[4].green, 25); test::near(plan.phases[4].start, 19);
    test::near(plan.phases[2].start, 51); test::near(plan.cycle, 75);
    // Dual entry: a phase with no demand of its own is called with the one beside it.
    in = {phase(30, 360, 0, 0), phase(30, 0, 1, 0), phase(30, 360, 0, 1)};
    const auto some = [](std::size_t i, const AveragePlan&) { return i == 1 ? PhaseLoad{} : PhaseLoad{6, {{360, 1, 3}}}; };
    CHECK(averagePlan(in, true, some).phases[1].called == 0);
    in[1].dualEntry = true; plan = averagePlan(in, true, some);
    test::near(plan.phases[1].called, plan.phases[0].called); test::near(plan.phases[1].duration, plan.phases[0].duration);
    // Step N: beside a phase at its maximum, simultaneous gap-out adds only this phase's own share of the extension.
    in = {phase(50, 360, 0, 0), phase(20, 1080, 1, 0)}; for (auto& p : in) p.recall = AverageRecall::minimum;
    const auto full = [](std::size_t i, const AveragePlan&) { return i ? PhaseLoad{20, {{1080, 1, 3}}} : PhaseLoad{6, {{360, 1, 3}}}; };
    plan = averagePlan(in, true, full);
    const auto both = extensionRate({{360, 1, 3}, {1080, 1, 3}}); const double alone = extensionRate({{360, 1, 3}}).rate;
    test::near(plan.phases[0].unbalanced, 4 + 8 + plan.phases[0].extension * alone / both.rate, 1e-9); CHECK(plan.phases[0].extension > 3);
    in[1].simultaneousGapOut = false; plan = averagePlan(in, true, full); // off in either: each for itself
    test::near(plan.phases[0].extension, greenExtension(extensionRate({{360, 1, 3}}), 50, 6).duration, 1e-9);
}
