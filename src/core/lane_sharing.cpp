#include "lane_sharing.hpp"
#include "lateral.hpp"
#include <array>
#include <cmath>

namespace multra {
namespace {
// §6's bounds: filterBelowSpeed in (0, 50 km/h], filterStartGap in [0, ∞); both finite.
bool valid(const char* name, double v) {
    if (!std::isfinite(v)) return false;
    return std::string(name) == "filterBelowSpeed" ? v > 0 && v <= 13.8889 : v >= 0;
}
constexpr std::array<std::pair<LateralPosition, const char*>, 4> kNames{{
    {LateralPosition::kerb, "kerb"}, {LateralPosition::centre, "centre"},
    {LateralPosition::offside, "offside"}, {LateralPosition::any, "any"}}};
}
const std::vector<LaneSharingKey>& laneSharingNumberKeys() {
    using P = LaneSharingParameters;
    static const std::vector<LaneSharingKey> keys{{"filterBelowSpeed", &P::filterBelowSpeed},
                                                  {"filterStartGap", &P::filterStartGap}};
    return keys;
}
const char* lateralPositionName(LateralPosition position) {
    for (const auto& [p, name] : kNames) if (p == position) return name;
    return "";
}
std::optional<LateralPosition> lateralPositionFromName(const std::string& name) {
    for (const auto& [p, n] : kNames) if (name == n) return p;
    return std::nullopt;
}
bool hasLaneSharing(const LaneSharingParameters& p) {
    return p.filterBelowSpeed || p.filterStartGap || p.desiredLateralPosition;
}
std::vector<ValidationIssue> laneSharingIssues(const LateralParameters& p, const std::string& path) {
    const auto& s = p.sharing;
    if (!hasLaneSharing(s)) return {};
    // §5: void without LATERAL §9's three; the path names the first missing one, as lateralParameterIssues does.
    for (const auto& key : lateralParameterKeys())
        if (!(p.*key.member)) return {{"INVALID_BEHAVIOUR_PARAMETER", path + "." + key.name}};
    const auto& keys = laneSharingNumberKeys();
    if (s.filterBelowSpeed || s.filterStartGap)
        for (const auto& key : keys)
            if (!(s.*key.member)) return {{"INVALID_BEHAVIOUR_PARAMETER", path + "." + key.name}};
    for (const auto& key : keys)
        if (const auto& v = s.*key.member; v && !valid(key.name, *v))
            return {{"INVALID_BEHAVIOUR_PARAMETER", path + "." + key.name}};
    return {};
}
}
