#pragma once
#include <QString>
#include <QWidget>
#include <functional>
#include <string>

class QAction;
class QFormLayout;
class QVBoxLayout;
namespace multra {
class SectionHeader;
// D863 (EDITOR_WORKFLOW): one heading of Properties and what folds under it. The heading shows the section's main value at
// its right, so a folded one still answers the usual question. It stays folded or open as it was left while the program runs.
class PropertiesSection final : public QWidget {
public:
    // `key` names the title's text and the section's checkable action; `text` is the window's translation.
    PropertiesSection(QWidget* parent, std::function<QString(const std::string&)> text, const std::string& key, bool open);
    QFormLayout* form() const { return form_; }
    QVBoxLayout* body() const { return body_; }
    // Before each refresh of the section: its title in the language on show, and its value (empty: none).
    void setValue(const QString& value) { setValue(key_, value); }
    void setValue(const std::string& titleKey, const QString& value); // a title for the state on show
    void setOpen(bool);
private:
    std::function<QString(const std::string&)> text_;
    std::string key_;
    QAction* open_{};
    SectionHeader* header_{};
    QWidget* host_{};
    QVBoxLayout* body_{};
    QFormLayout* form_{};
};
}
