#include "behaviour_library.hpp"
#include "../core/text.hpp"
#include "network_fields.hpp"
#include "../core/validate.hpp"
#include "../core/w74.hpp"
#include "../core/perception.hpp"
#include "../core/lateral.hpp"
#include "../core/speed_control.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>
#include <map>
#include <set>

namespace multra {
namespace {
std::string at(const char* base, std::size_t i) { return std::string(base) + "[" + std::to_string(i) + "]"; }
const Json& list(const Json& object, const char* key) {
    if (!object.at(key).is_array()) throw std::invalid_argument("EDIT_CATALOG_READ");
    return object.at(key);
}
std::string text(const Json& object, const char* key, bool required = true) {
    if (!object.contains(key)) {
        if (required) throw std::invalid_argument(std::string("Missing field: ") + key);
        return {};
    }
    if (!object.at(key).is_string()) throw std::invalid_argument(std::string("Expected text: ") + key);
    return object.at(key).get<std::string>();
}
std::vector<std::string> texts(const Json& object, const char* key) {
    std::vector<std::string> result;
    for (const auto& item : list(object, key)) {
        if (!item.is_string()) throw std::invalid_argument(std::string("Expected text: ") + key);
        result.push_back(item.get<std::string>());
    }
    return result;
}
template<class Road> bool assigned(const std::vector<Road>& roads) {
    return std::any_of(roads.begin(), roads.end(), [](const auto& r) { return r.behaviourTypeId.has_value(); });
}
// Every road naming a behaviour type that does not exist.
template<class Road> void roadIssues(const std::vector<Road>& roads, const char* base, const std::set<std::string>& known,
                                     std::vector<ValidationIssue>& issues) {
    for (std::size_t i = 0; i < roads.size(); ++i)
        if (roads[i].behaviourTypeId && !known.contains(*roads[i].behaviourTypeId))
            issues.push_back({"UNKNOWN_BEHAVIOUR_TYPE", at(base, i) + ".behaviourType"});
}
}
bool ownsW74Behaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.w74.has_value(); });
}
bool ownsW99Behaviour(const ProjectDocument& d) { // W99.md §9 (D639)
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.w99.has_value(); });
}
bool ownsAmberBehaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.amberDeceleration.has_value(); });
}
bool usesBehaviourLibrary(const ProjectDocument& d) {
    if (assigned(d.network.links) || assigned(d.network.connectors) || ownsW74Behaviour(d) || ownsW99Behaviour(d)) return true;
    return d.definition && (!d.definition->behaviourNames.empty() || !d.definition->vehicleClasses.empty() ||
                            !d.definition->linkBehaviourTypes.empty());
}
void rejectBehaviourLibraryBefore21(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    for (const char* key : {"vehicleClasses", "linkBehaviourTypes"})
        if (definition.contains(key)) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", std::string("definition.") + key}});
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        for (const char* key : {"name", "model"})
            if (behaviours[i].is_object() && behaviours[i].contains(key))
                throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + "." + key}});
}
namespace {
void rejectModel(const Json& j, const char* model) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains("model") && behaviours[i].at("model") == model)
            throw ValidationError({{"UNSUPPORTED_BEHAVIOUR_MODEL", at("behaviours", i) + ".model"}});
}
}
void rejectW74Before25(const Json& j) { rejectModel(j, kW74BehaviourModel); }
void rejectW99Before85(const Json& j) { rejectModel(j, kW99BehaviourModel); } // D639
// M3.5 (D181): schema 32 exactly when an owned behaviour carries a perception key.
bool ownsPerceptionBehaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(),
                    [](const auto& b) { return hasPerception(b.perception); });
}
void rejectPerceptionBefore32(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        for (const auto& key : perceptionParameterKeys())
            if (behaviours[i].is_object() && behaviours[i].contains(key.name))
                throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + "." + key.name}});
}
// B-9 (D238): schema 44 exactly when an owned behaviour carries a red-running key.
bool ownsRedRunning(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) {
            return b.redRunningShare.has_value() || b.redRunningTime.has_value(); });
}
void rejectRedRunningBefore44(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        for (const char* key : {"redRunningShare", "redRunningTime"})
            if (behaviours[i].is_object() && behaviours[i].contains(key))
                throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + "." + key}});
}
// B-4 (D236): schema 43 exactly when an owned behaviour carries driverFactorSpread.
bool ownsDriverFactorSpread(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.driverFactorSpread.has_value(); });
}
void rejectDriverFactorSpreadBefore43(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains("driverFactorSpread"))
            throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + ".driverFactorSpread"}});
}
// D581: schema 78 exactly when an owned behaviour carries missedExitAfter.
bool ownsMissedExit(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.missedExitAfter.has_value(); });
}
void rejectMissedExitBefore78(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains("missedExitAfter"))
            throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + ".missedExitAfter"}});
}
// D608: schema 81 exactly when an owned behaviour carries the inattention pair or an owned type a curve.
bool ownsStartUp(const ProjectDocument& d) {
    if (!d.definition) return false;
    const auto& def = *d.definition;
    return (!def.externalBehaviours && std::any_of(def.behaviours.begin(), def.behaviours.end(), [](const auto& b) {
               return b.inattentionDuration.has_value() || b.inattentionProbability.has_value(); })) ||
           (!def.externalVehicleTypes && std::any_of(def.vehicleTypes.begin(), def.vehicleTypes.end(), [](const auto& t) {
               return !t.accelerationCurve.empty(); }));
}
void rejectStartUpBefore81(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    for (const auto& [list, keys] : {std::pair{"behaviours", std::vector<const char*>{"inattentionDuration", "inattentionProbability"}},
                                     std::pair{"vehicleTypes", std::vector<const char*>{"accelerationCurve"}}}) {
        if (!definition.contains(list) || !definition.at(list).is_array()) continue;
        const auto& rows = definition.at(list);
        for (std::size_t i = 0; i < rows.size(); ++i)
            for (const char* key : keys)
                if (rows[i].is_object() && rows[i].contains(key))
                    throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at(list, i) + "." + key}});
    }
}
// D613: schema 82 exactly when an owned behaviour carries diffusionTime.
bool ownsDiffusion(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.diffusionTime.has_value(); });
}
void rejectDiffusionBefore82(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains("diffusionTime"))
            throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + ".diffusionTime"}});
}
// D618: schema 84 exactly when an owned behaviour carries a yield-time or impatience key.
constexpr const char* kYieldKeys[] = {"yieldTime", "yieldTimeDeviation", "yieldTimeMinimum", "yieldTimeMaximum", "impatience", "timeToImpatience"};
bool ownsYield(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) {
            return b.yieldTime || b.yieldTimeDeviation || b.yieldTimeMinimum || b.yieldTimeMaximum || b.impatience || b.timeToImpatience; });
}
void rejectYieldBefore84(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        for (const char* key : kYieldKeys)
            if (behaviours[i].is_object() && behaviours[i].contains(key))
                throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + "." + key}});
}
// B-8 (D231): schema 41 exactly when an owned behaviour carries stopDwellTime.
bool ownsStopDwellBehaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.stopDwellTime.has_value(); });
}
void rejectStopDwellBefore41(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains("stopDwellTime"))
            throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + ".stopDwellTime"}});
}
// B-3 (D221): schema 37 exactly when an owned behaviour carries a mandatory deceleration key.
bool ownsMandatoryBehaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) {
            return b.mandatoryDecelerationOwn.has_value() || b.mandatoryDecelerationTrailingVehicle.has_value(); });
}
void rejectMandatoryBefore37(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        for (const char* key : {"mandatoryDecelerationOwn", "mandatoryDecelerationTrailingVehicle"})
            if (behaviours[i].is_object() && behaviours[i].contains(key))
                throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + "." + key}});
}
// B-2 (D219): schema 36 exactly when an owned behaviour carries the commitment deceleration.
bool ownsCommitmentBehaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.commitmentDeceleration.has_value(); });
}
void rejectCommitmentBefore36(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains("commitmentDeceleration"))
            throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + ".commitmentDeceleration"}});
}
// M3.4 (D215): schema 35 exactly when an owned behaviour carries the kerb bias.
bool ownsKerbBehaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.kerbLaneBias.has_value(); });
}
void rejectKerbBefore35(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains("kerbLaneBias"))
            throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + ".kerbLaneBias"}});
}
// M3.6 (D212): schema 34 exactly when an owned behaviour carries the curve key.
bool ownsCurveBehaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours && curveSwitch(d.definition->behaviours);
}
void rejectCurveBefore34(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains("curveLateralAcceleration"))
            throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + ".curveLateralAcceleration"}});
}
// M3.7 (D187): schema 33 exactly when an owned behaviour carries a lateral key.
bool ownsLateralBehaviour(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours && lateralSwitch(d.definition->behaviours);
}
void rejectLateralBefore33(const Json& j) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        for (const auto& key : lateralParameterKeys())
            if (behaviours[i].is_object() && behaviours[i].contains(key.name))
                throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + "." + key.name}});
}
// An owned behaviour carrying `key` below its floor: EDIT_UNSUPPORTED_FIELD at the key.
void rejectBehaviourKey(const Json& j, const char* key) {
    if (!j.contains("definition") || !j.at("definition").is_object()) return;
    const auto& definition = j.at("definition");
    if (!definition.contains("behaviours") || !definition.at("behaviours").is_array()) return;
    const auto& behaviours = definition.at("behaviours");
    for (std::size_t i = 0; i < behaviours.size(); ++i)
        if (behaviours[i].is_object() && behaviours[i].contains(key))
            throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at("behaviours", i) + "." + key}});
}
void rejectAmberBefore28(const Json& j) { rejectBehaviourKey(j, "amberDeceleration"); }
bool ownsW99Cc1Curve(const ProjectDocument& d) { // W99 §5a (D646)
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.w99 && !b.w99->cc1Curve.empty(); });
}
void rejectW99Cc1CurveBefore86(const Json& j) { rejectBehaviourKey(j, "cc1Curve"); }
bool ownsLineSetback(const ProjectDocument& d) { // LINE_SETBACK (D670)
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(), [](const auto& b) { return b.lineSetback.has_value(); });
}
void rejectLineSetbackBefore88(const Json& j) { rejectBehaviourKey(j, "lineSetback"); }
constexpr const char* kOvertakingIncentiveKeys[] = {"speedGainEagerness", "kerbEagerness", "speedGainKerbFactor", "speedGainRemainTime"};
bool ownsOvertakingIncentive(const ProjectDocument& d) { // OVERTAKING_INCENTIVE §2 (D815)
    return d.definition && !d.definition->externalBehaviours && std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(),
        [](const auto& b) { return b.speedGainEagerness || b.kerbEagerness || b.speedGainKerbFactor || b.speedGainRemainTime; });
}
void rejectOvertakingIncentiveBefore90(const Json& j) { for (const auto* key : kOvertakingIncentiveKeys) rejectBehaviourKey(j, key); }
void parseBehaviourLibrary(const Json& j, AuthoringDefinition& d) {
    if (j.contains("behaviours")) {
        const auto& behaviours = list(j, "behaviours");
        for (std::size_t i = 0; i < behaviours.size(); ++i) {
            const auto& b = behaviours[i]; const auto path = at("behaviours", i);
            // Every model's keys are known here; parseBehaviour already refused the other model's.
            // D563: the schema's behaviour table, which generates W74/perception/lateral from core.
            for (const auto& [key, unused] : b.items()) {
                (void)unused;
                if (!networkCodec::behaviourKey(key)) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", path + "." + key}});
            }
            // The model is explicit from schema 21: a missing or unknown model is never read as the prototype.
            if (!b.contains("model") || !b.at("model").is_string() ||
                (b.at("model") != kPrototypeBehaviourModel && b.at("model") != kW74BehaviourModel && b.at("model") != kW99BehaviourModel))
                throw ValidationError({{"UNSUPPORTED_BEHAVIOUR_MODEL", path + ".model"}});
            if (const auto name = text(b, "name", false); !name.empty()) d.behaviourNames[text(b, "id")] = name;
        }
    }
    if (j.contains("vehicleTypes")) {
        const auto& types = list(j, "vehicleTypes");
        for (std::size_t i = 0; i < types.size(); ++i)
        {
            using networkCodec::Object;
            const auto path = at("vehicleTypes", i);
            networkCodec::knownFields(types[i], Object::vehicleType, path, networkCodec::behaviourVersion); // D560
            if (!types[i].is_object() || !types[i].contains("desiredSpeed")) continue;
            const auto& speed = types[i].at("desiredSpeed"); // D562: closed from 21 with the row
            networkCodec::knownFields(speed, Object::speedRange, path + ".desiredSpeed", networkCodec::behaviourVersion);
            if (!speed.is_object() || !speed.contains("curve") || !speed.at("curve").is_array()) continue;
            for (std::size_t k = 0; k < speed.at("curve").size(); ++k)
                networkCodec::knownFields(speed.at("curve")[k], Object::speedPoint, path + ".desiredSpeed" + at(".curve", k), networkCodec::behaviourVersion);
        }
    }
    if (j.contains("vehicleClasses")) {
        const auto& classes = list(j, "vehicleClasses");
        for (std::size_t i = 0; i < classes.size(); ++i) {
            const auto& c = classes[i];
            networkCodec::knownFields(c, networkCodec::Object::vehicleClass, at("vehicleClasses", i), networkCodec::behaviourVersion); // D565
            d.vehicleClasses.push_back({text(c, "id"), text(c, "name", false), texts(c, "vehicleTypeIds")});
        }
    }
    if (j.contains("linkBehaviourTypes")) {
        const auto& types = list(j, "linkBehaviourTypes");
        for (std::size_t i = 0; i < types.size(); ++i) {
            const auto& t = types[i]; const auto path = at("linkBehaviourTypes", i);
            networkCodec::knownFields(t, networkCodec::Object::linkBehaviourType, path, networkCodec::behaviourVersion);
            LinkBehaviourType type{text(t, "id"), text(t, "name", false), text(t, "defaultBehaviourId", false), {}};
            if (t.contains("overrides")) {
                const auto& overrides = list(t, "overrides");
                for (std::size_t k = 0; k < overrides.size(); ++k) {
                    networkCodec::knownFields(overrides[k], networkCodec::Object::behaviourOverride, path + at(".overrides", k), networkCodec::behaviourVersion);
                    type.overrides.push_back({text(overrides[k], "classId"), text(overrides[k], "behaviourId")});
                }
            }
            d.linkBehaviourTypes.push_back(std::move(type));
        }
    }
}
void addBehaviourLibraryJson(const AuthoringDefinition& d, Json& j) {
    if (!d.externalBehaviours && j.contains("behaviours"))
        for (auto& b : j["behaviours"]) {
            const auto id = b.at("id").get<std::string>();
            const auto owned = std::find_if(d.behaviours.begin(), d.behaviours.end(), [&](const auto& x) { return x.id == id; });
            b["model"] = owned == d.behaviours.end() ? kPrototypeBehaviourModel
                       : owned->w74 ? kW74BehaviourModel : owned->w99 ? kW99BehaviourModel : kPrototypeBehaviourModel;
            if (const auto name = d.behaviourNames.find(b.at("id").get<std::string>()); name != d.behaviourNames.end())
                b["name"] = name->second;
        }
    if (!d.vehicleClasses.empty()) {
        j["vehicleClasses"] = Json::array();
        for (const auto& c : d.vehicleClasses) {
            Json item{{"id", c.id}, {"vehicleTypeIds", c.vehicleTypeIds}};
            if (!c.name.empty()) item["name"] = c.name;
            j["vehicleClasses"].push_back(std::move(item));
        }
    }
    if (!d.linkBehaviourTypes.empty()) {
        j["linkBehaviourTypes"] = Json::array();
        for (const auto& t : d.linkBehaviourTypes) {
            Json overrides = Json::array();
            for (const auto& o : t.overrides) overrides.push_back({{"classId", o.classId}, {"behaviourId", o.behaviourId}});
            Json item{{"id", t.id}, {"defaultBehaviourId", t.defaultBehaviourId}, {"overrides", overrides}};
            if (!t.name.empty()) item["name"] = t.name;
            j["linkBehaviourTypes"].push_back(std::move(item));
        }
    }
}
std::vector<ValidationIssue> behaviourLibraryIssues(const ProjectDocument& d) {
    std::vector<ValidationIssue> issues;
    if (!usesBehaviourLibrary(d)) return issues;
    std::set<std::string> behaviourTypes;
    if (d.definition) for (const auto& t : d.definition->linkBehaviourTypes) behaviourTypes.insert(t.id);
    roadIssues(d.network.links, "links", behaviourTypes, issues);
    roadIssues(d.network.connectors, "connectors", behaviourTypes, issues);
    if (!d.definition) return issues;
    const auto& def = *d.definition;
    // Portable ownership: the library names behaviours and types the file itself carries (BA09).
    if (def.externalBehaviours || def.externalVehicleTypes) {
        issues.push_back({"EXTERNAL_BEHAVIOUR_CATALOG", "definition"});
        return issues;
    }
    std::set<std::string> behaviours, types, classes, typeIds;
    for (const auto& b : def.behaviours) behaviours.insert(b.id);
    for (const auto& t : def.vehicleTypes) types.insert(t.id);
    for (const auto& [id, name] : def.behaviourNames)
        if (!behaviours.contains(id)) issues.push_back({"UNKNOWN_BEHAVIOUR", "behaviourNames." + id});
    std::set<std::string> members;
    for (std::size_t i = 0; i < def.vehicleClasses.size(); ++i) {
        const auto& c = def.vehicleClasses[i]; const auto path = at("vehicleClasses", i);
        if (isBlank(c.id)) issues.push_back({"INVALID_ID", path + ".id"});
        else if (!classes.insert(c.id).second) issues.push_back({"DUPLICATE_ID", path + ".id"});
        for (std::size_t k = 0; k < c.vehicleTypeIds.size(); ++k) {
            const auto& type = c.vehicleTypeIds[k]; const auto where = path + at(".vehicleTypeIds", k);
            if (!types.contains(type)) issues.push_back({"UNKNOWN_VEHICLE_TYPE", where});
            else if (!members.insert(type).second) issues.push_back({"DUPLICATE_CLASS_MEMBERSHIP", where});
        }
    }
    for (std::size_t i = 0; i < def.linkBehaviourTypes.size(); ++i) {
        const auto& t = def.linkBehaviourTypes[i]; const auto path = at("linkBehaviourTypes", i);
        if (isBlank(t.id)) issues.push_back({"INVALID_ID", path + ".id"});
        else if (!typeIds.insert(t.id).second) issues.push_back({"DUPLICATE_ID", path + ".id"});
        // A default is required on every behaviour type, used or not; there is no silent fallback.
        if (t.defaultBehaviourId.empty()) issues.push_back({"MISSING_DEFAULT_BEHAVIOUR", path + ".defaultBehaviourId"});
        else if (!behaviours.contains(t.defaultBehaviourId)) issues.push_back({"UNKNOWN_BEHAVIOUR", path + ".defaultBehaviourId"});
        std::set<std::string> overridden;
        for (std::size_t k = 0; k < t.overrides.size(); ++k) {
            const auto& o = t.overrides[k]; const auto where = path + at(".overrides", k);
            if (!classes.contains(o.classId)) issues.push_back({"UNKNOWN_VEHICLE_CLASS", where + ".classId"});
            else if (!overridden.insert(o.classId).second) issues.push_back({"DUPLICATE_OVERRIDE", where + ".classId"});
            if (!behaviours.contains(o.behaviourId)) issues.push_back({"UNKNOWN_BEHAVIOUR", where + ".behaviourId"});
        }
    }
    return issues;
}
std::vector<SegmentBehaviour> compileBehaviourAssignments(const Network& network, const AuthoringDefinition& d) {
    std::map<std::string, std::string> owner; // road id -> behaviour type id
    for (const auto& l : network.links) if (l.behaviourTypeId) owner[l.id] = *l.behaviourTypeId;
    for (const auto& c : network.connectors) if (c.behaviourTypeId) owner[c.id] = *c.behaviourTypeId;
    std::vector<SegmentBehaviour> result;
    if (owner.empty()) return result;
    std::map<std::string, std::vector<RoadBehaviour>> byType; // resolved once per behaviour type
    const auto select = [&](const std::string& segment, const std::string& road) {
        const auto assigned = owner.find(road);
        if (assigned == owner.end()) return;
        auto at = byType.find(assigned->second);
        if (at == byType.end()) at = byType.emplace(assigned->second, effectiveRoadBehaviours(d, assigned->second)).first;
        for (const auto& r : at->second) result.push_back({segment, r.vehicleTypeId, r.behaviourId});
    };
    const auto table = runtimeSections(network);
    for (const auto& section : table.sections) select(section.id, section.linkId);
    for (std::size_t p = 0; p < table.paths.size(); ++p) select(table.paths[p].id, table.pathConnector[p]);
    return result;
}
std::vector<RoadBehaviour> effectiveRoadBehaviours(const AuthoringDefinition& d, const std::optional<std::string>& id) {
    std::vector<RoadBehaviour> result;
    const LinkBehaviourType* type = nullptr;
    if (id) {
        const auto found = std::find_if(d.linkBehaviourTypes.begin(), d.linkBehaviourTypes.end(),
                                        [&](const auto& t) { return t.id == *id; });
        // Validation guarantees the reference; an unknown one stays refused, never defaulted.
        if (found == d.linkBehaviourTypes.end()) throw ValidationError({{"UNKNOWN_BEHAVIOUR_TYPE", *id}});
        type = &*found;
    }
    std::map<std::string, std::string> classOf;
    for (const auto& c : d.vehicleClasses) for (const auto& t : c.vehicleTypeIds) classOf[t] = c.id;
    for (const auto& vehicle : d.vehicleTypes) {
        RoadBehaviour r{vehicle.id, vehicle.behaviourId, BehaviourSource::inherited};
        if (type) {
            r = {vehicle.id, type->defaultBehaviourId, BehaviourSource::typeDefault};
            if (const auto group = classOf.find(vehicle.id); group != classOf.end())
                for (const auto& o : type->overrides)
                    if (o.classId == group->second) r = {vehicle.id, o.behaviourId, BehaviourSource::classOverride};
        }
        result.push_back(std::move(r));
    }
    return result;
}
}
