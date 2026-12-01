#pragma once
class QDockWidget;
class QMainWindow;
namespace multra {
// Transfer palette width to the canvas; presets supply their intended Properties width.
void resizePalette(QMainWindow& window,int requested,int inspectorWidth=-1);
// D712: whether the user can see a dock. Qt keeps a dock behind another tab of its tab group
// "visible" (isVisible() is true, moved outside the window), so isVisible() alone cannot say. Qt's
// visibilityChanged does: it reports a tab picked or left, a dock shown, hidden or floated. A dock is
// in front when it is visible and its last report was "shown". trackInFront starts recording those
// reports for a dock (once per dock; later calls do nothing); call it before connecting anything
// else to that dock's visibilityChanged, so those slots already read the new state. Until its first
// report a tracked dock counts as in front when visible, and a visible floating dock always does (no
// report comes when a dock floats out from behind a tab). An untracked dock counts as isVisible().
void trackInFront(QDockWidget* dock);
bool dockInFront(const QDockWidget* dock);
}
