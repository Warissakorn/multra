#pragma once
class QTableWidget;
class QTabWidget;
namespace multra {
// Size initial object columns once, cap long prose, then retain user-resized widths on refresh.
void fitTableColumns(QTableWidget*);
// D707: widens each column to at least its header's text, as fitTableColumns does; for a table that is empty when
// shown or whose content fit (resizeColumnsToContents) can leave a header cut. A Stretch column is held by the
// header's minimum, which Qt applies only while the other columns leave the Stretch columns some room.
void fitHeaderWidths(QTableWidget*);
void sizeTabPages(QTabWidget*);
}
