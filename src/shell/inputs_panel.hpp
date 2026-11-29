#pragma once
#include "object_tab_panel.hpp"
#include <functional>
#include <string>

class QToolBar;
namespace multra {
// D697: what the Inputs tab needs from the window beyond the context: the confirmed delete it shares with
// the other demand tabs (deleteDemand), and what a change of row means outside the tab -- the window
// clears the Routes row and highlights the route the input feeds.
struct InputsPanelHooks {
    std::function<void(const std::string& id)> remove;
    std::function<void(bool chosen)> rowChanged;
};
// D697 (EDITOR_WORKFLOW, M2.2): the Inputs object tab -- its table (id, the route, decision or Link it
// enters on, and the volume with its per-lane split and period), Add/Edit/Delete and the vehicle input
// dialog. An input commits as one History step through the context.
class InputsPanel final : public ObjectTabPanel {
public:
    InputsPanel(QWidget* parent, ObjectTabContext, InputsPanelHooks);
    void translate();
    // Rebuilds the rows, keeping the selected input's row.
    void refresh();
    // The dialog (inputs_panel_dialog.cpp): a new input when `id` is empty, opened on `route` or, with no
    // route, on following the network from `link`. Its input is selected and shown when committed.
    void edit(const std::string& id, const std::string& route = {}, const std::string& link = {});
    std::string selected() const;
    // The tab's toolbar, where the window adds Preview, Catalog and the behaviour library.
    QToolBar* toolbar() const { return bar_; }
private:
    InputsPanelHooks hooks_;
    QToolBar* bar_{};
};
}
