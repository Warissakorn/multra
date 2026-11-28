#pragma once
#include "object_tab_context.hpp"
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
// D688: what the Connector Properties page needs from the window beyond an object tab's context.
// Building and translating form rows stays the window's (its label column, range hints and text
// registry), as does the canvas: the page names the connector it shows by the context's selection.
struct ConnectorPanelHooks {
    std::function<void(QFormLayout*, const std::string& key, QWidget* field)> row; // one labelled field, named by key
    std::function<void(QLabel*, const std::string& key)> translated;              // a label the window retranslates
    std::function<void(std::function<void()>)> validation;                        // re-run on every refresh and translation
    std::function<void(const std::string& id)> select;                             // the canvas selection, one object
    std::function<std::string()> hintKey;        // the canvas's connector gesture, as the hint's text key
    std::function<void(const QString&)> selectionInfo; // the shared length/lane summary under Properties
};
// D688 (EDITOR_WORKFLOW, NETWORK_EDITOR_CONNECTORS): the Connector Properties page -- attachments,
// counts and stations that double as the creation form, intermediate points, the Lanes fields and the
// lane-change side. Every edit is one History step through the context.
class ConnectorPanel final : public QWidget {
public:
    ConnectorPanel(QWidget* parent, ObjectTabContext, ConnectorPanelHooks);
    // Shows the selected connector, or the empty creation form; also the hint and selection summary.
    void refresh();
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
    QAction* action(const std::string& key, const std::function<void()>& run);
    ObjectTabContext context_;
    ConnectorPanelHooks hooks_;
    std::map<std::string, QAction*> actions_;
    QComboBox *object_{}, *from_{}, *to_{}, *laneSide_{};
    QSpinBox *fromCount_{}, *toCount_{}, *points_{};
    QDoubleSpinBox *fromPosition_{}, *toPosition_{};
    QLineEdit *widths_{}, *markings_{};
    QLabel* hint_{};
};
}
