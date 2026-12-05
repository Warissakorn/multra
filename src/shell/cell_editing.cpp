#include "cell_editing.hpp"
#include <QAbstractSpinBox>
#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
#include <QLineEdit>
#include <QPointer>
#include <QTableView>
#include <QVariant>

namespace multra {
namespace {
// The view's state is protected; named through a subclass, a pointer to it is not.
struct ViewState : QAbstractItemView {
    static bool editing(const QAbstractItemView* view) { return (view->*(&ViewState::state))()==EditingState; }
};
// A field set on a table cell (not a delegate's editor, which Qt opens and closes itself), its table and cell.
struct Cell { QTableView* table{}; QWidget* field{}; QModelIndex index; };
Cell cellOf(QWidget* widget) {
    for(auto* at=widget;at && !at->isWindow();at=at->parentWidget()) {
        auto* viewport=at->parentWidget();if(!viewport)break;
        auto* table=qobject_cast<QTableView*>(viewport->parentWidget());
        if(!table || viewport!=table->viewport())continue;
        if(!qobject_cast<QLineEdit*>(at) && !qobject_cast<QComboBox*>(at) && !qobject_cast<QAbstractSpinBox*>(at))return {};
        if(table->focusPolicy()==Qt::NoFocus || !table->model())return {};
        // Where it sits names its cell once laid out; a row just added is found by the table's own record (D681).
        QModelIndex index=table->indexAt(at->geometry().center());
        if(!index.isValid() || table->indexWidget(index)!=at) {
            index={};auto* model=table->model();
            for(int r=0;r<model->rowCount(table->rootIndex()) && !index.isValid();++r)
                for(int c=0;c<model->columnCount(table->rootIndex());++c)
                    if(table->indexWidget(model->index(r,c,table->rootIndex()))==at){index=model->index(r,c,table->rootIndex());break;}
        }
        if(!index.isValid())return {};
        // A delegate's editor (Qt opens it in EditingState, on the current cell) is Qt's to run.
        if(ViewState::editing(table) && index==table->currentIndex())return {};
        return {table,at,index};
    }
    return {};
}
// The property Esc restores.
const char* valueOf(const QWidget* field) {
    if(auto* combo=qobject_cast<const QComboBox*>(field))return combo->isEditable()?"currentText":"currentIndex";
    if(qobject_cast<const QLineEdit*>(field))return "text";
    for(const char* name:{"value","dateTime"})if(field->metaObject()->indexOfProperty(name)>=0)return name;
    return nullptr;
}
QPointer<QWidget> editing; // the field the user asked to edit
QVariant original;         // its value when the edit began
bool inside(const QWidget* widget) { return editing && (widget==editing || editing->isAncestorOf(widget)); }
void select(const Cell& cell,Qt::FocusReason reason) {
    editing=nullptr;
    static bool moving=false; // the view focuses a cell's widget when its current cell moves
    if(!moving && cell.index!=cell.table->currentIndex()){moving=true;cell.table->setCurrentIndex(cell.index);moving=false;}
    cell.table->setFocus(reason);
}
void begin(const Cell& cell,bool replace) {
    editing=cell.field;
    if(const char* name=valueOf(cell.field))original=cell.field->property(name);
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
    if(restore)if(const char* name=valueOf(cell.field))cell.field->setProperty(name,original);
    select(cell,Qt::OtherFocusReason);
}
}
bool CellEditing::eventFilter(QObject* object,QEvent* event) {
    auto* widget=qobject_cast<QWidget*>(object);if(!widget)return false;
    switch(event->type()) {
    case QEvent::FocusIn: {
        if(inside(widget))return false;
        const auto cell=cellOf(widget);if(!cell.field)return false;
        select(cell,static_cast<QFocusEvent*>(event)->reason());return true;
    }
    case QEvent::MouseButtonPress: case QEvent::MouseButtonRelease: {
        if(inside(widget))return false;
        const auto cell=cellOf(widget);if(!cell.field)return false;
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
        return cellOf(table->indexWidget(table->indexAt(move->position().toPoint()))).field!=nullptr;
    }
    case QEvent::MouseButtonDblClick: {
        if(inside(widget))return false;
        const auto cell=cellOf(widget);if(!cell.field)return false;
        open(cell);return true;
    }
    case QEvent::KeyPress: {
        const auto* key=static_cast<QKeyEvent*>(event);
        if(inside(widget)) {
            // Enter keeps the value, Esc restores it; neither reaches the dialog's buttons.
            const bool escape=key->key()==Qt::Key_Escape,enter=key->key()==Qt::Key_Return||key->key()==Qt::Key_Enter;
            if(!escape && !enter)return false;
            const auto cell=cellOf(editing);if(!cell.field)return false;
            finish(cell,escape);return true;
        }
        auto* table=qobject_cast<QTableView*>(widget);if(!table)return false;
        const auto cell=cellOf(table->indexWidget(table->currentIndex()));if(!cell.field)return false;
        if(key->key()==Qt::Key_F2){begin(cell,false);return true;}
        // Excel opens a cell's list with Alt+Down; F4 is Windows' key for a list.
        if(qobject_cast<QComboBox*>(cell.field)&&((key->key()==Qt::Key_Down&&(key->modifiers()&Qt::AltModifier))||key->key()==Qt::Key_F4)){open(cell);return true;}
        const auto text=key->text();
        if(text.isEmpty() || !text.at(0).isPrint() || (key->modifiers()&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier)))return false;
        begin(cell,true); // typing replaces the value, as in Excel
        QKeyEvent typed(QEvent::KeyPress,key->key(),key->modifiers(),text,key->isAutoRepeat(),key->count());
        QApplication::sendEvent(QApplication::focusWidget()?QApplication::focusWidget():cell.field,&typed);
        return true;
    }
    default: return false;
    }
}
}
