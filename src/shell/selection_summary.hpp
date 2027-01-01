#pragma once
#include "object_tab_context.hpp"
#include "properties_page.hpp"
#include <QString>
#include <QWidget>
#include <string>

class QLabel;
class QLineEdit;
namespace multra {
// D692 (EDITOR_WORKFLOW): the block above the Properties pages -- the selected object's No. (read only)
// and Name, and the summary line every page writes through PropertiesHooks::selectionInfo. Name applies
// to a Link, a Connector or a signal head alike (Vissim's Name sits beside No. on every object dialog);
// a changed name is one History step, an unchanged one none.
class SelectionSummary final : public QWidget {
public:
    // Rows are built with `row`, the window's labelled field (its label column and translation).
    SelectionSummary(QWidget* parent, ObjectTabContext, std::function<void(QFormLayout*, const std::string&, QWidget*)> row);
    void refresh();
    void setInfo(const QString&);
    // D863: No. and Name only while an object is selected.
    void showObject(bool);
    // The fields in focus order, for the window's tab chain.
    QLineEdit* idField() const { return id_; }
    QLineEdit* nameField() const { return name_; }
    // The selected object's name: the context's last selected Link, Connector or signal head; empty otherwise.
    std::string shownName() const;
private:
    ObjectTabContext context_;
    QLineEdit *id_{}, *name_{};
    QLabel* info_{};
};
}
