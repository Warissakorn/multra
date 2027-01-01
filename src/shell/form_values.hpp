#pragma once
#include <QString>
#include <QDialog>
#include <algorithm>
#include <functional>
#include <vector>
class QDialogButtonBox;
class QDoubleSpinBox;
class QLineEdit;
namespace multra {
class FormDialog : public QDialog {
public:
    using QDialog::QDialog;
    void setValidation(std::function<bool()> validate){validate_=std::move(validate);}
    void accept() override {if(!validate_||validate_())QDialog::accept();}
    // D896: Esc and the window's own close ask first when this says no; the Cancel button is the author's answer already.
    void setLeave(std::function<bool()> leave){leave_=std::move(leave);}
protected:
    void keyPressEvent(QKeyEvent*) override;
    void closeEvent(QCloseEvent*) override;
private:
    std::function<bool()> leave_;
    std::function<bool()> validate_;
};
// Display rounded numbers without rewriting untouched source precision or out-of-display-range values.
std::function<void()> preserveFormDraft(QWidget*);
void setFormNumber(QDoubleSpinBox*,double);
double formNumber(const QDoubleSpinBox*);
// `next` in the order `before` had it, what is new last: a dialog lists types in the catalog's order, not the file's (D893).
template <class T, class Key> void keepOrder(const std::vector<T>& before, std::vector<T>& next, Key key) {
    const auto place = [&](const T& x) { return std::find_if(before.begin(), before.end(), [&](const T& y) { return key(y) == key(x); }) - before.begin(); };
    std::stable_sort(next.begin(), next.end(), [&](const T& a, const T& b) { return place(a) < place(b); });
}
// A name field in a table cell: a name longer than it shows its start, and whole as its tooltip (D893).
void showNameStart(QLineEdit*);
// Commit while the dialog still owns its inputs. A failed validation leaves the form open and editable.
void validateDialog(FormDialog&,QDialogButtonBox*,const std::function<void()>& commit,
                    const std::function<QString(const char*)>& text);
}
