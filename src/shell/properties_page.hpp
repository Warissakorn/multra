#pragma once
#include <QString>
#include <functional>
#include <string>

class QAction;
class QFormLayout;
class QLabel;
class QWidget;
namespace multra {
struct ObjectTabContext;
// D689: what a Properties page needs from the window beyond an object tab's context (D521). Building
// and translating form rows stays the window's (its label column, range hints and text registry), as
// does the canvas: a page names the object it shows by the context's selection.
struct PropertiesHooks {
    std::function<void(QFormLayout*, const std::string& key, QWidget* field)> row; // one labelled field, named by key
    std::function<void(QLabel*, const std::string& key)> translated;              // a label the window retranslates
    std::function<void(std::function<void()>)> validation;                        // re-run on every refresh and translation
    std::function<void(const std::string& id)> select;                             // the canvas selection, one object
    std::function<void(const QString&)> selectionInfo; // the shared length/lane summary under Properties
};
// The Properties pages' shared form: spacing, wrapping, eyebrow headings and action buttons.
QFormLayout* propertiesForm(QWidget* page);
void propertiesHeading(QFormLayout*, const PropertiesHooks&, const std::string& key);
QAction* propertiesButton(QFormLayout*, ObjectTabContext&, const std::string& key, const std::function<void()>& run);
// Shows or hides the whole row of a propertiesButton().
void showPropertiesButton(QAction*, bool shown);
}
