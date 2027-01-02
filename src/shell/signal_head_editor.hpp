#pragma once
#include "object_tab_context.hpp"
#include "../model/network/network.hpp"
#include "../model/network/right_of_way.hpp"
#include <QString>
#include <functional>
#include <optional>
#include <string>

class QWidget;
namespace multra {
// What a head shows, in words: "Main · 2 East" for a signal group of a controller, "Legacy program p"
// otherwise. `text` is the window's translation.
QString signalLabel(const ProjectDocument&, const std::function<QString(const char*)>& text,
                    const std::string& controllerId, int groupNumber, const std::string& programId);
// The same for a head, with its second phase (PERMITTED_TURNS, D869): "Main · 5 East right, also phase 2".
QString headLabel(const ProjectDocument&, const std::function<QString(const char*)>& text, const NetworkSignalHead&);
// D700 (M2.7b): the Signal head dialog -- the lane or connector path and stop-line station a head stands
// at, and the signal group it shows. It is opened by the Signal heads toolbar (Add, Edit) and by a click
// of the head tool (`placed`), and commits as one History step through the context. A new head shows the
// group the last committed one showed, so heads are placed approach by approach without a choice each
// time. "New signal controller..." is `newController`: the controllers tab's dialog, returning the id it
// committed (empty when cancelled).
class SignalHeadEditor {
public:
    SignalHeadEditor(QWidget* parent, ObjectTabContext, std::function<std::string()> newController, std::function<PriorityDefaults()>,
                     double turnOnRedGap); // the gap the dialog first offers: loadTurnOnRedGap
    void edit(const std::string& id = {}, const std::optional<HeadPlacement>& placed = {});
private:
    QString text(const char* key) const;
    QWidget* parent_;
    ObjectTabContext context_;
    std::function<std::string()> newController_;
    std::function<PriorityDefaults()> priorityDefaults_;
    double turnOnRedGap_;
    std::string last_; // "c:<controller>#<group>" or "p:<program>" the last head took; the next defaults to it
};
}
