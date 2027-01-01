#pragma once
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include "properties_section.hpp"
#include <QString>
#include <QWidget>
#include <functional>
#include <map>
#include <string>

class QAction;
class QDoubleSpinBox;
namespace multra {
// D691: what the Background page needs from the window beyond the shared Properties hooks: which image
// file to import (the window's file dialog; empty when cancelled), and what to do once one is in (fit
// the canvas to it).
struct BackgroundPanelHooks {
    std::function<QString()> chooseFile;
    std::function<void()> imported;
};
// D691 (NETWORK_EDITOR): the Background image Properties page -- Import, placement (x, y, metres per
// pixel, rotation, opacity), Apply and Remove. Each is one History step through the context. An image
// over 24 MiB or 32 megapixels, or one Qt cannot read, is refused (EDIT_BACKGROUND_INVALID); it is
// stored re-encoded as PNG.
class BackgroundPanel final : public QWidget {
public:
    BackgroundPanel(QWidget* parent, ObjectTabContext, PropertiesHooks, BackgroundPanelHooks);
    // Shows the document's placement.
    void refresh();
    // Imports `file` as the background, replacing any image and its placement; false when refused.
    bool import(const QString& file);
    PropertiesSection* section() const { return section_; }
private:
    ObjectTabContext context_;
    PropertiesHooks hooks_;
    BackgroundPanelHooks backgroundHooks_;
    std::map<std::string, QAction*> actions_;
    PropertiesSection* section_{};
    QDoubleSpinBox *x_{}, *y_{}, *scale_{}, *angle_{}, *opacity_{};
};
}
