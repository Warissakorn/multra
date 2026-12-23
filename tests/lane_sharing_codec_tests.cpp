#include "test.hpp"
#include "../src/commands/behaviour_commands.hpp"
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/network_commands.hpp"
#include "../src/core/lane_sharing.hpp"
#include "../src/core/lateral.hpp"
#include "../src/core/validate.hpp"
#include "../src/project/demand_catalog.hpp"
#include "../src/project/run.hpp"
#include <cmath>
#include <filesystem>
#include <fstream>
#include <functional>
using namespace multra;
// M3.8 slice 1 (D748): rows BA289 and BA288 of docs/reference/MOTORCYCLES.md §9 -- the lane-sharing keys
// of §6 are stored, validated and round-tripped at schema 89 (BA289); with them absent nothing changes (BA288).
namespace {
LateralParameters lateral() {
    LateralParameters p;
    p.lateralMinDistanceStanding = 0.3; p.lateralMinDistanceAt50 = 0.6; p.maxLateralSpeed = 1.0;
    return p;
}
LateralParameters sharing() {
    auto p = lateral();
    p.sharing.filterBelowSpeed = 5.0; p.sharing.filterStartGap = 30.0;
    p.sharing.desiredLateralPosition = LateralPosition::kerb;
    return p;
}
// Owned catalogs from data/ (amber removed), a two-lane Link, an input; the prototype behaviour carries `p`.
ProjectDocument owned(const std::optional<LateralParameters>& p) {
    ProjectDocument d;
    changeDrivingSide(d, DrivingSide::left);
    const auto a = addLink(d, {{0, 0}, {300, 0}}, 2, 3.5);
    const auto route = putRoute(d, {"route", {a}}); changeRunSettings(d, 60, .1);
    auto catalog = resolveDemandCatalog(AuthoringDefinition{}, test::root() / "data");
    for (auto& b : catalog.behaviours) { b.amberDeceleration.reset(); b.speedGainEagerness.reset(); b.acceptedDecelerationTrailingVehicle.reset(); }
    putDemandCatalog(d, catalog);
    putInput(d, {"in", route, "car", 600, 0, 60});
    if (p) d.definition->behaviours[0].lateral = *p;
    validateDocument(d);
    return d;
}
bool hasIssue(const std::function<void()>& f, const std::string& code, const std::string& suffix) {
    try { f(); } catch (const ValidationError& e) {
        return std::any_of(e.issues.begin(), e.issues.end(), [&](const auto& i) {
            return i.code == code && i.path.size() >= suffix.size() &&
                   i.path.compare(i.path.size() - suffix.size(), suffix.size(), suffix) == 0;
        });
    }
    return false;
}
// Exactly one issue, at `path`.
bool oneIssueAt(const LateralParameters& p, const std::string& path) {
    const auto issues = laneSharingIssues(p, "p");
    return issues.size() == 1 && issues.front().code == "INVALID_BEHAVIOUR_PARAMETER" && issues.front().path == path;
}
}

TEST(lanesharingcodec, ba289_names_of_the_positions_exist_once_and_round_trip) {
    for (const auto p : {LateralPosition::kerb, LateralPosition::centre, LateralPosition::offside, LateralPosition::any})
        CHECK(lateralPositionFromName(lateralPositionName(p)) == p);
    CHECK(std::string(lateralPositionName(LateralPosition::kerb)) == "kerb");
    CHECK(std::string(lateralPositionName(LateralPosition::offside)) == "offside");
    CHECK(!lateralPositionFromName("left")); CHECK(!lateralPositionFromName("")); CHECK(!lateralPositionFromName("Kerb"));
    CHECK(laneSharingNumberKeys().size() == 2);
    CHECK(hasLaneSharing(sharing().sharing)); CHECK(!hasLaneSharing(lateral().sharing));
}

TEST(lanesharingcodec, ba289_a_valid_set_and_the_position_alone_pass) {
    CHECK(laneSharingIssues(sharing(), "p").empty());
    auto alone = lateral(); alone.sharing.desiredLateralPosition = LateralPosition::any;
    CHECK(laneSharingIssues(alone, "p").empty());
    auto edge = sharing(); edge.sharing.filterBelowSpeed = 13.8889; edge.sharing.filterStartGap = 0;
    CHECK(laneSharingIssues(edge, "p").empty());
    CHECK(laneSharingIssues(lateral(), "p").empty());
    CHECK(laneSharingIssues(LateralParameters{}, "p").empty());
}

TEST(lanesharingcodec, ba289_one_filtering_key_without_the_other_is_refused_at_the_missing_one) {
    auto below = sharing(); below.sharing.filterStartGap.reset();
    CHECK(oneIssueAt(below, "p.filterStartGap"));
    auto gap = sharing(); gap.sharing.filterBelowSpeed.reset();
    CHECK(oneIssueAt(gap, "p.filterBelowSpeed"));
}

TEST(lanesharingcodec, ba289_any_key_without_the_lateral_keys_is_refused_at_the_first_missing_lateral_key) {
    for (int which = 0; which < 3; ++which) {
        LateralParameters p;
        if (which == 0) { p.sharing = sharing().sharing; }
        if (which == 1) { p.sharing.desiredLateralPosition = LateralPosition::kerb; }
        if (which == 2) { p.sharing = sharing().sharing; p.maxLateralSpeed = 1; } // a partial lateral set
        const auto issues = lateralParameterIssues(p, "p");
        CHECK(!issues.empty());
        CHECK(issues.front().code == "INVALID_BEHAVIOUR_PARAMETER");
        CHECK(issues.front().path == "p.lateralMinDistanceStanding");
    }
}

TEST(lanesharingcodec, ba289_out_of_range_numbers_are_refused_at_their_key) {
    for (const double v : std::vector<double>{0.0, -1.0, 13.89, std::nan(""), INFINITY}) {
        auto p = sharing(); p.sharing.filterBelowSpeed = v;
        CHECK(oneIssueAt(p, "p.filterBelowSpeed"));
    }
    for (const double v : std::vector<double>{-0.1, std::nan(""), INFINITY, -INFINITY}) {
        auto p = sharing(); p.sharing.filterStartGap = v;
        CHECK(oneIssueAt(p, "p.filterStartGap"));
    }
    // Through the document validator, on the behaviour's path (validate.cpp calls lateralParameterIssues).
    auto d = owned(sharing()); d.definition->behaviours[0].lateral.sharing.filterBelowSpeed = 20;
    CHECK(hasIssue([&] { compileDocument(d, test::root() / "data"); }, "INVALID_BEHAVIOUR_PARAMETER", ".filterBelowSpeed"));
}

TEST(lanesharingcodec, ba289_schema89_round_trips_byte_identically_only_when_a_key_is_carried) {
    const auto plain = documentJson(owned(lateral()));
    CHECK(plain["schemaVersion"] < 89);
    const auto d = owned(sharing());
    const auto j = documentJson(d);
    CHECK(j["schemaVersion"] == 89);
    const auto& item = j["definition"]["behaviours"][0];
    CHECK(item["filterBelowSpeed"] == 5.0); CHECK(item["filterStartGap"] == 30.0);
    CHECK(item["desiredLateralPosition"] == "kerb");
    const auto reopened = parseDocument(Json::parse(j.dump()));
    CHECK(reopened == d);
    CHECK(reopened.definition->behaviours[0].lateral == sharing());
    CHECK(documentJson(reopened).dump() == j.dump());
}

TEST(lanesharingcodec, ba289_wrong_types_unknown_names_and_older_schemas_are_refused_with_their_path) {
    const auto j = documentJson(owned(sharing()));
    const std::string at = "behaviours[0]";
    auto text = j; text["definition"]["behaviours"][0]["filterBelowSpeed"] = "5";
    CHECK(hasIssue([&] { parseDocument(text); }, "INVALID_BEHAVIOUR_PARAMETER", at + ".filterBelowSpeed"));
    auto number = j; number["definition"]["behaviours"][0]["desiredLateralPosition"] = 1;
    CHECK(hasIssue([&] { parseDocument(number); }, "INVALID_BEHAVIOUR_PARAMETER", at + ".desiredLateralPosition"));
    auto unknown = j; unknown["definition"]["behaviours"][0]["desiredLateralPosition"] = "left";
    CHECK(hasIssue([&] { parseDocument(unknown); }, "INVALID_BEHAVIOUR_PARAMETER", at + ".desiredLateralPosition"));
    for (const auto* key : {"filterBelowSpeed", "filterStartGap", "desiredLateralPosition"}) {
        auto older = j; older["schemaVersion"] = 88;
        auto& b = older["definition"]["behaviours"][0];
        for (const auto* other : {"filterBelowSpeed", "filterStartGap", "desiredLateralPosition"}) b.erase(other);
        b[key] = nullptr; // refused even null (D564)
        CHECK(hasIssue([&] { parseDocument(older); }, "EDIT_UNSUPPORTED_FIELD", at + "." + key));
    }
}

TEST(lanesharingcodec, ba288_no_shipped_project_carries_a_key_and_the_four_leg_compiles_unchanged) {
    for (const auto& entry : std::filesystem::directory_iterator(test::root() / "data/projects")) {
        if (entry.path().extension() != ".json") continue;
        if (entry.path().filename() == "motorcycle-lab.traffic.json") continue; // D751: the one lab that carries them (BA300)
        std::ifstream file(entry.path()); Json project; file >> project;
        const auto text = project.dump();
        // D841: an owned copy of the default carries LC2013's keys (90); D861: actuated phases (91, 92). The lane-sharing keys are checked below.
        CHECK(project.value("schemaVersion", 0) < 89 || text.find("speedGainEagerness") != std::string::npos || text.find("\"actuation\"") != std::string::npos);
        for (const auto* key : {"filterBelowSpeed", "filterStartGap", "desiredLateralPosition"})
            CHECK(text.find(key) == std::string::npos);
    }
    std::ifstream file(test::root() / "data/projects/four-leg-signalised.traffic.json");
    Json project; file >> project;
    const auto scenario = compileDocument(parseDocument(project), test::root() / "data").scenario;
    for (const auto& b : scenario.behaviours) CHECK(!hasLaneSharing(b.lateral.sharing));
}
