#include "behaviour_lane_sharing.hpp"
#include "behaviour_library.hpp"
#include "../core/lane_sharing.hpp"
#include "../core/validate.hpp"
#include <nlohmann/json.hpp>
#include <algorithm>

namespace multra {
void readLaneSharing(const Json& b, const std::string& path, LaneSharingParameters& p) {
    for (const auto& key : laneSharingNumberKeys()) {
        if (!b.contains(key.name)) continue;
        if (!b.at(key.name).is_number()) throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", path + "." + key.name}});
        p.*key.member = b.at(key.name).get<double>();
    }
    if (!b.contains(kDesiredLateralPositionKey)) return;
    const auto& value = b.at(kDesiredLateralPositionKey);
    const auto position = value.is_string() ? lateralPositionFromName(value.get<std::string>()) : std::nullopt;
    if (!position) throw ValidationError({{"INVALID_BEHAVIOUR_PARAMETER", path + "." + kDesiredLateralPositionKey}});
    p.desiredLateralPosition = position;
}
void writeLaneSharing(const LaneSharingParameters& p, Json& item) {
    for (const auto& key : laneSharingNumberKeys())
        if (const auto& v = p.*key.member) item[key.name] = *v;
    if (p.desiredLateralPosition) item[kDesiredLateralPositionKey] = lateralPositionName(*p.desiredLateralPosition);
}
bool ownsLaneSharing(const ProjectDocument& d) {
    return d.definition && !d.definition->externalBehaviours &&
        std::any_of(d.definition->behaviours.begin(), d.definition->behaviours.end(),
                    [](const auto& b) { return hasLaneSharing(b.lateral.sharing); });
}
void rejectLaneSharingBefore89(const Json& j) {
    for (const auto& key : laneSharingNumberKeys()) rejectBehaviourKey(j, key.name);
    rejectBehaviourKey(j, kDesiredLateralPositionKey);
}
}
