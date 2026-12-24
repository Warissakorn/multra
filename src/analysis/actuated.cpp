#include "actuated.hpp"
#include <algorithm>
#include <cmath>

namespace multra {
double detectedLength(double heavyPercent) { return 25 * (1 - .01 * heavyPercent) + .01 * 45 * heavyPercent - 8; }
double allowableHeadway(double passage, double zoneFeet, double heavyPercent, double approachSpeedMph) {
    return passage + (zoneFeet + detectedLength(heavyPercent)) / (1.47 * approachSpeedMph);
}
double turnHeadway(double equivalent, double baseSaturation) { return (equivalent - 1) / (baseSaturation / 3600); }
double permittedTurnHeadway(double saturation) { return 3600 / saturation - 2.5; }

ExtensionRate extensionRate(const std::vector<ExtensionGroup>& groups) {
    ExtensionRate r;
    double exponent = 0, bunched = 0, headway = 0;
    for (const auto& g : groups) {
        const double q = g.flowRate / 3600;
        if (!(q > 0)) continue;
        const double spacing = g.lanes == 1 ? 1.5 : .5, factor = g.lanes == 1 ? .6 : g.lanes == 2 ? .5 : .8; // Δ_i and b_i
        r.flow += q;
        if (spacing * q >= 1) { r.dense = true; continue; }
        const double rate = std::exp(-factor * spacing * q) * q / (1 - spacing * q);
        r.rate += rate; exponent += factor * spacing * q;
        bunched += rate * spacing; headway += rate * g.headway;
    }
    r.free = std::exp(-exponent);
    if (r.rate > 0) { r.bunched = bunched / r.rate; r.headway = headway / r.rate; }
    return r;
}
GreenExtension greenExtension(const ExtensionRate& r, double maxGreen, double serviceTime) {
    GreenExtension x;
    const double left = maxGreen - (serviceTime + kPhaseStartUpLost);
    if (left <= 0) { x.probability = r.flow > 0 ? 1 : 0; x.maxOut = 1; return x; } // the queue alone fills the green
    if (!(r.flow > 0)) return x;
    const double none = r.free * std::exp(-r.rate * (r.headway - r.bunched)); // no call within MAH*
    if (r.dense || none < 1e-12) return {1, left, 1}; // Eq. 31-30 as p goes to 1: n/q*
    x.probability = std::max(0.0, 1 - none);
    if (x.probability <= 0) return x;
    const double p = x.probability;
    x.duration = p * p * (1 - std::pow(p, r.flow * left)) / (r.flow * (1 - p));
    const double between = (r.bunched + r.free / r.rate - (r.headway + 1 / r.rate) * none) / p; // h, Eq. 31-45
    x.maxOut = std::pow(p, std::max(0.0, (left - r.headway) / between));
    return x;
}
double callProbability(double callRate, double cycle) { return 1 - std::exp(-callRate * cycle); }

AveragePlan averagePlan(const std::vector<AveragePhaseInput>& in, bool twoRings,
                        const std::function<PhaseLoad(std::size_t, const AveragePlan&)>& load) {
    const std::size_t count = in.size();
    const auto concurrent = [&](std::size_t a, std::size_t b) { return twoRings && in[a].side == in[b].side && in[a].ring != in[b].ring; };
    // The call rate that activates each phase: dual entry adds that of the phases beside it (PDF p. 2921).
    std::vector<double> calls(count), change(count);
    std::vector<bool> served(count);
    for (std::size_t i = 0; i < count; ++i) {
        calls[i] = in[i].callFlow / 3600;
        for (std::size_t j = 0; j < count; ++j) if (in[i].dualEntry && concurrent(i, j)) calls[i] += in[j].callFlow / 3600;
        served[i] = calls[i] > 0 || in[i].recall != AverageRecall::none;
    }
    // The phase of the other ring that ends at the barrier with this one, or `count`.
    const auto last = [&](std::size_t i) {
        for (std::size_t j = i + 1; j < count; ++j) if (served[j] && in[j].ring == in[i].ring && in[j].side == in[i].side) return false;
        return true;
    };
    std::vector<std::size_t> partner(count, count);
    for (std::size_t i = 0; i < count; ++i)
        for (std::size_t j = 0; j < count; ++j) if (served[i] && served[j] && concurrent(i, j) && last(i) && last(j)) partner[i] = j;
    for (std::size_t i = 0; i < count; ++i) { // Step A
        change[i] = in[i].amber + in[i].allRed;
        if (partner[i] < count) change[i] = std::max(change[i], in[partner[i]].amber + in[partner[i]].allRed);
    }
    // Steps O and Q: the plan of a set of unbalanced greens.
    const auto balance = [&](AveragePlan& plan, const std::vector<double>& greens) {
        for (std::size_t i = 0; i < count; ++i) plan.phases[i].unbalanced = plan.phases[i].duration = served[i] ? greens[i] + change[i] : 0;
        plan.cycle = 0;
        const auto place = [&](int side, int ring, double from, double room) {
            double at = from;
            for (std::size_t i = 0; i < count; ++i) {
                auto& p = plan.phases[i];
                if (twoRings && (in[i].side != side || in[i].ring != ring)) continue;
                p.start = at;
                if (twoRings && served[i] && last(i)) p.duration = from + room - at; // Eqs. 31-38 and 31-39
                p.green = served[i] ? p.duration - change[i] : 0;
                at += p.duration;
            }
            return at;
        };
        if (!twoRings) { plan.cycle = place(0, 0, 0, 0); return; }
        std::vector<int> sides;
        for (const auto& x : in) if (std::find(sides.begin(), sides.end(), x.side) == sides.end()) sides.push_back(x.side);
        std::sort(sides.begin(), sides.end());
        for (const int side : sides) {
            double room[2]{};
            for (std::size_t i = 0; i < count; ++i) if (in[i].side == side) room[in[i].ring != 0] += plan.phases[i].unbalanced;
            const double longest = std::max(room[0], room[1]);
            place(side, 0, plan.cycle, longest); place(side, 1, plan.cycle, longest);
            plan.cycle += longest;
        }
    };
    AveragePlan plan;
    plan.phases.resize(count);
    std::vector<double> greens(count);
    for (std::size_t i = 0; i < count; ++i) greens[i] = in[i].maxGreen; // Step B
    balance(plan, greens);
    while (plan.iterations < 100 && !plan.converged) {
        ++plan.iterations;
        AveragePlan next = plan;
        std::vector<PhaseLoad> loads(count);
        std::vector<double> own(count), extension(count);
        for (std::size_t i = 0; i < count; ++i) if (served[i]) { loads[i] = load(i, plan); own[i] = extensionRate(loads[i].groups).rate; }
        for (std::size_t i = 0; i < count; ++i) {
            if (!served[i]) continue;
            auto& p = next.phases[i];
            const auto j = partner[i];
            auto groups = loads[i].groups;
            const bool together = j < count && in[i].simultaneousGapOut && in[j].simultaneousGapOut;
            if (together) groups.insert(groups.end(), loads[j].groups.begin(), loads[j].groups.end());
            const auto rate = extensionRate(groups);
            const auto x = greenExtension(rate, in[i].maxGreen, loads[i].serviceTime);
            p.headway = rate.headway; p.serviceTime = loads[i].serviceTime; p.extension = extension[i] = x.duration;
            const bool held = in[i].recall == AverageRecall::maximum;
            p.maxOut = held ? 1 : x.maxOut;
            p.called = in[i].recall != AverageRecall::none ? 1 : callProbability(calls[i], plan.cycle);
            // Step N: with the phase beside it at its maximum, only this phase's own calls extend the green.
            if (together && own[i] + own[j] > 0 && loads[j].serviceTime + kPhaseStartUpLost >= in[j].maxGreen) extension[i] *= own[i] / (own[i] + own[j]);
            greens[i] = held ? in[i].maxGreen
                             : std::min(in[i].maxGreen, std::max(kPhaseStartUpLost + loads[i].serviceTime + extension[i], in[i].minGreen) * p.called); // Step M
        }
        balance(next, greens);
        next.converged = true; // Step R
        for (std::size_t i = 0; i < count; ++i) next.converged = next.converged && std::abs(next.phases[i].green - plan.phases[i].green) < .1;
        plan = std::move(next);
    }
    return plan;
}
double availableGreen(double maxGreen) { return maxGreen - kPhaseStartUpLost + kPhaseGreenExtension; }
double actuatedDelayFactor(double passage, double availableRatio) {
    const double least = std::clamp(-.375 + .354 * passage - .0910 * passage * passage + .00889 * passage * passage * passage, .04, .5);
    return std::clamp((1 - 2 * least) * (availableRatio - .5) + least, least, .5);
}
}
