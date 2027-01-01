#pragma once
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include "properties_section.hpp"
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
// D693 (EDITOR_WORKFLOW): the display section of Properties -- the network's when nothing is selected, else the
// shown object's (D863). drivingSide is one step on change; the shown Link's or Connector's level and display type wait for
// Apply. Level and display type also give a newly drawn Link its appearance.
class AppearancePanel final : public QWidget {
public:
    AppearancePanel(QWidget* parent, ObjectTabContext, PropertiesHooks, AppearancePanelHooks);
    void refresh();
    void translate(); // the driving-side names
    PropertiesSection* section() const { return section_; }
    // What a newly drawn Link is given.
    int level() const;
    std::string displayType() const;
private:
    ObjectTabContext context_;
    PropertiesHooks hooks_;
    AppearancePanelHooks appearanceHooks_;
    PropertiesSection* section_{};
    QWidget* divider_{};
    QAction* apply_{};
    QComboBox *side_{}, *level_{}, *display_{};
};
}
