#pragma once
// UI_GEOMETRY D705: the dialog sweep's own project, built at run time from `macro-four-step` with the editor's
// commands and saved where the sweep can open it. It holds what no shipped project has, so the sweep reaches
// their dialogs: a speed decision and a reduced speed area, an OD matrix naming a mode (so the project owns its
// modes), two Nodes with no detail and no number, and a Street segment a zone connector can name. Every value
// is a placeholder for layout checks, not a study (PRINCIPLES rule 4); nothing is shipped or run.
#include "../src/commands/catalog_commands.hpp"
#include "../src/commands/demand_commands.hpp"
#include "../src/commands/history.hpp"
#include "../src/commands/node_commands.hpp"
#include "../src/commands/street_segment_commands.hpp"
#include "../src/commands/zone_commands.hpp"
#include "../src/project/document.hpp"
#include "../src/project/mode_codec.hpp"
#include <nlohmann/json.hpp>
#include <filesystem>
#include <fstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace multra::uiSweep {
inline void writeFixture(const std::filesystem::path& data, const std::filesystem::path& out) {
    std::ifstream in(data / "projects" / "macro-four-step.traffic.json");
    if (!in) throw std::runtime_error("Sweep fixture: cannot read macro-four-step");
    History history; history.reset(parseDocument(nlohmann::json::parse(in)));
    const auto modes = modesOf(resolveModes(history.document().definition.value(), data));
    if (modes.empty()) throw std::runtime_error("Sweep fixture: no installed mode");
    const bool changed = history.execute("uiSweepFixture", [&](ProjectDocument& d) {
        const auto link = d.network.links.front().id;
        putSpeedDecision(d, {"", "Sweep speed decision", link, 10, {{"car", 30, 40}}});
        putReducedSpeedArea(d, {"", "Sweep reduced speed area", link, 20, 40, {}, std::nullopt, {{"car", 20, 30}}});
        OdMatrix matrix{"", 0, 3600, "", {}, {}};
        for (const auto& z : d.zones.zones) matrix.zoneIds.push_back(z.id);
        matrix.cells.assign(matrix.zoneIds.size(), std::vector<double>(matrix.zoneIds.size(), 10));
        matrix.modeId = modes.front().id;
        putOdMatrix(d, matrix);
        ownModesWhenNamed(d, modes);
        // Far from the drawing, so neither Node holds detail: Edit coarse, Merge and Number apply.
        putNode(d, {"", "Sweep node A", {{5000, 5000}, {5040, 5000}, {5040, 5040}, {5000, 5040}}, false});
        putNode(d, {"", "Sweep node B", {{5100, 5000}, {5140, 5000}, {5140, 5040}, {5100, 5040}}, false});
        putCrossSection(d, {"sweep-1x1", "Sweep cross section", 2, 1, 1, 3.5, {}, 0, std::nullopt, "UI sweep placeholder", 50}, {});
        putStreetSegment(d, {"", "Sweep street segment", {{6000, 6000}, {6300, 6000}}, std::string("sweep-1x1"), 0, {}, {}});
    });
    if (!changed) throw std::runtime_error("Sweep fixture: the commands changed nothing");
    std::ofstream file(out, std::ios::binary);
    file << documentJson(history.document()).dump(2) << "\n";
    if (!file) throw std::runtime_error("Sweep fixture: cannot write " + out.string());
}
}
