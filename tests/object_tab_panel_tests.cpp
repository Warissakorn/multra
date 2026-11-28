#include "fake_object_tab_context.hpp"
#include "../src/shell/counters_panel.hpp"
#include "../src/project/document.hpp"
#include <nlohmann/json.hpp>
#include <QApplication>
#include <QTableWidget>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace multra;
// D685: an object tab's panel built over FakeObjectTabContext, with no EditorWindow. The Queue counters
// tab is the first: Add over the selected heads, refusal, the canvas-clear hub and Delete, each read
// through the panel's own table and actions and the History it commits to.
namespace {
void require(bool ok, const char* message) { if (!ok) { std::cerr << message << "\n"; throw std::runtime_error(message); } }
ProjectDocument fixture(const std::filesystem::path& data) {
    std::ifstream in(data / "projects/four-leg-signalised.traffic.json");
    require(in.good(), "Fixture missing");
    return parseDocument(nlohmann::json::parse(in));
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    try {
        require(argc > 1, "Expected data directory");
        const std::filesystem::path data(argv[1]);
        test::FakeObjectTabContext fake(fixture(data), data);
        require(fake.history.document().network.queueCounters.empty(), "The fixture already has a counter");
        std::vector<std::string> heads;
        for (const auto& h : fake.history.document().network.signalHeads) if (h.lane.linkId == "link-4") heads.push_back(h.id);
        require(heads.size() == 3, "The pocket does not have three heads");

        CountersPanel panel(nullptr, fake.context());
        fake.refresh = [&] { panel.refresh(); };
        panel.translate(); panel.refresh();
        auto* table = panel.table();
        require(table && table->rowCount() == 0, "An empty document listed a counter");
        require(table->horizontalHeaderItem(2)->text() == "editorCounterLines", "Headers are not the context's text");
        for (const auto* key : {"editorAddCounter", "editorEditCounter", "editorDeleteCounter"})
            require(fake.actions.count(key) == 1, "A panel action was not registered through the context");
        require(!fake.actions.at("editorAddCounter")->isEnabled(), "Add is enabled with nothing selected");

        // Add over the selected heads: one History step, the page shown, its row selected.
        fake.selection = heads; panel.refresh();
        require(fake.actions.at("editorAddCounter")->isEnabled(), "Add is disabled with heads selected");
        const auto before = fake.history.revision();
        fake.actions.at("editorAddCounter")->trigger();
        require(fake.history.revision() != before && fake.history.undoName() == "editorAddCounter", "Add was not one History step");
        const auto& counters = fake.history.document().network.queueCounters;
        require(counters.size() == 1 && counters.front().lines.size() == 3, "The counter does not hold the three heads");
        require(fake.shown.size() == 1 && fake.shown.front() == &panel, "Add did not show its page");
        require(table->rowCount() == 1 && panel.selected() == counters.front().id, "The new counter's row is not selected");
        require(fake.actions.at("editorDeleteCounter")->isEnabled(), "Delete is disabled with a row selected");

        // A refused command changes nothing and shows nothing. The forcing first: the context refuses.
        fake.refuse = true;
        const auto kept = fake.history.revision();
        fake.actions.at("editorAddCounter")->trigger();
        require(!fake.errors.empty(), "The context did not refuse");
        require(fake.history.revision() == kept && fake.shown.size() == 1, "A refused Add changed the document or the page");
        fake.refuse = false;

        // D522: the canvas-clear hub clears the tab's row.
        fake.hub.clear();
        require(panel.selected().empty(), "Clearing the canvas left the row selected");
        panel.selectRow(counters.front().id); panel.refresh();

        // Delete: one more History step, and the table follows.
        fake.actions.at("editorDeleteCounter")->trigger();
        require(fake.history.document().network.queueCounters.empty() && fake.history.undoName() == "editorDeleteCounter",
                "Delete was not one History step");
        require(table->rowCount() == 0, "The deleted counter is still listed");
        std::cout << "object tab panel tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "object tab panel tests failed: " << e.what() << "\n";
        return 1;
    }
}
