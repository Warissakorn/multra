#include "following.hpp"
#include "w74.hpp"
#include "w99.hpp"
#include "start_up.hpp"
#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace multra {
// Reduced Wiedemann-inspired prototype, NOT W74/W99. See docs/reference/SIMULATION.md.
FollowingResult followingAcceleration(double speed, double desiredSpeed, double driverFactor,
    const VehicleType& type, const DriverBehaviour& behaviour, std::optional<Leader> leader) {
    // Above the target (only after a live retune) free flow slows at the comfortable rate, as W74 (D191).
    const double free = std::clamp((desiredSpeed - speed) / behaviour.followingTime,
                                   -type.comfortableDeceleration, maxAccelerationAt(type, speed)); // D608
    double acceleration = free;
    auto mode = FollowingMode::free;
    // LINE_APPROACH §9 (D596): a conflict zone's waiting line is where the front stops, so the law
    // aims at the line itself -- no standstill distance and no speed term -- and the hard cap at the
    // line finishes the stop (GIVE_WAY_STOP §2). Behind a vehicle, a signal head or a derived rule's
    // line nothing changes.
    const bool zoneLine = leader && leader->zoneLine;
    const double standstill = zoneLine ? 0.0 : behaviour.standstillDistance;
    if (leader) {
        // M6_SWEEP §4 (D546), lever D: behind a leader slower than 0.1 m/s, the standstill gap alone.
        const double desiredGap = standstill + (zoneLine || (behaviour.standingTarget && leader->speed < 0.1) ? 0.0 :
            (behaviour.additiveSafetyDistance + behaviour.multiplicativeSafetyDistance * driverFactor) *
            std::sqrt(std::max(0.0, speed)));
        const double closing = speed - leader->speed;
        const double room = std::max(0.01, leader->gap - desiredGap);
        const auto following = [&] {
            return std::min(free, -closing / behaviour.followingTime + (leader->gap - desiredGap) /
                            (behaviour.followingTime * behaviour.followingTime));
        };
        if (leader->gap < desiredGap) {
            mode = FollowingMode::braking;
            acceleration = following();
        } else if (closing > behaviour.speedThreshold &&
                   room < closing * closing / (2 * type.comfortableDeceleration) +
                          speed * behaviour.followingTime) {
            mode = FollowingMode::approaching;
            acceleration = std::min(free, -(closing * closing) / (2 * room));
        } else if (leader->gap < desiredGap * 1.5) {
            mode = FollowingMode::following;
            acceleration = following();
        }
        // LINE_APPROACH §7 (D258): behind a standing obstacle the law's braking softens near it; at
        // least the deceleration that stops exactly there, capped at the maximum below.
        if (behaviour.stopFloor && mode == FollowingMode::braking && leader->speed == 0 && speed > 0)
            acceleration = std::min(acceleration, -(speed * speed) / (2 * std::max(0.01, leader->gap)));
    }
    // A moving merge leader can leave less than the standstill gap at the shared segment's
    // start. A stopped follower must wait for room, not accelerate into the zero hard cap.
    // Moving followers keep their existing braking/clamp behaviour (D105).
    if (speed == 0 && leader && leader->gap <= standstill)
        acceleration = std::min(0.0, acceleration);
    return {std::max(-type.maxDeceleration, acceleration), mode};
}
double standstillGap(const DriverBehaviour& b) { return b.w74 ? b.w74->ax : b.w99 ? b.w99->cc0 : b.standstillDistance; }
bool standingVehicleFloor(FollowingResult& r, double speed, const Leader& body, const VehicleType& type, const DriverBehaviour& b,
                          double dt) {
    if (speed <= 0) return false;
    const bool prototype = b.stopFloor && !b.w74 && !b.w99 && r.mode == FollowingMode::braking;
    const bool wiedemann = (b.w99 || b.w74) && b.lineRest; // LINE_APPROACH §11 (D725), and W74 (D734): §10's moving floor, any mode
    if (!prototype && !wiedemann) return false;
    const double room = std::max(0.01, body.gap - b.standstillDistance);
    if (body.speed == 0) {
        if (!prototype) return false; // W99 and W74 at rest behind a vehicle: LINE_QUEUE Q2 (D656)
        r.acceleration = std::max(-type.maxDeceleration, std::min(r.acceleration, -(speed * speed) / (2 * room)));
        return false;
    }
    // LINE_APPROACH §10 (D722, D724): behind a moving vehicle, only where a clamp is certain: the law's own move passes
    // this tick's cap, or, after the law's own tick with the leader at its speed, not even the maximum fits inside the
    // next tick's. The cap credits the leader one tick of maximum braking (MERGE_CLAMPS §2 B; here the follower's type's
    // maximum). Then the stop at the leader's worst-case stop point, capped at the maximum. D736: whatever the leader's
    // speed; at a coarse step a slower follower's acceleration can pass the cap too.
    const double max = type.maxDeceleration;
    const double credit = body.speed >= max * dt ? body.speed * dt - 0.5 * max * dt * dt : body.speed * body.speed / (2 * max);
    const auto own = integrate(speed, r.acceleration, dt);
    const double now = body.gap - standstillGap(b) + credit, next = now - own.distance + body.speed * dt;
    if (own.distance > now || (own.speed > 0 && integrate(own.speed, -max, dt).distance > next)) {
        const double point = body.gap - standstillGap(b) + body.speed * body.speed / (2 * max);
        r.acceleration = std::max(-type.maxDeceleration, std::min(r.acceleration, -(speed * speed) / (2 * std::max(0.01, point))));
        return true;
    }
    return false;
}
void landAtCap(FollowingResult& r, double speed, double cap, const VehicleType& type, double dt) {
    // §12 (D728, D729): the engine's own cap, a nanometre inside it so the sums' rounding cannot pass it.
    const double at = cap - 1e-9;
    if (speed <= 0 || at <= 0 || integrate(speed, r.acceleration, dt).distance <= at) return;
    const double fit = speed * dt / 2 >= at ? -(speed * speed) / (2 * at) : 2 * (at - speed * dt) / (dt * dt);
    r.acceleration = std::max(-type.maxDeceleration, std::min(r.acceleration, fit));
}
double desiredGap(const DriverBehaviour& b, double driverFactor, double speed, std::optional<double> cc1Share) {
    if (b.w74) return b.w74->ax + (b.w74->bxAdd + b.w74->bxMult * driverFactor) * std::sqrt(std::max(speed, 0.1));
    if (b.w99) return b.w99->cc0 + w99DriverParameters(*b.w99, cc1Share).cc1 * std::max(speed, 0.0); // W99 §6: SDXc with vSlow = v
    return b.standstillDistance + (b.additiveSafetyDistance + b.multiplicativeSafetyDistance * driverFactor) *
           std::sqrt(std::max(0.0, speed));
}
FollowingResult follow(double speed, const PendingVehicle& driver, std::optional<W74State> previous,
    double previousAcceleration, double timeStep, const VehicleType& type, const DriverBehaviour& behaviour, std::optional<Leader> leader) {
    if (behaviour.w99) { // W99 §6-§7 (D642): no state of its own, so the result carries none
        if (!driver.w99Trait) throw std::logic_error("w99 behaviour without driver trait");
        const auto r = w99Acceleration(speed, driver.desiredSpeed, previousAcceleration, timeStep, driver.driverFactor,
                                       *driver.w99Trait, type, w99DriverParameters(*behaviour.w99, driver.w99Cc1Share), leader);
        return {r.acceleration, r.mode, std::nullopt};
    }
    if (!behaviour.w74)
        return followingAcceleration(speed, driver.desiredSpeed, driver.driverFactor, type, behaviour, leader);
    // Every vehicle of a scenario holding w74 carries traits (D137); one without is a broken state.
    if (!driver.w74Traits) throw std::logic_error("w74 behaviour without driver traits");
    const auto r = w74Acceleration(speed, driver.desiredSpeed, type, *behaviour.w74, *driver.w74Traits, previous, leader);
    return {r.acceleration, r.mode, r.state};
}
Motion integrate(double speed, double acceleration, double dt) {
    if (acceleration < 0 && speed + acceleration * dt < 0)
        return {0, -(speed * speed) / (2 * acceleration)};
    return {std::max(0.0, speed + acceleration * dt),
            std::max(0.0, speed * dt + 0.5 * acceleration * (dt * dt))};
}
}
