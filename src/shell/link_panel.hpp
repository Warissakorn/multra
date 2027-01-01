#pragma once
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include "properties_section.hpp"
#include "../model/network/network.hpp"
#include <QWidget>
#include <functional>
#include <map>
#include <string>
#include <vector>

class QAction;
class QComboBox;
class QDoubleSpinBox;
class QLineEdit;
class QSpinBox;
namespace multra {
// D689: what the Link page needs from the window beyond the shared Properties hooks: a change to the
// drawing lanes is the window's to pass on (the canvas preview and the Default template's label).
struct LinkPanelHooks {
    std::function<void(int lanes, double width)> drawingLanesChanged; // on each change, not at construction
};
// D689 (EDITOR_WORKFLOW, AUTHORING_EXTENSIONS): the Link Properties page -- lane count and default
// width (which double as the next drawn Link's lanes), lane widths, boundary markings, geometry points,
// split, pocket and opposite, which edit the shown Link; and its Macro type and posted speed (D690), which
// edit every selected Link. Every edit is one History step through the context.
class LinkPanel final : public QWidget {
public:
    LinkPanel(QWidget* parent, ObjectTabContext, PropertiesHooks, LinkPanelHooks);
    // Shows the selected Link's lanes and markings, or clears them; also the selection summary.
    void refresh();
    // D863: the page's sections, which Properties sets among those a Link shares with a Connector.
    PropertiesSection *lanes() const { return lanes_; }
    PropertiesSection *type() const { return typeSection_; }
    PropertiesSection *geometry() const { return geometry_; }
    PropertiesSection *split() const { return splitSection_; }
    QWidget* markings() const { return markingRows_; } // rows for the shared display section
    // The Link the page shows: the context's last selected object, when it is a Link.
    const Link* shown() const;
    // The lanes a newly drawn Link gets (D433), and the creation dialog's way to set them.
    int laneCount() const;
    double defaultWidth() const;
    void setDrawingLanes(int lanes, double width);
private:
    void applyLanes();
    void applyMarkings();
    void buildTypeRows(QFormLayout*);
    void refreshTypeRows();
    std::vector<std::string> selectedLinks(const std::function<bool(const Link&)>& keep) const;
    // One History step on the shown Link; a split that makes a new Link selects it.
    void onShown(const std::string& key, const std::function<std::string(ProjectDocument&, const std::string&)>& edit);
    ObjectTabContext context_;
    PropertiesHooks hooks_;
    LinkPanelHooks linkHooks_;
    std::map<std::string, QAction*> actions_;
    QSpinBox* count_{};
    QDoubleSpinBox *width_{}, *pointStation_{}, *split_{}, *gap_{};
    QLineEdit *widths_{}, *markings_{}, *speed_{};
    QComboBox* type_{};
    PropertiesSection *lanes_{}, *typeSection_{}, *geometry_{}, *splitSection_{};
    QWidget* markingRows_{};
};
}
