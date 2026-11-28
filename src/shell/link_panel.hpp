#pragma once
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include "../model/network/network.hpp"
#include <QWidget>
#include <functional>
#include <map>
#include <string>

class QAction;
class QDoubleSpinBox;
class QLineEdit;
class QSpinBox;
namespace multra {
// D689: what the Link page needs from the window beyond the shared Properties hooks. The Link type and
// posted-speed rows stay the window's (editor_link_types.cpp) and are placed in the form by it; a change
// to the drawing lanes is the window's to pass on (the canvas preview and the Default template's label).
struct LinkPanelHooks {
    std::function<void(QFormLayout*)> typeRows;
    std::function<void(int lanes, double width)> drawingLanesChanged; // on each change, not at construction
};
// D689 (EDITOR_WORKFLOW, AUTHORING_EXTENSIONS): the Link Properties page -- lane count and default
// width (which double as the next drawn Link's lanes), lane widths, boundary markings, geometry points,
// split, pocket and opposite. Every edit is one History step on the shown Link through the context.
class LinkPanel final : public QWidget {
public:
    LinkPanel(QWidget* parent, ObjectTabContext, PropertiesHooks, LinkPanelHooks);
    // Shows the selected Link's lanes and markings, or clears them; also the selection summary.
    void refresh();
    // The Link the page shows: the context's last selected object, when it is a Link.
    const Link* shown() const;
    // The lanes a newly drawn Link gets (D433), and the creation dialog's way to set them.
    int laneCount() const;
    double defaultWidth() const;
    void setDrawingLanes(int lanes, double width);
private:
    void applyLanes();
    void applyMarkings();
    // One History step on the shown Link; a split that makes a new Link selects it.
    void onShown(const std::string& key, const std::function<std::string(ProjectDocument&, const std::string&)>& edit);
    ObjectTabContext context_;
    PropertiesHooks hooks_;
    LinkPanelHooks linkHooks_;
    std::map<std::string, QAction*> actions_;
    QSpinBox* count_{};
    QDoubleSpinBox *width_{}, *pointStation_{}, *split_{}, *gap_{};
    QLineEdit *widths_{}, *markings_{};
};
}
