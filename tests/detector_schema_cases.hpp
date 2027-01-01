#pragma once
#include "../src/project/document.hpp"
#include "../src/project/latest_schema.hpp"
#include <nlohmann/json.hpp>

// D854 (SIGNAL_ACTUATION §10.1): network.detectors, a controller's `actuated` and a group's `actuation`;
// D859 (SIGNAL_RINGS §2): `rings`, `dualEntry` and `simultaneousGapOut` from schema 92;
// D868 (SIGNAL_ACTUATION §13): a detector's `delay` from schema 93; D869 (PERMITTED_TURNS §5): a head's `permittedGroup` from 94.
namespace detectorCases {
struct Case {std::string name;multra::Json document;bool schemaAccepts;};
// Structurally complete, so the native codec opens it too at schema 91.
inline multra::Json minimal(int version=multra::kLatestSchema) {
    using namespace multra;
    ProjectDocument d;d.definition.emplace();d.definition->timeStep=0.1;d.definition->duration=1;
    auto j=documentJson(d);j["schemaVersion"]=version;
    j["network"]["links"].push_back({{"id","link"},
        {"geometry",Json::array({Json{{"x",0},{"y",0}},Json{{"x",100},{"y",0}}})},
        {"lanes",Json::array({Json{{"id","lane"},{"width",3.5}}})}});
    j["definition"]["signalControllers"]=Json::array({Json{{"id","controller"},{"cycle",60},{"offset",0},
        {"groups",Json::array({Json{{"number",1},{"greenStart",0},{"greenEnd",20},{"amber",3}}})}}});
    if(version<91)return j;
    j["network"]["detectors"]=Json::array({Json{{"id","detector"},{"lane",{{"linkId","link"},{"laneId","lane"}}},{"position",10},{"length",5}}});
    auto& c=j["definition"]["signalControllers"][0];c["actuated"]=true;
    c["groups"][0]["actuation"]={{"minGreen",5},{"maxGreen",20},{"passage",2},{"allRed",1},{"recall","minimum"},{"lockCalls",true},
        {"detectorIds",Json::array({"detector"})}};
    return j;
}
inline std::vector<Case> cases() {
    using namespace multra;
    std::vector<Case> result;
    const std::string c="/definition/signalControllers/0",a=c+"/groups/0/actuation",x="/network/detectors/0";
    for(int v=1;v<=kLatestSchema;++v) {
        const auto base=minimal(v);result.push_back({"minimal",base,true});
        const auto set=[&](const std::string& path,Json value,bool valid) {
            auto j=base;j[Json::json_pointer(path)]=std::move(value);result.push_back({path,std::move(j),valid});
        };
        if(v<91) {
            for(const auto& path:{std::string("/network/detectors"),c+"/actuated",a})
                for(const auto& value:{Json(nullptr),Json::array(),Json(true)})set(path,value,false);
            continue;
        }
        for(const auto& [path,value]:std::vector<std::pair<std::string,Json>>{{c+"/rings",2},{a+"/dualEntry",true},{a+"/simultaneousGapOut",false}}) {
            set(path,value,v>=92);set(path,nullptr,false);set(path,"2",false);
        }
        set(x+"/delay",5,v>=93);set(x+"/delay",nullptr,false);set(x+"/delay","5",false);
        for(const auto& [path,value]:std::vector<std::pair<std::string,Json>>{{a+"/secondMaxGreen",40},{c+"/secondMaxTimes",Json::array({Json::array({21600,28800})})}}) { // D870
            set(path,value,v>=95);set(path,nullptr,false);set(path,"40",false);
        }
        if(v>=95){set(a+"/secondMaxGreen",-1,true);set(c+"/secondMaxTimes",Json::array(),true);set(c+"/secondMaxTimes",Json::array({21600,28800}),false);set(c+"/secondMaxTimes",Json::array({Json::array({"6",28800})}),false);}
        if(v>=93)set(x+"/delay",-1,true); // its range is validation's
        if(v>=92) {set(c+"/rings",1,true);set(c+"/rings",3,true);} // the count itself is validation's
        const auto missing=[&](const std::string& parent,const char* key,bool valid) {
            auto j=base;j[Json::json_pointer(parent)].erase(key);result.push_back({parent+" missing "+key,std::move(j),valid});
        };
        for(const auto* key:{"id","lane","position","length"}) {missing(x,key,false);set(x+"/"+key,nullptr,false);set(x+"/"+key,true,false);}
        for(const auto* key:{"minGreen","maxGreen","passage","allRed","detectorIds"}) {missing(a,key,false);set(a+"/"+key,nullptr,false);set(a+"/"+key,true,false);}
        for(const auto* key:{"recall","lockCalls"}) {missing(a,key,true);set(a+"/"+key,nullptr,false);set(a+"/"+key,7,false);}
        for(const auto& [recall,valid]:std::vector<std::pair<const char*,bool>>{{"none",true},{"maximum",true},{"Minimum",false},{"",false}})set(a+"/recall",recall,valid);
        set(a+"/lockCalls",false,true);set(a+"/detectorIds",Json::array(),true);set(a+"/detectorIds",Json::array({1}),false);
        set(x+"/name",nullptr,true);set(x+"/name","ไทย",true);set(x+"/name",1,false);
        set(x+"/connectorId","connector",false); // beside a lane
        set(x+"/position",-1,true);set(a+"/minGreen",-1,true); // ranges are validation's
        for(const auto& path:{x,a})set(path+"/extra",1,false);
        set(x+"/lane/extra",1,false);set("/network/detectors",nullptr,false);set("/network/detectors",7,false);set("/network/detectors",Json::array(),true);
        set(a,nullptr,false);set(a,7,false);set(c+"/actuated",nullptr,false);set(c+"/actuated",1,false);
        missing(c,"actuated",true);missing("/network","detectors",true);
        {auto j=base;auto& row=j["network"]["detectors"][0];row.erase("lane");row["connectorId"]="connector";result.push_back({"on a Connector",std::move(j),true});}
    }
    return result;
}
}
