#pragma once
#include "object_tab_panel.hpp"
#include "../model/network/network.hpp"
#include <functional>
#include <optional>
#include <string>
#include <vector>

namespace multra {
// M4.1 A3 (SIGNAL_ACTUATION §11.1): the Detectors object tab and its dialog. A detector is a canvas object, so the
// rows and the canvas share one selection: a chosen row is handed to `select`, and refresh() follows the canvas
// back. A new detector's dialog ticks the phases the signal heads of its lane show; it can place one on every lane
// of the Link at the same distance from the end, each with its own lane's phases unless a tick was changed. Each commit is one Undo step.
struct DetectorsPanelHooks {
    std::function<void(const std::vector<std::string>& ids)> select; // on the canvas, framed
    std::function<void(double metres)> lengthUsed;                   // the length the tool offers next
};
class DetectorsPanel final : public ObjectTabPanel {
public:
    DetectorsPanel(QWidget* parent, ObjectTabContext, DetectorsPanelHooks);
    void translate();
    void refresh();
    // The dialog for an existing detector.
    void edit(const std::string& id);
    // The dialog for a new one, starting from this place (the tool's click).
    void place(const NetworkDetector&);
private:
    std::vector<TableRow> tableRows() const;
    void add();
    void open(NetworkDetector value, bool existing, bool placed); // placed: its position was chosen, not proposed
    void commit(const NetworkDetector&, const std::vector<struct PhaseRef>& phases, bool everyLane, bool existing, bool proposed);
    std::vector<std::string> namesOfPhases(const std::string& detectorId) const;
    DetectorsPanelHooks hooks_;
    bool syncing_{};
};
}
