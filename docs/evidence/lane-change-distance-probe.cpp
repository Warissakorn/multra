// Probe for docs/evidence/lane-change-distance.md. Build from the repository root against build/desktop:
// g++ -std=c++20 -Isrc <includes from compile_commands.json> docs/evidence/lane-change-distance-probe.cpp -Lbuild/desktop \
//   -lmultra_project -lmultra_commands -lmultra_model -lmultra_core -lmultra_geo ; then run it with the data directory.
// Probe: long 3-lane Link, route exits from lane 0 at the far end. (C) where does a vehicle on lane 2 move
// to lane 0? (B) does a vehicle on lane 0 behind a slow one pass it in lane 1 and how far does it stay there?
// Control: same, but every lane continues to a 3-lane exit.
#include <nlohmann/json.hpp>
#include "commands/connector_commands.hpp"
#include "commands/network_commands.hpp"
#include "commands/demand_commands.hpp"
#include "project/run.hpp"
#include "core/validate.hpp"
#include "core/simulation.hpp"
#include <iostream>
#include <map>
#include <cstdlib>
using namespace multra;
int main(int, char** argv){
  for(int control=0;control<2;++control){
    ProjectDocument d; d.definition=AuthoringDefinition{};
    const double L=1500;
    const auto a=addLink(d,{{0,0},{L,0}},3,3.5);
    const auto out=addLink(d,{{L+10,0},{L+200,0}},control?3:1,3.5);
    const auto other=addLink(d,{{L+10,30},{L+200,60}},2,3.5);
    const auto la=d.network.links[0].lanes; const auto lo=d.network.links[1].lanes; const auto lt=d.network.links[2].lanes;
    std::string c0=control?addConnectorRange(d,{a,la[0].id},{out,lo[0].id},3,3):addConnector(d,{a,la[0].id},{out,lo[0].id});
    if(!control){addConnector(d,{a,la[1].id},{other,lt[0].id});addConnector(d,{a,la[2].id},{other,lt[1].id});}
    const std::vector<std::string> route{a,c0,out};
    const auto rid=putRoute(d,{"",route}); putInput(d,{"",rid,"car",1,0,1,{}});
    auto s=buildScenario(d.network,*d.definition);
    const auto cat=resolveCatalogs(AuthoringDefinition{},argv[1]); s.vehicleTypes=cat.vehicleTypes; s.behaviours=cat.behaviours;
    s.duration=400; s.inputs.clear();
    if(std::getenv("DISC"))for(auto& b:s.behaviours){b.discretionaryLaneChangeThreshold=0.5;b.acceptedDecelerationTrailingVehicle=1;}
    std::map<std::string,int> laneOf; std::set<std::string> dead; for(auto& e:s.routeDeadEnds)dead.insert(e.routeId);
    for(auto& r:s.routes) for(int k=0;k<3;++k) if(!r.segmentIds.empty() && r.segmentIds[0].rfind(la[k].id,0)==0) laneOf[r.id]=k;
    std::cout<<(control?"CONTROL (all lanes reach exit)":"EXIT FROM LANE 0 ONLY")<<": routes";
    for(auto&[id,k]:laneOf)std::cout<<" "<<id<<"=lane"<<k<<(dead.count(id)?"(stub)":"");
    std::cout<<", validate issues "<<validateScenario(s).size()<<"\n";
    std::string r0,r2; for(auto&[id,k]:laneOf){if(k==0&&r0.empty())r0=id;if(k==2&&r2.empty())r2=id;}
    // (C) a lone car on lane 2.
    {auto st=createSimulation(s,1); st=placeVehicle(std::move(st),{r2,"car",10,13.9});
     int last=-1; while(st.time<200 && !st.vehicles.empty()){ auto& v=st.vehicles[0]; int k=laneOf.count(s.routes[v.routeIndex].id)?laneOf[s.routes[v.routeIndex].id]:-1;
       if(k!=last){std::cout<<"  (C) lone car: lane "<<k<<" from distance "<<v.distance<<" m, t="<<st.time<<"\n";last=k;} st=stepSimulation(std::move(st));}}
    // (B) slow car on lane 0 at 300 m (8 m/s), fast car behind at 100 m.
    {auto st=createSimulation(s,1); st=placeVehicle(std::move(st),{r0,"car",300,8}); st.vehicles.back().desiredSpeed=8;
     st=placeVehicle(std::move(st),{r0,"car",100,15}); st.vehicles.back().desiredSpeed=20;
     const auto slowId=st.vehicles[0].id, fastId=st.vehicles[1].id; int last=-1; bool passed=false;
     while(st.time<300 && st.vehicles.size()>0){ const Vehicle* f=nullptr; const Vehicle* sl=nullptr;
       for(auto& v:st.vehicles){if(v.id==fastId)f=&v;if(v.id==slowId)sl=&v;}
       if(!f)break; int k=laneOf.count(s.routes[f->routeIndex].id)?laneOf[s.routes[f->routeIndex].id]:-1;
       if(k!=last){std::cout<<"  (B) fast car: lane "<<k<<" at distance "<<f->distance<<" m (slow car at "<<(sl?sl->distance:-1)<<"), t="<<st.time<<"\n";last=k;}
       if(sl && !passed && f->distance>sl->distance){passed=true;std::cout<<"  (B) fast car passes slow car at "<<f->distance<<" m, t="<<st.time<<"\n";}
       st=stepSimulation(std::move(st));}
     if(!passed)std::cout<<"  (B) fast car never passed the slow car\n";}
  }
}
