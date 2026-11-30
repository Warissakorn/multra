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
void fitTableColumns(QTableWidget* table) {
    if(table->rowCount()==0)return;
    // Fit again when rows, language (header text) or density change; otherwise keep user-dragged widths.
    QString key=QString::number(table->rowCount())+'|'+QString::number(qApp->property("editorDensity").toInt());
    for(int column=0;column<table->columnCount();++column)if(auto* header=table->horizontalHeaderItem(column))key+='|'+header->text();
    if(table->property("editorColumnsSized").toString()==key)return;
    table->resizeColumnsToContents();table->horizontalHeader()->setStretchLastSection(false);
    for(int column=0;column<table->columnCount();++column) {
        int minimum=std::max(40,headerMinimum(table,column));
        for(int row=0;row<table->rowCount();++row)if(auto* widget=table->cellWidget(row,column))
            minimum=std::max(minimum,std::max(widget->minimumWidth(),widget->minimumSizeHint().width()));
        table->setColumnWidth(column,std::clamp(table->columnWidth(column),minimum,std::max(minimum,320)));
    }
    table->setProperty("editorColumnsSized",key);
}
}
