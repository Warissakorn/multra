#include "cell_fields.hpp"
#include <QHeaderView>
#include <QAbstractItemView>
#include <QAbstractSpinBox>
#include <QCheckBox>
#include <QApplication>
#include <QComboBox>
#include <QKeyEvent>
#include <QItemSelectionModel>
#include <QLineEdit>
#include <QScrollBar>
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
// The tick on the current cell, when that is what the cell holds.
QCheckBox* currentTick(const QTableView* table) {
    auto* held=table->indexWidget(table->currentIndex());if(!held || isField(held))return nullptr;
    auto* tick=qobject_cast<QCheckBox*>(held);return tick?tick:held->findChild<QCheckBox*>();
}
bool blocks(const QTableView* table) { return table->selectionMode()==QAbstractItemView::ExtendedSelection && table->selectionModel(); }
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
QPointer<QComboBox> opening; // a list double-clicked and not yet released
bool inside(const QWidget* widget) { return editing && (widget==editing || editing->isAncestorOf(widget)); }
void select(const Cell& cell,Qt::FocusReason reason) {
    editing=nullptr;makeCurrent(cell);cell.table->setFocus(reason);
}
// D849: a press or drag over fields selects as over plain cells. It is drawn here: QAbstractItemView hands a press or a
// move over a cell's widget to the widget and loses the block. `drag` is the last press; its cell stays the current one
// and is where Shift extends from.
struct { QPointer<QTableView> table; QPointer<QWidget> field; QPersistentModelIndex from; QItemSelection kept; bool down{}; } drag;
void selectTo(const QModelIndex& to) {
    const auto* model=drag.table->model();const QModelIndex from=drag.from;
    if(!to.isValid()||!from.isValid())return;
    QItemSelection block(model->index(std::min(from.row(),to.row()),std::min(from.column(),to.column())),
                         model->index(std::max(from.row(),to.row()),std::max(from.column(),to.column())));
    block.merge(drag.kept,QItemSelectionModel::Select);
    drag.table->selectionModel()->select(block,QItemSelectionModel::ClearAndSelect);
}
// A left press on `index`, on its field or (field null) on the view's own pixels, which the view then selects itself.
void press(QTableView* table,QWidget* field,const QModelIndex& index,Qt::KeyboardModifiers keys) {
    auto* selection=table->selectionModel();
    const bool extend=keys&Qt::ShiftModifier,add=keys&Qt::ControlModifier;
    if(!extend||drag.table!=table||!selection->isSelected(drag.from))drag.from=extend&&table->currentIndex().isValid()?table->currentIndex():index;
    drag.table=table;drag.field=field;drag.down=index.isValid();
    drag.kept=add?selection->selection():QItemSelection();
    if(!field)return;
    if(extend){selectTo(index);return;}
    selection->setCurrentIndex(index,add?QItemSelectionModel::Toggle:QItemSelectionModel::ClearAndSelect);
}
void dragTo(QPoint at) {
    auto* table=drag.table.data();const auto area=table->viewport()->rect();
    // Past an edge the table scrolls on, a step a move.
    const auto step=[](QScrollBar* bar,int by){if(by)bar->setValue(bar->value()+by*bar->singleStep());};
    step(table->verticalScrollBar(),at.y()<area.top()?-1:at.y()>area.bottom()?1:0);
    step(table->horizontalScrollBar(),at.x()<area.left()?-1:at.x()>area.right()?1:0);
    selectTo(table->indexAt({std::clamp(at.x(),area.left(),area.right()),std::clamp(at.y(),area.top(),area.bottom())}));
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
// Alt+Down, F4 or a double click (a list then waits for the release): the field as editor, a list opened.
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
    case QEvent::FocusOut: {
        // A view that loses the focus to a cell's widget makes that cell the only one selected. For a press on a field not
        // being edited the focus comes straight back (FocusIn below), and the press itself selects.
        auto* taker=QApplication::focusWidget();
        if(static_cast<QFocusEvent*>(event)->reason()!=Qt::MouseFocusReason || !taker || inside(taker))return false;
        const auto cell=fieldOf(taker);return cell.field && cell.table==widget && blocks(cell.table);
    }
    case QEvent::FocusIn: {
        if(inside(widget))return false;
        const auto cell=fieldOf(widget);if(!cell.field){makeCurrent(onCell(widget));return false;}
        // Qt focuses the field before it sends the press; the press then selects, with its Shift or Ctrl.
        if(static_cast<QFocusEvent*>(event)->reason()==Qt::MouseFocusReason && blocks(cell.table)){editing=nullptr;cell.table->setFocus(Qt::MouseFocusReason);return true;}
        select(cell,static_cast<QFocusEvent*>(event)->reason());return true;
    }
    case QEvent::MouseButtonPress: case QEvent::MouseButtonRelease: {
        // The release of a double click opens the list. Opened on the press, the list came up under the pointer, the
        // release picked the item there and the list was gone before it was seen (Windows, package #202).
        if(event->type()==QEvent::MouseButtonRelease && opening){const auto list=opening;opening=nullptr;if(list==widget){list->showPopup();return true;}}
        if(inside(widget))return false;
        const auto cell=fieldOf(widget);
        const auto* mouse=static_cast<QMouseEvent*>(event);
        const bool pressed=event->type()==QEvent::MouseButtonPress,left=mouse->button()==Qt::LeftButton;
        if(!pressed)drag.down=false;
        if(!cell.field) {
            auto* table=widget->parentWidget()?qobject_cast<QTableView*>(widget->parentWidget()):nullptr;
            if(pressed && left && table && widget==table->viewport() && blocks(table))press(table,nullptr,table->indexAt(mouse->position().toPoint()),mouse->modifiers());
            else if(pressed)makeCurrent(onCell(widget));
            return false;
        }
        if(!pressed)return true;
        if(!left || !blocks(cell.table)){select(cell,Qt::MouseFocusReason);return true;}
        editing=nullptr;press(cell.table,cell.field,cell.index,mouse->modifiers());cell.table->setFocus(Qt::MouseFocusReason);
        return true;
    }
    case QEvent::MouseMove: {
        // Owner on package 162: "การชี้ทำให้ตารางเข้าสู่สถานะเลือก". QAbstractItemView::mouseMoveEvent calls edit() for
        // the cell under the pointer, and edit() focuses a cell's widget whatever the trigger: the pointer over the
        // view's own pixels beside a field (a grid line, the cell's edge) made that field current. Over a cell with a
        // field the view has nothing else to do on a move without a button, so the move stops here.
        const auto* move=static_cast<QMouseEvent*>(event);
        auto* table=widget->parentWidget()?qobject_cast<QTableView*>(widget->parentWidget()):nullptr;
        if(drag.table && drag.down && (move->buttons()&Qt::LeftButton)) {
            const bool field=drag.field && (widget==drag.field || drag.field->isAncestorOf(widget));
            const auto at=field||widget==drag.table->viewport()?widget->mapTo(drag.table->viewport(),move->position().toPoint()):QPoint(-1,-1);
            if(!field && (widget!=drag.table->viewport() || !fieldOf(drag.table->indexWidget(drag.table->indexAt(at))).field))return false;
            dragTo(at);return true;
        }
        if(move->buttons()!=Qt::NoButton)return false;
        if(!table || widget!=table->viewport())return false;
        return fieldOf(table->indexWidget(table->indexAt(move->position().toPoint()))).field!=nullptr;
    }
    case QEvent::MouseButtonDblClick: {
        if(inside(widget))return false;
        const auto cell=fieldOf(widget);if(!cell.field)return false;
        if(auto* combo=qobject_cast<QComboBox*>(cell.field)){begin(cell,true);opening=combo;}else open(cell);
        return true;
    }
    case QEvent::ShortcutOverride: { // Space is also the window's one-step key
        auto* table=qobject_cast<QTableView*>(widget);const auto* key=static_cast<QKeyEvent*>(event);
        if(!table || key->key()!=Qt::Key_Space || key->modifiers()!=Qt::NoModifier || !currentTick(table))return false;
        event->accept();return true;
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
        if(key->key()==Qt::Key_Space && key->modifiers()==Qt::NoModifier)if(auto* tick=currentTick(table);tick && tick->isEnabled()){tick->click();return true;}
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
    case QEvent::Hide: {
        // D896: a list that closes gives its cell back, as Excel's does. Left as the editor, it takes the next double click
        // itself, a press to open and a press to close: the likely reason one double click of three opened on Windows (package #209).
        auto* combo=qobject_cast<QComboBox*>(editing.data());
        if(!combo || combo->isEditable() || !widget->isWindow() || widget->parentWidget()!=combo)return false;
        QMetaObject::invokeMethod(combo,[combo]{ // once the list has told what was picked
            if(editing!=combo || combo->view()->isVisible() || !combo->hasFocus())return;
            if(const auto cell=fieldOf(combo);cell.field)finish(cell,false);
        },Qt::QueuedConnection);
        return false;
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
