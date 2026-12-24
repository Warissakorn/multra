// The urban corridor example (tools/urban_corridor_network.hpp, D876): its roads and junctions.
#include "test.hpp"
#include "../tools/urban_corridor_network.hpp"
#include "../src/model/network/node_membership.hpp"
#include "../src/model/network/right_of_way.hpp"
#include "../src/project/document.hpp"
#include "../src/project/json.hpp"
#include <set>
using namespace multra;
namespace {
const ProjectDocument& corridor() { static const auto d = fixture::urbanCorridor(test::root() / "data"); return d; }
}
TEST(urbancorridor, eight_junctions_with_every_turn) {
    const auto& d = corridor();
    CHECK(d.network.nodes.size() == 8 && d.network.drivingSide == DrivingSide::left);
    std::size_t signals = 0;
    for (const auto& n : d.network.nodes) {
        const auto m = nodeMembership(d.network, n);
        const bool soi = n.junction->templateId == "soi";
        CHECK(m.issues.empty());
        CHECK(m.inLegs.size() == (soi ? 3 : 4) && m.outLegs.size() == m.inLegs.size());
        CHECK(m.turns.size() == (soi ? 6 : 12));
        signals += n.junction->signal.has_value();
    }
    CHECK(signals == 4 && d.definition->signalControllers.size() == 4);
    CHECK(documentJson(parseDocument(documentJson(d))) == documentJson(d));
}
// A right-turn pocket widens into the median: on a road whose median is too narrow it lies on the opposite lanes.
TEST(urbancorridor, no_link_lies_on_another) {
    const auto& n = corridor().network;
    for (std::size_t i = 0; i < n.links.size(); ++i) for (std::size_t k = i + 1; k < n.links.size(); ++k)
        for (const auto& a : n.links[i].lanes) for (const auto& b : n.links[k].lanes)
            for (const auto& o : surfaceOverlaps(n, {n.links[i].id, a.id}, {n.links[k].id, b.id})) {
                double area = 0;
                for (const auto& p : o.polygons) for (std::size_t v = 0; v < p.size(); ++v) {
                    const auto &q = p[v], &r = p[(v + 1) % p.size()];
                    area += (q.x * r.y - r.x * q.y) / 2;
                }
                CHECK(std::abs(area) < 0.5); // two pieces of one road may touch where they join
            }
}
TEST(urbancorridor, every_road_end_is_an_entry_and_an_exit) {
    const auto& n = corridor().network;
    std::set<std::string> from, to;
    for (const auto& c : n.connectors) { from.insert(c.from.linkId); to.insert(c.to.linkId); }
    std::size_t entries = 0, exits = 0;
    for (const auto& l : n.links) { entries += !to.contains(l.id); exits += !from.contains(l.id); }
    CHECK(entries == 12 && exits == 12); // both ends of five roads, the open end of two Soi
}
