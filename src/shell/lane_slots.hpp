#pragma once
#include "../model/network/network.hpp"
#include <QString>
#include <functional>
#include <string>

class QComboBox;
namespace multra {
// The lanes and Connector paths a signal head or a detector can stand on, as one list: "Main St · lane 2",
// names first, the way the canvas shows them. Each entry carries the length of its lane or path.
using ShellText = std::function<QString(const char*)>;
QString laneSlotLabel(const Network&, const LaneReference&, const std::string& connectorId, const ShellText&);
void addLaneSlots(QComboBox*, const Network&, const ShellText&);
void selectLaneSlot(QComboBox*, const LaneReference&, const std::string& connectorId);
struct LaneSlotChoice { LaneReference lane; std::string connectorId; double length{}; };
LaneSlotChoice chosenLaneSlot(const QComboBox*);
}
