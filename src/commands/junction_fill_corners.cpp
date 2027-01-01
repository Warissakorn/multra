#include "junction_fill_detail.hpp"
#include <algorithm>
#include <cmath>
#include <numbers>
namespace multra::junctionDetail {
// D879 (JUNCTION_CORNERS): a kerb arc of radius R that turns the angle a touches its two kerb lines R tan(a/2)
// from where they meet. Each stop line of a kerb turn moves back until it is at least that far; never forward.
std::vector<ValidationIssue> setBackCorners(const Network& measured,std::vector<LegCut>& cuts,double radius,const std::string& path) {
    struct End { LegCut* cut; std::string arm; Point kerb, along; double back{}; };
    std::vector<End> ends;
    for(auto& cut:cuts) {
        auto l=*std::find_if(measured.links.begin(),measured.links.end(),[&](const auto& x){return x.id==cut.linkId;});
        l.geometry=cut.geometry;
        const auto rail=laneBoundaryGeometry(l,0,measured.drivingSide); // lanes run kerb to far
        ends.push_back({&cut,legArm(l),cut.in?rail.back():rail.front(),directionAlong(l.geometry,cut.in?polylineLength(l.geometry):0,cut.in)});
    }
    for(auto& a:ends)if(a.cut->in)for(auto& b:ends)if(!b.cut->in&&a.arm!=b.arm) {
        const auto corner=kerbCorner(a.kerb,a.along,b.kerb,b.along,measured.drivingSide);
        if(!corner)continue;
        const double tangent=radius*std::tan(corner->angle/2);
        a.back=std::max(a.back,tangent-corner->before);b.back=std::max(b.back,tangent-corner->after);
    }
    std::vector<ValidationIssue> issues;
    for(auto& e:ends)if(e.back>0) {
        auto& cut=*e.cut;const double length=polylineLength(cut.geometry);
        if(!(length-e.back>=kMinSectionLength)){issues.push_back({"JUNCTION_CORNER_RANGE",path+".cornerRadius"});continue;}
        cut.geometry=cut.in?polylineSpan(cut.geometry,0,length-e.back):polylineSpan(cut.geometry,e.back,length);
        cut.station+=cut.in?-e.back:e.back;
    }
    return issues;
}
}
