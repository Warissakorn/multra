#include "cell_fields.hpp"
#include <QHeaderView>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPointer>
#include <QTableView>
#include <QPersistentModelIndex>
#include <QVariant>
#include <vector>
#include <algorithm>

namespace multra {
namespace {
// The view's state is protected; named through a subclass, a pointer to it is not.
struct ViewState : QAbstractItemView {
    static bool editing(const QAbstractItemView* view) { return (view->*(&ViewState::state))()==EditingState; }
};
// The widget a table holds on one of its cells (its viewport's direct child), the table and the cell.
struct Cell { QTableView* table{}; QWidget* field{}; QModelIndex index; };
Cell onCell(QWidget* widget) {
    for(auto* at=widget;at && !at->isWindow();at=at->parentWidget()) {
        auto* viewport=at->parentWidget();if(!viewport)break;
        auto* table=qobject_cast<QTableView*>(viewport->parentWidget());
        if(!table || viewport!=table->viewport())continue;
        auto* model=table->model();if(!model)return {};
        // D681: a widget set on a cell names its own cell. Where it sits names it once the table lays it out; a row
        // just added (junction lanes) is found by the table's record. A delegate's editor goes by where it sits.
        // Each widget remembers its cell from the last full look, a persistent index that follows rows added above it;
        // one look records every widget's cell, so a grid of n cells costs one pass, not one per widget.
        const auto known=at->property("editorCellIndex").value<QPersistentModelIndex>();
        if(known.isValid() && known.model()==model && table->indexWidget(known)==at)return {table,at,known};
        QModelIndex index=table->indexAt(at->geometry().center());
        if(!index.isValid() || table->indexWidget(index)!=at) {
            const auto root=table->rootIndex();QModelIndex found;
            for(int r=0;r<model->rowCount(root);++r)
                for(int c=0;c<model->columnCount(root);++c) {
                    const auto cell=model->index(r,c,root);
                    if(auto* held=table->indexWidget(cell)) {
                        held->setProperty("editorCellIndex",QVariant::fromValue(QPersistentModelIndex(cell)));
                        if(held==at)found=cell;
                    }
                }
            if(found.isValid())return {table,at,found};
        }
        return {table,at,index};
    }
    return {};
}
bool isField(const QWidget* widget) {
    return qobject_cast<const QLineEdit*>(widget) || qobject_cast<const QComboBox*>(widget) || qobject_cast<const QAbstractSpinBox*>(widget);
}
// A field set on a cell, edited the Excel way: not a delegate's editor, which Qt opens and closes itself.
Cell fieldOf(QWidget* widget) {
    const auto cell=onCell(widget);
    if(!cell.field || !isField(cell.field) || cell.table->focusPolicy()==Qt::NoFocus)return {};
    if(!cell.index.isValid() || cell.table->indexWidget(cell.index)!=cell.field)return {};
    if(ViewState::editing(cell.table) && cell.index==cell.table->currentIndex())return {};
    return cell;
}
bool moving=false; // the view focuses a cell's widget when its current cell moves
void makeCurrent(const Cell& cell) {
    if(!moving && cell.index.isValid() && cell.index!=cell.table->currentIndex()){moving=true;cell.table->setCurrentIndex(cell.index);moving=false;}
}
// The properties Esc restores, in order: a typed list's item, then its text.
std::vector<const char*> valuesOf(const QWidget* field) {
    if(auto* combo=qobject_cast<const QComboBox*>(field))return combo->isEditable()?std::vector<const char*>{"currentIndex","currentText"}:std::vector<const char*>{"currentIndex"};
    if(qobject_cast<const QLineEdit*>(field))return {"text"};
    for(const char* name:{"value","dateTime"})if(field->metaObject()->indexOfProperty(name)>=0)return {name};
    return {};
}
QPointer<QWidget> editing; // the field the user asked to edit
std::vector<QVariant> original; // its value when the edit began
bool inside(const QWidget* widget) { return editing && (widget==editing || editing->isAncestorOf(widget)); }
void select(const Cell& cell,Qt::FocusReason reason) {
    editing=nullptr;makeCurrent(cell);cell.table->setFocus(reason);
}
void begin(const Cell& cell,bool replace) {
    editing=cell.field;
    original.clear();for(const char* name:valuesOf(cell.field))original.push_back(cell.field->property(name));
    cell.field->setFocus(Qt::OtherFocusReason);
    // D778: a list you can also type in (Procedures' inputs) is edited as text, the list a press away.
    if(auto* combo=qobject_cast<QComboBox*>(cell.field);combo&&!combo->isEditable()){if(!replace)combo->showPopup();return;}
    auto* edit=qobject_cast<QLineEdit*>(cell.field);if(!edit)edit=cell.field->findChild<QLineEdit*>();
    if(edit){if(replace)edit->selectAll();else edit->end(false);}
}
// A double click, Alt+Down or F4: the field as editor, a list opened.
void open(const Cell& cell) {
    begin(cell,true);if(auto* combo=qobject_cast<QComboBox*>(cell.field))combo->showPopup();
}
void finish(const Cell& cell,bool restore) {
    if(restore) {
        const auto names=valuesOf(cell.field);
        for(std::size_t i=0;i<names.size()&&i<original.size();++i)cell.field->setProperty(names[i],original[i]);
    }
    select(cell,Qt::OtherFocusReason);
}
}
bool CellFields::eventFilter(QObject* object,QEvent* event) {
    auto* widget=qobject_cast<QWidget*>(object);if(!widget)return false;
    switch(event->type()) {
    case QEvent::FocusIn: {
        if(inside(widget))return false;
        const auto cell=fieldOf(widget);if(!cell.field){makeCurrent(onCell(widget));return false;}
        select(cell,static_cast<QFocusEvent*>(event)->reason());return true;
    }
    case QEvent::MouseButtonPress: case QEvent::MouseButtonRelease: {
        if(inside(widget))return false;
        const auto cell=fieldOf(widget);
        if(!cell.field){if(event->type()==QEvent::MouseButtonPress)makeCurrent(onCell(widget));return false;}
        if(event->type()==QEvent::MouseButtonPress)select(cell,Qt::MouseFocusReason);
        return true;
    }
    case QEvent::MouseMove: {
        // Owner on package 162: "การชี้ทำให้ตารางเข้าสู่สถานะเลือก". QAbstractItemView::mouseMoveEvent calls edit() for
        // the cell under the pointer, and edit() focuses a cell's widget whatever the trigger: the pointer over the
        // view's own pixels beside a field (a grid line, the cell's edge) made that field current. Over a cell with a
        // field the view has nothing else to do on a move without a button, so the move stops here.
        const auto* move=static_cast<QMouseEvent*>(event);
        if(move->buttons()!=Qt::NoButton)return false;
        auto* table=widget->parentWidget()?qobject_cast<QTableView*>(widget->parentWidget()):nullptr;
        if(!table || widget!=table->viewport())return false;
        return fieldOf(table->indexWidget(table->indexAt(move->position().toPoint()))).field!=nullptr;
    }
    case QEvent::MouseButtonDblClick: {
        if(inside(widget))return false;
        const auto cell=fieldOf(widget);if(!cell.field)return false;
        open(cell);return true;
    }
    case QEvent::KeyPress: {
        const auto* key=static_cast<QKeyEvent*>(event);
        if(inside(widget)) {
            // Enter keeps the value, Esc restores it; neither reaches the dialog's buttons.
            const bool escape=key->key()==Qt::Key_Escape,enter=key->key()==Qt::Key_Return||key->key()==Qt::Key_Enter;
            if(!escape && !enter)return false;
            const auto cell=fieldOf(editing);if(!cell.field)return false;
            finish(cell,escape);return true;
        }
        auto* table=qobject_cast<QTableView*>(widget);if(!table)return false;
        const auto cell=fieldOf(table->indexWidget(table->currentIndex()));if(!cell.field)return false;
        if(key->key()==Qt::Key_F2){begin(cell,false);return true;}
        // Excel opens a cell's list with Alt+Down; F4 alone is Windows' key for a list (Alt+F4 still closes the window).
        if(qobject_cast<QComboBox*>(cell.field)&&((key->key()==Qt::Key_Down&&(key->modifiers()&Qt::AltModifier))||(key->key()==Qt::Key_F4&&key->modifiers()==Qt::NoModifier))){open(cell);return true;}
        const auto text=key->text();
        if(text.isEmpty() || !text.at(0).isPrint() || (key->modifiers()&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier)))return false;
        begin(cell,true); // typing replaces the value, as in Excel
        QKeyEvent typed(QEvent::KeyPress,key->key(),key->modifiers(),text,key->isAutoRepeat(),key->count());
        QApplication::sendEvent(QApplication::focusWidget()?QApplication::focusWidget():cell.field,&typed);
        return true;
    }
    case QEvent::Show: case QEvent::FontChange: {
        // D683: a field set on a cell widens its column to the field's width, rather than run past its cell.
        if(!isField(widget))return false;
        const auto cell=onCell(widget);
        if(cell.field!=widget || !cell.index.isValid() || cell.table->indexWidget(cell.index)!=widget)return false;
        const int need=fieldMinimumWidth(widget)+(cell.table->showGrid()?1:0); // the grid line is not the cell's
        auto* header=cell.table->horizontalHeader();
        // A Stretch column ignores setColumnWidth; its floor is the header's minimum section size, so a
        // neighbour that fills the table (Thai headers on Windows) cannot squeeze it past the field.
        if(header->sectionResizeMode(cell.index.column())==QHeaderView::Stretch) {
            if(header->minimumSectionSize()<need)header->setMinimumSectionSize(need);
        } else if(cell.table->columnWidth(cell.index.column())<need)cell.table->setColumnWidth(cell.index.column(),need);
        return false;
    }
    default: return false;
    }
}
QString cellFieldStyle() {
    return QStringLiteral(R"(
        /* F8 (owner, 2026-11-26): a cell's editor fills its cell (table_grid.cpp): not a pinned 24 px field. */
        QLineEdit[cellEditor="true"], QLineEdit[cellEditor="true"]:focus, QAbstractSpinBox[cellEditor="true"], QAbstractSpinBox[cellEditor="true"]:focus { min-height: 0; max-height: 9999px; margin: 0; padding: 0 @space1px; border: 1px solid palette(highlight); border-radius: 0; }
        /* D683: a field set on a cell (a combo, spin box or line edit in a table) fills its cell too, as the
           editor does: the 24 px field rule made a combo 1 px taller than a 23 px row and left 4 px under a spin box. */
        QTableView QComboBox, QTableView QAbstractSpinBox, QTableView QLineEdit { min-height: 0; max-height: 9999px; border-radius: 0; }
        QTableView QComboBox:focus, QTableView QAbstractSpinBox:focus, QTableView QLineEdit:focus { min-height: 0; max-height: 9999px; }
        /* D765 (owner on package 159: "แบบ Excel"): a field set on a cell reads as the cell's value, Excel-like -- no frame,
           arrow or step buttons, and the pointer over it changes nothing; a double click, F2 or typing (D770) makes it the editor, with
           the focus frame, and leaving it keeps the value. An invalid value keeps its red frame. */
        QTableView QLineEdit, QTableView QComboBox, QTableView QAbstractSpinBox,
        QTableView QLineEdit:hover:!focus, QTableView QComboBox:hover:!focus, QTableView QAbstractSpinBox:hover:!focus { border: 1px solid transparent; background: transparent; }
        QTableView QComboBox::drop-down:!focus { width: 0; border: 0; }
        QTableView QComboBox::down-arrow:!focus { image: none; width: 0; }
        QTableView QAbstractSpinBox::up-button:!focus, QTableView QAbstractSpinBox::down-button:!focus { width: 0; border: 0; }
        QTableView QAbstractSpinBox::up-arrow:!focus, QTableView QAbstractSpinBox::down-arrow:!focus { image: none; width: 0; }
        QTableView QLineEdit:focus, QTableView QComboBox:focus, QTableView QAbstractSpinBox:focus { background: palette(base); }
        QTableView QLineEdit:read-only { background: transparent; }
        QTableView QLineEdit[validationState="invalid"], QTableView QAbstractSpinBox[validationState="invalid"],
        QTableView QLineEdit[validationState="invalid"]:hover, QTableView QAbstractSpinBox[validationState="invalid"]:hover { border: 2px solid palette(bright-text); }
    )");
}
int fieldMinimumWidth(const QWidget* field) {
    const auto original=field->property("editorOriginalMinimumWidth");
    return std::max(original.isValid()?original.toInt():field->minimumWidth(),std::min(field->minimumSizeHint().width(),field->maximumWidth()));
}
}
