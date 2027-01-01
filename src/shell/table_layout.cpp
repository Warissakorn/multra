#include "table_layout.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QFontMetrics>
#include <QAbstractSpinBox>
#include <QApplication>
#include <QHeaderView>
#include <QMetaObject>
#include <QTableWidget>
#include <QTabWidget>
#include <algorithm>
#include <numeric>
#include <vector>
namespace multra {
void sizeTabPages(QTabWidget* tabs) {
    // A hidden Results page must not impose its two-table minimum on another task group.
    for(int i=0;i<tabs->count();++i) {
        auto* page=tabs->widget(i);
        if(!page->property("editorPagePolicy").isValid())page->setProperty("editorPagePolicy",QVariant::fromValue(page->sizePolicy()));
        auto policy=page->property("editorPagePolicy").value<QSizePolicy>();
        if(i!=tabs->currentIndex())policy.setVerticalPolicy(QSizePolicy::Ignored);
        page->setSizePolicy(policy);
    }
}
namespace {
// The header's own font: English headers are tracked capitals, which Qt's content fit
// does not count, so "SIGNAL HEADS" lost its first letter (D490).
int headerMinimum(const QTableWidget* table, int column) {
    const auto* item = table->horizontalHeaderItem(column);
    return item ? QFontMetrics(table->horizontalHeader()->font()).horizontalAdvance(item->text()) + 2 * editorDesign::space2 + 4 : 0;
}
}
void fitHeaderWidths(QTableWidget* table) {
    // Polished first: the table recipe (applyTableRecipe, on Polish) resets the header's minimum section size,
    // and the style sheet sets the header's font.
    table->ensurePolished();
    auto* header = table->horizontalHeader();
    header->ensurePolished();
    for (int column = 0; column < table->columnCount(); ++column) {
        const int need = headerMinimum(table, column);
        switch (header->sectionResizeMode(column)) {
        case QHeaderView::ResizeToContents: break; // Qt sizes it from the header and the cells
        // A Stretch column ignores a set width; the header's minimum holds it, as for a field (D683).
        case QHeaderView::Stretch: if (header->minimumSectionSize() < need) header->setMinimumSectionSize(need); break;
        default: table->setColumnWidth(column, std::max(table->columnWidth(column), need));
        }
    }
    // A shown table lays its Stretch sections out again only on its next resize; do it now (a protected slot).
    if (table->isVisible()) QMetaObject::invokeMethod(header, "resizeSections");
}
namespace {
// D863: a column cut at the 320 px cap takes the room its table has to spare, and gives it back when the table narrows. A
// column dragged by the user ends it until the next fit.
class SpareRoom final : public QObject {
public:
    explicit SpareRoom(QTableWidget* table) : QObject(table), table_(table) {
        setObjectName("editorSpareRoom");table->viewport()->installEventFilter(this);
        connect(table->horizontalHeader(),&QHeaderView::sectionResized,this,[this]{if(!sharing_)wanted_.clear();});
    }
    void fit(std::vector<int> least, std::vector<int> wanted) { least_=std::move(least);wanted_=std::move(wanted);share(); }
    // One column needs more: up to the cap at once, past it from the room to spare. After a drag the widths are the user's: only up to the cap.
    void grow(int column, int need) {
        const auto at=static_cast<std::size_t>(column);
        if(at>=wanted_.size()){if(std::min(need,320)>table_->columnWidth(column))table_->setColumnWidth(column,std::min(need,320));return;}
        wanted_[at]=std::max(wanted_[at],need);least_[at]=std::max(least_[at],std::min(need,320));share();
    }
    bool eventFilter(QObject*, QEvent* event) override { if(event->type()==QEvent::Resize)share();return false; }
private:
    void share() {
        if(wanted_.empty()||static_cast<int>(wanted_.size())!=table_->columnCount())return;
        int spare=table_->viewport()->width()-std::accumulate(least_.begin(),least_.end(),0);
        sharing_=true;
        for(std::size_t i=0;i<wanted_.size();++i) {
            const int more=std::clamp(wanted_[i]-least_[i],0,std::max(0,spare));spare-=more;
            table_->setColumnWidth(static_cast<int>(i),least_[i]+more);
        }
        sharing_=false;
    }
    QTableWidget* table_;
    std::vector<int> least_, wanted_;
    bool sharing_{};
};
}
void widenTableColumn(QTableWidget* table, int column) {
    const int need=static_cast<const QAbstractItemView*>(table)->sizeHintForColumn(column)+1;
    if(need<=table->columnWidth(column))return;
    if(auto* room=static_cast<SpareRoom*>(table->findChild<QObject*>("editorSpareRoom",Qt::FindDirectChildrenOnly)))room->grow(column,need);
}
void fitTableColumns(QTableWidget* table) {
    if(table->rowCount()==0){fitHeaderWidths(table);return;} // an empty table shows its whole headers too (D865)
    // Fit again when rows, language (header text) or density change; otherwise keep user-dragged widths.
    QString key=QString::number(table->rowCount())+'|'+QString::number(qApp->property("editorDensity").toInt());
    for(int column=0;column<table->columnCount();++column)if(auto* header=table->horizontalHeaderItem(column))key+='|'+header->text();
    if(table->property("editorColumnsSized").toString()==key)return;
    table->horizontalHeader()->setStretchLastSection(false);table->resizeColumnsToContents(); // in this order: a stretched last column ignores its contents (D863)
    std::vector<int> least,wanted;
    for(int column=0;column<table->columnCount();++column) {
        int minimum=std::max(40,headerMinimum(table,column));
        for(int row=0;row<table->rowCount();++row)if(auto* widget=table->cellWidget(row,column))
            minimum=std::max(minimum,std::max(widget->minimumWidth(),widget->minimumSizeHint().width()));
        wanted.push_back(std::max(minimum,table->columnWidth(column)));least.push_back(std::min(wanted.back(),std::max(minimum,320)));
        table->setColumnWidth(column,least.back());
    }
    auto* room=static_cast<SpareRoom*>(table->findChild<QObject*>("editorSpareRoom",Qt::FindDirectChildrenOnly));
    (room?room:new SpareRoom(table))->fit(std::move(least),std::move(wanted));
    table->setProperty("editorColumnsSized",key);
}
}
