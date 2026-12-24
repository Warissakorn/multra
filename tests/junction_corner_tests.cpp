#include "junction_t_fixture.hpp"
#include "../src/model/network/connector_surface.hpp"
#include "../src/model/network/node_detail.hpp"
#include "../src/project/document_schema.hpp"
#include <cmath>
#include <numbers>
// D879 (docs/reference/JUNCTION_CORNERS.md): a recipe's kerb corner radius moves the stop lines of its kerb turns back.
namespace {
using namespace multra;
using junctionTest::apply;
using junctionTest::link;
using junctionTest::node;
struct Corner { KerbCorner at; const Connector* turn{}; };
// Every kerb turn of the filled junction, read from the drawing alone.
std::vector<Corner> corners(const ProjectDocument& d) {
    std::vector<Corner> out;
    for (const auto& c : d.network.connectors) {
        const auto &a = link(d, c.from.linkId), &b = link(d, c.to.linkId);
        if (legArm(a) == legArm(b)) continue; // a taper
        const auto side = d.network.drivingSide;
        const auto k = kerbCorner(laneBoundaryGeometry(a, 0, side).back(), directionAlong(a.geometry, polylineLength(a.geometry), true),
                                  laneBoundaryGeometry(b, 0, side).front(), directionAlong(b.geometry, 0, false), side);
        if (k) out.push_back({*k, &c});
    }
    return out;
}
void setRadius(ProjectDocument& d, std::optional<double> r) { auto j = *node(d).junction; j.cornerRadius = r; setNodeJunction(d, node(d).id, j); }
std::size_t tight(const Network& n) {
    const auto issues = connectorShapeIssues(n);
    return static_cast<std::size_t>(std::count_if(issues.begin(), issues.end(), [](const auto& i) { return i.code == "TIGHT_CONNECTOR_RADIUS"; }));
}
}
TEST(junctioncorners, jc1_the_stop_lines_stand_the_arcs_tangent_from_the_corner) {
    for (const auto side : {DrivingSide::left, DrivingSide::right}) for (const bool pockets : {false, true}) {
        auto plain = junctionTest::cross(side, pockets), wide = plain;
        setRadius(wide, 8);
        History a, b; a.reset(plain); b.reset(wide); apply(a); apply(b);
        const auto square = corners(a.document()), round = corners(b.document());
        CHECK(square.size() == 4 && round.size() == 4);
        for (const auto& c : square) CHECK(std::min(c.at.before, c.at.after) < 1); // forcing: the kerbs met square
        for (const auto& c : round) { test::near(c.at.before, 8, 1e-6); test::near(c.at.after, 8, 1e-6); }
        CHECK(tight(a.document().network) >= 4 && tight(b.document().network) == 0);
        if (pockets) junctionTest::checkLayout(b.document()); // the lanes, storage and taper are the recipe's still
    }
}
TEST(junctioncorners, jc2_no_radius_keeps_every_byte) {
    auto d = junctionTest::cross(); History h; h.reset(d); apply(h);
    const auto j = documentJson(h.document());
    CHECK(!j["network"]["nodes"][0]["junction"].contains("cornerRadius") && documentSchemaVersion(h.document()) < 96);
}
TEST(junctioncorners, jc3_a_three_leg_junction_has_two_corners) {
    for (const auto side : {DrivingSide::left, DrivingSide::right}) for (int stem = 0; stem < 4; ++stem) {
        auto d = junctionTTest::junction(side, stem); setRadius(d, 9);
        History h; h.reset(d); apply(h);
        const auto c = corners(h.document());
        CHECK(c.size() == 2);
        for (const auto& k : c) CHECK(k.at.before > 9 - 1e-6 && k.at.after > 9 - 1e-6);
        CHECK(junctionTTest::seams(h.document()).empty());
    }
}
TEST(junctioncorners, jc4_a_leg_too_short_is_refused_at_the_radius) {
    auto d = junctionTest::cross(); setRadius(d, 5000);
    const auto offers = junctionTest::offers(d);
    CHECK(offers.size() == 1 && !offers[0].refusal.empty() && junctionTest::issue(offers[0].issues, "JUNCTION_CORNER_RANGE", ".junction.cornerRadius"));
}
TEST(junctioncorners, jc5_changing_the_radius_and_filling_again) {
    auto d = junctionTest::cross(); setRadius(d, 6);
    History h; h.reset(d); apply(h);
    const auto six = documentJson(h.document());
    const auto seams = [&](const ProjectDocument& x) { return junctionSeamIssues(x.network, junctionTest::catalogs(x).junctionTemplates, {}, {}, x.definition->timeStep); };
    CHECK(seams(h.document()).empty());
    CHECK(h.execute("radius", [&](auto& x) { setRadius(x, 10); }, true));
    CHECK(seams(h.document()).size() == 1); // the drawing is tighter than the recipe now
    apply(h);
    CHECK(seams(h.document()).empty());
    for (const auto& c : corners(h.document())) { test::near(c.at.before, 10, 1e-6); test::near(c.at.after, 10, 1e-6); }
    CHECK(h.execute("radius", [&](auto& x) { setRadius(x, 6); }, true)); apply(h);
    for (const auto& c : corners(h.document())) test::near(c.at.before, 6, 1e-6); // smaller again: the legs grow back
    while (h.canUndo() && documentJson(h.document()) != six) h.undo();
    CHECK(documentJson(h.document()) == six);
}
TEST(junctioncorners, jc6_the_file_is_schema_96_and_older_ones_refuse_the_key) {
    auto d = junctionTest::cross(); setRadius(d, 7.5);
    auto j = documentJson(d);
    CHECK(j["schemaVersion"] == 96 && parseDocument(j) == d && documentJson(parseDocument(j)) == j);
    for (const int v : {61, 95}) for (const auto& value : {Json(7.5), Json(nullptr)}) {
        j["schemaVersion"] = v; j["network"]["nodes"][0]["junction"]["cornerRadius"] = value;
        try { parseDocument(j); CHECK(false); }
        catch (const ValidationError& e) { CHECK(e.issues[0].code == "EDIT_UNSUPPORTED_FIELD" && e.issues[0].path == "network.nodes[0].junction.cornerRadius"); }
    }
    j["schemaVersion"] = 96;
    for (const auto& value : {Json(0), Json(-6), Json("6"), Json(nullptr)}) {
        j["network"]["nodes"][0]["junction"]["cornerRadius"] = value;
        try { parseDocument(j); CHECK(false); }
        catch (const ValidationError& e) { CHECK(e.issues[0].code == "EDIT_NODE_INVALID" && e.issues[0].path == "network.nodes[0].junction.cornerRadius"); }
    }
}
TEST(junctioncorners, jc7_a_skew_corner_uses_its_own_angle) {
    // 60 and 120 degrees: R tan(a/2) is 0.577 R and 1.732 R.
    for (const double degrees : {60., 90., 120.}) {
        const double a = degrees * std::numbers::pi / 180;
        const auto c = kerbCorner({0, 0}, {1, 0}, {3 + 2 * std::cos(a), 2 * std::sin(a)}, {std::cos(a), std::sin(a)}, DrivingSide::left);
        CHECK(c); test::near(c->before, 3, 1e-12); test::near(c->after, 2, 1e-12); test::near(c->angle, a, 1e-12);
        CHECK(!kerbCorner({0, 0}, {1, 0}, {3, 2}, {std::cos(a), std::sin(a)}, DrivingSide::right)); // a far turn there
    }
    CHECK(!kerbCorner({0, 0}, {1, 0}, {3, 0}, {1, 0}, DrivingSide::left)); // through
}
