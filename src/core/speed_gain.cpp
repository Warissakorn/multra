#include "speed_gain.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

// Line references are to SUMO v1_29_0 src/microsim/lcmodels/MSLCM_LC2013.cpp.
namespace multra {
namespace {
constexpr double kRelativeGainMinSpeed = 10.0; // RELGAIN_NORMALIZATION_MIN_SPEED (l. 63)
constexpr double kKeepRightTime = 5.0;         // KEEP_RIGHT_TIME (l. 67)
constexpr double kKerbSlower = 5 / 3.6;        // l. 1742
constexpr double kThreshold = 0.2;             // l. 148-149
constexpr double kTurnLaneDistance = 200.0;    // TURN_LANE_DIST (l. 71): stayOnBest, l. 1454-1472
}
std::vector<ValidationIssue> speedGainIssues(const DriverBehaviour& b, const std::string& path) {
    std::vector<ValidationIssue> issues;
    const auto check = [&](const char* key, const std::optional<double>& v, bool positive) {
        if (v && !(std::isfinite(*v) && (positive ? *v > 0 : *v >= 0))) issues.push_back({"INVALID_BEHAVIOUR_PARAMETER", path + "." + key});
    };
    check("speedGainEagerness", b.speedGainEagerness, false);
    check("kerbEagerness", b.kerbEagerness, false);
    check("speedGainKerbFactor", b.speedGainKerbFactor, true);
    check("speedGainRemainTime", b.speedGainRemainTime, false);
    if (!b.speedGainEagerness) {
        for (const auto& [key, v] : {std::pair{"kerbEagerness", b.kerbEagerness}, {"speedGainKerbFactor", b.speedGainKerbFactor},
                                     {"speedGainRemainTime", b.speedGainRemainTime}})
            if (v) issues.push_back({"INCOMPLETE_DISCRETIONARY_BEHAVIOUR", path + "." + key});
        return issues;
    }
    if (b.w74 || b.w99) issues.push_back({"INVALID_BEHAVIOUR_PARAMETER", path + ".speedGainEagerness"}); // §2: prototype only
    if (!b.acceptedDecelerationTrailingVehicle) issues.push_back({"INCOMPLETE_DISCRETIONARY_BEHAVIOUR", path + ".speedGainEagerness"});
    if (b.discretionaryLaneChangeThreshold) issues.push_back({"CONFLICTING_DISCRETIONARY_INCENTIVE", path + ".discretionaryLaneChangeThreshold"});
    if (b.kerbLaneBias) issues.push_back({"CONFLICTING_DISCRETIONARY_INCENTIVE", path + ".kerbLaneBias"});
    return issues;
}
double anticipatedSpeed(double speed, double acceleration, double desiredSpeed, bool leaderSeen) {
    if (!leaderSeen) return desiredSpeed;
    return std::clamp(speed + acceleration * 1.0, 0.0, desiredSpeed); // l. 1577-1578: one second ahead
}
SpeedGainThresholds speedGainThresholds(const DriverBehaviour& b) {
    const double eagerness = b.speedGainEagerness.value_or(1), factor = b.speedGainKerbFactor.value_or(0.1); // lcSpeedGainRight 0.1 (l. 114)
    const double keep = kThreshold / factor / (eagerness > 0 ? eagerness : 1); // l. 153: finite even with no speed gain
    if (!(eagerness > 0)) return {std::numeric_limits<double>::infinity(), std::numeric_limits<double>::infinity(), keep};
    const double out = kThreshold / eagerness;
    return {out, out / factor, keep};
}
double relativeSpeedGain(double here, double there) {
    return (there - here) / std::max(there, kRelativeGainMinSpeed); // l. 1724-1725
}
double updateOutward(double desire, double here, double there, double dt) { // l. 1849-1856
    if (here > there) return desire * std::pow(0.5, dt);
    if (here == there) return desire * std::pow(0.8, dt);
    return desire + dt * relativeSpeedGain(here, there);
}
double keepKerbAcceptanceTime(double speed) { return 7 * std::max(1.0, speed); } // l. 1756
KerbStep updateKerb(double kerb, double keep, double here, double there, double speed, double freeSeconds,
                    double keepThreshold, double dt) { // l. 1742-1786
    if (here - kKerbSlower > there) return {kerb * std::pow(0.5, dt), keep};
    const double accept = keepKerbAcceptanceTime(speed);
    const double rate = keepThreshold * (std::min(freeSeconds, accept) / accept) / kKeepRightTime;
    return {kerb + dt * relativeSpeedGain(here, there), keep - dt * rate};
}
double freeSeconds(const DriverBehaviour& b, double comfortable, double vd, const SpeedGainSide& side) { // §3 rule 4
    if (!(vd > 0)) return std::numeric_limits<double>::infinity();
    double gap = std::max(0.0, side.remain - vd * vd / (2 * comfortable));
    double seconds = gap / vd;
    if (side.leader && side.leader->speed < vd) {
        gap = std::min(gap, std::max(0.0, side.leader->gap - (b.standstillDistance + b.followingTime * vd)));
        seconds = std::min(seconds, gap / (vd - side.leader->speed));
    }
    return seconds;
}
SpeedGainStep stepSpeedGain(SpeedGainDesire d, const DriverBehaviour& b, double comfortable, double speed,
                            double desiredSpeed, double here, const std::optional<SpeedGainSide>& out,
                            const std::optional<SpeedGainSide>& kerb, double dt) {
    const auto th = speedGainThresholds(b);
    const double remainTime = b.speedGainRemainTime.value_or(20); // lcSpeedGainRemainTime 20 s
    const auto staysLongEnough = [&](const SpeedGainSide& side) { return side.remain / std::max(0.1, speed) > remainTime; };
    // §3 rule 5: never off the best lane onto one that leads elsewhere within 200 m (VARIANT_21, stayOnBest).
    const auto allowed = [](const SpeedGainSide& side) { return !side.stub || side.remain >= kTurnLaneDistance; };
    SpeedGainStep step{d};
    if (kerb) {
        const auto k = updateKerb(d.kerb, d.keep, here, kerb->there, speed,
                                  freeSeconds(b, comfortable, desiredSpeed, *kerb), th.keep, dt);
        step.desire.kerb = k.kerb; step.desire.keep = k.keep;
        step.kerb = allowed(*kerb) && (step.desire.keep * b.kerbEagerness.value_or(1) < -th.keep || // lcKeepRight 1
                    (step.desire.kerb > th.kerb && staysLongEnough(*kerb)));
    }
    if (out) {
        step.desire.out = updateOutward(d.out, here, out->there, dt);
        step.out = allowed(*out) && step.desire.out > th.out && relativeSpeedGain(here, out->there) > 0 && staysLongEnough(*out);
    }
    return step;
}
}
