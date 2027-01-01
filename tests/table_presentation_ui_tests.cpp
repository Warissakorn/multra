#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include "cell_field_helpers.hpp"
#include "../src/editor/ui_design_tokens.hpp"
#include <QMenu>
#include <QHBoxLayout>
#include <QCheckBox>
#include <QAbstractItemView>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDialog>
#include <QHeaderView>
#include <QHelpEvent>
#include <QLineEdit>
#include <QRegularExpression>
#include <QSpinBox>
#include <QScreen>
#include <QStandardPaths>
#include <QTableWidget>
#include <QTest>
#include <QTextEdit>
#include <QTimer>
#include <filesystem>
#include <iostream>
using namespace multra;
// UI slice d2: one table recipe for every table, including those built after startup; a full-text
// tooltip on elided cells; figures that read the same in either language.
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class T> T* item(QObject& root,const char* name){auto* value=root.findChild<T*>(name);require(value,"Missing table widget");return value;}
void settle(){QApplication::processEvents();QTest::qWait(20);}
bool recipe(const QTableView* table) {
    return table->verticalHeader()->defaultSectionSize()==editorDesign::tableRowHeight&&!table->alternatingRowColors()&&table->showGrid() // D490
        &&table->property("editorSpreadsheet").toBool();
}
QTextEdit* popup(EditorWindow& window) {
    for(auto* widget:QApplication::topLevelWidgets())
        if(widget->objectName()=="editorBoundedTooltip"&&widget->isVisible())return qobject_cast<QTextEdit*>(widget);
    if(auto* own=window.findChild<QTextEdit*>("editorBoundedTooltip"))if(own->isVisible())return own;
    return nullptr;
}
void hover(QTableWidget* table,int row,int column) {
    const auto at=table->visualRect(table->model()->index(row,column)).center();
    QHelpEvent help(QEvent::ToolTip,at,table->viewport()->mapToGlobal(at));
    QApplication::sendEvent(table->viewport(),&help);settle();
}
const QRegularExpression figure(QStringLiteral("^-?[0-9]+(\\.[0-9]+)?$"));
// D765 (owner on #159, "แบบ Excel"): a field on a table cell reads as a value until clicked.
void cellFieldLook(QWidget& window) {
    using cellFields::plain;
    auto* table=new QTableWidget(2,3,&window);table->setWindowFlags(Qt::Window);table->resize(420,140);
    auto* edit=new QLineEdit(QStringLiteral("12.50"));edit->setProperty("numeric",true);table->setCellWidget(0,0,edit);
    auto* combo=new QComboBox;combo->addItems({"Car","Bus"});table->setCellWidget(0,1,combo);
    auto* spin=new QSpinBox;spin->setValue(2);table->setCellWidget(0,2,spin);
    table->setColumnWidth(0,120);table->setColumnWidth(1,120);table->setColumnWidth(2,120);
    table->show();table->activateWindow();require(QTest::qWaitForWindowActive(table),"Fixture: the table window is not active");table->setFocus();
    spin->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);settle(); // its value away from where the buttons would be
    const auto shot=[](QWidget* field){return field->grab().toImage();};
    require(plain(shot(edit),0,2),"An idle table field draws a frame");
    require(plain(shot(combo),combo->width()-22,combo->width()-1),"An idle table combo draws its arrow");
    require(plain(shot(spin),spin->width()-18,spin->width()-1),"An idle table spin box draws its buttons");
    for(auto* field:std::initializer_list<QWidget*>{edit,combo,spin}) {
        const auto before=shot(field);
        field->setAttribute(Qt::WA_UnderMouse,true);QEvent enter(QEvent::Enter);QApplication::sendEvent(field,&enter);
        field->style()->unpolish(field);field->style()->polish(field);
        spin->setAlignment(Qt::AlignLeft|Qt::AlignVCenter);field->update();settle(); // polish restores the style's alignment
        require(shot(field)==before,"The pointer over a table field changed it");
        field->setAttribute(Qt::WA_UnderMouse,false);
    }
    // Owner on package 162, the pointer only: "การชี้ทำให้ตารางเข้าสู่สถานะเลือก". The pointer over the table's own
    // pixels (a grid line beside a field) made the view focus that cell's field. It selects and opens nothing.
    table->clearFocus();table->setCurrentIndex({});settle();
    for(int c=0;c<3;++c) {
        const auto cell=table->visualRect(table->model()->index(0,c));
        for(const QPoint at:{QPoint(cell.right()+1,cell.center().y()),QPoint(cell.center().x(),cell.bottom()+1),cell.center()})
            {QMouseEvent move(QEvent::MouseMove,QPointF(at),table->viewport()->mapToGlobal(QPointF(at)),Qt::NoButton,Qt::NoButton,Qt::NoModifier);
             QApplication::sendEvent(table->viewport(),&move);}
        settle();
    }
    require(!edit->hasFocus()&&!combo->hasFocus()&&!spin->hasFocus()&&!table->currentIndex().isValid(),
            "The pointer alone selected a cell or opened its field");
    // D770 (owner: "แบบ Excel"): a click selects the cell; a double click, F2 or typing edits it.
    QTest::mouseClick(edit,Qt::LeftButton);settle();
    require(!edit->hasFocus()&&table->hasFocus()&&table->currentIndex()==table->model()->index(0,0)&&plain(shot(edit),0,2),
            "A click on a table field opened it rather than select its cell");
    QTest::mouseDClick(edit,Qt::LeftButton);settle();
    require(edit->hasFocus()&&!plain(shot(edit),0,2),"A double-clicked table field has no focus frame");
    QTest::keyClick(edit,Qt::Key_Escape);settle();
    require(table->hasFocus()&&edit->text()=="12.50","Esc did not return to the cell with its value");
    QTest::mouseClick(spin,Qt::LeftButton);settle();QTest::keyClicks(table,"7");settle();
    require(spin->hasFocus()&&spin->value()==7,"Typing on a selected cell did not replace its value");
    QTest::keyClick(spin,Qt::Key_Return);settle();
    require(table->hasFocus()&&spin->value()==7&&table->currentIndex()==table->model()->index(0,2),"Enter did not keep the value and return to the cell");
    QTest::keyClick(table,Qt::Key_F2);settle();require(spin->hasFocus(),"F2 did not edit the selected cell");
    QTest::keyClicks(spin,"9");QTest::keyClick(spin,Qt::Key_Escape);settle();
    require(table->hasFocus()&&spin->value()==7,"Esc did not restore the value");
    QTest::mouseClick(edit,Qt::LeftButton);settle();QTest::keyClick(table,Qt::Key_Tab);settle();
    require(!combo->hasFocus()&&table->hasFocus(),"Tab opened the next field rather than select its cell");
    // The list opens on the release: opened on the press, the release would pick the item under the pointer and close it.
    {QMouseEvent twice(QEvent::MouseButtonDblClick,QPointF(5,5),combo->mapToGlobal(QPointF(5,5)),Qt::LeftButton,Qt::LeftButton,Qt::NoModifier);
     QApplication::sendEvent(combo,&twice);settle();require(!combo->view()->isVisible(),"The list opened before the button was released");
     QMouseEvent up(QEvent::MouseButtonRelease,QPointF(5,5),combo->mapToGlobal(QPointF(5,5)),Qt::LeftButton,Qt::NoButton,Qt::NoModifier);
     QApplication::sendEvent(combo,&up);settle();require(combo->view()->isVisible(),"A double click did not open the list");}
    combo->hidePopup();settle(); // D896: closed, it is the cell's value again
    require(table->hasFocus()&&plain(shot(combo),combo->width()-22,combo->width()-1),"A closed table combo is still the editor");
    QTest::keyClick(table,Qt::Key_Z);settle();require(combo->hasFocus()&&!plain(shot(combo),combo->width()-22,combo->width()-1),"An edited table combo has no arrow");
    QTest::mouseDClick(spin,Qt::LeftButton);settle();
    require(!plain(shot(spin),spin->width()-18,spin->width()-1),"A clicked table spin box has no buttons");
    // Space turns a tick on the selected cell, alone or centred in a holder.
    {auto* ticks=new QTableWidget(1,2);auto* alone=new QCheckBox;auto* holder=new QWidget;auto* centred=new QCheckBox;(new QHBoxLayout(holder))->addWidget(centred);
     ticks->setCellWidget(0,0,alone);ticks->setCellWidget(0,1,holder);ticks->show();settle();
     for(int c=0;c<2;++c){auto* tick=c?centred:alone;ticks->setCurrentCell(0,c);ticks->setFocus();QTest::keyClick(ticks,Qt::Key_Space);require(tick->isChecked(),"Space did not turn a selected tick");
         QTest::keyClick(ticks,Qt::Key_Space);require(!tick->isChecked(),"Space did not turn the tick back");}
     delete ticks;}
    edit->setProperty("validationState","invalid");edit->style()->unpolish(edit);edit->style()->polish(edit);settle();
    require(!plain(shot(edit),0,2),"An invalid table field lost its red frame");
    delete table;
}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>=2,"Expected data directory");const std::filesystem::path data(argv[1]);
        EditorWindow window(data);window.resize(1360,860);window.show();settle();
        window.openFile(QString::fromStdString((data/"scenarios/crossing.json").string()));settle();
        // Startup tables keep the recipe; a table built after the window is shown gets it too.
        require(recipe(item<QTableWidget>(window,"editorLinkTable")),"Startup table lost the recipe");
        auto* late=new QTableWidget(3,2,&window);late->setWindowFlags(Qt::Window);late->show();settle();
        require(recipe(late),"A table built after startup missed the recipe");
        delete late;
        cellFieldLook(window);
        { // D888: a menu row that cannot be used is paler than one that can.
            QMenu menu(&window);menu.addAction("MMMM");menu.addAction("MMMM")->setEnabled(false);menu.show();settle();
            const auto image=menu.grab().toImage();const double scale=image.devicePixelRatio();
            const auto darkest=[&](int row){const auto r=menu.actionGeometry(menu.actions()[row]);int least=255;
                for(int y=int(r.top()*scale)+2;y<int(r.bottom()*scale)-2;++y)for(int x=int(r.left()*scale)+2;x<int(r.right()*scale)-2;++x)least=std::min(least,qGray(image.pixel(x,y)));
                return least;};
            require(darkest(1)>darkest(0)+40,"A disabled menu row looks like an enabled one");
        }
        // A real dialog's tables, built when its action runs.
        bool inspected=false;
        QTimer::singleShot(300,[&]{
            auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget());
            if(!dialog)return;
            const auto tables=dialog->findChildren<QTableWidget*>();
            inspected=!tables.isEmpty();
            for(auto* table:tables)if(table->isVisibleTo(dialog)&&!table->property("editorCustomRows").toBool()&&!recipe(table))inspected=false;
            if(argc>2)dialog->grab().save(QString::fromUtf8(argv[2])+"-dialog.png");
            dialog->reject();
        });
        item<QAction>(window,"editorDemandCatalog")->trigger();settle();
        require(inspected,"A dialog table missed the recipe");
        // An elided name shows in full on hover; a cell that fits shows nothing.
        auto* links=item<QTableWidget>(window,"editorLinkTable");
        auto* canvas=window.canvas();canvas->select(window.history().document().network.links.front().id);settle();
        const QString longName=QStringLiteral("Approach from the western interchange, northbound slip lane");
        auto* name=item<QLineEdit>(window,"editorName");name->setFocus();name->setText(longName);QTest::keyClick(name,Qt::Key_Return);settle();
        int row=-1;for(int r=0;r<links->rowCount();++r)if(links->item(r,1)->text()==longName)row=r;
        require(row>=0,"Rename fixture did not reach the table");
        links->setColumnWidth(1,60);settle();
        require(links->fontMetrics().horizontalAdvance(longName)>links->visualRect(links->model()->index(row,1)).width(),"Elision fixture did not take effect");
        hover(links,row,1);
        auto* shown=popup(window);
        require(shown&&shown->toPlainText()==longName,"An elided cell has no full-text tooltip");
        if(argc>2)require(window.screen()->grabWindow(0).save(QString::fromUtf8(argv[2])+"-tooltip.png")||window.grab().save(QString::fromUtf8(argv[2])+"-tooltip.png"),"Screenshot failed");
        shown->hide();
        links->resizeColumnsToContents();settle();
        hover(links,row,2);
        require(!popup(window),"A cell that fits shows a tooltip");
        // Figures read the same in English and Thai: Latin digits, '.' decimals, right-aligned.
        item<QAction>(window,"editorStep")->trigger();
        for(int i=0;i<300;++i)item<QAction>(window,"editorStep")->trigger();
        settle();
        auto* language=item<QComboBox>(window,"editorLanguage");
        const auto collect=[&]{
            QStringList out;
            for(const auto* table:{"editorLinkTable","editorRouteTable","editorMovementTable"}) {
                auto* view=item<QTableWidget>(window,table);
                for(int r=0;r<view->rowCount();++r)for(int c=0;c<view->columnCount();++c)
                    if(auto* cell=view->item(r,c);cell&&figure.match(cell->text()).hasMatch()&&c>0) {
                        require(cell->textAlignment()&Qt::AlignRight,"A figure is not right-aligned");
                        out<<cell->text();
                    }
            }
            return out;
        };
        language->setCurrentIndex(0);settle();const auto english=collect();
        language->setCurrentIndex(1);settle();const auto thai=collect();
        require(english.size()>4,"Figure fixture is empty");
        require(english==thai,"A figure changed with the language");
        require(english.contains(QStringLiteral("150.00")),"Link length lost its fixed precision");
        std::cout<<"Tables: recipe after startup, elided tooltips and language-stable figures passed\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
