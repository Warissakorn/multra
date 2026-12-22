#include "phase_range_view.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QPainter>
#include <algorithm>

namespace multra {
namespace {
constexpr int nameWidth=96,rowHeight=22,legendHeight=20;
using editorDesign::Semantic;
}
PhaseRangeView::PhaseRangeView(QWidget* parent) : QWidget(parent) { setObjectName("editorPhaseRanges"); }
void PhaseRangeView::setRanges(std::vector<PhaseRange> ranges) { ranges_=std::move(ranges);updateGeometry();update(); }
QSize PhaseRangeView::sizeHint() const {
    return {460,2*editorDesign::space2+rowHeight*std::max(1,static_cast<int>(ranges_.size()))+2*legendHeight};
}
void PhaseRangeView::paintEvent(QPaintEvent*) {
    QPainter p(this);p.fillRect(rect(),palette().base());p.setFont(editorDesign::numericFont());
    const auto green=editorDesign::semantic(Semantic::ok),amber=editorDesign::semantic(Semantic::warning),red=editorDesign::semantic(Semantic::error);
    const auto hatched=[&](const QRectF& box) {
        p.fillRect(box,QBrush(green,Qt::BDiagPattern));p.setPen(green);p.setBrush(Qt::NoBrush);p.drawRect(box.adjusted(.5,.5,-.5,-.5));
    };
    double longest=1;
    for(const auto& r:ranges_)longest=std::max(longest,std::max(r.minGreen,r.maxGreen)+r.amber+r.allRed);
    const double scale=std::max(1,width()-nameWidth-editorDesign::space3)/longest;
    int y=editorDesign::space2;
    for(const auto& r:ranges_) {
        p.setPen(palette().text().color());
        p.drawText(QRect(0,y,nameWidth-editorDesign::space2,rowHeight-4),Qt::AlignRight|Qt::AlignVCenter,
            p.fontMetrics().elidedText(r.name,Qt::ElideRight,nameWidth-editorDesign::space2));
        double x=nameWidth;const double h=rowHeight-6;
        const auto part=[&](double seconds){const QRectF box(x,y+1,seconds*scale,h);x+=seconds*scale;return box;};
        p.fillRect(part(r.minGreen),green);
        if(r.maxGreen>r.minGreen)hatched(part(r.maxGreen-r.minGreen));
        p.fillRect(part(r.amber),amber);p.fillRect(part(r.allRed),red);
        y+=rowHeight;
    }
    // Two legend lines, so a narrow dialog never cuts one.
    y+=editorDesign::space1;
    for(int i=0;i<legend_.size() && i<4;++i) {
        const int x=nameWidth+(i%2)*std::max(120,(width()-nameWidth)/2),top=y+(i/2)*(legendHeight-4);
        const QRectF box(x,top+3,12,9);
        if(i==1)hatched(box);else p.fillRect(box,i==0?green:i==2?amber:red);
        p.setPen(palette().text().color());p.drawText(QRect(x+18,top,width()-x-18,16),Qt::AlignLeft|Qt::AlignVCenter,legend_[i]);
    }
}
}
