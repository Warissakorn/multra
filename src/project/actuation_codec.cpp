#include "actuation_codec.hpp"
#include "network_fields.hpp"
#include "../core/validate.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <stdexcept>
#include <string_view>

namespace multra {
bool usesActuation(const ProjectDocument& d) {
    if (!d.network.detectors.empty()) return true;
    return d.definition && std::any_of(d.definition->signalControllers.begin(), d.definition->signalControllers.end(), [](const auto& c) {
        return c.actuated || std::any_of(c.groups.begin(), c.groups.end(), [](const auto& g) { return g.actuation.has_value(); }); });
}
bool usesSignalRings(const ProjectDocument& d) {
    return d.definition && std::any_of(d.definition->signalControllers.begin(), d.definition->signalControllers.end(), [](const auto& c) {
        return c.rings != 1 || std::any_of(c.groups.begin(), c.groups.end(), [](const auto& g) {
            return g.actuation && (g.actuation->dualEntry || !g.actuation->simultaneousGapOut); }); });
}
bool usesDetectorDelay(const ProjectDocument& d) {
    return std::any_of(d.network.detectors.begin(), d.network.detectors.end(), [](const auto& x) { return x.delay != 0; });
}
bool usesSecondMaximum(const ProjectDocument& d) {
    return d.definition && std::any_of(d.definition->signalControllers.begin(), d.definition->signalControllers.end(), [](const auto& c) {
        return !c.secondMaxTimes.empty() || std::any_of(c.groups.begin(), c.groups.end(), [](const auto& g) { return g.actuation && g.actuation->secondMaxGreen != 0; }); });
}
bool usesPermittedGroup(const ProjectDocument& d) {
    return std::any_of(d.network.signalHeads.begin(), d.network.signalHeads.end(), [](const auto& x) { return x.permittedGroup != 0; });
}
bool usesTurnOnRed(const ProjectDocument& d) {
    return std::any_of(d.network.signalHeads.begin(), d.network.signalHeads.end(), [](const auto& x) { return x.turnOnRed != 0; });
}
void rejectActuationFields(const Json& file, int version) {
    if (version >= networkCodec::turnOnRedVersion || !file.is_object()) return;
    const bool actuation = version >= networkCodec::actuationVersion, twoRings = version >= networkCodec::signalRingsVersion;
    const auto refuse = [](const Json& owner, const char* key, const std::string& path) {
        if (owner.is_object() && owner.contains(key)) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", path + "." + key}});
    };
    const auto rows = [](const Json& owner, const char* key) -> const Json* {
        return owner.is_object() && owner.contains(key) && owner.at(key).is_array() ? &owner.at(key) : nullptr;
    };
    if (!actuation && file.contains("network")) refuse(file.at("network"), "detectors", "network");
    if (const auto* heads = file.contains("network") ? rows(file.at("network"), "signalHeads") : nullptr; heads)
        for (std::size_t i = 0; i < heads->size(); ++i) {
            const auto path = "network.signalHeads[" + std::to_string(i) + "]";
            if (version < networkCodec::permittedGroupVersion) refuse((*heads)[i], "permittedGroup", path);
            refuse((*heads)[i], "turnOnRed", path);
        }
    if (version >= networkCodec::secondMaximumVersion) return;
    if (const auto* detectors = file.contains("network") ? rows(file.at("network"), "detectors") : nullptr; detectors && version < networkCodec::detectorDelayVersion)
        for (std::size_t i = 0; i < detectors->size(); ++i) refuse((*detectors)[i], "delay", "network.detectors[" + std::to_string(i) + "]");
    if (!file.contains("definition")) return;
    const auto* controllers = rows(file.at("definition"), "signalControllers");
    if (!controllers) return;
    for (std::size_t i = 0; i < controllers->size(); ++i) {
        const auto& c = (*controllers)[i];
        const auto path = "definition.signalControllers[" + std::to_string(i) + "]";
        if (!actuation) refuse(c, "actuated", path);
        if (!twoRings) refuse(c, "rings", path);
        refuse(c, "secondMaxTimes", path);
        const auto* groups = rows(c, "groups");
        if (groups) for (std::size_t j = 0; j < groups->size(); ++j) {
            const auto& g = (*groups)[j]; const auto group = path + ".groups[" + std::to_string(j) + "]";
            if (!actuation) refuse(g, "actuation", group);
            else if (g.is_object() && g.contains("actuation"))
                for (const char* key : {"dualEntry", "simultaneousGapOut", "secondMaxGreen"})
                    if (!twoRings || key == std::string_view("secondMaxGreen")) refuse(g.at("actuation"), key, group + ".actuation");
        }
    }
}
void addDetectorsJson(const Network& n, Json& network) {
    if (n.detectors.empty()) return;
    auto& list = network["detectors"] = Json::array();
    for (const auto& d : n.detectors) {
        Json row{{"id", d.id}, {"position", d.position}, {"length", d.length}};
        if (!d.name.empty()) row["name"] = d.name;
        if (!d.connectorId.empty()) row["connectorId"] = d.connectorId;
        else row["lane"] = {{"linkId", d.lane.linkId}, {"laneId", d.lane.laneId}};
        if (d.delay != 0) row["delay"] = d.delay; // so other files keep their version and bytes
        if (d.lane.station) row["lane"]["station"] = *d.lane.station; // not used, as on a head; kept as read
        list.push_back(std::move(row));
    }
}
Json phaseActuationJson(const PhaseActuation& a) {
    const char* recall = "none";
    for (const auto& [name, value] : networkCodec::phaseRecalls) if (value == a.recall) recall = name;
    Json row{{"minGreen", a.minGreen}, {"maxGreen", a.maxGreen}, {"passage", a.passage}, {"allRed", a.allRed},
             {"recall", recall}, {"lockCalls", a.lockCalls}, {"detectorIds", a.detectorIds}};
    if (a.dualEntry) row["dualEntry"] = true; // each only when it is not the default, so other files keep their bytes
    if (!a.simultaneousGapOut) row["simultaneousGapOut"] = false;
    if (a.secondMaxGreen != 0) row["secondMaxGreen"] = a.secondMaxGreen;
    return row;
}
namespace networkCodec {
std::vector<NetworkDetector> readDetectors(const Json& network, int version) {
    std::vector<NetworkDetector> result;
    if (version < actuationVersion || !network.contains("detectors")) return result;
    for (const auto& row : value(network, Object::network, "detectors")) {
        const auto path = "detectors[" + std::to_string(result.size()) + "]";
        knownFields(row, Object::detector, path, version);
        const auto field = [&](const char* key) -> const Json& { return value(row, Object::detector, key); };
        NetworkDetector d;
        d.id = field("id").get<std::string>();
        if (present(row, "name")) d.name = field("name").get<std::string>();
        if (row.contains("connectorId")) { // the place is one or the other
            if (row.contains("lane")) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", path + ".lane"}});
            d.connectorId = field("connectorId").get<std::string>();
        } else {
            d.lane = readReference(field("lane"), version);
        }
        d.position = field("position").get<double>();
        d.length = field("length").get<double>();
        if (row.contains("delay")) d.delay = field("delay").get<double>();
        result.push_back(std::move(d));
    }
    return result;
}
PhaseActuation readPhaseActuation(const Json& row, const std::string& path) {
    knownFields(row, Object::phaseActuation, path, secondMaximumVersion);
    const auto field = [&](const char* key) -> const Json& { return value(row, Object::phaseActuation, key); };
    PhaseActuation a{field("minGreen").get<double>(), field("maxGreen").get<double>(), field("passage").get<double>(),
                     field("allRed").get<double>()};
    if (row.contains("recall")) {
        const auto name = field("recall").get<std::string>();
        const auto it = std::find_if(std::begin(phaseRecalls), std::end(phaseRecalls), [&](const auto& r) { return name == r.first; });
        if (it == std::end(phaseRecalls)) throw std::invalid_argument("INVALID_ENUM");
        a.recall = it->second;
    }
    if (row.contains("lockCalls")) a.lockCalls = field("lockCalls").get<bool>();
    if (row.contains("dualEntry")) a.dualEntry = field("dualEntry").get<bool>();
    if (row.contains("simultaneousGapOut")) a.simultaneousGapOut = field("simultaneousGapOut").get<bool>();
    if (row.contains("secondMaxGreen")) a.secondMaxGreen = field("secondMaxGreen").get<double>();
    for (const auto& id : field("detectorIds")) {
        if (!id.is_string()) throw std::invalid_argument("Expected text: detectorIds");
        a.detectorIds.push_back(id.get<std::string>());
    }
    return a;
}
}
}
