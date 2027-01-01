#pragma once
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include "properties_section.hpp"
#include <QWidget>
#include <functional>
#include <string>

class QLabel;
class QToolButton;
namespace multra {
// D863: Properties of a signal head or a detector -- where it stands, and the signal it shows or the phases it calls. Both
// are read here and changed in the object's own dialog, which `edit` opens.
class PlacedObjectPanel final : public QWidget {
public:
    PlacedObjectPanel(QWidget* parent, ObjectTabContext, PropertiesHooks, std::function<void(const std::string& id)> edit);
    // Shows the selected head or detector and its kind as the selection's line; false when it is neither.
    bool refresh();
    PropertiesSection* place() const { return place_; }
    PropertiesSection* signal() const { return signal_; }
protected:
    void resizeEvent(QResizeEvent*) override;
private:
    bool showSelected();
    void fitRows(); // lays the two forms out again, once the event at hand is done
    bool fitting_{};
    ObjectTabContext context_;
    PropertiesHooks hooks_;
    PropertiesSection *place_{}, *signal_{};
    QLabel *lane_{}, *position_{}, *length_{}, *shows_{};
    QToolButton* edit_{};
};
}
