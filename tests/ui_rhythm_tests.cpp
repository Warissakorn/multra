#include "../src/editor/ui_design_tokens.hpp"
#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include <QAbstractButton>
#include <QAction>
#include <QApplication>
#include <QComboBox>
#include <QDockWidget>
#include <QHeaderView>
#include <QImage>
#include <QLabel>
#include <QLineEdit>
#include <QMenuBar>
#include <QScrollArea>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTabBar>
#include <QTableWidget>
#include <QTest>
#include <QToolButton>
#include <QTreeWidget>
#include <algorithm>
#include <iostream>
#include <map>
#include <set>
#include <stdexcept>
#include <optional>
using namespace multra;
// D865 (UI_GEOMETRY §6): a run moves nothing up or down; text stands in the middle of its box; lines above and beside the
// canvas are as low as their text allows.
namespace {
void require(bool ok, const QString& what) { if (!ok) throw std::runtime_error(what.toStdString()); }
template <class T> T* item(QWidget& root, const char* name) { auto* value = root.findChild<T*>(name); require(value, name); return value; }
void settle() { for (int n = 0; n < 3; ++n) { QApplication::processEvents(); QTest::qWait(10); } }
// How far the middle of the ink in `text` is from the middle of `box`, in logical pixels; both in the picture's coordinates.
std::optional<double> offCentre(const QImage& image, QRect text, QRectF box) {
    const double ratio = image.devicePixelRatio();
    const QRect area = QRect(qRound(text.x() * ratio), qRound(text.y() * ratio), qRound(text.width() * ratio), qRound(text.height() * ratio)).intersected(image.rect());
    std::map<int, int> shades; for (int y = area.top(); y <= area.bottom(); ++y) for (int x = area.left(); x <= area.right(); ++x) ++shades[qGray(image.pixel(x, y))];
    if (shades.empty()) return {};
    const int ground = std::max_element(shades.begin(), shades.end(), [](const auto& a, const auto& b) { return a.second < b.second; })->first;
    int top = -1, bottom = -1;
    for (int y = area.top(); y <= area.bottom(); ++y) for (int x = area.left(); x <= area.right(); ++x) if (std::abs(qGray(image.pixel(x, y)) - ground) > 70) { if (top < 0) top = y; bottom = y; break; }
    if (top < 0) return {};
    return (top + bottom + 1) / 2. / ratio - box.center().y();
}
// Every text of `root` is written as a capital H, whose height all sizes share, measured, and put back.
int centred(QWidget& root, const char* where) {
    int count = 0;
    const auto check = [&](const QString& what, const QImage& image, const QRect& text, const QRectF& box) {
        const auto off = offCentre(image, text, box); if (!off) return;
        ++count; require(std::abs(*off) <= 1.01, QString("%1: %2 stands %3 px off the middle of %4 px").arg(where, what).arg(*off).arg(box.height()));
    };
    for (auto* w : root.findChildren<QWidget*>()) {
        if (!w->isVisible() || w->visibleRegion().isEmpty()) continue;
        const auto name = w->objectName().isEmpty() ? QString(w->metaObject()->className()) : w->objectName();
        if (auto* button = qobject_cast<QAbstractButton*>(w)) {
            auto* tool = qobject_cast<QToolButton*>(w); if (button->text().isEmpty() || (tool && tool->toolButtonStyle() == Qt::ToolButtonIconOnly) || button->property("editorSectionHeader").toBool()) continue;
            const auto text = button->text(); const auto icon = button->icon(); button->setIcon({}); button->setText("H");
            check(name, button->grab().toImage(), button->rect().adjusted(button->isCheckable() && !tool ? 20 : 5, 3, -5, -3), button->rect()); button->setText(text); button->setIcon(icon);
        } else if (auto* label = qobject_cast<QLabel*>(w)) {
            if (label->text().isEmpty() || label->height() > 30) continue;
            const auto text = label->text(); label->setText("H"); check(name, label->grab().toImage(), label->rect().adjusted(1, 1, -1, -1), label->rect()); label->setText(text);
        } else if (auto* combo = qobject_cast<QComboBox*>(w)) {
            const int at = combo->currentIndex(); if (combo->isEditable() || at < 0) continue;
            const QSignalBlocker quiet(combo); const auto text = combo->itemText(at); combo->setItemText(at, "H");
            check(name, combo->grab().toImage(), combo->rect().adjusted(4, 3, -30, -3), combo->rect()); combo->setItemText(at, text);
        } else if (auto* edit = qobject_cast<QLineEdit*>(w)) {
            const QSignalBlocker quiet(edit); const auto text = edit->text(); edit->setText("H");
            if (auto* spin = qobject_cast<QAbstractSpinBox*>(edit->parentWidget())) check(spin->objectName(), spin->grab().toImage(), spin->rect().adjusted(4, 3, -26, -3), spin->rect());
            else check(name, edit->grab().toImage(), edit->rect().adjusted(4, 3, -4, -3), edit->rect());
            edit->setText(text);
        } else if (auto* table = qobject_cast<QTableWidget*>(w)) {
            const QSignalBlocker quiet(table); table->clearSelection();
            for (int c = 0; c < table->columnCount(); ++c) {
                if (table->isColumnHidden(c) || table->columnViewportPosition(c) + table->columnWidth(c) > table->viewport()->width()) continue; // only whole columns
                if (auto* title = table->horizontalHeaderItem(c); title && table->horizontalHeader()->isVisible()) {
                    auto* header = table->horizontalHeader(); const auto text = title->text(); title->setText("H"); // before the box: a column may fit its title
                    const QRect box(header->sectionViewportPosition(c), 0, header->sectionSize(c), header->height()); check(name + " header", header->viewport()->grab().toImage(), box.adjusted(3, 2, -3, -2), box); title->setText(text);
                }
                if (auto* cell = table->rowCount() ? table->item(0, c) : nullptr; cell && !table->cellWidget(0, c) && !(cell->flags() & Qt::ItemIsUserCheckable)) {
                    const auto box = table->visualItemRect(cell); const auto text = cell->text(); cell->setText("H");
                    check(name + " cell", table->viewport()->grab().toImage(), box.adjusted(4, 3, -4, -3), box); cell->setText(text);
                }
            }
        } else if (auto* tree = qobject_cast<QTreeWidget*>(w)) {
            for (int g = 0; g < tree->topLevelItemCount(); ++g) for (auto* row : {tree->topLevelItem(g), tree->topLevelItem(g)->child(0)}) {
                if (!row || row->text(0).isEmpty()) continue;
                const auto box = tree->visualItemRect(row); if (!tree->viewport()->rect().contains(box)) continue;
                const auto text = row->text(0); const auto icon = row->icon(0); row->setIcon(0, {}); row->setText(0, "H");
                check(name + " row", tree->viewport()->grab().toImage(), box.adjusted(18, 2, -40, -2), box); row->setText(0, text); row->setIcon(0, icon);
            }
        } else if (auto* tabs = qobject_cast<QTabBar*>(w)) {
            for (int i = 0; i < tabs->count(); ++i) if (tabs->isTabVisible(i)) {
                const auto text = tabs->tabText(i); tabs->setTabText(i, "H"); const auto box = tabs->tabRect(i);
                check(name + " tab", tabs->grab().toImage(), box.adjusted(3, 4, -3, -4), box); tabs->setTabText(i, text);
            }
        }
    }
    return count;
}
void run(const std::filesystem::path& data, const QString& language, const char* project) {
    EditorWindow w(data, language); w.resize(1536, 816); w.show(); settle();
    w.openFile(QString::fromStdString((data / "projects" / project).string())); settle();
    // The tools show without scrolling, and the two lines above the canvas take one row of text each.
    auto* tools = item<QTreeWidget>(w, "editorObjectPalette"); require(tools->verticalScrollBar()->maximum() == 0, "The named palette scrolls on a laptop's screen");
    require(tools->visualItemRect(tools->topLevelItem(0)->child(0)).height() <= editorDesign::controlHeight, "A tool's row is taller than a control");
    for (const char* line : {"editorScope", "editorRunInfo"}) require(item<QLabel>(w, line)->height() <= editorDesign::controlHeight + 2, QString("%1 is taller than one row").arg(line));
    // A run moves nothing: every widget keeps its place and height from its second step on.
    auto* step = item<QAction>(w, "editorStep"); step->trigger(); settle();
    std::map<QWidget*, std::pair<int, int>> places; std::set<QString> words;
    for (auto* x : w.findChildren<QWidget*>()) if (x->isVisible()) places[x] = {x->mapTo(&w, QPoint()).y(), x->height()};
    auto* scroll = item<QScrollArea>(w, "editorSignalStatusScroll"); const int whole = scroll->widget()->sizeHint().height();
    require(whole <= 440, QString("The signal status asks for %1 px").arg(whole));
    auto* why = scroll->findChild<QLabel*>(places.contains(w.findChild<QLabel*>("editorSignalStatusWhy")) ? "editorSignalStatusWhy" : "editorSignalStatusRing1Why");
    for (int i = 0; i < 900; ++i) {
        step->trigger(); QApplication::processEvents(); words.insert(why->toolTip().section(' ', 0, 1));
        if (scroll->widget()->sizeHint().height() != whole) require(false, "The signal status changed its height in a run: " + why->text());
        if (i % 5 == 0) for (const auto& [x, was] : places) if (x->isVisible() && std::pair{x->mapTo(&w, QPoint()).y(), x->height()} != was) require(false, "A run moved " + x->objectName() + ": " + why->text());
    }
    require(words.size() > 2, "The run never changed its words"); // forcing
}
void middle(const std::filesystem::path& data, const QString& language) {
    EditorWindow w(data, language); w.resize(1536, 900); w.show(); settle();
    w.openFile(QString::fromStdString((data / "projects" / "four-leg-eight-phase.traffic.json").string())); settle();
    w.canvas()->select(w.history().document().network.links[0].id); settle();
    int count = centred(w, "window");
    auto* menu = w.menuBar()->actions().front(); const auto text = menu->text(); menu->setText("H"); const auto box = w.menuBar()->actionGeometry(menu);
    if (const auto off = offCentre(w.menuBar()->grab().toImage(), box.adjusted(2, 2, -2, -2), QRectF(w.menuBar()->rect()))) require(std::abs(*off) <= 1.01, "The menu bar's text is off its middle");
    menu->setText(text);
    item<QAction>(w, "editorWorkspaceTables")->trigger(); settle();
    for (const char* group : {"Network", "Demand", "Control", "Results"}) {
        auto* dock = item<QDockWidget>(w, QString("editorObjectGroup%1Dock").arg(group).toUtf8().constData()); dock->show(); dock->raise(); settle(); count += centred(*dock, group);
        // An empty table's headers are whole: they kept Qt's 100 px, which cut the longer ones at both ends.
        for (auto* table : dock->findChildren<QTableWidget*>()) if (table->isVisible()) for (int c = 0; c < table->columnCount(); ++c) if (!table->isColumnHidden(c) && table->horizontalHeaderItem(c))
            require(table->columnWidth(c) >= QFontMetrics(table->horizontalHeader()->font()).horizontalAdvance(table->horizontalHeaderItem(c)->text()), table->objectName() + " cuts a header: " + table->horizontalHeaderItem(c)->text());
    }
    require(count > 50, QString("Only %1 texts were measured").arg(count)); // forcing
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try {
        require(argc > 2, "Expected data directory and language"); const std::filesystem::path data(argv[1]); const QString language(argv[2]);
        { QImage low(20, 24, QImage::Format_RGB32); low.fill(Qt::white); for (int y = 12; y < 20; ++y) low.setPixel(8, y, qRgb(0, 0, 0)); // forcing: 4 px low is seen
          const auto off = offCentre(low, low.rect(), low.rect()); require(off && *off == 4 - .0, "The measure misses text off its middle"); }
        middle(data, language); run(data, language, "four-leg-eight-phase.traffic.json");
        std::cout << "ui rhythm tests passed\n"; return 0;
    } catch (const std::exception& e) { std::cerr << "ui rhythm tests failed: " << e.what() << "\n"; return 1; }
}
