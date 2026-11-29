#include "editor_interaction.hpp"
#include "editor_window.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "behaviour_library_dialog.hpp"
#include "../commands/behaviour_commands.hpp"
#include "../commands/demand_commands.hpp"
#include "../editor/canvas.hpp"
#include "../project/behaviour_library.hpp"
#include "../project/demand_catalog.hpp"
#include <QComboBox>
#include <QFormLayout>
#include <QLabel>
#include <QSignalBlocker>
#include <QStringList>
#include <QToolButton>
#include <QVBoxLayout>
#include <algorithm>
namespace multra {
// M3.3.2c (D128, DRIVING_BEHAVIOUR.md §9): the library dialog. The road assignment is RoadBehaviourPanel (D695).
void EditorWindow::openBehaviourLibrary() {
    auto staged = history_.document();
    try {
        // The library needs project-owned behaviours and vehicle types. Capturing them is part of
        // the same transaction: Cancel leaves ownership exactly as it was, one Undo restores it.
        auto& def = demand(staged);
        if (def.externalBehaviours || def.externalVehicleTypes) {
            auto catalog = resolveDemandCatalog(def, data_);
            if (def.externalVehicleTypes) { def.vehicleTypes = catalog.vehicleTypes; def.vehicleTypeNames = catalog.vehicleTypeNames; }
            if (def.externalBehaviours) def.behaviours = catalog.behaviours;
            def.externalVehicleTypes = false; def.externalBehaviours = false;
        }
    } catch (const std::exception& e) { showError(e); return; }
    const auto captured = staged;
    const CatalogText tr = [this](const char* key) { return text(key); };
    // No library edit: no revision, and catalogs a project does not own yet stay external.
    if (!editBehaviourLibrary(this, staged, tr) || staged == captured) return;
    execute("editorBehaviourLibrary", [&](auto& d) { d.network = staged.network; d.definition = staged.definition; });
}
}
