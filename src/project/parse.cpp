#include "json.hpp"
#include "network_fields.hpp"
#include "node_codec.hpp"
#include "actuation_codec.hpp"
#include "behaviour_lane_sharing.hpp"
#include "../core/validate.hpp"
#include "../core/w74.hpp"
#include "../core/w99.hpp"
#include "../core/perception.hpp"
#include "../core/lateral.hpp"
#include <nlohmann/json.hpp>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace multra {
bool present(const Json& value, const char* name) {
    return value.is_object() && value.contains(name) && !value.at(name).is_null();
}
const Json& section(const Json& value, const char* name) {
    if (!present(value, name)) throw std::invalid_argument(std::string("Missing section: ") + name);
    return value.at(name);
}
namespace {
// Every accessor goes through this: reaching .at() on a null or a non-object is how an
// nlohmann type_error escapes to the user instead of a sentence naming the missing field.
const Json& member(const Json& value, const char* name) {
    if (!value.is_object()) throw std::invalid_argument(std::string("Expected an object containing: ") + name);
    if (!value.contains(name)) throw std::invalid_argument(std::string("Missing field: ") + name);
    if (value.at(name).is_null()) throw std::invalid_argument(std::string("Field is null: ") + name);
    return value.at(name);
}
template<class T> T field(const Json& value, const char* name) {
    const auto& item = member(value, name);
    if constexpr (std::is_same_v<T, double>) {
        if (!item.is_number()) throw std::invalid_argument(std::string("Expected number: ") + name);
    } else if constexpr (std::is_same_v<T, std::string>) {
        if (!item.is_string()) throw std::invalid_argument(std::string("Expected text: ") + name);
    } else if constexpr (std::is_same_v<T, bool>) {
        if (!item.is_boolean()) throw std::invalid_argument(std::string("Expected true or false: ") + name);
    }
    return item.get<T>();
}
const Json& array(const Json& value, const char* name) {
    const auto& items = member(value, name);
    if (!items.is_array()) throw std::invalid_argument(std::string("Expected array: ") + name);
    return items;
}
// Below schema 5 the stored number is a fraction of the lane's own arclength. Convert it to a
// station on the link once every link is parsed, so the attachment keeps the world position it
// was drawn at. Signal heads share LaneReference, so they are walked too.
void migrateAttachments(Network& network) {
    const auto convert=[&](LaneReference& ref,bool outgoing) {
        if(!ref.station)return;
        for(const auto& link:network.links)if(link.id==ref.linkId) {
            const auto lane=laneGeometry(link,ref.laneId,network.drivingSide);
            const double station=matchedStation(lane,link.geometry,*ref.station*polylineLength(lane));
            const double reference=polylineLength(link.geometry);
            // An attachment that was exactly at the end keeps meaning "the end" as the link changes.
            if(station<=0 && !outgoing)ref.station.reset();
            else if(station>=reference && outgoing)ref.station.reset();
            else ref.station=std::clamp(station,0.,reference);
            return;
        }
    };
    for(auto& c:network.connectors){convert(c.from,true);convert(c.to,false);}
    for(auto& h:network.signalHeads)convert(h.lane,false);
}

}
Network parseNetwork(const Json& value, int schemaVersion) {
    networkCodec::knownFields(value,networkCodec::Object::network,"network",schemaVersion);
    Network network;
    network.id = networkCodec::value(value,networkCodec::Object::network,"id").get<std::string>();
    const auto side = networkCodec::value(value,networkCodec::Object::network,"drivingSide").get<std::string>();
    if (side != "left" && side != "right") throw std::invalid_argument("INVALID_DRIVING_SIDE");
    network.drivingSide = side == "left" ? DrivingSide::left : DrivingSide::right;
    network.links=networkCodec::readLinks(value,schemaVersion);
    network.connectors=networkCodec::readConnectors(value,schemaVersion);
    network.signalHeads=networkCodec::readSignalHeads(value,schemaVersion);
    if(schemaVersion<5)migrateAttachments(network);
    if(schemaVersion>=14 && present(value,"rightOfWay"))network.rightOfWay=networkCodec::readRightOfWay(value.at("rightOfWay"),schemaVersion);
    network.queueCounters=networkCodec::readQueueCounters(value,schemaVersion);
    network.travelTimeSections=networkCodec::readTravelTimeSections(value,schemaVersion);
    network.detectors=networkCodec::readDetectors(value,schemaVersion);
    return network;
}
PriorityDefaults parsePriorityDefaults(const Json& value) {
    return {field<double>(value, "gapTime"), field<double>(value, "headway")};
}
// M3.5 (PERCEPTION.md §6, D181): the optional perception keys, read the same way on both models.
// A non-number, or a non-integer where the key is an integer, is refused here; ranges are the
// validator's (perceptionParameterIssues), so an unused behaviour is checked as well.
static void readPerception(const Json& b, const std::string& path, PerceptionParameters& p) {
    for (const auto& key : perceptionParameterKeys()) {
        if (!b.contains(key.name)) continue;
        const auto& value = b.at(key.name);
        if (!value.is_number() || (key.integer && !value.is_number_integer()))
            throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", path + "." + key.name}});
        p.*key.member = value.get<double>();
    }
}
// One optional number each (curve D212, kerb D215, commitment D219, mandatory D221, Stop dwell D231, spread D236, red running D238); ranges are the validator's.
// D564: the keys, their order and members are the schema's table (networkCodec::behaviourOptionalNumbers).
static void readOptionals(const Json& b, const std::string& path, DriverBehaviour& d) {
    for (const auto& key : networkCodec::behaviourOptionalNumbers()) {
        if (!key.parameter || !b.contains(key.name)) continue;
        if (!b.at(key.name).is_number()) throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", path + "." + key.name}});
        d.*key.member = b.at(key.name).get<double>();
    }
}
// M3.7 (LATERAL.md §9, D187): the same for the lateral keys; completeness and ranges are the validator's.
static void readLateral(const Json& b, const std::string& path, LateralParameters& p) {
    for (const auto& key : lateralParameterKeys()) {
        if (!b.contains(key.name)) continue;
        if (!b.at(key.name).is_number()) throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", path + "." + key.name}});
        p.*key.member = b.at(key.name).get<double>();
    }
    readLaneSharing(b, path, p.sharing); // M3.8 (D748)
}
DriverBehaviour parseBehaviour(const Json& b, const std::string& path) {
    static constexpr const char* prototypeKeys[] = {"standstillDistance", "additiveSafetyDistance",
        "multiplicativeSafetyDistance", "followingTime", "speedThreshold", "discretionaryLaneChangeThreshold",
        "acceptedDecelerationTrailingVehicle", "discretionaryLaneChangeHoldTime"};
    std::string model = kPrototypeBehaviourModel;
    if (b.is_object() && b.contains("model")) {
        if (!b.at("model").is_string()) throw ValidationError({{"UNSUPPORTED_BEHAVIOUR_MODEL", path + ".model"}});
        model = b.at("model").get<std::string>();
    }
    const auto refuse = [&](const auto& keys) {
        for (const auto& key : keys)
            if (b.contains(key.name)) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", path + "." + key.name}});
    };
    const auto read = [&](const auto& keys, auto& parameters) {
        for (const auto& key : keys) {
            if (!b.contains(key.name) || !b.at(key.name).is_number())
                throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", path + "." + key.name}});
            parameters.*key.member = b.at(key.name).template get<double>();
        }
    };
    if (model == kW74BehaviourModel || model == kW99BehaviourModel) {
        for (const char* key : prototypeKeys)
            if (b.contains(key)) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", path + "." + key}});
        DriverBehaviour behaviour{field<std::string>(b, "id")};
        if (model == kW74BehaviourModel) { // D136
            refuse(w99ParameterKeys());
            if (b.contains("cc1Curve")) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", path + ".cc1Curve"}}); // D646
            W74Parameters parameters{}; read(w74ParameterKeys(), parameters); behaviour.w74 = parameters;
        } else { // W99.md §5 and §9 (D639): every cc key required; no key is another model's alias
            refuse(w74ParameterKeys());
            W99Parameters parameters{};
            if (b.contains("cc1Curve")) { // §5a (D646): exactly one of cc1 and cc1Curve
                if (b.contains("cc1")) throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", path + ".cc1"}});
                std::vector<W99Key> others;
                for (const auto& key : w99ParameterKeys()) if (std::string_view(key.name) != "cc1") others.push_back(key);
                read(others, parameters);
                const auto& curve = b.at("cc1Curve");
                if (!curve.is_array()) throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", path + ".cc1Curve"}});
                for (std::size_t i = 0; i < curve.size(); ++i) {
                    const auto at = path + ".cc1Curve[" + std::to_string(i) + "]";
                    const auto& point = curve[i];
                    if (!point.is_object()) throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", at}});
                    for (const auto& [key, unused] : point.items())
                        if (key != "value" && key != "share") throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", at + "." + key}});
                    for (const char* key : {"value", "share"})
                        if (!point.contains(key) || !point.at(key).is_number()) throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", at + "." + key}});
                    parameters.cc1Curve.push_back({point.at("value").get<double>(), point.at("share").get<double>()});
                }
            } else read(w99ParameterKeys(), parameters);
            behaviour.w99 = parameters;
        }
        if (b.contains("maxDecelerationCooperativeBraking"))
            behaviour.maxDecelerationCooperativeBraking = field<double>(b, "maxDecelerationCooperativeBraking");
        if (b.contains("amberDeceleration")) behaviour.amberDeceleration = field<double>(b, "amberDeceleration"); // M4.2
        readPerception(b, path, behaviour.perception); readLateral(b, path, behaviour.lateral);
        readOptionals(b, path, behaviour);
        return behaviour;
    }
    if (model != kPrototypeBehaviourModel) throw ValidationError({{"UNSUPPORTED_BEHAVIOUR_MODEL", path + ".model"}});
    refuse(w74ParameterKeys()); refuse(w99ParameterKeys());
    if (b.contains("cc1Curve")) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", path + ".cc1Curve"}}); // D646
    DriverBehaviour behaviour{field<std::string>(b, "id"), field<double>(b, "standstillDistance"),
        field<double>(b, "additiveSafetyDistance"), field<double>(b, "multiplicativeSafetyDistance"),
        field<double>(b, "followingTime"), field<double>(b, "speedThreshold"), std::nullopt};
    // Optional (M3.2.8c): absent, the behaviour does not brake cooperatively.
    if (b.contains("maxDecelerationCooperativeBraking"))
        behaviour.maxDecelerationCooperativeBraking = field<double>(b, "maxDecelerationCooperativeBraking");
    // Optional (D95): absent, the behaviour makes no discretionary lane change.
    if (b.contains("discretionaryLaneChangeThreshold"))
        behaviour.discretionaryLaneChangeThreshold = field<double>(b, "discretionaryLaneChangeThreshold");
    if (b.contains("acceptedDecelerationTrailingVehicle"))
        behaviour.acceptedDecelerationTrailingVehicle = field<double>(b, "acceptedDecelerationTrailingVehicle");
    // Optional (D101): absent, a discretionary change is never held.
    if (b.contains("discretionaryLaneChangeHoldTime"))
        behaviour.discretionaryLaneChangeHoldTime = field<double>(b, "discretionaryLaneChangeHoldTime");
    // Optional (M4.2, D147): absent, amber holds like red.
    if (b.contains("amberDeceleration")) behaviour.amberDeceleration = field<double>(b, "amberDeceleration");
    readPerception(b, path, behaviour.perception); readLateral(b, path, behaviour.lateral);
    readOptionals(b, path, behaviour);
    return behaviour;
}
// D560: the scalars and axles read through the schema's field metadata; desiredSpeed is read before id.
VehicleType parseVehicleType(const Json& t) {
    using networkCodec::Object;using networkCodec::value;
    const auto& range = value(t, Object::vehicleType, "desiredSpeed");
    const auto number = [&](const char* key) { return value(t, Object::vehicleType, key).get<double>(); };
    const auto text = [&](const char* key) { return value(t, Object::vehicleType, key).get<std::string>(); };
    VehicleType type{text("id"), number("length"), number("width"), parseSpeedRange(range), number("maxAcceleration"),
        number("comfortableDeceleration"), number("maxDeceleration"), text("behaviourId")};
    if(t.contains("axles")) {
        const auto& a=value(t,Object::vehicleType,"axles");
        networkCodec::knownFields(a,Object::axles,"vehicleType.axles",networkCodec::strictVersion);
        const auto axle=[&](const char* key) { return value(a,Object::axles,key).get<double>(); };
        type.axles=VehicleAxles{axle("wheelbase"),axle("frontOverhang"),axle("rearOverhang")};
    }
    type.kerbLanes=parseKerbLanes(t); type.pcu=parsePcu(t); // B-7 (D234); S1.2 (D270)
    if(t.contains("accelerationCurve")) { // START_UP §2 (D608)
        const auto& curve=value(t,Object::vehicleType,"accelerationCurve");
        for(std::size_t k=0;k<curve.size();++k) {
            networkCodec::knownFields(curve[k],Object::accelerationPoint,"vehicleType.accelerationCurve["+std::to_string(k)+"]",networkCodec::strictVersion);
            type.accelerationCurve.push_back({value(curve[k],Object::accelerationPoint,"speed").get<double>(),
                value(curve[k],Object::accelerationPoint,"acceleration").get<double>()});
        }
    }
    return type;
}
// D558: the rows read through the field metadata the composed schema is generated from. They are
// closed at every file version (allowsAdditionalFields), so the version argument is not a gate.
Composition parseComposition(const Json& c) {
    using networkCodec::Object;using networkCodec::value;
    const auto shares=[](const Json& row,Object object,const std::string& path) {
        std::vector<CompositionShare> result;
        for(const auto& t:value(row,object,"types")) {
            networkCodec::knownFields(t,Object::compositionShare,path,networkCodec::strictVersion);
            result.push_back({value(t,Object::compositionShare,"vehicleTypeId").get<std::string>(),
                value(t,Object::compositionShare,"share").get<double>()});
        }
        return result;
    };
    networkCodec::knownFields(c,Object::composition,"composition",networkCodec::strictVersion);
    Composition composition{value(c,Object::composition,"id").get<std::string>(),{}};
    if(c.contains("name"))composition.name=value(c,Object::composition,"name").get<std::string>();
    composition.types=shares(c,Object::composition,"composition.types");
    if(c.contains("intervals"))for(const auto& p:value(c,Object::composition,"intervals")) {
        networkCodec::knownFields(p,Object::compositionInterval,"composition.intervals",networkCodec::strictVersion);
        CompositionInterval period{value(p,Object::compositionInterval,"startTime").get<double>(),
            value(p,Object::compositionInterval,"endTime").get<double>(),{}};
        period.types=shares(p,Object::compositionInterval,"composition.intervals.types");
        composition.intervals.push_back(std::move(period));
    }
    return composition;
}
ScenarioDefinition parseDefinition(const Json& value) {
    ScenarioDefinition definition;
    definition.duration=networkCodec::value(value,networkCodec::Object::definition,"duration").get<double>();
    definition.timeStep=networkCodec::value(value,networkCodec::Object::definition,"timeStep").get<double>();
    definition.routes=networkCodec::readRoutes(value);
    definition.inputs=networkCodec::readVehicleInputs(value);
    definition.signalPrograms=networkCodec::readSignalPrograms(value);
    if (value.contains("vehicleTypes"))
        for (const auto& t : array(value, "vehicleTypes")) definition.vehicleTypes.push_back(parseVehicleType(t));
    if (value.contains("behaviours"))
        for (const auto& b : array(value, "behaviours"))
            definition.behaviours.push_back(parseBehaviour(b, "behaviours[" + std::to_string(definition.behaviours.size()) + "]"));
    return definition;
}
}
