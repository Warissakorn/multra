#include "document.hpp"
#include "document_schema.hpp"
#include "document_envelope.hpp"
#include "actuation_codec.hpp"
#include "network_fields.hpp"
#include <algorithm>
#include "zone_codec.hpp"
#include "demand_time_types.hpp"
#include "behaviour_library.hpp"
#include "behaviour_lane_sharing.hpp"
#include "priority_rule_classes.hpp"
#include "evaluation_period.hpp"
#include "clamp_rules.hpp"
#include "random_streams_codec.hpp"
#include "macro_settings.hpp"
#include "meso_settings.hpp"
#include "study_period_codec.hpp"
#include "study_area_codec.hpp"
#include "mode_codec.hpp"
#include "link_type_codec.hpp"
#include "street_segment_codec.hpp"
#include "link_speed_codec.hpp"
#include "node_codec.hpp"
#include "node_analysis_source_codec.hpp"
#include "junction_template_codec.hpp"
#include "counted_volumes.hpp"
#include "route_destination.hpp"
#include "speed_decisions.hpp"
#include "speed_areas.hpp"
#include "speed_curve.hpp"
#include "lane_preference.hpp"
#include "../core/validate.hpp"
#include "../model/network/diagnostics.hpp"
#include <nlohmann/json.hpp>
#include <cmath>
#include <optional>
#include <set>
#include <limits>

namespace multra {
namespace {
// Written as names, not as the enum's integers: a project file a human opens should say `dashed`,
// and an added marking kind must not silently renumber what older files meant.
Json markingNames(const std::vector<MarkingType>& markings) {
    Json result=Json::array();
    for(const auto m:markings)result.push_back(markingName(m));
    return result;
}
}

namespace {
Json points(const std::vector<Point>& ps) {
    Json out = Json::array();
    for (const auto& p : ps) out.push_back({{"x", p.x}, {"y", p.y}});
    return out;
}
Json controlPath(const ControlPathRef& p) {
    if(p.connectorId.empty())return {{"linkId",p.linkId},{"laneId",p.laneId}};
    return {{"connectorId",p.connectorId},{"fromLaneId",p.fromLaneId},{"toLaneId",p.toLaneId}};
}
Json side(const ConflictSide& s) {
    return {{"path",controlPath(s.path)},{"entryStation",s.entryStation},{"exitStation",s.exitStation},
            {"waitingLineId",s.waitingLineId}};
}
// D618, schema 84: the three gap-reduction keys, only when set.
void gapReductionJson(Json& j,const std::optional<GapReduction>& r) {
    if(r)j["finalGapTime"]=r->finalGapTime,j["gapReductionStart"]=r->start,j["gapReductionEnd"]=r->end;
}
// D606: a priority rule's marker form; class lists only when set, so "every type" writes no key.
Json priorityMarkerRuleJson(const AuthoredPriorityRule& r) {
    Json markers=Json::array();
    for(const auto& m:r.markers) {
        markers.push_back({{"point",{{"path",controlPath(m.point.path)},{"station",m.point.station}}},{"gapTime",m.gapTime},{"headway",m.headway}});
        if(m.maxSpeed)markers.back()["maxSpeed"]=*m.maxSpeed;
        if(!m.vehicleClassIds.empty())markers.back()["vehicleClassIds"]=m.vehicleClassIds;
        gapReductionJson(markers.back(),m.gapReduction);
    }
    Json result={{"id",r.id},{"name",r.name},{"waitingLineId",r.waitingLineId},{"markers",markers}};
    if(!r.vehicleClassIds.empty())result["vehicleClassIds"]=r.vehicleClassIds;
    return result;
}
// S4.5 (D323, D324): the last object written carries `generated` only when true (schema 54).
void generated(Json& list, bool flag) { if (flag) list.back()["generated"] = true; }
// M3.2.2. Written only when there is something to write, so a project without controls saves
// exactly the keys it always did.
Json rightOfWayJson(const RightOfWay& row) {
    Json lines=Json::array(),areas=Json::array(),rules=Json::array();
    for(const auto& w:row.waitingLines)
        lines.push_back({{"id",w.id},{"name",w.name},{"point",{{"path",controlPath(w.point.path)},{"station",w.point.station}}}}),generated(lines,w.generated);
    for(const auto& a:row.conflictAreas)
        areas.push_back({{"id",a.id},{"name",a.name},{"kind",conflictKindName(a.kind)},{"first",side(a.first)},
                         {"second",side(a.second)},{"priority",conflictPriorityName(a.priority)}}),generated(areas,a.generated);
    for(const auto& r:row.priorityRules) {
        if(r.markerForm()) {rules.push_back(priorityMarkerRuleJson(r));generated(rules,r.generated);continue;} // D606, schema 83
        rules.push_back({{"id",r.id},{"name",r.name},{"conflictAreaId",r.conflictAreaId},{"gapTime",r.gapTime},{"headway",r.headway}}),generated(rules,r.generated);
        if(r.visibility)rules.back()["visibility"]=*r.visibility; // D607, schema 80
        gapReductionJson(rules.back(),r.gapReduction);
    }
    Json result={{"waitingLines",lines},{"conflictAreas",areas},{"priorityRules",rules}};
    // D594, schema 79: only when it is not the default, so other files keep their keys.
    if(row.frontStopDistance!=RightOfWay::kDefaultFrontStopDistance)result["frontStopDistance"]=row.frontStopDistance;
    // M3.2.5, schema 15: only when there is one, so a file without controls keeps its keys.
    if(!row.stopControls.empty()) {
        Json controls=Json::array();
        for(const auto& c:row.stopControls)
            controls.push_back({{"id",c.id},{"name",c.name},{"waitingLineId",c.waitingLineId},
                                {"mode",stopModeName(c.mode)},{"conflictAreaIds",c.conflictAreaIds}}),generated(controls,c.generated);
        result["stopControls"]=controls;
    }
    return result;
}
Json reference(const LaneReference& r) {
    Json result={{"linkId",r.linkId},{"laneId",r.laneId}};
    if(r.station)result["station"]=*r.station;
    return result;
}
}
int documentSchemaVersion(const ProjectDocument& d) {
    const bool positioned=d.definition && std::any_of(d.definition->routingDecisions.begin(),d.definition->routingDecisions.end(),[](const auto& x){return x.position.has_value();});
    const bool library=usesBehaviourLibrary(d);
    const bool period=d.definition && d.definition->evaluation;
    const bool controlled=std::any_of(d.network.travelTimeSections.begin(),d.network.travelTimeSections.end(),[](const auto& s){return s.controlType.has_value();});
    const bool cooled=period && d.definition->evaluation->cooldown>0;
    const bool constrained=std::any_of(d.deterrenceSets.begin(),d.deterrenceSets.end(),[](const auto& s){
        return std::any_of(s.purposes.begin(),s.purposes.end(),[](const auto& p){return p.constraint.has_value();});});
    const bool generated=std::any_of(d.zones.odMatrices.begin(),d.zones.odMatrices.end(),[](const auto& m){return !m.generatedBy.empty();});
    const bool nested=std::any_of(d.modeChoiceSets.begin(),d.modeChoiceSets.end(),[](const auto& s){
        return std::any_of(s.purposes.begin(),s.purposes.end(),[](const auto& p){return !p.nests.empty();});});
    const bool toDestinations=std::any_of(d.deterrenceSets.begin(),d.deterrenceSets.end(),[](const auto& s){
        return std::any_of(s.purposes.begin(),s.purposes.end(),[](const auto& p){return p.constraint==std::optional<std::string>("destination");});});
    const bool logsum=std::any_of(d.modeChoiceSets.begin(),d.modeChoiceSets.end(),[](const auto& s){
        return std::any_of(s.purposes.begin(),s.purposes.end(),[](const auto& p){return p.distributionCost.has_value();});});
    const bool entryLanes=d.definition && std::any_of(d.definition->routingDecisions.begin(),d.definition->routingDecisions.end(),
        [](const auto& x){return !x.entryLanes.empty();}); // D580
    const auto& row=d.network.rightOfWay;
    const bool derivedLines=row.frontStopDistance!=RightOfWay::kDefaultFrontStopDistance ||
        std::any_of(row.conflictAreas.begin(),row.conflictAreas.end(),[](const auto& a){return a.first.waitingLineId.empty() || a.second.waitingLineId.empty();});
    const bool visibility=std::any_of(row.priorityRules.begin(),row.priorityRules.end(),[](const auto& r){return r.visibility.has_value();}); // D607
    const bool markers=std::any_of(row.priorityRules.begin(),row.priorityRules.end(),[](const auto& r){return r.markerForm();}); // D606
    const bool gapReductions=std::any_of(row.priorityRules.begin(),row.priorityRules.end(),[](const auto& r){
        return r.gapReduction || std::any_of(r.markers.begin(),r.markers.end(),[](const auto& m){return m.gapReduction.has_value();});}); // D618
    return usesTurnOnRed(d) ? networkCodec::turnOnRedVersion : usesCornerRadius(d) ? networkCodec::cornerRadiusVersion : usesSecondMaximum(d) ? networkCodec::secondMaximumVersion : usesPermittedGroup(d) ? networkCodec::permittedGroupVersion : usesDetectorDelay(d) ? networkCodec::detectorDelayVersion : usesSignalRings(d) ? networkCodec::signalRingsVersion : usesActuation(d) ? networkCodec::actuationVersion : ownsOvertakingIncentive(d) ? networkCodec::overtakingIncentiveVersion : ownsLaneSharing(d) ? networkCodec::laneSharingVersion : ownsLineSetback(d) ? networkCodec::lineSetbackVersion : ownsW99Cc1Curve(d) ? networkCodec::w99Cc1CurveVersion : ownsW99Behaviour(d) ? networkCodec::w99ModelVersion : gapReductions || ownsYield(d) ? networkCodec::yieldVersion : markers ? networkCodec::priorityMarkerVersion : ownsDiffusion(d) ? networkCodec::diffusionVersion : ownsStartUp(d) ? networkCodec::startUpVersion : visibility ? networkCodec::visibilityVersion : derivedLines ? networkCodec::derivedLineVersion : ownsMissedExit(d) ? networkCodec::missedExitVersion : entryLanes ? networkCodec::entryLanesVersion : logsum ? networkCodec::logsumVersion : std::any_of(d.procedures.begin(),d.procedures.end(),[](const auto& p){return p.feedback.has_value();}) ? networkCodec::feedbackVersion : ownsRandomStreams(d) ? 74 : !d.procedures.empty() ? networkCodec::procedureVersion : toDestinations ? networkCodec::destinationConstraintVersion : nested ? networkCodec::modeNestVersion : !d.modeChoiceSets.empty() || generated ? networkCodec::modeChoiceVersion : !d.periodFactors.empty() ? networkCodec::periodFactorVersion : constrained ? networkCodec::constraintVersion : !d.deterrenceSets.empty() || !d.costMatrices.empty() ? networkCodec::distributionVersion : !d.tripRateSets.empty() ? networkCodec::tripRateVersion : usesNodeNumbers(d) ? 65 : usesNodeAnalysisSource(d) ? 64 : usesTransitionFields(d) ? 63 :
        std::any_of(d.network.links.begin(),d.network.links.end(),[](const auto& l){return l.generated;}) ? 62 :
        usesJunctionFields(d) ? 61 :
        usesLinkSpeedLimits(d) ? 60 :
        usesStreetSegmentKeys(d) ? 59 :
        usesNodeAnalysis(d) ? 58 :
        usesStreetSegmentZoneConnectors(d.zones) ? 57 :
        !d.macroRuns.empty() ? 56 :
        usesStudyArea(d) ? 55 :
        usesGeneratedFlags(d) ? 54 :
        usesStreetSegmentFields(d)||usesCapacityBasis(d) ? 53 :
        usesMesoFields(d) ? 52 :
        usesMacroSettings(d) ? 51 :
        usesLinkTypes(d) ? 50 :
        usesStudyPeriods(d)||usesModes(d) ? 49 :
        !d.network.nodes.empty() ? 48 :
        ownsStandingStopFloor(d) ? 47 :
        ownsJoinAnticipation(d) ? 46 :
        ownsClampRules(d) ? 45 :
        ownsRedRunning(d) ? 44 :
        ownsDriverFactorSpread(d) ? 43 :
        ownsKerbLanes(d) ? 42 :
        ownsStopDwellBehaviour(d) ? 41 :
        ownsSpeedCurve(d) ? 40 :
        d.definition && !d.definition->reducedSpeedAreas.empty() ? 39 :
        d.definition && !d.definition->speedDecisions.empty() ? 38 :
        ownsMandatoryBehaviour(d) ? 37 :
        ownsCommitmentBehaviour(d) ? 36 :
        ownsKerbBehaviour(d) ? 35 :
        ownsCurveBehaviour(d) ? 34 :
        ownsLateralBehaviour(d) ? 33 :
        ownsPerceptionBehaviour(d) ? 32 :
        !d.zones.empty() ? 31 :
        d.definition && !d.definition->routeDestinations.empty() ? 30 :
        d.map ? 29 :
        ownsAmberBehaviour(d) ? 28 :
        cooled ? 27 :
        usesCountedVolumes(d) ? 26 :
        ownsW74Behaviour(d) ? 25 :
        controlled ? 24 :
        !d.network.travelTimeSections.empty() ? 23 :
        period ? 22 :
        library ? 21 :
        positioned ? 20 :
        d.definition && hasTimeTypeDemand(*d.definition) ? 19 :
        d.definition && (!d.definition->externalCompositions ||
        (!d.definition->externalVehicleTypes && !d.definition->vehicleTypeNames.empty())) ? 18 :
        17;
}
Json documentJson(const ProjectDocument& d) {
    Json network = {{"id", d.network.id}, {"drivingSide", d.network.drivingSide == DrivingSide::left ? "left" : "right"},
        {"links", Json::array()}, {"connectors", Json::array()}, {"signalHeads", Json::array()}};
    for (const auto& l : d.network.links) {
        Json lanes = Json::array();
        for (const auto& lane : l.lanes) lanes.push_back({{"id", lane.id}, {"width", lane.width}});
        network["links"].push_back({{"id", l.id}, {"geometry", points(l.geometry)}, {"lanes", lanes}, {"level",l.level}, {"displayType",l.displayType}, {"laneOffset",l.laneOffset}, {"name",l.name},
            {"boundaryMarkings",markingNames(l.boundaryMarkings)}});
        generated(network["links"],l.generated);
        if (l.behaviourTypeId) network["links"].back()["behaviourType"] = *l.behaviourTypeId; // M3.3.2a, schema 21
        if (l.linkTypeId) network["links"].back()["linkType"] = *l.linkTypeId; // S2.1, schema 50
        if (l.streetSegmentId) network["links"].back()["streetSegmentId"] = *l.streetSegmentId; // S3.3, schema 53
        if (l.speedLimit) network["links"].back()["speedLimit"] = *l.speedLimit; // J1, schema 60
    }
    for (const auto& c : d.network.connectors) {
        network["connectors"].push_back({{"id", c.id}, {"from", reference(c.from)}, {"to", reference(c.to)}, {"geometry", points(c.geometry)}, {"fromLaneCount",c.fromLaneCount}, {"toLaneCount",c.toLaneCount},
            {"level",c.level}, {"displayType",c.displayType}, {"laneBlend",c.laneBlend}, {"name",c.name},
            {"laneWidths",c.laneWidths}, {"laneMarkings",markingNames(c.laneMarkings)}});
        // M3.2.9a, schema 17: only when chosen, so the kerb-side default keeps a file's keys.
        if (c.laneChangeSide) network["connectors"].back()["laneChangeSide"] = *c.laneChangeSide == LaneSide::left ? "left" : "right";
        if (c.behaviourTypeId) network["connectors"].back()["behaviourType"] = *c.behaviourTypeId;
        generated(network["connectors"], c.generated); // S4.5a, schema 54
    }
    for (const auto& h : d.network.signalHeads) {
        network["signalHeads"].push_back({{"id", h.id}, {"lane", reference(h.lane)}, {"position", h.position}, {"programId", h.programId}, {"connectorId",h.connectorId}, {"name",h.name}});
        if (!h.controllerId.empty()) { network["signalHeads"].back()["controllerId"] = h.controllerId; network["signalHeads"].back()["groupNumber"] = h.groupNumber; }
        if (h.permittedGroup) network["signalHeads"].back()["permittedGroup"] = h.permittedGroup; // D869, schema 94
        if (h.turnOnRed != 0) network["signalHeads"].back()["turnOnRed"] = h.turnOnRed; // D905, schema 97
        generated(network["signalHeads"], h.generated); // S4.5c, schema 54
    }
    if (!d.network.rightOfWay.empty()) network["rightOfWay"] = rightOfWayJson(d.network.rightOfWay);
    // M3.2.6b, schema 16: only when there is one, so a file without counters keeps its keys.
    if (!d.network.queueCounters.empty()) {
        Json counters = Json::array();
        for (const auto& c : d.network.queueCounters) {
            Json lines = Json::array();
            for (const auto& l : c.lines) {
                Json line = Json::object();
                if (!l.referenceId.empty()) line["referenceId"] = l.referenceId;
                if (l.point) line["point"] = {{"path", controlPath(l.point->path)}, {"station", l.point->station}};
                lines.push_back(line);
            }
            counters.push_back({{"id", c.id}, {"name", c.name}, {"lines", lines}});
        }
        network["queueCounters"] = counters;
    }
    // M5.4, schema 23: likewise only when there is one.
    if (!d.network.travelTimeSections.empty()) {
        Json sections = Json::array();
        const auto line = [](const SectionLine& l) { return Json{{"linkId", l.linkId}, {"station", l.station}}; };
        for (const auto& s : d.network.travelTimeSections)
        {
            sections.push_back({{"id", s.id}, {"name", s.name}, {"start", line(s.start)}, {"end", line(s.end)}});
            if (s.controlType) sections.back()["controlType"] = sectionControlName(*s.controlType); // M5.5, schema 24
        }
        network["travelTimeSections"] = sections;
    }
    addDetectorsJson(d.network, network); // D854, schema 91
    addNodesJson(d.network, network); // S0.1, schema 48
    addStreetSegmentsJson(d.network, network); // S3.3, schema 53
    const auto& b = d.background;
    const int schema=documentSchemaVersion(d);
    Json definition = d.definition ? definitionJson(*d.definition) : Json(nullptr);
    // From schema 21 the reader requires every owned behaviour's model, so any file at 21 or later
    // tags them, not only one with a library: owned catalogs with an evaluation period (22) and no
    // library were written untagged and could not be reopened (found by M4.2, D147).
    if (schema >= 21 && d.definition) addBehaviourLibraryJson(*d.definition, definition);
    if (d.definition) {addEvaluationPeriodJson(*d.definition, definition);addClampRulesJson(*d.definition, definition);addRandomStreamsJson(*d.definition, definition);addMacroSettingsJson(*d.definition, definition);addMesoSettingsJson(*d.definition, definition);addClockStartJson(*d.definition, definition);addRouteDestinationsJson(*d.definition,definition);addSpeedDecisionsJson(*d.definition,definition);addSpeedAreasJson(*d.definition,definition);}
    Json result={{"format", "TrafficSim"}, {"schemaVersion", schema}, {"nextId", d.nextId}, {"revision", d.revision}, {"network", network},
        {"definition", definition}, {"background", {{"pngBase64", *b.pngBase64}, {"x", b.x}, {"y", b.y},
            {"metresPerPixel", b.metresPerPixel}, {"rotation", b.rotation}, {"opacity", b.opacity}}}};
    if (d.map) result["map"]=mapSettingsJson(*d.map);
    addZoneLayerJson(d.zones,result);
    addStudyPeriodsJson(d.zones,result); // S1.1
    addStudyAreaJson(d.zones,result); // S5.2a
    addMacroRunDefinitionsJson(d,result); // Named Macro definitions, schema 56
    addOwnedTripRateSetsJson(d.tripRateSets,result); // M10.2 G2, schema 66
    addOwnedDeterrenceSetsJson(d.deterrenceSets,result); addOwnedCostMatricesJson(d.costMatrices,result); // M10.3 D2, schema 67
    addPeriodFactorsJson(d.periodFactors,result); // M10.4 E1, schema 69
    addOwnedModeChoiceSetsJson(d.modeChoiceSets,result); // M10.4 E2, schema 70
    addProceduresJson(d.procedures,result); // D484, schema 73
    return result;
}
void validateDocument(const ProjectDocument& d) {
    validateNodeAnalysisSources(d);
    auto issues = validateNetwork(d.network);
    // blocksDraft owns the "an empty network is a legal draft" rule, for this and the editor alike.
    std::erase_if(issues, [](const auto& i) { return !blocksDraft(i.code); });
    if (!issues.empty()) throw ValidationError(issues);
    if (auto issues = junctionDocumentIssues(d); !issues.empty()) throw ValidationError(std::move(issues));
    validateProjectEnvelope(d);
    if (d.map) validateMapSettings(*d.map);
    validateAuthoredDemand(d);
    validateRouteDestinations(d);
    if (d.definition) validateEvaluationPeriod(*d.definition);
    if (d.definition && !(std::isfinite(d.definition->clockStart) && d.definition->clockStart >= 0 && d.definition->clockStart <= kClockLimit))
        throw ValidationError({{"INVALID_NUMBER", "definition.clockStart"}}); // S1.1
    if (auto issues = behaviourLibraryIssues(d); !issues.empty()) throw ValidationError(std::move(issues));
    if (auto issues = priorityRuleClassIssues(d); !issues.empty()) throw ValidationError(std::move(issues)); // D606
    if (auto issues = macroRunDefinitionIssues(d); !issues.empty()) throw ValidationError(std::move(issues));
    if (auto issues = ownedTripRateSetIssues(d.tripRateSets); !issues.empty()) throw ValidationError(std::move(issues));
    if (auto issues = ownedDeterrenceSetIssues(d.deterrenceSets); !issues.empty()) throw ValidationError(std::move(issues));
    if (auto issues = ownedCostMatrixIssues(d.costMatrices); !issues.empty()) throw ValidationError(std::move(issues));
    if (auto issues = periodFactorIssues(d); !issues.empty()) throw ValidationError(std::move(issues)); // M10.4 E1
    if (auto issues = ownedModeChoiceSetIssues(d.modeChoiceSets); !issues.empty()) throw ValidationError(std::move(issues)); // M10.4 E2
    if (auto issues = procedureIssues(d.procedures); !issues.empty()) throw ValidationError(std::move(issues)); // D484
    if (auto issues = zoneLayerIssues(d); !issues.empty()) throw ValidationError(std::move(issues));
    if (auto issues = studyAreaIssues(d); !issues.empty()) throw ValidationError(std::move(issues)); // S5.2a
}
ProjectDocument parseDocument(const Json& j) {
    ProjectDocument d;
    if (!j.is_object()) throw std::invalid_argument("EDIT_VERSION");
    if (j.contains("schemaVersion"))readProjectEnvelope(j,d);
    if (!present(j, "network")) throw std::invalid_argument("EDIT_NO_NETWORK");
    if(j.contains("schemaVersion") && j.at("schemaVersion")<networkCodec::routingPositionVersion && present(j,"definition") && present(j.at("definition"),"routingDecisions") && j.at("definition").at("routingDecisions").is_array())
        for(const auto& x:j.at("definition").at("routingDecisions"))
            if(x.contains("position"))throw std::invalid_argument("UNSUPPORTED_FIELD: routingDecision.position");
    if(j.contains("schemaVersion") && j.at("schemaVersion")<networkCodec::entryLanesVersion && present(j,"definition") && present(j.at("definition"),"routingDecisions") && j.at("definition").at("routingDecisions").is_array())
        for(const auto& x:j.at("definition").at("routingDecisions")) // D580
            if(x.is_object() && x.contains("entryLanes"))throw std::invalid_argument("UNSUPPORTED_FIELD: routingDecision.entryLanes");
    const int version = j.contains("schemaVersion") ? j.at("schemaVersion").get<int>() : 0;
    if (version < 61) rejectJunctionFieldsBefore61(j); // J3a: presence, even null, at its path
    if (version < 63) rejectTransitionFieldsBefore63(j);
    d.map=parseMapSettings(j,version);
    if (version < networkCodec::modeVersion) { rejectStudyPeriodsBefore49(j); rejectModesBefore49(j); } // S1.1, S1.2: before the matrices are read
    if (version < networkCodec::linkTypeVersion) rejectLinkTypesBefore50(j); // S2.1, before the network is read
    if (version < networkCodec::macroSettingsVersion) rejectMacroSettingsBefore51(j); // S2.3
    if (version < 52) rejectMesoFieldsBefore52(j); // M11.2
    if (version < 53) rejectCapacityBasisBefore53(j); // S3.2
    if (version < networkCodec::streetSegmentVersion) rejectStreetSegmentFieldsBefore53(j); // S3.3
    rejectOtherStreetSegmentKeys(j, version); // D389
    rejectLinkSpeedFields(j, version); // J1 (D390)
    rejectActuationFields(j, version); // D854, D859
    if (version < 54) rejectGeneratedControllersBefore54(j); // S4.5c
    if (version < networkCodec::studyAreaVersion) rejectStudyAreaBefore55(j); // S5.2a
    if (version < networkCodec::macroRunVersion && j.contains("macroRuns")) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "macroRuns"}});
    d.macroRuns = parseMacroRunDefinitions(j);
    if (version < networkCodec::tripRateVersion && j.contains("tripRateSets")) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "tripRateSets"}});
    d.tripRateSets = parseOwnedTripRateSets(j);
    for (const auto* key : {"deterrenceSets", "costMatrices"})
        if (version < networkCodec::distributionVersion && j.contains(key)) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", key}});
    if (version < networkCodec::destinationConstraintVersion && j.contains("deterrenceSets") && j.at("deterrenceSets").is_array()) // D3 (D476): 68; D4 "destination" (D482): 72
        for (std::size_t i = 0; i < j.at("deterrenceSets").size(); ++i) {
            const auto& set = j.at("deterrenceSets")[i];
            if (!set.is_object() || !set.contains("purposes") || !set.at("purposes").is_array()) continue;
            for (std::size_t k = 0; k < set.at("purposes").size(); ++k)
                if (const auto& purpose = set.at("purposes")[k]; purpose.is_object() && purpose.contains("constraint") &&
                    (version < networkCodec::constraintVersion || purpose.at("constraint") == "destination"))
                    throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "deterrenceSets[" + std::to_string(i) + "].purposes[" + std::to_string(k) + "].constraint"}});
        }
    d.deterrenceSets = parseOwnedDeterrenceSets(j);
    d.costMatrices = parseOwnedCostMatrices(j);
    if (version < networkCodec::periodFactorVersion && j.contains("periodFactors")) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "periodFactors"}});
    d.periodFactors = parsePeriodFactors(j); // M10.4 E1
    if (version < networkCodec::modeChoiceVersion && j.contains("modeChoiceSets")) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "modeChoiceSets"}});
    if (version < networkCodec::modeNestVersion && j.contains("modeChoiceSets") && j.at("modeChoiceSets").is_array()) // M10.4 N1 (D481)
        for (std::size_t i = 0; i < j.at("modeChoiceSets").size(); ++i) {
            const auto& set = j.at("modeChoiceSets")[i];
            if (!set.is_object() || !set.contains("purposes") || !set.at("purposes").is_array()) continue;
            for (std::size_t k = 0; k < set.at("purposes").size(); ++k)
                if (set.at("purposes")[k].is_object() && set.at("purposes")[k].contains("nests"))
                    throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "modeChoiceSets[" + std::to_string(i) + "].purposes[" + std::to_string(k) + "].nests"}});
        }
    if (version < networkCodec::logsumVersion && j.contains("modeChoiceSets") && j.at("modeChoiceSets").is_array()) // D548 (MODE_CHOICE_LOGSUM §2)
        for (std::size_t i = 0; i < j.at("modeChoiceSets").size(); ++i) {
            const auto& set = j.at("modeChoiceSets")[i];
            if (!set.is_object() || !set.contains("purposes") || !set.at("purposes").is_array()) continue;
            for (std::size_t k = 0; k < set.at("purposes").size(); ++k)
                if (set.at("purposes")[k].is_object() && set.at("purposes")[k].contains("distributionCost"))
                    throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "modeChoiceSets[" + std::to_string(i) + "].purposes[" + std::to_string(k) + "].distributionCost"}});
        }
    d.modeChoiceSets = parseOwnedModeChoiceSets(j); // M10.4 E2
    if (version < networkCodec::procedureVersion && j.contains("procedures")) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "procedures"}});
    d.procedures = parseProcedures(j); // D484
    for (std::size_t i = 0; version < networkCodec::feedbackVersion && i < d.procedures.size(); ++i) // PROCEDURE_FEEDBACK §2 (D547)
        if (d.procedures[i].feedback) throw ValidationError({{"EDIT_UNSUPPORTED_FIELD", "procedures[" + std::to_string(i) + "].feedback"}});
    d.zones=parseZoneLayer(j,version);
    d.zones.studyPeriods=parseStudyPeriods(j,version);
    d.zones.studyArea=parseStudyArea(j,version);
    if (version < 21) rejectBehaviourLibraryBefore21(j);
    if (version < 22) rejectEvaluationPeriodBefore22(j);
    if (version < networkCodec::w74ModelVersion) rejectW74Before25(j);
    if (version < networkCodec::w99ModelVersion) rejectW99Before85(j); // D639
    if (version < networkCodec::w99Cc1CurveVersion) rejectW99Cc1CurveBefore86(j); // D646
    if (version < networkCodec::lineRestVersion) rejectLineRestBefore87(j); // D652
    if (version < networkCodec::lineSetbackVersion) rejectLineSetbackBefore88(j); // D670
    if (version < networkCodec::laneSharingVersion) rejectLaneSharingBefore89(j); // D748
    if (version < networkCodec::overtakingIncentiveVersion) rejectOvertakingIncentiveBefore90(j); // D815
    if (version < networkCodec::countedVolumeVersion) rejectCountedVolumesBefore26(j);
    if (version < 27) rejectCooldownBefore27(j);
    if (version < networkCodec::amberVersion) rejectAmberBefore28(j);
    if (version < networkCodec::perceptionVersion) rejectPerceptionBefore32(j);
    if (version < networkCodec::lateralVersion) rejectLateralBefore33(j);
    if (version < networkCodec::curveLateralVersion) rejectCurveBefore34(j);
    if (version < networkCodec::kerbBiasVersion) rejectKerbBefore35(j);
    if (version < networkCodec::commitmentVersion) rejectCommitmentBefore36(j);
    if (version < networkCodec::mandatoryVersion) rejectMandatoryBefore37(j);
    if (version < networkCodec::speedCurveVersion) rejectSpeedCurveBefore40(j);
    if (version < networkCodec::stopDwellVersion) rejectStopDwellBefore41(j);
    if (version < networkCodec::kerbLanesVersion) rejectKerbLanesBefore42(j);
    if (version < networkCodec::driverFactorSpreadVersion) rejectDriverFactorSpreadBefore43(j);
    if (version < networkCodec::redRunningVersion) rejectRedRunningBefore44(j);
    if (version < networkCodec::missedExitVersion) rejectMissedExitBefore78(j); // D581
    if (version < networkCodec::startUpVersion) rejectStartUpBefore81(j); // D608
    if (version < networkCodec::diffusionVersion) rejectDiffusionBefore82(j); // D613
    if (version < networkCodec::yieldVersion) rejectYieldBefore84(j); // D618
    if (version < 45) rejectClampRulesBefore45(j);
    if (version < 46) rejectJoinAnticipationBefore46(j);
    if (version < 47) rejectStandingStopFloorBefore47(j);
    if (version < 74) rejectRandomStreamsBefore74(j); // INPUT_STREAMS §8 slice 3 (D510)
    d.network = parseNetwork(j.at("network"), version);
    d.network.nodes = parseNodes(j.at("network"), version); // S0.1 (NODES §2)
    readLinkTypeIds(j.at("network"), d.network); // S2.1 (MACRO_NETWORK §4)
    d.network.streetSegments = parseStreetSegments(j.at("network"), version); // S3.3 (STREET_SEGMENTS §3)
    d.network.overpasses = parseOverpasses(j.at("network"), version); // S3.5 (STREET_SEGMENTS §5)
    readStreetSegmentIds(j.at("network"), d.network, version);
    readLinkSpeedLimits(j.at("network"), d.network); // J1 (D390)
    carryApproachSpeeds(j.at("network"), d.network, version); // 58-59 approach speeds move to their Links
    if (present(j, "definition")) {
        d.definition = parseAuthoringDefinition(j.at("definition"));
        parseRouteDestinations(j.at("definition"),version,*d.definition);
        parseSpeedDecisions(j.at("definition"),version,*d.definition); // B-6, schema 38
        parseSpeedAreas(j.at("definition"),version,*d.definition); // B-6 §7, schema 39
        if (version >= 21) parseBehaviourLibrary(j.at("definition"), *d.definition);
        if (version >= 22) d.definition->evaluation = parseEvaluationPeriod(j.at("definition"));
        if (version >= 45) d.definition->clampRules = parseClampRules(j.at("definition")); // D251
        d.definition->randomStreams = parseRandomStreams(j.at("definition")); // D510, gated above
        d.definition->clockStart = parseClockStart(j.at("definition")); // S1.1, gated above
        d.definition->macroSettings = parseMacroSettings(j.at("definition")); // S2.3, gated above
        d.definition->mesoSettings = parseMesoSettings(j.at("definition")); // M11.2, gated above
        // M4.2 (D147): a bare M0 scenario keeps amber as red, as the CLI reads it (loadScenario).
        if (!j.contains("schemaVersion")) d.definition->provenance.legacyAmber = true;
        // Schema 7 and earlier stored a route as lanes and Connector paths. Schema 8 stores the
        // Links and Connectors those belong to, so that narrowing a Connector cannot invalidate
        // a route. The mapping is idempotent, which is what lets it run on every read.
        migrateRoutesToObjects(d.network, *d.definition);
        // Projects only: an M0 scenario (no schemaVersion) keeps its programs, exactly as the CLI
        // compiles it, so the frozen fixtures and `multra-cli 42` cannot move.
        if (j.contains("schemaVersion") && j.at("schemaVersion").get<int>() < 13) migrateSignalPrograms(d);
    }
    validateDocument(d);
    return d;
}
namespace {
template<class Match, class Objects>
bool anyObjectId(const Objects& objects, const Match& match) {
    return std::any_of(objects.begin(), objects.end(), [&](const auto& object) { return match(object.id); });
}
// One traversal defines the network/definition namespace for both enumeration and allocation.
// A membership query stops at its first match; enumeration visits every id without copying a set.
template<class Match>
bool anyDocumentId(const ProjectDocument& d, bool includeMacroRuns, const Match& match) {
    if (match(d.network.id) || (includeMacroRuns && anyObjectId(d.macroRuns, match))) return true;
    for (const auto& link : d.network.links)
        if (match(link.id) || anyObjectId(link.lanes, match)) return true;
    for (const auto& connector : d.network.connectors)
        for (int i = 0; i < std::max(connector.fromLaneCount, connector.toLaneCount); ++i)
            if (match(connectorPathId(connector, i))) return true;
    if (anyObjectId(d.network.signalHeads, match) || anyObjectId(d.network.detectors, match) || anyObjectId(d.network.rightOfWay.waitingLines, match) ||
        anyObjectId(d.network.rightOfWay.conflictAreas, match) || anyObjectId(d.network.rightOfWay.priorityRules, match) ||
        anyObjectId(d.network.rightOfWay.stopControls, match) || anyObjectId(d.network.queueCounters, match) ||
        anyObjectId(d.network.travelTimeSections, match) || anyObjectId(d.network.nodes, match) ||
        anyObjectId(d.network.streetSegments, match)) return true;
    return d.definition && (anyObjectId(d.definition->routes, match) || anyObjectId(d.definition->inputs, match) ||
        anyObjectId(d.definition->signalPrograms, match) || anyObjectId(d.definition->signalControllers, match) ||
        anyObjectId(d.definition->routingDecisions, match));
}
template<class Match>
bool anyAllocatedId(const ProjectDocument& d, const Match& match) {
    return anyDocumentId(d, true, match) || anyObjectId(d.zones.zones, match) ||
        anyObjectId(d.zones.zoneConnectors, match) || anyObjectId(d.zones.odMatrices, match) ||
        anyObjectId(d.zones.parkingLots, match) || anyObjectId(d.zones.studyPeriods, match) ||
        (d.definition && anyObjectId(d.definition->modes, match));
}
}
std::set<std::string> documentIds(const ProjectDocument& d, bool includeMacroRuns) {
    std::set<std::string> used;
    anyDocumentId(d, includeMacroRuns, [&](const std::string& id) { used.insert(id); return false; });
    return used;
}
std::string allocateId(ProjectDocument& d, const std::string& prefix) {
    // The usual first candidate is free: one scan, no set. A file whose nextId trails its ids
    // collides repeatedly, so build the set once rather than rescanning per candidate.
    std::optional<std::set<std::string>> used;
    for (;;) {
        if (d.nextId >= std::numeric_limits<std::uint64_t>::max() - 1) throw std::invalid_argument("EDIT_ID_LIMIT");
        auto id = prefix + "-" + std::to_string(d.nextId++);
        if (used) { if (!used->contains(id)) return id; continue; }
        if (!anyAllocatedId(d, [&](const std::string& existing) { return existing == id; })) return id;
        used.emplace();
        anyAllocatedId(d, [&](const std::string& existing) { used->insert(existing); return false; });
    }
}
}
