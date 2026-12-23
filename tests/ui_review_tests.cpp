#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include <QAction>
#include <QApplication>
#include <QDockWidget>
#include <QHeaderView>
#include <QLabel>
#include <QScrollBar>
#include <QTableWidget>
#include <QTest>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <iostream>
using namespace multra;
// D863: the findings of the UI review of 2026-12-23 that no other test holds (1, 4, 7 and 8 of ui-review-2026-12-23).
namespace {
void require(bool ok, const char* what) { if (!ok) throw std::runtime_error(what); }
template <class T> T* item(QWidget& root, const char* name) { auto* value = root.findChild<T*>(name); require(value, name); return value; }
void settle() { for (int n = 0; n < 3; ++n) { QApplication::processEvents(); QTest::qWait(15); } }
void run(const std::filesystem::path& data, const QString& language) {
    EditorWindow w(data, language); w.resize(1536, 816); w.show(); settle();
    w.openFile(QString::fromStdString((data / "projects" / "four-leg-eight-phase.traffic.json").string())); settle();
    // 1: an enabled button of a panel's toolbar has a frame, as a disabled one has; the window's own icons have none.
    const auto framed = [&](const char* key) {
        auto* action = item<QAction>(w, key); QToolButton* button = nullptr;
        for (auto* o : action->associatedObjects()) if (auto* b = qobject_cast<QToolButton*>(o); b && b->isVisible()) button = b;
        require(button, "Setup: the button is not on screen");
        const auto image = button->grab().toImage(); const int y = image.height() / 2; const auto ground = image.pixelColor(image.width() / 2, 2);
        return std::abs(image.pixelColor(0, y).lightness() - ground.lightness()) > 20;
    };
    auto* demand = item<QDockWidget>(w, "editorObjectGroupDemandDock"); demand->show(); demand->raise(); settle();
    require(item<QAction>(w, "editorAddRoute")->isEnabled() && framed("editorAddRoute"), "An enabled panel button has no frame");
    require(!framed("editorFit"), "The window's icon toolbars are not flat");
    // 4: a route begins with its ends' names, and a cut column takes the room its table has to spare.
    auto* routes = item<QTableWidget>(w, "editorRouteTable"); require(routes->rowCount() > 0, "Setup: no routes");
    require(routes->item(0, 1)->text().startsWith(QString::fromUtf8("West approach → East exit")), "A route does not begin with its ends");
    const auto total = [&] { int all = 0; for (int c = 0; c < routes->columnCount(); ++c) all += routes->columnWidth(c); return all; };
    const auto needed = [&] { int most = 0; for (int r = 0; r < routes->rowCount(); ++r) most = std::max(most, routes->fontMetrics().horizontalAdvance(routes->item(r, 1)->text())); return most; };
    require(needed() > 320 && total() <= routes->viewport()->width(), "Setup: the routes do not need, or have no room for, more than the cap");
    require(routes->columnWidth(1) >= needed(), "A column is cut beside empty space");
    w.resize(700, 816); settle(); require(routes->columnWidth(1) < needed() && routes->columnWidth(1) >= 320, "A narrower table did not take the spare room back");
    w.resize(1536, 816); settle(); require(routes->columnWidth(1) >= needed(), "The spare room was not given again");
    routes->setColumnWidth(1, 200); w.resize(1500, 816); settle(); require(routes->columnWidth(1) == 200, "A resize undid a width the user chose");
    auto* control = item<QDockWidget>(w, "editorObjectGroupControlDock"); control->show(); control->raise(); settle();
    auto* controllers = item<QTableWidget>(w, "editorProgramTable"); const auto* timing = controllers->item(0, 2);
    require(controllers->columnWidth(2) >= QFontMetrics(timing->font()).horizontalAdvance(timing->text()), "The controller's timing is cut");
    // 7: an empty Problems table says so in its middle, not as a row.
    auto* found = item<QDockWidget>(w, "editorObjectGroupProblemsDock"); found->show(); found->raise(); settle();
    auto* problems = item<QTableWidget>(w, "editorProblemTable"); auto* note = problems->viewport()->findChild<QLabel*>("editorEmptyNote");
    require(problems->rowCount() == 0 && note && note->isVisible() && !note->text().isEmpty() && note->alignment() == Qt::AlignCenter && note->size() == problems->viewport()->size(),
            "An empty Problems table does not say so in its middle");
    // 8: the icons-only palette on a 680 px window: no title cut to an ellipsis, every tool without scrolling.
    item<QAction>(w, "editorWorkspaceDrawing")->trigger(); w.resize(1280, 680); settle();
    require(item<QAction>(w, "editorPaletteIconsOnly")->isChecked(), "Setup: the palette is not icons only");
    auto* tree = item<QTreeWidget>(w, "editorObjectPalette"); auto* dock = item<QDockWidget>(w, "editorPaletteDock");
    require(dock->windowTitle().isEmpty() && !dock->accessibleName().isEmpty(), "The icons-only palette has a title it cannot show");
    require(tree->verticalScrollBar()->maximum() == 0, "The icons-only palette scrolls");
    w.resize(1536, 816); settle(); require(!dock->windowTitle().isEmpty(), "The named palette lost its title");
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv); useTestStorage();
    try { require(argc > 1, "Expected data directory"); for (const auto* language : {"en", "th"}) run(argv[1], language); std::cout << "ui review tests passed\n"; return 0; }
    catch (const std::exception& e) { std::cerr << "ui review tests failed: " << e.what() << "\n"; return 1; }
}
