#pragma once
#include "object_tab_panel.hpp"
#include <functional>
#include <string>
#include <vector>

namespace multra {
// D696: what the Routes tab needs from the window beyond the context: the confirmed delete it shares with
// the other demand tabs (deleteDemand), and what a change of row means outside the tab -- the window
// clears the Inputs row, highlights the route and, given `canvas`, selects those objects on the canvas
// (empty when no row is chosen or the route names nothing the canvas selects).
struct RoutesPanelHooks {
    std::function<void(const std::string& id)> remove;
    std::function<void(const std::vector<std::string>& canvas, bool chosen)> rowChanged;
};
// D696 (EDITOR_WORKFLOW): the Routes object tab -- its table (id, authored Links and Connectors, compiled
// length), Add/Edit/Delete and the route dialog. A route commits as one History step through the context.
class RoutesPanel final : public ObjectTabPanel {
public:
    RoutesPanel(QWidget* parent, ObjectTabContext, RoutesPanelHooks);
    void translate();
    // Rebuilds the rows, keeping the selected route's row.
    void refresh();
    // The dialog: a new route when `id` is empty. Its route is selected and shown when committed.
    void edit(const std::string& id);
    std::string selected() const;
private:
    RoutesPanelHooks hooks_;
};
}
