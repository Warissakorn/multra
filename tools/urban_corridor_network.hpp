#pragma once
// The urban corridor example (data/projects/urban-corridor.traffic.json, D876): eight junctions close enough to affect
// one another, which no single-junction example shows. Built the way the editor builds a network: Street segments,
// Find crossings, a junction template on each Node, then Fill. urban_corridor_traffic.hpp adds the signals' coordination
// and the traffic, urban_corridor_measures.hpp the measurements. Regenerate with multra-urban-corridor, never by hand.
//
// Layout, left-hand traffic, metres, north up. An east-west main road and a parallel road about 300 m north of it, three
// cross streets (A, B, C) and two side streets (Soi) off the main road to the south:
//
//        A            B           C
//    ----6------------7-----------8----   Parallel road
//        |            |           |
//    ----1-----2------3-----4-----5----   Main road
//        |     |      |     |     |
//
// 1, 3, 5: fixed-time signals. 7: actuated. 6, 8: the parallel road stops. 2, 4: the Soi yields.
//
// An invented place. Every dimension, limit and time is an illustration, none is a survey, and no output is a claim
// about a real road (rule 4).
#include "../src/commands/fill_commands.hpp"
#include "../src/commands/junction_commands.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/commands/right_of_way_commands.hpp"
#include "../src/commands/street_segment_commands.hpp"
#include "../src/project/junction_template_codec.hpp"
#include <algorithm>
#include <array>
#include <cmath>
#include <filesystem>
#include <map>
#include <stdexcept>
#include <string>
#include <vector>

namespace multra::fixture {
inline constexpr const char* kUrbanCitation =
    "Illustrative values for the shipped urban corridor example only (data/projects/README.md); not a survey, not a study";
inline constexpr double kUrbanStorage = 45, kUrbanTaper = 15; // each right-turn pocket, metres
inline constexpr double kUrbanCorner = 6; // m, kerb radius at every corner; an example value, not a design (D879)
inline constexpr double kUrbanFlare = 20, kUrbanFlareTaper = 10;  // the left-turn lane at a Soi's mouth

// A junction by number: where it is, what it is called, its template, the road that has priority (or the major phases)
// and half the side of its square.
struct UrbanJunction { Point at; const char* name; const char* recipe; const char* major; double half; };
inline const std::array<UrbanJunction, 8>& urbanJunctions() {
    static const std::array<UrbanJunction, 8> j{{
        {{0, 0}, "1 Main road / Street A", "signal-4-p3-major-far-pockets", "Main road", 30},
        {{230, 7}, "2 Main road / Soi 1", "soi", "Main road", 18},
        {{450, 0}, "3 Main road / Street B", "signal-4-p3-major-far-pockets", "Main road", 30},
        {{650, -14}, "4 Main road / Soi 2", "soi", "Main road", 18},
        {{830, -20}, "5 Main road / Street C", "signal-4-p3-major-far-pockets", "Main road", 30},
        {{0, 300}, "6 Parallel road / Street A", "street-stop", "Street A", 26},
        {{450, 320}, "7 Parallel road / Street B", "street-signal", "Street B", 28},
        {{845, 290}, "8 Parallel road / Street C", "street-stop", "Street C", 26}}};
    return j;
}

// Three layouts the installed catalog does not have: a one-lane Soi whose mouth widens for the left turn, and the one-lane parallel road with a right-turn pocket.
inline std::vector<JunctionTemplate> urbanTemplates() {
    const JunctionLane pocket{"F", true}, through{"T"}, throughKerb{"TK"}, farThrough{"FT"}, farTurn{"F"}, kerbFlare{"K", true};
    JunctionTemplate soi{"soi", "Three legs, one-lane side street with a flared mouth, far-turn pocket on the major", "junction", 3, "twoWayStop", "",
                         {{"major-far", {pocket, through, through}}, {"major-kerb", {through, throughKerb}}, {"minor", {farTurn, kerbFlare}}}, {}};
    JunctionTemplate stop{"street-stop", "Four legs, one-lane minor with far-turn pockets, two-way stop", "junction", 4, "twoWayStop", "",
                          {{"major", {farThrough, throughKerb}}, {"minor", {pocket, throughKerb}}}, {}};
    JunctionTemplate signal{"street-signal", "Four legs, P3, one-lane minor, far-turn pockets on every leg", "junction", 4, "signalised", "P3",
                            {{"major", {pocket, through, throughKerb}}, {"minor", {pocket, throughKerb}}}, {}};
    return {soi, stop, signal};
}

// A smooth line through `points` (cubic Hermite pieces, each tangent along the chord of its neighbours), sampled about
// every 25 m and rounded to a centimetre; the given points stay on it, so the junctions do too.
inline std::vector<Point> urbanCurve(const std::vector<Point>& points) {
    std::vector<Point> line{points.front()};
    const auto tangent = [&](std::size_t i) {
        const auto& a = points[i == 0 ? 0 : i - 1]; const auto& b = points[std::min(i + 1, points.size() - 1)];
        const double length = std::hypot(b.x - a.x, b.y - a.y);
        return Point{(b.x - a.x) / length, (b.y - a.y) / length};
    };
    const auto round = [](double v) { return std::round(v * 100) / 100; };
    for (std::size_t i = 0; i + 1 < points.size(); ++i) {
        const auto &p = points[i], &q = points[i + 1];
        const auto s = tangent(i), e = tangent(i + 1);
        const double chord = std::hypot(q.x - p.x, q.y - p.y);
        const int pieces = std::max(1, static_cast<int>(std::round(chord / 25)));
        for (int k = 1; k < pieces; ++k) {
            const double t = static_cast<double>(k) / pieces, t2 = t * t, t3 = t2 * t;
            const double h0 = 2 * t3 - 3 * t2 + 1, h1 = (t3 - 2 * t2 + t) * chord, h2 = 3 * t2 - 2 * t3, h3 = (t3 - t2) * chord;
            line.push_back({round(h0 * p.x + h1 * s.x + h2 * q.x + h3 * e.x), round(h0 * p.y + h1 * s.y + h2 * q.y + h3 * e.y)});
        }
        line.push_back(q);
    }
    return line;
}

inline ProjectDocument urbanRoads(const std::filesystem::path& data) {
    ProjectDocument d;
    d.network.id = "urban-corridor";
    d.network.drivingSide = DrivingSide::left;
    d.definition = AuthoringDefinition{};
    const auto section = [&](const char* id, const char* name, int lanes, double width, double median, double limit) {
        putCrossSection(d, {id, name, 2, lanes, lanes, width, {}, median, std::nullopt, kUrbanCitation, limit}, {});
    };
    // A right-turn pocket widens into the median, so a road with pockets needs a median wider than the pocket lane.
    section("main", "Main road, two lanes each way", 2, 3.5, 4, 60);
    section("street", "Street, two lanes each way", 2, 3.25, 1, 50);
    section("street-divided", "Street, two lanes each way, divided", 2, 3.25, 3.75, 50);
    section("parallel", "Parallel road, one lane each way, divided", 1, 3.5, 4, 50);
    section("soi", "Soi, one lane each way", 1, 3.0, 0, 30);
    const auto road = [&](const char* name, const char* type, const std::vector<Point>& line) {
        putStreetSegment(d, {"", name, urbanCurve(line), std::string(type), 0, {}, {}});
    };
    road("Main road", "main", {{-420, -46}, {-300, -24}, {-160, -6}, {0, 0}, {230, 7}, {450, 0}, {650, -14}, {830, -20}, {980, -12}, {1110, 8}, {1240, 38}});
    road("Parallel road", "parallel", {{-420, 262}, {-300, 280}, {-160, 294}, {0, 300}, {150, 314}, {300, 322}, {450, 320}, {600, 304}, {720, 292}, {845, 290}, {990, 300}, {1120, 322}, {1240, 352}});
    road("Street A", "street", {{-34, -340}, {-14, -170}, {0, 0}, {8, 100}, {8, 200}, {0, 300}, {-18, 430}, {-44, 560}});
    road("Street B", "street-divided", {{462, -340}, {454, -170}, {450, 0}, {444, 110}, {444, 210}, {450, 320}, {464, 450}, {488, 580}});
    road("Street C", "street", {{808, -360}, {818, -190}, {830, -20}, {842, 90}, {848, 190}, {845, 290}, {832, 430}, {810, 560}});
    road("Soi 1", "soi", {{212, -250}, {222, -120}, {230, 7}});
    road("Soi 2", "soi", {{676, -270}, {660, -140}, {650, -14}});
    auto templates = urbanTemplates();
    std::vector<JunctionTemplate> used;
    for (const auto& t : resolveJunctionTemplates(*d.definition, data)) if (t.type.id == "signal-4-p3-major-far-pockets") used.push_back(t.type);
    used.insert(used.end(), templates.begin(), templates.end());
    putJunctionTemplateCatalog(d, used);
    return d;
}

// First times, NEMA numbers: 2/6 major through, 1/5 its far turns, 4/8 minor through, 3/7 its far turns.
inline JunctionSignal urbanSignal(double cycle, double through, double farTurn, double minor, double minorFar) {
    JunctionSignal s;
    s.cycle = cycle;
    for (const auto& [number, green] : std::array<std::pair<int, double>, 8>{{{1, farTurn}, {2, through}, {3, minorFar}, {4, minor}, {5, farTurn}, {6, through}, {7, minorFar}, {8, minor}}})
        s.phases.push_back({number, green, 3, 1});
    return s;
}

// Step 1: the roads and the eight junctions, with first signal times and no demand.
inline ProjectDocument urbanNetwork(const std::filesystem::path& data) {
    auto d = urbanRoads(data);
    const auto sections = d.definition->crossSections;
    const auto places = findCrossings(d.network, 2);
    if (places.size() != urbanJunctions().size()) throw std::logic_error("urban corridor: eight crossings expected");
    const auto nodes = applyCrossings(d, places, std::vector<CrossingChoice>(places.size(), CrossingChoice::junction), 2, sections);
    for (std::size_t i = 0; i < d.network.streetSegments.size(); ++i) applyTemplate(d, d.network.streetSegments[i].id, sections);
    NodeFillCatalogs catalogs{sections, {}, {3.0, 7.0}, d.definition->junctionTemplates};
    // Places come sorted by x; each junction is found by its position.
    for (const auto& j : urbanJunctions()) {
        std::size_t k = 0;
        while (k < places.size() && std::hypot(places[k].at.x - j.at.x, places[k].at.y - j.at.y) > 1) ++k;
        if (k == places.size()) throw std::logic_error(std::string("urban corridor: no crossing at ") + j.name);
        const auto [x, y] = j.at;
        putNode(d, {nodes[k], j.name, {{x - j.half, y - j.half}, {x + j.half, y - j.half}, {x + j.half, y + j.half}, {x - j.half, y + j.half}}, false});
        NodeJunction recipe;
        recipe.templateId = j.recipe;
        recipe.cornerRadius = kUrbanCorner;
        const std::string kind = j.recipe;
        for (const auto& s : d.network.streetSegments) {
            const bool start = std::hypot(s.centreline.front().x - x, s.centreline.front().y - y) < 1;
            const bool end = std::hypot(s.centreline.back().x - x, s.centreline.back().y - y) < 1;
            if (!start && !end) continue;
            const bool major = s.name == j.major;
            if (major) recipe.major.push_back(s.id);
            // The pocket legs: the major at the installed template and at 7, both roads at 7, the minor at 6 and 8,
            // and at a Soi the main-road leg whose right turn goes in (traffic from the west).
            const bool pocket = kind == "soi" ? major && end : kind == "street-stop" ? !major : kind == "street-signal" || major;
            if (kind == "soi" && !major) { recipe.legs[s.id].storage = {kUrbanFlare}; recipe.legs[s.id].taper = {kUrbanFlareTaper}; }
            if (pocket) { recipe.legs[s.id].storage = {kUrbanStorage}; recipe.legs[s.id].taper = {kUrbanTaper}; }
        }
        if (kind == "street-signal") recipe.signal = urbanSignal(80, 25, 10, 20, 9);
        // Street C sends more traffic through and to the left, and less to the right, than A and B.
        else if (kind != "soi" && kind != "street-stop") recipe.signal = j.name[0] == '5' ? urbanSignal(100, 35, 13, 26, 10) : urbanSignal(100, 35, 13, 22, 14);
        setNodeJunction(d, nodes[k], recipe);
    }
    History history;
    history.reset(d);
    auto offers = fillOffers(history.document(), catalogs);
    std::erase_if(offers, [](const auto& o) { return o.kind != FillKind::junction; });
    if (offers.size() != nodes.size()) throw std::logic_error("urban corridor: eight junctions to fill expected");
    for (const auto& o : offers)
        if (!o.refusal.empty()) {
            std::string why = "urban corridor: " + o.objectId + " " + o.refusal;
            for (const auto& i : o.issues) why += " | " + i.path + " " + i.code;
            throw std::logic_error(why);
        }
    history.execute("editorFillDefaults", [&](auto& x) { applyFills(x, offers, catalogs); }, true);
    return history.document();
}
}
