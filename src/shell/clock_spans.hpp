#pragma once
#include "../core/signal_actuation_types.hpp"
#include <QString>
#include <optional>
#include <vector>

namespace multra {
// SIGNAL_ACTUATION §14 (D870): times of day as one line of text, "06:00-08:00, 16:00-18:00". A span over midnight
// ("22:00-06:00") is read as its two parts. Blank is none; nothing when the text cannot be read.
std::optional<std::vector<ClockSpan>> clockSpans(const QString&);
QString clockSpansText(const std::vector<ClockSpan>&);
QString clockOfDay(double seconds); // HH:MM, with seconds only when there are some; 24:00 is the end of the day
}
