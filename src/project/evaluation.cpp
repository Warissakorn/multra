#include "evaluation.hpp"
#include "csv_format.hpp"
#include "random_streams_codec.hpp"
#include "input_manifest.hpp"
#include "los_output.hpp"
#include "node_output.hpp"
#include "signal_output.hpp"
#include "json.hpp"
#include "demand_paths.hpp"
#include "../model/network/right_of_way.hpp"
#include "../model/network/travel_time.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <cmath>
#include <optional>
#include <set>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

namespace multra {
QueueDefinition loadQueueDefinition(const std::filesystem::path& dataDirectory,InputManifest* manifest) {
    try {
        const auto j=readInputJson(dataDirectory / "evaluation" / "queue-counter.json",
                                   "evaluation/queue-counter.json",manifest);
        QueueDefinition q{j.at("beginSpeed").get<double>() / 3.6, j.at("endSpeed").get<double>() / 3.6,
                          j.at("maxHeadway").get<double>()};
        for (const double v : {q.beginSpeed, q.endSpeed, q.maxGap})
            if (!(std::isfinite(v) && v >= 0)) throw std::runtime_error("range");
        if (q.endSpeed < q.beginSpeed) throw std::runtime_error("order");
        return q;
    } catch (const std::exception&) { throw std::runtime_error("EDIT_CATALOG_READ"); }
}
namespace {
std::string linkLabel(const Network& network, const std::string& id) {
    for (const auto& link : network.links)
        if (link.id == id) return link.name.empty() ? id : link.name;
    return id;
}
}
std::string queueRowName(const AuthoredQueueCounter& c) { return c.name.empty() ? c.id : c.name; }
std::vector<std::string> replacedApproaches(const Network& network, const AuthoredQueueCounter& c) {
    std::vector<std::string> links;
    for (const auto& link : network.links) {
        const bool measured = std::any_of(c.lines.begin(), c.lines.end(), [&](const auto& l) {
            return !l.point && std::any_of(network.signalHeads.begin(), network.signalHeads.end(), [&](const auto& h) {
                return h.id == l.referenceId && h.connectorId.empty() && h.lane.linkId == link.id; });
        });
        if (measured) links.push_back(link.id);
    }
    return links;
}
EvaluationSpec evaluationSpec(const ProjectDocument& document, const RunSnapshot& snapshot,
                              const std::filesystem::path& dataDirectory,InputManifest* manifest) {
    EvaluationSpec spec;
    spec.queue = loadQueueDefinition(dataDirectory,manifest);
    if (document.definition && document.definition->evaluation) {
        spec.warmup = document.definition->evaluation->warmup;
        spec.end = document.definition->evaluation->end; // none: the end of the run, unbounded
        // M5.9 (D146): the run goes on past the duration, so the window's end is the authored one.
        if (const auto cooldown = document.definition->evaluation->cooldown; cooldown > 0) {
            spec.cooldown = cooldown;
            if (!spec.end) spec.end = document.definition->duration;
        }
    }
    std::map<std::string, std::size_t> movementOfAuthored;
    if (document.definition) {
        std::map<std::pair<std::string, std::string>, std::size_t> movementOfPair;
        for (const auto& route : document.definition->routes) {
            if (route.segmentIds.empty()) continue;
            const std::pair key{route.segmentIds.front(), route.segmentIds.back()};
            auto [it, added] = movementOfPair.try_emplace(key, spec.movementNames.size());
            if (added)
                spec.movementNames.push_back(linkLabel(document.network, key.first) + " → " +
                                             linkLabel(document.network, key.second));
            movementOfAuthored[route.id] = it->second;
        }
    }
    // A route no author drew -- a routeless path (M2.1.1) -- is a movement by the Links its lane
    // sections belong to, first and last, grouped and named exactly as an authored one. A stub
    // (M3.2.8b) is never one: no vehicle arrives on it, so it would only be an empty row.
    const auto stub = [&](const std::string& id) {
        return std::any_of(snapshot.scenario.routeDeadEnds.begin(), snapshot.scenario.routeDeadEnds.end(),
                           [&](const auto& d) { return d.routeId == id; });
    };
    const auto table = runtimeSections(snapshot.network);
    const auto linkOf = [&](const std::string& segment) -> std::string {
        for (const auto& section : table.sections) if (section.id == segment) return section.linkId;
        return {};
    };
    std::map<std::pair<std::string, std::string>, std::size_t> movementOfLinks;
    if (document.definition)
        for (const auto& route : document.definition->routes)
            if (!route.segmentIds.empty())
                movementOfLinks.try_emplace({route.segmentIds.front(), route.segmentIds.back()}, movementOfAuthored[route.id]);
    for (const auto& route : snapshot.scenario.routes) {
        const auto origin = snapshot.routeOrigins.find(route.id);
        if (const auto it = movementOfAuthored.find(origin == snapshot.routeOrigins.end() ? route.id : origin->second);
            it != movementOfAuthored.end()) { spec.movementOfRoute[route.id] = it->second; continue; }
        if (route.segmentIds.empty() || stub(route.id)) continue;
        // D841: a routeless change or lap exit starts part-way; its movement is from the input's Link.
        const auto entry = routelessEntryLink(route.id);
        const std::pair key{entry.empty() ? linkOf(route.segmentIds.front()) : entry, linkOf(route.segmentIds.back())};
        if (key.first.empty() || key.second.empty()) continue;
        auto [it, added] = movementOfLinks.try_emplace(key, spec.movementNames.size());
        if (added)
            spec.movementNames.push_back(linkLabel(document.network, key.first) + " \u2192 " +
                                         linkLabel(document.network, key.second));
        spec.movementOfRoute[route.id] = it->second;
    }
    // Counter lines are places on runtime segments (M3.2.6b). A head's is where the core stops
    // traffic for it, read from the compiled scenario, so a head-derived counter measures exactly
    // the line it always did.
    const auto& network = snapshot.network;
    const auto headLine = [&](const std::string& id) -> std::optional<CounterLine> {
        for (const auto& h : snapshot.scenario.signalHeads) if (h.id == id) return CounterLine{h.segmentId, h.position};
        return std::nullopt;
    };
    std::set<std::string> replaced; // Links an authored counter measures heads on: their derived row goes
    std::vector<QueueCounter> authored;
    for (const auto& c : network.queueCounters) {
        QueueCounter counter{queueRowName(c), {}};
        for (const auto& l : c.lines) {
            std::optional<CounterLine> line;
            if (l.point) {
                if (const auto at = locateControlPoint(network, table, *l.point)) line = CounterLine{at->segment, at->position};
            } else if (!(line = headLine(l.referenceId))) {
                for (const auto& w : network.rightOfWay.waitingLines)
                    if (w.id == l.referenceId)
                        if (const auto at = locateControlPoint(network, table, w.point)) line = CounterLine{at->segment, at->position};
            }
            if (line) counter.lines.push_back(*line);
        }
        // A line that no longer resolves measures nothing; a counter with none is not a row.
        if (counter.lines.empty()) continue;
        for (auto& link : replacedApproaches(network, c)) replaced.insert(std::move(link));
        authored.push_back(std::move(counter));
    }
    for (const auto& link : network.links) {
        // One row per approach (A23): an authored counter over any of its heads replaces it.
        if (replaced.contains(link.id)) continue;
        QueueCounter counter{link.name.empty() ? link.id : link.name, {}};
        for (const auto& head : network.signalHeads)
            if (head.connectorId.empty() && head.lane.linkId == link.id)
                if (const auto line = headLine(head.id)) counter.lines.push_back(*line);
        if (!counter.lines.empty()) spec.counters.push_back(std::move(counter));
    }
    for (auto& c : authored) spec.counters.push_back(std::move(c));
    // M8.5 (D160): each lot is a row, named by its zone, and its gate a queue counter -- one line at
    // the end of every distinct last segment of its gate routes, where the gate holds traffic.
    for (const auto& lot : document.zones.parkingLots) {
        std::string name = lot.id;
        for (const auto& z : document.zones.zones) if (z.id == lot.zoneId && !z.name.empty()) name = z.name;
        spec.lots.push_back({name, lot.id});
        QueueCounter gate{name + " gate", {}};
        for (const auto& compiled : snapshot.scenario.parkingLots) {
            if (compiled.id != lot.id) continue;
            for (const auto& id : compiled.gateRouteIds)
                for (const auto& route : snapshot.scenario.routes) {
                    if (route.id != id || route.segmentIds.empty()) continue;
                    for (const auto& segment : snapshot.scenario.segments)
                        if (segment.id == route.segmentIds.back()) {
                            const CounterLine line{segment.id, segment.length};
                            if (std::find(gate.lines.begin(), gate.lines.end(), line) == gate.lines.end()) gate.lines.push_back(line);
                        }
                }
        }
        if (!gate.lines.empty()) spec.counters.push_back(std::move(gate));
    }
    // M4.1 A4 (D856): the actuated controllers of this run, phases named as the editor names them.
    if (document.definition) for (const auto& compiled : snapshot.scenario.actuatedControllers)
        for (const auto& c : document.definition->signalControllers) if (c.id == compiled.id) {
            SignalPhaseSpec s{c.id, c.name.empty() ? c.id : c.name, {}};
            for (const auto& g : c.groups) s.phases.push_back(std::to_string(g.number) + (g.name.empty() ? "" : " " + g.name));
            spec.signalPhases.push_back(std::move(s));
        }
    // M5.4 (D133): every authored section is a row, even one whose lines no longer resolve.
    for (const auto& section : network.travelTimeSections) {
        SectionSpec s{section.name.empty() ? section.id : section.name, {}, {}, {}, linkLabel(document.network, section.start.linkId)};
        if (section.controlType) s.controlType = sectionControlName(*section.controlType); // M5.5
        for (const auto& at : locateSectionLine(network, table, section.start)) s.start.push_back({at.segment, at.position});
        for (const auto& at : locateSectionLine(network, table, section.end)) s.end.push_back({at.segment, at.position});
        spec.sections.push_back(std::move(s));
    }
    std::map<std::string, CounterLine> headLines;
    for (const auto& h : snapshot.scenario.signalHeads) headLines[h.id] = {h.segmentId, h.position};
    spec.nodes = nodeSpecs(network, table, headLines); // S0.3 (D264)
    // M5.5 (D134): the pack is read only when a letter can be given, so other projects' input
    // manifests are unchanged.
    if (std::any_of(spec.sections.begin(), spec.sections.end(), [](const auto& s) { return s.controlType.has_value(); }) ||
        std::any_of(spec.nodes.begin(), spec.nodes.end(), [](const auto& n) { return n.controlType.has_value(); }))
        spec.los = loadLosPack(dataDirectory, manifest);
    return spec;
}
std::vector<LosInput> losInputs(const MovementReport& r) {
    std::vector<LosInput> inputs;
    for (const auto& s : r.sections) inputs.push_back({s.approach, s.controlType, static_cast<double>(s.vehicles), s.meanDelay});
    return inputs;
}
Json movementJson(const MovementReport& r) {
    Json j;
    j["validated"] = false;
    j["measure"] = "simulated movement delay, not HCM control delay; one run";
    if (r.randomStreams == RandomStreams::perInput) j["randomStreams"] = randomStreamsName(r.randomStreams); // IS8: only then, so shared keeps its bytes
    j["movements"] = Json::array();
    for (const auto& m : r.movements) {
        j["movements"].push_back({{"movement", m.name}, {"vehicles", m.vehicles},
                                  {"meanDelay", m.meanDelay ? Json(*m.meanDelay) : Json(nullptr)},
                                  {"meanTravelTime", m.meanTravelTime ? Json(*m.meanTravelTime) : Json(nullptr)},
                                  {"unfinished", m.unfinished}});
        if (m.diverted) j["movements"].back()["diverted"] = *m.diverted; // D581: only with the key
    }
    j["queues"] = Json::array();
    for (const auto& q : r.queues)
        j["queues"].push_back({{"approach", q.name}, {"meanLength", q.meanLength}, {"maxLength", q.maxLength}});
    j["completed"] = r.completed; j["notInMovement"] = r.unassigned; j["meanDelay"] = r.meanDelay ? Json(*r.meanDelay) : Json(nullptr);
    j["pending"] = r.pending; j["active"] = r.active; j["safetyClamps"] = r.safetyClamps; j["time"] = r.time;
    j["laneChanges"] = r.laneChanges;
    if (r.redRunning) j["redRunning"] = *r.redRunning; // B-9 (D238): only with the keys
    if (r.diverted) j["diverted"] = *r.diverted; // D581: only with the key
    if (r.removed) j["removed"] = *r.removed; // D613: only with the key
    j["evaluationPeriod"] = {{"warmup", r.warmup}, {"end", r.evaluationEnd}}; // M5.3
    if (r.cooldown) j["evaluationPeriod"]["cooldown"] = *r.cooldown; // M5.9: only with one
    if (!r.sections.empty()) { // M5.4: only with a section, so other projects keep their bytes
        j["sections"] = Json::array();
        for (const auto& row : r.sections)
            j["sections"].push_back({{"section", row.name}, {"vehicles", row.vehicles},
                                     {"meanTravelTime", row.meanTravelTime ? Json(*row.meanTravelTime) : Json(nullptr)},
                                     {"meanDelay", row.meanDelay ? Json(*row.meanDelay) : Json(nullptr)},
                                     {"unfinished", row.unfinished},
                                     {"controlType", row.controlType ? Json(*row.controlType) : Json(nullptr)},
                                     {"los", losCell(row.meanDelay, row.controlType, r.los).empty() ? Json(nullptr)
                                                                                                  : Json(losCell(row.meanDelay, row.controlType, r.los))}});
        addLosJson(j, losInputs(r), r.los); // M5.5
    }
    addNodesJson(j, r); // S0.3: only with a Node
    if (!r.lots.empty()) { // M8.5: only with a lot, so other projects keep their bytes
        Json rows = Json::array();
        for (const auto& l : r.lots)
            rows.push_back({{"lot", l.name}, {"capacity", l.capacity}, {"occupancyEnd", l.occupancyEnd},
                            {"occupancyMean", l.occupancyMean}, {"occupancyPeak", l.occupancyPeak},
                            {"admitted", l.admitted}, {"departed", l.departed},
                            {"gateWaitMean", l.gateWaitMean ? Json(*l.gateWaitMean) : Json(nullptr)},
                            {"gateWaitMax", l.gateWaitMax ? Json(*l.gateWaitMax) : Json(nullptr)},
                            {"waitedOverTick", l.waitedOverTick}, {"endParked", l.endParked},
                            {"endAtGate", l.endAtGate}, {"endInExitQueue", l.endInExitQueue}});
        j["lots"] = {{"validated", false},
                     {"measure", "simulated lot occupancy, flows and gate wait (end of gate service to admission); one run"},
                     {"rows", rows}};
        j["parked"] = r.parked;
    }
    addSignalPhasesJson(j, r); // M4.1 A4: only with an actuated controller
    return j;
}
Json laneChangeJson(const LaneChangeReport& r) {
    Json j;
    j["validated"] = false;
    j["measure"] = "mandatory lane changes and dead-end waits, by the movement a vehicle arrived on; one run";
    j["rows"] = Json::array();
    for (const auto& row : r.rows) {
        // Nearest-rank quantiles, and the share of changes at most 20 m from the reference.
        const auto spread = [](std::vector<double> values) {
            if (values.empty()) return Json(nullptr);
            std::sort(values.begin(), values.end());
            const auto rank = [&](double q) {
                const auto k = static_cast<std::size_t>(std::ceil(q * static_cast<double>(values.size())));
                return values[std::clamp<std::size_t>(k, 1, values.size()) - 1];
            };
            const auto near = std::count_if(values.begin(), values.end(), [](double d) { return d <= 20; });
            return Json{{"min", rank(0)}, {"p10", rank(0.1)}, {"median", rank(0.5)}, {"p90", rank(0.9)},
                        {"max", rank(1)}, {"within20m", static_cast<double>(near) / static_cast<double>(values.size())}};
        };
        j["rows"].push_back({{"movement", row.name}, {"changes", row.changes}, {"changedVehicles", row.changedVehicles},
                             {"positions", row.beforeDeadEnd.size()}, {"unplaced", row.unplaced},
                             {"beforeDeadEnd", spread(row.beforeDeadEnd)}, {"fromNetworkEdge", spread(row.atDistance)},
                             {"waitingVehicles", row.waitingVehicles}, {"waitSeconds", row.waitSeconds},
                             {"longestWait", row.longestWait}});
        // D95, written only when there is one, so a run without discretionary changes reads as before.
        if (row.discretionaryChanges) j["rows"].back()["discretionaryChanges"] = row.discretionaryChanges;
        if (row.quickRepeats) {
            j["rows"].back()["quickRepeats"] = row.quickRepeats;
            j["rows"].back()["quickRepeatsByKind"] = {{"back", row.quickBack}, {"afterMandatory", row.quickAfterMandatory},
                                                      {"onward", row.quickOnward}};
        }
    }
    return j;
}
Json waitCauseJson(const WaitCauseReport& r) {
    Json j;
    j["validated"] = false;
    j["measure"] = "dead-end waits by the cause found at each wait's start, by the movement a vehicle arrived on; one run";
    j["rows"] = Json::array();
    for (const auto& row : r.rows) {
        Json causes = Json::object();
        for (std::size_t c = 0; c < kWaitCauses; ++c)
            causes[waitCauseName(static_cast<WaitCause>(c))] = {{"waits", row.waits[c]}, {"seconds", row.seconds[c]}};
        j["rows"].push_back({{"movement", row.name}, {"causes", causes}});
    }
    return j;
}
Json segmentTimeJson(const SegmentTimeReport& r) {
    Json j;
    j["validated"] = false;
    j["measure"] = "mean time from departure to entering each runtime segment, by the movement a vehicle arrived on; one run";
    j["unassigned"] = r.unassigned; j["undeparted"] = r.undeparted;
    j["rows"] = Json::array();
    for (const auto& row : r.rows) {
        Json segments = Json::array();
        for (const auto& s : row.segments)
            segments.push_back({{"segmentId", s.segmentId}, {"vehicles", s.vehicles}, {"meanSinceDeparture", s.meanSinceDeparture}});
        j["rows"].push_back({{"movement", row.name}, {"vehicles", row.vehicles},
                             {"meanDepartureDelay", row.meanDepartureDelay}, {"meanTravelTime", row.meanTravelTime},
                             {"meanFreeFlowTime", row.meanFreeFlowTime}, {"segments", std::move(segments)}});
    }
    return j;
}
namespace {
// D534 (PRIORITY_LINES §5): saturated gaps, the per-n means and the fit (null below two n).
Json sieglochJson(const PriorityLineRow& z) {
    Json points = Json::array();
    for (const auto& p : z.sieglochPoints) points.push_back({{"n", p.vehicles}, {"gaps", p.gaps}, {"meanGap", p.meanGap}});
    Json j{{"gaps", z.sieglochGaps}, {"points", points}};
    j["t0"] = z.siegloch ? Json(z.siegloch->t0) : Json(nullptr);
    j["tf"] = z.siegloch ? Json(z.siegloch->tf) : Json(nullptr);
    j["tc"] = z.siegloch ? Json(z.siegloch->tc) : Json(nullptr);
    return j;
}
}
Json priorityLineJson(const PriorityLineReport& r) {
    Json j;
    j["validated"] = false;
    j["measure"] = "per conflict area: minor vehicles past the waiting line and major vehicles into the area in the window, and follow-up "
                   "headways between queued minor vehicles in one major gap (PRIORITY_LINES, D528); not an HCM capacity; one run";
    j["rows"] = Json::array();
    const auto value = [](const std::optional<double>& v) { return v ? Json(*v) : Json(nullptr); };
    for (const auto& z : r.rows)
        j["rows"].push_back({{"zone", z.zoneId}, {"control", z.control == ZoneControl::stop ? "stop" : "yield"}, {"window", z.window},
                             {"minorCrossed", z.minorCrossed}, {"minorPerHour", z.minorPerHour},
                             {"majorEntered", z.majorEntered}, {"majorPerHour", z.majorPerHour},
                             {"followUps", z.followUps}, {"followUpMean", value(z.followUpMean)}, {"followUpSd", value(z.followUpSd)},
                             {"excluded", z.excluded}, {"siegloch", sieglochJson(z)}});
    return j;
}
Json stopLineJson(const StopLineReport& r) {
    Json j;
    j["validated"] = false;
    j["measure"] = "stop-line discharge per signal head: standing upstream in red and green, greens held through; one run";
    j["rows"] = Json::array();
    for (const auto& h : r.rows)
        j["rows"].push_back({{"head", h.headId}, {"crossed", h.crossed}, {"greens", h.greens},
                             {"meanStandRed", h.meanStandRed}, {"meanStandGreen", h.meanStandGreen},
                             {"heldShare", h.heldShare}, {"meanHeld", h.meanHeld},
                             {"meanDischarged", h.meanDischarged}, {"meanHeadway", h.meanHeadway},
                             {"meanResidual", h.meanResidual}});
    return j;
}
Json arrivalPhaseJson(const ArrivalPhaseReport& r) {
    Json j;
    j["validated"] = false;
    j["measure"] = "cycle phase (time mod cycle) at which vehicles entered each segment and first stood on it, by movement; one run";
    j["cycle"] = r.cycle; j["binWidth"] = r.binWidth; j["unassigned"] = r.unassigned;
    j["rows"] = Json::array();
    for (const auto& row : r.rows)
        j["rows"].push_back({{"movement", row.movement}, {"segmentId", row.segmentId}, {"entered", row.entered},
                             {"stopped", row.stopped}, {"enteredAt", row.enteredAt}, {"firstStopAt", row.firstStopAt}});
    return j;
}
std::string movementCsv(const MovementReport& r) {
    std::ostringstream out;
    out << "# MULTRA - not yet validated. Simulated movement delay, not HCM control delay; one run.\n";
    if (r.randomStreams == RandomStreams::perInput) out << "# randomStreams: " << randomStreamsName(r.randomStreams) << '\n'; // IS8
    out << "movement,vehicles,meanDelay_s,meanTravelTime_s,unfinished\n";
    for (const auto& m : r.movements)
        out << csvQuoted(m.name) << ',' << m.vehicles << ',' << csvNumber(m.meanDelay) << ',' << csvNumber(m.meanTravelTime) << ',' << m.unfinished << '\n';
    out << "\napproach,meanQueue_m,maxQueue_m\n";
    for (const auto& q : r.queues)
        out << csvQuoted(q.name) << ',' << csvNumber(q.meanLength) << ',' << csvNumber(q.maxLength) << '\n';
    if (!r.sections.empty()) { // M5.4
        out << "\nsection,vehicles,meanTravelTime_s,meanDelay_s,unfinished,controlType,los\n";
        for (const auto& row : r.sections)
            out << csvQuoted(row.name) << ',' << row.vehicles << ',' << csvNumber(row.meanTravelTime) << ','
                << csvNumber(row.meanDelay) << ',' << row.unfinished << ',' << row.controlType.value_or("") << ','
                << losCell(row.meanDelay, row.controlType, r.los) << '\n';
        writeLosCsv(out, losInputs(r), r.los); // M5.5
    }
    writeNodesCsv(out, r); // S0.3: only with a Node
    if (!r.lots.empty()) { // M8.5
        out << "\nlot,capacity,occupancyEnd,occupancyMean,occupancyPeak,admitted,departed,gateWaitMean_s,gateWaitMax_s,"
               "waitedOverTick,endParked,endAtGate,endInExitQueue\n";
        for (const auto& l : r.lots)
            out << csvQuoted(l.name) << ',' << l.capacity << ',' << l.occupancyEnd << ',' << csvNumber(l.occupancyMean) << ','
                << l.occupancyPeak << ',' << l.admitted << ',' << l.departed << ',' << csvNumber(l.gateWaitMean) << ','
                << csvNumber(l.gateWaitMax) << ',' << l.waitedOverTick << ',' << l.endParked << ',' << l.endAtGate << ','
                << l.endInExitQueue << '\n';
    }
    writeSignalPhasesCsv(out, r); // M4.1 A4
    out << "\ncompleted," << r.completed << "\nnotInMovement," << r.unassigned << "\npending," << r.pending
        << "\nactive," << r.active << "\nsafetyClamps," << r.safetyClamps << "\nlaneChanges," << r.laneChanges
        << "\nevaluationPeriod_s," << csvNumber(r.warmup) << ',' << csvNumber(r.evaluationEnd) << '\n';
    if (r.cooldown) out << "cooldown_s," << csvNumber(*r.cooldown) << '\n'; // M5.9: only with one
    if (r.redRunning) out << "redRunning," << *r.redRunning << '\n'; // B-9 (D238)
    if (r.diverted) out << "diverted," << *r.diverted << '\n'; // D581
    if (r.removed) out << "removed," << *r.removed << '\n'; // D613
    if (!r.lots.empty()) out << "parked," << r.parked << '\n'; // M8.5: closes the vehicle count
    return out.str();
}
}
