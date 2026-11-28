#pragma once
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include "../model/network/display.hpp"
#include <QWidget>
#include <functional>
#include <string>

class QAction;
class QComboBox;
namespace multra {
// D693: what the appearance section needs from the window beyond the shared Properties hooks: the
// installed display catalog (levels and display types), and the language its names are read in.
struct AppearancePanelHooks {
    std::function<const DisplayCatalog&()> catalog;
    std::function<std::string()> language;
};
// D693 (EDITOR_WORKFLOW): the collapsible Network and appearance section above the Properties pages.
// drivingSide is one step on change; the shown Link's or Connector's level and display type wait for
// Apply. Level and display type also give a newly drawn Link its appearance.
class AppearancePanel final : public QWidget {
public:
    AppearancePanel(QWidget* parent, ObjectTabContext, PropertiesHooks, AppearancePanelHooks);
    void refresh();
    void translate(); // the driving-side names
    // What a newly drawn Link is given.
    int level() const;
    std::string displayType() const;
private:
    ObjectTabContext context_;
    PropertiesHooks hooks_;
    AppearancePanelHooks appearanceHooks_;
    QAction* apply_{};
    QComboBox *side_{}, *level_{}, *display_{};
};
}
