#pragma once
#include "object_tab_panel.hpp"
#include <functional>
#include <string>
#include <vector>

namespace multra {
// D698 (EDITOR_WORKFLOW, M2.4): the Routing decisions object tab -- its table (id, name, and the flows
// with where the decision sits, its intervals and the inputs it feeds), Add/Edit/Delete and the decision
// dialog (decisions_panel_dialog.cpp). A decision commits as one History step through the context; Delete
// asks first (deleteEachAsked).
class DecisionsPanel final : public ObjectTabPanel {
public:
    DecisionsPanel(QWidget* parent, ObjectTabContext);
    void translate();
    // Rebuilds the rows, keeping the selected decision's row.
    void refresh();
    // The dialog: a new decision when `id` is empty. Its decision is selected and shown when committed.
    void edit(const std::string& id);
private:
    std::vector<TableRow> tableRows() const;
};
}
