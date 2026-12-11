// D803 (owner, #176): the route band is the stretch of each Link and Connector the route travels,
// drawn over the whole carriageway of that object -- every lane its vehicles may use -- and inset
// from that object's own edges. It no longer reads the compiled lane chains (D789), so the drawing
// never follows a simulation rule and never needs a seam closed or a corner smoothed.
#include "network.hpp"
#include "connector_surface.hpp"
#include <algorithm>
#include <cmath>

namespace multra {
namespace {
const Link* findLink(const Network& n, const std::string& id) {
    for (const auto& link : n.links) if (link.id == id) return &link;
    return nullptr;
}
const Connector* findConnector(const Network& n, const std::string& id) {
    for (const auto& c : n.connectors) if (c.id == id) return &c;
    return nullptr;
}
// The point of `other` at the same fraction of its length as `station` is of `edge`'s.
Point alongSameFraction(const std::vector<Point>& edge, const std::vector<Point>& other, double station) {
    const double length = polylineLength(edge);
    return pointAlong(other, length > 0 ? station / length * polylineLength(other) : 0);
}
// `edge` moved `inset` towards `other`, point by point (the conflict bands' rule, D509d), never by
// more than a quarter of the gap there.
std::vector<Point> insetToward(const std::vector<Point>& edge, const std::vector<Point>& other, double inset) {
    if (edge.size() < 2 || other.size() < 2 || inset <= 0) return edge;
    std::vector<double> offsets;
    double station = 0;
    for (std::size_t i = 0; i < edge.size(); ++i) {
        if (i) station += std::hypot(edge[i].x - edge[i - 1].x, edge[i].y - edge[i - 1].y);
        const auto u = directionAlong(edge, station, i + 1 == edge.size());
        const auto o = alongSameFraction(edge, other, station);
        const double across = u.x * (o.y - edge[i].y) - u.y * (o.x - edge[i].x);
        offsets.push_back(std::copysign(std::min(inset, std::abs(across) * 0.25), across));
    }
    return offsetGeometry(edge, offsets);
}
std::vector<Point> ring(const std::vector<Point>& a, const std::vector<Point>& b) {
    if (a.size() < 2 || b.size() < 2) return {};
    auto out = a;
    out.insert(out.end(), b.rbegin(), b.rend());
    return out;
}
}
// The entry and exit stations here are the ones route search checks passes with (passesOver in
// routing.cpp, D795), which keeps its own copy over a prebuilt object table for speed.
std::vector<RouteStretch> routeStretches(const Network& n, const std::vector<std::string>& ids,
                                         std::optional<double> origin, std::optional<double> end) {
    std::vector<RouteStretch> result;
    for (std::size_t i = 0; i < ids.size(); ++i) {
        const bool last = i + 1 == ids.size();
        double from = 0, to = 0;
        if (const auto* link = findLink(n, ids[i])) {
            to = polylineLength(link->geometry);
            if (i == 0 && origin) from = *origin;
            else if (i > 0) if (const auto* c = findConnector(n, ids[i - 1])) from = attachmentStation(n, c->to, false);
            if (!last) if (const auto* c = findConnector(n, ids[i + 1])) to = attachmentStation(n, c->from, true);
        } else if (findConnector(n, ids[i])) {
            to = polylineLength(objectGeometry(n, ids[i]));
        } else continue;
        if (last && end) to = std::min(to, *end);
        // D798: a later pass over a Link ends before the stretch an earlier pass travelled.
        for (const auto& earlier : result)
            if (earlier.objectId == ids[i] && earlier.from >= from - 1e-9) to = std::min(to, earlier.from);
        if (to > from + 1e-9) result.push_back({ids[i], from, to});
    }
    return result;
}
std::vector<RouteBandPiece> routeBandOutlines(const Network& n, const std::vector<RouteStretch>& stretches, double inset) {
    // Each Connector's two inset rails over its stretch, first, so a Link next to it can meet them.
    struct Rails { std::vector<Point> a, b; };
    std::vector<std::optional<Rails>> rails(stretches.size());
    for (std::size_t k = 0; k < stretches.size(); ++k) {
        const auto* c = findConnector(n, stretches[k].objectId);
        if (!c) continue;
        try {
            const auto edges = connectorSurface(n, *c).boundaries;
            if (edges.size() < 2) continue;
            const auto ia = insetToward(edges.front(), edges.back(), inset), ib = insetToward(edges.back(), edges.front(), inset);
            const double length = polylineLength(objectGeometry(n, c->id));
            const auto span = [&](const std::vector<Point>& edge) {
                const double whole = polylineLength(edge);
                return length > 0 ? polylineSpan(edge, stretches[k].from / length * whole, stretches[k].to / length * whole) : edge;
            };
            Rails r{span(ia), span(ib)};
            if (r.a.size() < 2 || r.b.size() < 2) continue;
            // D803 (#176, "ตรวจสอบรอยต่อ ระหว่าง link และ connector"): at a joint with a Link the rails run
            // on a little, so the two pieces overlap and no hairline shows where they meet.
            constexpr double overlap = 0.3;
            const auto run = [&](std::vector<Point>& edge, bool atStart) {
                const auto& p = atStart ? edge[0] : edge.back();
                const auto& q = atStart ? edge[1] : edge[edge.size() - 2];
                const double d = std::hypot(p.x - q.x, p.y - q.y);
                if (d <= 0) return;
                const Point out{p.x + (p.x - q.x) / d * overlap, p.y + (p.y - q.y) / d * overlap};
                if (atStart) edge.insert(edge.begin(), out); else edge.push_back(out);
            };
            if (k > 0 && stretches[k].from <= 1e-9) { run(r.a, true); run(r.b, true); }
            if (k + 1 < stretches.size() && stretches[k].to >= length - 1e-9) { run(r.a, false); run(r.b, false); }
            rails[k] = std::move(r);
        } catch (const std::exception&) {}
    }
    std::vector<RouteBandPiece> result;
    for (std::size_t k = 0; k < stretches.size(); ++k) {
        if (rails[k]) { if (auto r = ring(rails[k]->a, rails[k]->b); !r.empty()) result.push_back({stretches[k].objectId, std::move(r)}); continue; }
        const auto* link = findLink(n, stretches[k].objectId);
        if (!link) continue;
        try {
            // Where a Connector arrives or leaves part way along, its band ends on a slant; the Link's
            // square cut moves to that end's far corner, so no wedge of road is left between them.
            double from = stretches[k].from, to = stretches[k].to;
            const double reference = polylineLength(link->geometry);
            if (k > 0 && rails[k - 1] && from > 1e-9)
                for (const auto& p : {rails[k - 1]->a.back(), rails[k - 1]->b.back()}) from = std::min(from, stationOfClosestPoint(link->geometry, p));
            if (k + 1 < stretches.size() && rails[k + 1] && to < reference - 1e-9)
                for (const auto& p : {rails[k + 1]->a.front(), rails[k + 1]->b.front()}) to = std::max(to, stationOfClosestPoint(link->geometry, p));
            const auto a = laneBoundaryGeometry(*link, 0, n.drivingSide);
            const auto b = laneBoundaryGeometry(*link, link->lanes.size(), n.drivingSide);
            const auto ia = insetToward(a, b, inset), ib = insetToward(b, a, inset);
            // Boundaries share the reference's vertices, so a station names one cross-section.
            const auto span = [&](const std::vector<Point>& edge) {
                return polylineSpan(edge, matchedStation(link->geometry, edge, from), matchedStation(link->geometry, edge, to));
            };
            if (auto r = ring(span(ia), span(ib)); !r.empty()) result.push_back({stretches[k].objectId, std::move(r)});
        } catch (const std::exception&) {}
    }
    return result;
}
}
