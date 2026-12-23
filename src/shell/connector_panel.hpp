#pragma once
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include "properties_section.hpp"
#include "../model/network/network.hpp"
#include <QWidget>
#include <functional>
#include <map>
#include <string>

class QAction;
class QComboBox;
class QDoubleSpinBox;
class QFormLayout;
class QLabel;
class QLineEdit;
class QSpinBox;
namespace multra {
// D688 (EDITOR_WORKFLOW, NETWORK_EDITOR_CONNECTORS): the Connector Properties page -- attachments,
// counts and stations that double as the creation form, intermediate points, the Lanes fields and the
// lane-change side. Every edit is one History step through the context. Beyond the shared Properties
// hooks (D689) it asks the window for one thing: the canvas's connector gesture, as the hint's text key.
class ConnectorPanel final : public QWidget {
public:
    ConnectorPanel(QWidget* parent, ObjectTabContext, PropertiesHooks, std::function<std::string()> hintKey);
    // Shows the selected connector, or the empty creation form; also the hint and selection summary.
    void refresh();
    // D863: the page's sections, and the actions and help below them.
    PropertiesSection* attachments() const { return attachments_; }
    PropertiesSection* shape() const { return shape_; }
    QWidget* commands() const { return commands_; }
    void updateHint();
    // One History step that adds lanes `from` to `to`, clamped to the lanes each Link has from there;
    // the new connector becomes the selection.
    void create(const LaneReference& from, const LaneReference& to);
    // The canvas picked a source lane: it fills the From fields and starts the counts at one lane.
    void pickSource(const LaneReference& lane);
    // The connector the page shows: the context's last selected object, when it is a connector.
    const Connector* shown() const;
private:
    void refreshRanges();
    LaneReference positioned(bool outgoing) const;
    ObjectTabContext context_;
    PropertiesHooks hooks_;
    std::function<std::string()> hintKey_;
    std::map<std::string, QAction*> actions_;
    QComboBox *object_{}, *from_{}, *to_{}, *laneSide_{};
    QSpinBox *fromCount_{}, *toCount_{}, *points_{};
    QDoubleSpinBox *fromPosition_{}, *toPosition_{};
    QLineEdit *widths_{}, *markings_{};
    QLabel* hint_{};
    PropertiesSection *attachments_{}, *shape_{};
    QWidget* commands_{};
    QFormLayout* laneForm_{};
};
}
