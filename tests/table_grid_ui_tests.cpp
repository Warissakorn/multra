#include "../src/shell/editor_window.hpp"
#include "../src/shell/table_grid.hpp"
#include "ui_test_storage.hpp"
#include <QAction>
#include <QApplication>
#include <QCheckBox>
#include <QClipboard>
#include <QHelpEvent>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QDialog>
#include <QHeaderView>
#include <QStyle>
#include <QStyleOptionSpinBox>
#include <QLineEdit>
#include <QScrollBar>
#include <QTableWidget>
#include <QTest>
#include <filesystem>
#include <iostream>
using namespace multra;
// D490: every table reads like a spreadsheet -- grid, numbered rows, cell blocks where several
// cells may be selected, Ctrl+C as Excel's tab-separated text and Ctrl+A kept by a focused table.
namespace {
void require(bool ok,const char* message){if(!ok)throw std::runtime_error(message);}
template<class T> T* item(QObject& root,const char* name){auto* value=root.findChild<T*>(name);require(value,"Missing widget");return value;}
void settle(){QApplication::processEvents();QTest::qWait(20);}
// D782: the width a cell needs drawn as the current cell (the 2 px frame).
struct Probe:QTableWidget{using QTableWidget::QTableWidget;
    int focusedWidth(const QModelIndex& at){QStyleOptionViewItem o;initViewItemOption(&o);o.state|=QStyle::State_HasFocus|QStyle::State_Selected;
        return itemDelegate()->sizeHint(o,at).width();}};
void block(QTableWidget* table,int top,int left,int bottom,int right) {
    table->selectionModel()->setCurrentIndex(table->model()->index(top,left),QItemSelectionModel::NoUpdate);
    table->selectionModel()->select(QItemSelection(table->model()->index(top,left),table->model()->index(bottom,right)),QItemSelectionModel::ClearAndSelect);
    settle();
}
}
int main(int argc,char** argv) {
    QApplication app(argc,argv);useTestStorage();
    try {
        require(argc>=2,"Expected data directory");const std::filesystem::path data(argv[1]);
        EditorWindow window(data);window.resize(1360,860);window.show();
        window.activateWindow();require(QTest::qWaitForWindowActive(&window),"Window never became active");settle();
        window.openFile(QString::fromStdString((data/"scenarios/crossing.json").string()));settle();
        item<QAction>(window,"editorObjects")->setChecked(true);settle();

        // The grid look: lines drawn, no alternating rows, numbered rows, a select-all corner.
        auto* links=item<QTableWidget>(window,"editorLinkTable");
        require(links->showGrid()&&!links->alternatingRowColors(),"The link table is not a grid");
        require(links->verticalHeader()->isVisibleTo(links)&&links->isCornerButtonEnabled(),"The link table has no row header");
        require(links->model()->headerData(0,Qt::Vertical).toString()=="1","Rows are not numbered from 1");
        // Cell blocks where several cells may be selected; a one-object list keeps its row.
        require(links->selectionBehavior()==QAbstractItemView::SelectItems,"The link table selects whole rows");
        auto* routes=item<QTableWidget>(window,"editorRouteTable");
        require(routes->selectionMode()==QAbstractItemView::SingleSelection&&routes->selectionBehavior()==QAbstractItemView::SelectRows,"A single-selection table lost row selection");

        // A block of cells away from the ID column picks every row it touches on the canvas.
        require(links->rowCount()>=3,"Fixture has too few links");
        block(links,0,2,1,3);
        require(links->selectionModel()->selectedIndexes().size()==4,"The cell block did not take");
        require(links->selectionModel()->selectedRows().isEmpty(),"The block selected whole rows");
        require(selectedTableRows(links)==std::vector<int>{0,1},"Selected rows of a cell block are wrong");
        // D605 (owner, E35): one outline around the whole block -- its perimeter, no inner edge --
        // drawn by an overlay that a one-object list does not get.
        {
            const auto lines=tableSelectionOutline(links);
            require(lines.size()==8,"A 2 x 2 block does not have one outline of eight cell edges");
            const auto outer=links->visualRect(links->model()->index(0,2)).united(links->visualRect(links->model()->index(1,3)));
            for(const auto& line:lines) {
                const bool vertical=line.x1()==line.x2();
                require(vertical?(line.x1()==outer.left()||line.x1()==outer.right()):(line.y1()==outer.top()||line.y1()==outer.bottom()),
                        "An outline edge runs inside the block");
            }
            require(links->findChild<QWidget*>("editorTableSelectionOutline")&&!routes->findChild<QWidget*>("editorTableSelectionOutline"),
                    "The outline overlay is on the wrong tables");
            block(links,0,2,0,2);
            require(tableSelectionOutline(links).size()==4,"One cell is not framed on its four sides");
            block(links,0,2,1,3);
        }
        auto* canvas=window.canvas();
        const auto id=[&](int row){return links->item(row,0)->data(Qt::UserRole).toString().toStdString();};
        require(canvas->selection().size()==2&&canvas->isSelected(id(0))&&canvas->isSelected(id(1)),"A cell block did not select its rows' objects");

        // Ctrl+C on the focused table: headers, then the block, tab-separated.
        QApplication::clipboard()->setText(QStringLiteral("sentinel"));
        require(QApplication::clipboard()->text()=="sentinel","The test clipboard does not hold text");
        block(links,0,2,1,3);links->setFocus();settle();
        require(links->hasFocus(),"The link table did not take focus");
        QTest::keyClick(links,Qt::Key_C,Qt::ControlModifier);settle();
        const auto header=[&](int c){return links->horizontalHeaderItem(c)->text();};
        const QString expected=header(2)+'\t'+header(3)+'\n'+links->item(0,2)->text()+'\t'+links->item(0,3)->text()+'\n'
            +links->item(1,2)->text()+'\t'+links->item(1,3)->text()+'\n';
        require(QApplication::clipboard()->text()==expected,"Ctrl+C did not copy the block as Excel text");
        // One cell copies only its value.
        block(links,1,3,1,3);
        QTest::keyClick(links,Qt::Key_C,Qt::ControlModifier);settle();
        require(QApplication::clipboard()->text()==links->item(1,3)->text(),"One cell did not copy its value");

        // Ctrl+A belongs to the focused table; elsewhere it still toggles the wireframe view.
        auto* wireframe=item<QAction>(window,"editorToggleWireframe");
        canvas->setFocus();settle();const bool before=wireframe->isChecked();
        QTest::keyClick(canvas,Qt::Key_A,Qt::ControlModifier);settle();
        require(wireframe->isChecked()!=before,"Ctrl+A on the canvas no longer toggles the wireframe");
        QTest::keyClick(canvas,Qt::Key_A,Qt::ControlModifier);settle();
        links->setFocus();settle();
        QTest::keyClick(links,Qt::Key_A,Qt::ControlModifier);settle();
        require(wireframe->isChecked()==before,"Ctrl+A in a table toggled the wireframe");
        require(links->selectionModel()->selectedIndexes().size()==links->rowCount()*links->columnCount(),"Ctrl+A did not select every cell");

        // The Excel text: a field with a tab or quote is quoted, an unselected cell in the block
        // stays empty, named rows lead with their label, and a cell's editor gives its text.
        QTableWidget sheet(2,3);sheet.show();settle();
        require(sheet.showGrid()&&sheet.selectionBehavior()==QAbstractItemView::SelectItems,"A late table missed the grid recipe");
        sheet.setHorizontalHeaderLabels({"A","B","C"});sheet.setVerticalHeaderLabels({"Zone 1","Zone 2"});
        sheet.setItem(0,0,new QTableWidgetItem("a\tb"));sheet.setItem(0,1,new QTableWidgetItem("say \"hi\""));
        sheet.setItem(1,0,new QTableWidgetItem("x"));
        auto* combo=new QComboBox;combo->addItems({"left","right"});combo->setCurrentIndex(1);sheet.setCellWidget(1,2,combo);
        sheet.selectionModel()->select(sheet.model()->index(0,0),QItemSelectionModel::Select);
        sheet.selectionModel()->select(sheet.model()->index(0,1),QItemSelectionModel::Select);
        sheet.selectionModel()->select(sheet.model()->index(1,2),QItemSelectionModel::Select);
        require(sheet.selectionModel()->selectedIndexes().size()==3,"The scattered selection did not take");
        require(tableSelectionText(&sheet)==QStringLiteral("\tA\tB\tC\nZone 1\t\"a\tb\"\t\"say \"\"hi\"\"\"\t\nZone 2\t\t\tright\n"),"Excel text is wrong");
        // D775 (owner on package 165: "เปิดมาแล้วคลิกทันที ไม่ตรง"): the outline draws where the cells are, whatever moves the
        // viewport and whether or not the view heard it. Here the row header widens while the viewport's move and resize events are lost.
        {
            auto* outline=sheet.findChild<QWidget*>("editorTableSelectionOutline");require(outline,"The late table has no outline");
            struct LoseMoves:QObject{bool eventFilter(QObject*,QEvent* e)override{return e->type()==QEvent::Move||e->type()==QEvent::Resize;}} lose;
            // The table widens with its header, as a dialog's layout does: the viewport moves and keeps its size.
            const int before=sheet.viewport()->x();const auto size=sheet.viewport()->size();
            const int header=sheet.verticalHeader()->width();
            sheet.viewport()->installEventFilter(&lose);
            sheet.setVerticalHeaderLabels({"A much longer zone name than before","Zone 2"});
            sheet.resize(sheet.width()+sheet.verticalHeader()->sizeHint().width()-header,sheet.height());settle();
            sheet.viewport()->removeEventFilter(&lose);
            require(sheet.viewport()->x()>before&&sheet.viewport()->size()==size,"The wider row header did not move the viewport alone");
            require(outline->mapTo(&sheet,QPoint())==sheet.viewport()->pos()&&outline->size()==sheet.viewport()->size(),
                    "The selection outline is not over the cells after the row header widened");
            // Scrolled, it stays over the cells.
            sheet.setRowCount(60);settle();sheet.verticalScrollBar()->setValue(10);settle();
            require(outline->pos()==QPoint()&&outline->size()==sheet.viewport()->size(),"Scrolling moved the selection outline off the cells");
            sheet.verticalScrollBar()->setValue(0);sheet.setRowCount(2);settle();
            // A field set on a cell later stays under it.
            auto* late=new QLineEdit;sheet.setCellWidget(0,2,late);settle();
            require(sheet.viewport()->children().last()==outline,"A field set later covers the selection outline");
        }
        // D776 (owner on package 165: "เหมือนมีกรอกเลือกซ้อนกัน 2 อัน"): one selected cell has one frame, the outline's.
        {
            sheet.activateWindow();require(QTest::qWaitForWindowActive(&sheet),"The sheet never became active");
            const auto cell=sheet.model()->index(1,0);
            sheet.selectionModel()->setCurrentIndex(cell,QItemSelectionModel::ClearAndSelect);sheet.setFocus();settle();
            require(sheet.hasFocus()&&sheet.selectionModel()->selectedIndexes()==QModelIndexList{cell},"The one cell is not selected");
            const auto shot=sheet.viewport()->grab().toImage();const auto rect=sheet.visualRect(cell);
            const auto highlight=sheet.palette().color(QPalette::Highlight).rgb();
            const auto at=[&](int x){return shot.pixelColor(x,rect.center().y()).rgb();};
            require(at(rect.left())==highlight,"The outline does not frame the selected cell");
            for(int x=rect.left()+1;x<=rect.left()+3;++x)require(at(x)!=highlight,"A second frame is drawn inside the selected cell");
        }
        // D778 (owner on package 165: "ตรวจสอบ Dropdown และปุ่มเพิ่มลดทั้งหมดในตาราง"): a list opens with Alt+Down as in Excel,
        // and a list you can type in takes typing as its new text, not added to the old.
        {
            const auto pick=[&](int row,int column){
                sheet.selectionModel()->setCurrentIndex(sheet.model()->index(row,column),QItemSelectionModel::ClearAndSelect);sheet.setFocus();settle();
            };
            pick(1,2);QTest::keyClick(&sheet,Qt::Key_Down,Qt::AltModifier);settle();
            require(combo->view()->isVisible(),"Alt+Down did not open the cell's list");
            combo->hidePopup();settle();QTest::keyClick(combo,Qt::Key_Escape);settle();
            require(sheet.hasFocus()&&combo->currentIndex()==1,"Esc did not return to the cell with its value");
            // F4 alone opens the list; Alt+F4 is the window's, not the cell's.
            pick(1,2);QTest::keyClick(&sheet,Qt::Key_F4,Qt::AltModifier);settle();
            require(!combo->view()->isVisible()&&sheet.hasFocus(),"Alt+F4 opened the cell's list");
            QTest::keyClick(&sheet,Qt::Key_F4);settle();
            require(combo->view()->isVisible(),"F4 did not open the cell's list");
            combo->hidePopup();settle();QTest::keyClick(combo,Qt::Key_Escape);settle();
            auto* typed=new QComboBox;typed->setEditable(true);typed->addItems({"Speed","Gap"});typed->setCurrentText("Speed");
            sheet.setCellWidget(1,1,typed);settle();
            pick(1,1);QTest::keyClicks(&sheet,"Z");settle();
            require(typed->currentText()=="Z","Typing on a list you can type in did not replace its text");
            QTest::keyClick(QApplication::focusWidget(),Qt::Key_Escape);settle();
            require(sheet.hasFocus()&&typed->currentText()=="Speed","Esc did not restore the typed list's text");
            // A typed list's item picked from its list, then Esc: item and text both come back.
            pick(1,1);QTest::keyClick(&sheet,Qt::Key_Down,Qt::AltModifier);settle();
            typed->setCurrentIndex(1);typed->hidePopup();settle();
            require(typed->currentText()=="Gap","Fixture: the typed list did not take its second item");
            QTest::keyClick(QApplication::focusWidget(),Qt::Key_Escape);settle();
            require(typed->currentIndex()==0&&typed->currentText()=="Speed","Esc did not restore the typed list's item");
            pick(1,1);QTest::keyClick(&sheet,Qt::Key_F2);settle();
            require(!typed->view()->isVisible()&&typed->lineEdit()->hasFocus()&&typed->lineEdit()->cursorPosition()==5,"F2 did not edit the typed list's text at its end");
            QTest::keyClick(typed->lineEdit(),Qt::Key_Return);settle();
            // A number: its arrows are hidden on a selected cell and work once it is the editor.
            auto* number=new QDoubleSpinBox;number->setRange(0,100);number->setValue(5);sheet.setCellWidget(0,1,number);settle();
            pick(0,1);
            const auto up=[&]{
                QStyleOptionSpinBox option;option.initFrom(number);option.subControls=QStyle::SC_All;
                option.stepEnabled=QAbstractSpinBox::StepUpEnabled|QAbstractSpinBox::StepDownEnabled;
                return number->style()->subControlRect(QStyle::CC_SpinBox,&option,QStyle::SC_SpinBoxUp,number).center();
            };
            QTest::mouseClick(number,Qt::LeftButton,{},up());settle();
            require(number->value()==5&&sheet.hasFocus(),"A click on a selected number cell changed it");
            QTest::mouseDClick(number,Qt::LeftButton,{},number->rect().center());settle();
            require(number->hasFocus(),"A double click did not make the number the editor");
            QTest::mouseClick(number,Qt::LeftButton,{},up());settle();
            require(number->value()==6,"The up arrow of the number being edited did nothing");
            QTest::keyClick(QApplication::focusWidget(),Qt::Key_Up);settle();
            require(number->value()==7,"The Up key on the number being edited did nothing");
            QTest::keyClick(QApplication::focusWidget(),Qt::Key_Return);settle();
            require(sheet.hasFocus()&&number->value()==7,"Enter did not keep the number");
        }
        // D779 (D681): a widget on a cell that is not a field (a tick) makes its cell current when clicked.
        {
            auto* tick=new QCheckBox;sheet.setCellWidget(0,0,tick);settle();
            sheet.selectionModel()->setCurrentIndex(sheet.model()->index(1,2),QItemSelectionModel::ClearAndSelect);settle();
            QTest::mouseClick(tick,Qt::LeftButton,{},tick->rect().center());settle();
            require(sheet.currentIndex()==sheet.model()->index(0,0),"A click on a tick on a cell did not make its cell current");
            // A row added above it: the tick still names its own cell.
            sheet.insertRow(0);settle();
            sheet.selectionModel()->setCurrentIndex(sheet.model()->index(2,2),QItemSelectionModel::ClearAndSelect);settle();
            QTest::mouseClick(tick,Qt::LeftButton,{},tick->rect().center());settle();
            require(sheet.currentIndex()==sheet.model()->index(1,0),"After a row was added above it, a tick made the wrong cell current");
            sheet.removeRow(0);settle();
        }
        // A click on a cell's field closes a help popup, as a click anywhere else does.
        {
            auto* field=qobject_cast<QWidget*>(sheet.cellWidget(0,1));require(field,"Fixture: no number on the cell");
            field->setToolTip(QStringLiteral("Cell help"));
            QHelpEvent help(QEvent::ToolTip,field->rect().center(),field->mapToGlobal(field->rect().center()));
            QApplication::sendEvent(field,&help);settle();
            const auto popup=[]{for(auto* w:QApplication::topLevelWidgets())if(w->objectName()=="editorBoundedTooltip"&&w->isVisible())return true;return false;};
            require(popup(),"Fixture: the help popup did not show");
            QTest::mouseClick(field,Qt::LeftButton,{},field->rect().center());settle();
            require(!popup(),"A click on a cell's field left the help popup open");
        }
        // The outline follows the table: none in one-selection mode (the current-cell frame back), and a new viewport
        // gets its own.
        {
            const auto outlineOf=[&]{return sheet.viewport()->findChild<QWidget*>("editorTableSelectionOutline",Qt::FindDirectChildrenOnly);};
            sheet.setSelectionMode(QAbstractItemView::SingleSelection);sheet.viewport()->update();settle();settle();
            require(!sheet.property("editorSelectionOutline").toBool()&&!outlineOf()->isVisible(),"A one-selection table kept the outline");
            for(int r=0;r<sheet.rowCount();++r)for(int c=0;c<sheet.columnCount();++c)
                if(auto* held=sheet.cellWidget(r,c))require(held->isVisible(),"Putting the outline in step hid a cell's widget");
            sheet.setSelectionMode(QAbstractItemView::ExtendedSelection);sheet.viewport()->update();settle();settle();
            require(sheet.property("editorSelectionOutline").toBool()&&outlineOf()->isVisible(),"The outline did not come back");
            sheet.setViewport(new QWidget);settle();settle();
            require(outlineOf()&&outlineOf()->isVisible(),"A new viewport has no outline");
        }
        // Owner item 42 (looked at in the dialog sweep): a fitted column cut its current cell's text ("town-..."), the
        // 2 px current-cell frame missing from the width the column was fitted to.
        {
            QDialog host(&window);auto* fitted=new Probe(1,2,&host);fitted->resize(520,200);
            fitted->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);fitted->horizontalHeader()->setStretchLastSection(true);
            fitted->setItem(0,0,new QTableWidgetItem("town-daily"));fitted->setItem(0,1,new QTableWidgetItem("x"));
            host.show();fitted->setFocus();fitted->setCurrentCell(0,0);settle();
            const QModelIndex at=fitted->model()->index(0,0);
            require(fitted->focusedWidth(at)<=fitted->columnWidth(0),"A fitted column cuts its current cell's text");
        }
        std::cout<<"Tables: grid, cell blocks, Ctrl+C as Excel text and table-owned Ctrl+A passed\n";return 0;
    }catch(const std::exception& error){std::cerr<<error.what()<<'\n';return 1;}
}
