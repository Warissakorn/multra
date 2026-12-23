#include "ring_views.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QHelpEvent>
#include <QPainter>
#include <QToolTip>
#include <algorithm>

namespace multra {
namespace {
using editorDesign::Semantic;
constexpr int labelWidth=44,lineHeight=18,barHeight=18,ringHeight=lineHeight+barHeight+editorDesign::space2,barrier=4,cellLine=16;
int ringOf(int number) { return (number-1)/4; }
int sideOf(int number) { return (number-1)%4/2; }
bool placed(int number) { return number>=1 && number<=8; }
void hatch(QPainter& p,const QRectF& box,const QColor& ink,Qt::PenStyle line,Qt::BrushStyle fill) {
    p.fillRect(box,QBrush(ink,fill));p.setPen(QPen(ink,1,line));p.setBrush(Qt::NoBrush);p.drawRect(box.adjusted(.5,.5,-.5,-.5));
}
}
RingPlanView::RingPlanView(QWidget* parent,Words words) : QWidget(parent),words_(std::move(words)) { setObjectName("editorRingPlan"); }
void RingPlanView::setPhases(std::vector<RingPhase> phases,int chosen) { phases_=std::move(phases);chosen_=chosen;update(); }
QSize RingPlanView::sizeHint() const { return {560,2*editorDesign::space2+lineHeight+2*ringHeight+2*lineHeight}; }
std::vector<const RingPhase*> RingPlanView::at(int ring,int side) const {
    std::vector<const RingPhase*> out;
    for(const auto& p:phases_)if(placed(p.number) && ringOf(p.number)==ring && sideOf(p.number)==side)out.push_back(&p);
    return out;
}
double RingPlanView::greenEnd(int side) const {
    double latest=0;
    for(const int ring:{0,1}) {
        double t=0;const auto own=at(ring,side);
        for(const auto* p:own)t+=std::max(p->minGreen,p->maxGreen)+(p==own.back()?0:p->amber+p->allRed);
        latest=std::max(latest,t);
    }
    return latest;
}
double RingPlanView::length(int side) const { // the greens end together; each ring clears by its own times
    double clearance=0;
    for(const int ring:{0,1})if(const auto own=at(ring,side);!own.empty())clearance=std::max(clearance,own.back()->amber+own.back()->allRed);
    return greenEnd(side)+clearance;
}
std::array<std::array<std::optional<double>,2>,2> RingPlanView::waits() const {
    std::array<std::array<std::optional<double>,2>,2> out;
    for(const std::size_t ring:{0,1})for(const std::size_t side:{0,1}) {
        const auto own=at(static_cast<int>(ring),static_cast<int>(side));if(own.empty())continue;
        double t=0;for(const auto* p:own)t+=std::max(p->minGreen,p->maxGreen)+(p==own.back()?0:p->amber+p->allRed);
        out[ring][side]=greenEnd(static_cast<int>(side))-t;
    }
    return out;
}
void RingPlanView::paintEvent(QPaintEvent*) {
    QPainter p(this);p.fillRect(rect(),palette().base());p.setFont(editorDesign::numericFont());
    const auto green=editorDesign::semantic(Semantic::ok),amber=editorDesign::semantic(Semantic::warning),red=editorDesign::semantic(Semantic::error);
    const auto ink=palette().text().color(),soft=palette().windowText().color();
    const double gap=editorDesign::space2*2+barrier,left=labelWidth+editorDesign::space2;
    const double room=std::max(1.,width()-left-2*gap),total=std::max(1.,length(0)+length(1));
    const double least=std::min(90.,room/3); // a side without a phase keeps room for its words
    double wide[2]={room*length(0)/total,0};wide[0]=std::clamp(wide[0],least,room-least);wide[1]=room-wide[0];
    const int top=editorDesign::space2;double x=left;
    const auto waiting=waits();
    const auto write=[&](const QRectF& box,const QString& s,int flags,const QColor& pen){p.setPen(pen);p.drawText(box,flags|Qt::AlignVCenter,p.fontMetrics().elidedText(s,Qt::ElideRight,static_cast<int>(box.width())));};
    for(const int side:{0,1}) {
        write({x,double(top),wide[side],double(lineHeight)},words_.side.arg(side?QStringLiteral("B"):QStringLiteral("A"),side?QStringLiteral("3 4 7 8"):QStringLiteral("1 2 5 6")),Qt::AlignLeft,soft);
        const double scale=length(side)>0?wide[side]/length(side):0;
        for(const int ring:{0,1}) {
            const double y=top+lineHeight+ring*ringHeight;
            if(!side)write({0,y+lineHeight,double(labelWidth),double(barHeight)},words_.ring.arg(ring+1),Qt::AlignRight,ink);
            const auto own=at(ring,side);
            if(own.empty()) {
                const QRectF box(x,y+lineHeight,wide[side],barHeight);p.setPen(QPen(soft,1,Qt::DashLine));p.setBrush(Qt::NoBrush);p.drawRect(box.adjusted(.5,.5,-.5,-.5));
                write(box,words_.none,Qt::AlignHCenter,soft);continue;
            }
            double t=x;
            for(const auto* phase:own) {
                const double from=t;
                const auto part=[&](double seconds){const QRectF box(t,y+lineHeight,seconds*scale,barHeight);t+=seconds*scale;return box;};
                p.fillRect(part(phase->minGreen),green);
                if(phase->maxGreen>phase->minGreen)hatch(p,part(phase->maxGreen-phase->minGreen),green,Qt::SolidLine,Qt::BDiagPattern);
                if(const double wait=*waiting[static_cast<std::size_t>(ring)][static_cast<std::size_t>(side)];phase==own.back() && wait>1e-9)hatch(p,part(wait),green,Qt::DashLine,Qt::Dense7Pattern);
                p.fillRect(part(phase->amber),amber);p.fillRect(part(phase->allRed),red);
                write({from,y,t-from-2,double(lineHeight)},phase->name,Qt::AlignLeft,ink);
                if(phase->number==chosen_){p.setPen(QPen(editorDesign::accent(),2));p.setBrush(Qt::NoBrush);p.drawRect(QRectF(from,y+lineHeight,t-from,barHeight).adjusted(-1,-1,1,1));}
            }
        }
        x+=wide[side];p.fillRect(QRectF(x+editorDesign::space2,top+lineHeight,barrier,2*ringHeight-editorDesign::space2),ink);x+=gap;
    }
    const QString legend[]={words_.minimum,words_.extension,words_.waits,words_.amber,words_.red,words_.barrier};
    const double step=(width()-left)/3;
    for(int i=0;i<6;++i) {
        const double lx=left+(i%3)*step,ly=top+lineHeight+2*ringHeight+(i/3)*lineHeight;const QRectF box(lx,ly+4,12,9);
        if(i==1)hatch(p,box,green,Qt::SolidLine,Qt::BDiagPattern);else if(i==2)hatch(p,box,green,Qt::DashLine,Qt::Dense7Pattern);
        else if(i==5)p.fillRect(QRectF(lx+4,ly+2,barrier,13),ink);else p.fillRect(box,i==0?green:i==3?amber:red);
        write({lx+18,ly,step-20,double(lineHeight)},legend[i],Qt::AlignLeft,soft);
    }
}
RingPhaseGrid::RingPhaseGrid(QWidget* parent) : QWidget(parent) { setObjectName("editorSignalStatusGrid"); }
QSize RingPhaseGrid::sizeHint() const { return {300,2*(4*cellLine+2*editorDesign::space1)+editorDesign::space1}; }
void RingPhaseGrid::setCells(std::vector<Cell> cells) {
    if(cells==cells_)return; // every frame passes here
    cells_=std::move(cells);QStringList all;
    for(const auto& c:cells_)all<<c.name+", "+c.state+", "+c.occupied;
    setAccessibleDescription(all.join("; "));update();
}
QRectF RingPhaseGrid::place(std::size_t cell) const {
    const int number=cells_[cell].number,ring=ringOf(number),side=sideOf(number);int before=0;
    for(std::size_t i=0;i<cell;++i)before+=ringOf(cells_[i].number)==ring && sideOf(cells_[i].number)==side;
    const double space=editorDesign::space1,w=(width()-barrier-4*space)/4,h=(height()-space)/2;
    const int column=side*2+before;
    return {column*(w+space)+(side?barrier+space:0),ring*(h+space),w,h};
}
void RingPhaseGrid::paintEvent(QPaintEvent*) {
    QPainter p(this);p.setFont(editorDesign::numericFont());
    const auto ink=palette().text().color();
    const double space=editorDesign::space1,w=(width()-barrier-4*space)/4;
    p.fillRect(QRectF(2*(w+space),0,barrier,height()),ink);
    for(std::size_t i=0;i<cells_.size();++i) {
        const auto& c=cells_[i];const auto box=place(i);
        const bool lit=c.color!=SignalColor::red;
        p.fillRect(box,lit?editorDesign::semantic(c.color==SignalColor::green?Semantic::ok:Semantic::warning):palette().base().color());
        p.setBrush(Qt::NoBrush);p.setPen(QPen(c.next?editorDesign::accent():palette().mid().color(),c.next?2:1));
        if(!lit || c.next)p.drawRect(box.adjusted(1,1,-1,-1));
        const auto text=box.adjusted(space+1,space,-space,-space);p.setPen(lit?palette().base().color():ink);
        auto bold=editorDesign::numericFont();bold.setBold(true);p.setFont(bold); // two lines for the name
        p.drawText(QRectF(text.left(),text.top(),text.width(),2*cellLine),Qt::AlignLeft|Qt::AlignVCenter|Qt::TextWordWrap,c.name);
        p.setFont(editorDesign::numericFont());int line=2;
        const bool fits=p.fontMetrics().horizontalAdvance(c.state)<static_cast<int>(text.width()); // "Red · called" is "called" in a narrow panel
        const bool room=p.fontMetrics().horizontalAdvance(c.occupied)<static_cast<int>(text.width()); // else the figures alone: "0 / 2"
        const auto figures=std::find_if(c.occupied.begin(),c.occupied.end(),[](QChar x){return x.isDigit();})-c.occupied.begin();
        for(const auto& s:{fits?c.state:c.state.section(" · ",-1),room?c.occupied:c.occupied.mid(figures)}) {
            p.drawText(QRectF(text.left(),text.top()+line++*cellLine,text.width(),cellLine),Qt::AlignLeft|Qt::AlignVCenter,p.fontMetrics().elidedText(s,Qt::ElideRight,static_cast<int>(text.width())));
        }
    }
}
bool RingPhaseGrid::event(QEvent* e) {
    if(e->type()!=QEvent::ToolTip)return QWidget::event(e);
    const auto* help=static_cast<QHelpEvent*>(e);
    for(std::size_t i=0;i<cells_.size();++i)if(place(i).contains(help->pos())) {
        QToolTip::showText(help->globalPos(),cells_[i].name+"\n"+cells_[i].state+"\n"+cells_[i].occupied,this);return true;
    }
    QToolTip::hideText();e->ignore();return true;
}
}
