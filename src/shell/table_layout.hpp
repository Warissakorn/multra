#pragma once
class QTableWidget;
class QTabWidget;
namespace multra {
// Size initial object columns once, cap long prose, then retain user-resized widths on refresh.
void fitTableColumns(QTableWidget*);
// A fitted table whose column's texts changed: the column grows to show them, up to the cap or the room to spare (D890).
void widenTableColumn(QTableWidget* table, int column);
// D707: widens each column to at least its header's text, as fitTableColumns does; for a table that is empty when
// shown or whose content fit (resizeColumnsToContents) can leave a header cut. A Stretch column is held by the
// header's minimum, which Qt applies only while the other columns leave the Stretch columns some room.
void fitHeaderWidths(QTableWidget*);
void sizeTabPages(QTabWidget*);
}
