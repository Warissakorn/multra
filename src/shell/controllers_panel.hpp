#pragma once
#include "object_tab_panel.hpp"
#include <functional>
#include <string>
#include <vector>

namespace multra {
// D699 (EDITOR_WORKFLOW, M2.7b): the Signal controllers object tab -- its table (each controller's id,
// name, cycle, offset and groups, then any legacy program an older file still carries), Add/Edit/Delete,
// the controller dialog (controllers_panel_dialog.cpp) and the legacy program dialog. Each commits as one
// History step through the context; Delete is the window's confirmed delete, shared by every demand tab.
class ControllersPanel final : public ObjectTabPanel {
public:
    ControllersPanel(QWidget* parent, ObjectTabContext, std::function<void(const std::vector<std::string>& ids)> remove);
    void translate();
    // Rebuilds the rows, keeping the selected row.
    void refresh();
    // Opens the row's dialog: a legacy program's when `id` names one, else a controller's (new when empty).
    void edit(const std::string& id);
    // The controller dialog; the id committed, or empty when cancelled. Also the Signal head dialog's
    // "new controller". The committed controller is selected and shown.
    std::string editController(const std::string& id = {});
    void editProgram(const std::string& id); // legacy programs only
private:
    std::function<void(const std::vector<std::string>&)> remove_;
};
}
