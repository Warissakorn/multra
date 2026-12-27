#pragma once
#include "object_tab_panel.hpp"
#include <string>
#include <utility>
#include <vector>

namespace multra {
using Choices = std::vector<std::pair<std::string, QString>>;
// S1.2 (D269, STUDY_PERIODS §6-§8), D521: the Modes object tab. Installed modes (data/modes/) are
// listed read-only; a project owning its modes adds, edits and deletes them, each one History step.
// The PCU column is derived (§7) and shows "—" when it is unknown.
class ModesPanel final : public ObjectTabPanel {
public:
    // `compositions`: the catalog's compositions the mode dialog offers (the window's list).
    ModesPanel(QWidget* parent, ObjectTabContext, std::function<Choices()> compositions);
    void translate();
    void refresh();
    void edit(const std::string& id); // empty: a new mode
private:
    std::function<Choices()> compositions_;
    std::vector<Mode> rows_; // as of tab_.revision
    struct { std::vector<Composition> compositions; std::vector<VehicleType> types; } catalog_; // what the PCU is derived from
};
// The modes the OD dialog offers: id and name (installed or owned).
Choices modeChoicesOf(const ProjectDocument&, const std::filesystem::path& data);
}
