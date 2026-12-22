#include "actuation_codec.hpp"
#include "network_fields.hpp"
#include "../core/validate.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <stdexcept>

namespace multra {
bool usesActuation(const ProjectDocument& d) {
    if (!d.network.detectors.empty()) return true;
    return d.definition && std::any_of(d.definition->signalControllers.begin(), d.definition->signalControllers.end(), [](const auto& c) {
        return c.actuated || std::any_of(c.groups.begin(), c.groups.end(), [](const auto& g) { return g.actuation.has_value(); }); });
}
void rejectActuationBefore91(const Json& file) {
    const auto refuse = [](const std::string& path) { throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", path}}); };
    const auto rows = [](const Json& owner, const char* key) -> const Json* {
        return owner.is_object() && owner.contains(key) && owner.at(key).is_array() ? &owner.at(key) : nullptr;
    };
    if (!file.is_object()) return;
    if (file.contains("network") && file.at("network").is_object() && file.at("network").contains("detectors")) refuse("network.detectors");
    if (!file.contains("definition")) return;
    const auto* controllers = rows(file.at("definition"), "signalControllers");
    if (!controllers) return;
    for (std::size_t i = 0; i < controllers->size(); ++i) {
        const auto& c = (*controllers)[i];
        const auto path = "definition.signalControllers[" + std::to_string(i) + "]";
        if (c.is_object() && c.contains("actuated")) refuse(path + ".actuated");
        const auto* groups = rows(c, "groups");
        if (groups) for (std::size_t j = 0; j < groups->size(); ++j)
            if ((*groups)[j].is_object() && (*groups)[j].contains("actuation")) refuse(path + ".groups[" + std::to_string(j) + "].actuation");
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
        if (d.lane.station) row["lane"]["station"] = *d.lane.station; // not used, as on a head; kept as read
        list.push_back(std::move(row));
    }
}
Json phaseActuationJson(const PhaseActuation& a) {
    const char* recall = "none";
    for (const auto& [name, value] : networkCodec::phaseRecalls) if (value == a.recall) recall = name;
    return {{"minGreen", a.minGreen}, {"maxGreen", a.maxGreen}, {"passage", a.passage}, {"allRed", a.allRed},
            {"recall", recall}, {"lockCalls", a.lockCalls}, {"detectorIds", a.detectorIds}};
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
        result.push_back(std::move(d));
    }
    return result;
}
PhaseActuation readPhaseActuation(const Json& row, const std::string& path) {
    knownFields(row, Object::phaseActuation, path, actuationVersion);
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
    for (const auto& id : field("detectorIds")) {
        if (!id.is_string()) throw std::invalid_argument("Expected text: detectorIds");
        a.detectorIds.push_back(id.get<std::string>());
    }
    return a;
}
}
}
