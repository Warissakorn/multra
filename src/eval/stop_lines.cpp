#include "stop_lines.hpp"
#include "line_passage.hpp"
#include <algorithm>
#include <cmath>
#include <limits>
#include <set>

namespace multra {
StopLineAccumulator::StopLineAccumulator(const EvaluationSpec& spec) : beginSpeed_(spec.queue.beginSpeed) {}
void StopLineAccumulator::bind(const SimState& state) {
    if (bound_ == state.scenario.get()) return;
    bound_ = state.scenario.get();
    const auto& s = *bound_;
    heads_.clear();
    for (const auto& head : s.signalHeads)
        heads_.push_back({head.id, LinePlaces(*state.index, {{head.segmentId, head.position}})});
}
void StopLineAccumulator::observe(const SimState& state) {
    if (!state.scenario) return;
    bind(state);
    const double dt = state.scenario->timeStep;
    const auto standing = [&](std::size_t h) {
        std::uint64_t n = 0;
        for (const auto& v : state.vehicles) {
            const auto at = heads_[h].line.ahead(v.routeIndex, v.distance);
            n += at && *at > v.distance && v.speed < beginSpeed_;
        }
        return n;
    };
    for (const auto& event : state.events) {
        const auto* signal = std::get_if<SignalEvent>(&event);
        if (!signal) continue;
        for (std::size_t h = 0; h < heads_.size(); ++h) {
            auto& head = heads_[h];
            if (head.id != signal->signalId) continue;
            const bool green = signal->color == SignalColor::green;
            if (head.green && !green) {
                // Whoever is still standing upstream at the green's end was held through it.
                const auto left = standing(h);
                ++head.greenEnds; head.residual += left;
                for (auto& [key, tally] : open_)
                    if (key.second == h) {
                        const auto it = std::find_if(state.vehicles.begin(), state.vehicles.end(),
                                                     [&](const auto& v) { return v.id == key.first; });
                        if (it != state.vehicles.end() && it->speed < beginSpeed_) ++tally.held;
                    }
            }
            if (!head.green && green) { ++head.greens; head.lastCrossing = -1; }
            head.green = green;
        }
    }
    const auto slot = [&](const std::string& id) {
        const auto& routes = state.scenario->routes;
        return static_cast<std::uint32_t>(std::find_if(routes.begin(), routes.end(),
            [&](const auto& r) { return r.id == id; }) - routes.begin());
    };
    auto before = previous_;
    std::set<std::uint64_t> sources;
    for (const auto& event : state.events) if (const auto* d = std::get_if<DepartedEvent>(&event)) {
        before.try_emplace(d->vehicleId, Position{slot(d->routeId), 0});
        sources.insert(d->vehicleId);
    }
    for (const auto& event : state.events) if (const auto* r = std::get_if<RoutingEvent>(&event)) {
        auto p = before.find(r->vehicleId);
        if (p == before.end() || std::abs(r->time - (state.time - dt)) > 1e-9 || p->second.route != slot(r->fromRouteId)) continue;
        const double shift = landingShift(*state.scenario, *r); // D846: a landing at the tick's start is no drive
        if (p->second.distance != 0 && shift == 0) continue;
        p->second.route = slot(r->toRouteId); p->second.distance += shift;
    }
    // A lateral coordinate jump is not longitudinal travel past the target lane's head.
    for (const auto& event : state.events) if (const auto* c = std::get_if<LaneChangeEvent>(&event)) {
        const auto p = before.find(c->vehicleId);
        if (p == before.end() || p->second.route != slot(c->fromRouteId)) continue;
        const auto target = slot(c->toRouteId);
        const auto mapped = frontAfterLaneChange(*state.index, {p->second.route, p->second.distance}, target,
                                                 state.scenario->vehicleTypes[p->second.type].length);
        if (!mapped) { before.erase(p); continue; } // ambiguous motion cannot prove a passage
        p->second.route = target; p->second.distance = *mapped;
    }
    // How many times the drive ending at `end` took the vehicle over the head: once per pass (D846).
    const auto passes = [&](std::uint64_t id, std::size_t h, const RouteFront& end) {
        const auto p = before.find(id);
        if (p == before.end()) return 0;
        const auto& places = heads_[h].line.on(end.route);
        const auto& priors = heads_[h].line.on(p->second.route);
        int n = 0;
        for (std::size_t k = 0; k < places.size() && pastLine(end.distance, places[k]); ++k) {
            const double prior = k < priors.size() ? priors[k] : places[k]; // a suffix selected before this line
            n += !pastLine(p->second.distance, prior) || (sources.contains(id) && p->second.distance == 0 && prior == 0);
        }
        return n;
    };
    const auto count = [&](std::uint64_t id, std::size_t h) {
        auto& head = heads_[h];
        const auto was = open_.find({id, h});
        const auto tally = was == open_.end() ? Tally{} : was->second;
        if (was != open_.end()) open_.erase(was); // the next pass waits afresh
        ++head.crossed; head.red += tally.red; head.standGreen += tally.green;
        head.held += tally.held; head.heldAny += tally.held > 0;
        if (head.green) {
            ++head.discharged;
            if (head.lastCrossing >= 0) { head.gapSum += state.time - head.lastCrossing; ++head.gaps; }
            head.lastCrossing = state.time;
        }
    };
    const auto landed = frontsBeforeLanding(state);
    // Source and terminal evidence also covers a whole trip between two fleet snapshots.
    std::map<std::pair<std::uint64_t, std::size_t>, Tally> now;
    for (const auto& v : state.vehicles) {
        const auto l = landed.find(v.id);
        for (std::size_t h = 0; h < heads_.size(); ++h) {
            RouteFront end{v.routeIndex, v.distance};
            if (l != landed.end()) end = {l->second.route, heads_[h].line.beforeLanding(l->second, end)};
            for (int n = passes(v.id, h, end); n > 0; --n) count(v.id, h);
            if (!heads_[h].line.ahead(v.routeIndex, v.distance)) continue;
            const auto key = std::pair{v.id, h};
            const auto was = open_.find(key);
            auto tally = was == open_.end() ? Tally{} : was->second;
            if (v.speed < beginSpeed_) (heads_[h].green ? tally.green : tally.red) += dt;
            now.emplace(key, tally);
        }
    }
    for (const auto& event : state.events) if (const auto* a = std::get_if<ArrivedEvent>(&event)) {
        if (std::any_of(state.vehicles.begin(), state.vehicles.end(), [&](const auto& v) { return v.id == a->vehicleId; })) continue;
        const auto route = slot(a->routeId);
        for (std::size_t h = 0; h < heads_.size(); ++h) // an arrival is past every line on its route (D653)
            for (int n = passes(a->vehicleId, h, {route, std::numeric_limits<double>::infinity()}); n > 0; --n) count(a->vehicleId, h);
    }
    open_ = std::move(now);
    previous_.clear();
    for (const auto& v : state.vehicles) previous_.emplace(v.id, Position{v.routeIndex, v.distance, v.typeIndex});
}
StopLineReport StopLineAccumulator::report() const {
    StopLineReport r;
    const auto ratio = [](double a, std::uint64_t b) { return b ? a / static_cast<double>(b) : 0.0; };
    for (const auto& h : heads_)
        r.rows.push_back({h.id, h.crossed, h.greens, ratio(h.red, h.crossed), ratio(h.standGreen, h.crossed),
                          ratio(static_cast<double>(h.heldAny), h.crossed), ratio(static_cast<double>(h.held), h.crossed),
                          ratio(static_cast<double>(h.discharged), h.greens), ratio(h.gapSum, h.gaps),
                          ratio(static_cast<double>(h.residual), h.greenEnds)});
    return r;
}
}
