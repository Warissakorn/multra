#pragma once
#include "object_tab_context.hpp"
#include "properties_section.hpp"
#include <QWidget>
#include <functional>
#include <string>
#include <vector>

class QAction;
class QComboBox;
class QFormLayout;
class QLabel;
namespace multra {
// D695 (DRIVING_BEHAVIOUR §9, M3.3.2c): the road behaviour type in Properties. Apply assigns it to every
// selected Link and Connector in one step -- the one property edit that acts on the selection -- and
// the line below lists each vehicle type's effective behaviour by the compiler's precedence. Both need
// project-owned behaviours and vehicle types; with external catalogs the page says so instead.
class RoadBehaviourPanel final : public QWidget {
public:
    // Rows are built with `row`, the window's labelled field (its label column and translation).
    RoadBehaviourPanel(QWidget* parent, ObjectTabContext, std::function<void(QFormLayout*, const std::string&, QWidget*)> row);
    void refresh();
    PropertiesSection* section() const { return section_; }
    // The selected Links and Connectors, in selection order.
    std::vector<std::string> selectedRoads() const;
private:
    ObjectTabContext context_;
    PropertiesSection* section_{};
    QAction* apply_{};
    QComboBox* type_{};
    QLabel* effective_{};
};
}
