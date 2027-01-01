#include "signal_status_panel.hpp"
#include "ring_views.hpp"
#include "row_table.hpp"
#include "editor_interaction.hpp"
#include "../core/signal_actuation.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/network/detectors.hpp"
#include <QComboBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QProgressBar>
#include <QSignalBlocker>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>

namespace multra {
namespace {
void setWords(QLabel* label,const QString& words) { if(label->text()!=words)label->setText(words); } // every frame passes here
// One line whatever it says: a run rewrites these ten times a second, and nothing below may move (D865). What does not fit
// ends in "…"; the whole sentence is the tooltip.
void setLine(QLabel* label,const QString& words,const QString& whole) {
    setWords(label,words);
    if(label->toolTip()!=whole){label->setToolTip(whole);label->setAccessibleDescription(whole);}
}
QLabel* line(QWidget* parent,const QString& name) {
    auto* label=new ElidedLabel(parent);label->setObjectName(name);label->setFixedHeight(label->fontMetrics().lineSpacing());return label;
}
void setStatus(QWidget* w,const QString& status) {
    if(w->property("status").toString()==status)return;
    w->setProperty("status",status);w->style()->unpolish(w);w->style()->polish(w);
}
}
SignalStatusPanel::SignalStatusPanel(QWidget* parent,ShellText text,std::function<const ProjectDocument&()> document)
    : QWidget(parent),text_(std::move(text)),document_(std::move(document)) {
    setObjectName("editorSignalStatus");
    auto* layout=new QVBoxLayout(this);layout->setContentsMargins(editorDesign::space2,editorDesign::space1,editorDesign::space2,editorDesign::space1);
    layout->setSpacing(2);
    controllers_=new QComboBox(this);controllers_->setObjectName("editorSignalStatusController");layout->addWidget(controllers_);
    controllers_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    connect(controllers_,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{if(chosen)chosen();});
    one_=makeRing("editorSignalStatus");
    for(int r:{0,1})two_[r]=makeRing(QStringLiteral("editorSignalStatusRing%1").arg(r+1));
    cross_=line(this,"editorSignalStatusCross");cross_->setProperty("status",QStringLiteral("warning"));layout->addWidget(cross_);
    grid_=new RingPhaseGrid(this);layout->addWidget(grid_);
    phases_=makeRowTable(this,"editorSignalStatusPhases",3);layout->addWidget(phases_);
    phases_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);phases_->horizontalHeader()->setSectionResizeMode(2,QHeaderView::ResizeToContents);phases_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    phases_->setFixedHeight(6*editorDesign::tableRowHeight);
    hide();
}
SignalStatusPanel::Ring SignalStatusPanel::makeRing(const QString& name) {
    Ring ring;ring.body=new QWidget(this);layout()->addWidget(ring.body);
    auto* column=new QVBoxLayout(ring.body);column->setContentsMargins(0,0,0,0);column->setSpacing(0);
    auto* head=new QHBoxLayout;head->setSpacing(editorDesign::space2);column->addLayout(head);
    ring.phase=line(ring.body,name+"Phase");ring.state=new QLabel(ring.body);ring.state->setObjectName(name+"State");ring.state->setFixedHeight(ring.phase->height());
    for(auto* label:{ring.phase,ring.state}){auto bold=label->font();bold.setWeight(QFont::DemiBold);label->setFont(bold);label->setProperty("status",QStringLiteral("ok"));}
    head->addWidget(ring.phase,1);head->addWidget(ring.state);
    auto* grid=new QGridLayout;grid->setContentsMargins(0,0,0,0);grid->setHorizontalSpacing(editorDesign::space2);grid->setVerticalSpacing(0);column->addLayout(grid);
    int row=0;
    for(auto* timer:{&ring.minimum,&ring.passage,&ring.maximum}) {
        timer->name=new QLabel(ring.body);timer->value=new QLabel(ring.body);
        for(auto* label:{timer->name,timer->value}){label->setFont(editorDesign::numericFont());label->setProperty("numeric",true);label->setFixedHeight(label->fontMetrics().lineSpacing());}
        timer->bar=new QProgressBar(ring.body);timer->bar->setTextVisible(false);timer->bar->setRange(0,1000);timer->bar->setFixedHeight(6);
        grid->addWidget(timer->name,row,0);grid->addWidget(timer->bar,row,1,Qt::AlignVCenter);grid->addWidget(timer->value,row++,2,Qt::AlignRight);
    }
    ring.minimum.value->setObjectName(name+"Minimum");ring.passage.value->setObjectName(name+"Passage");ring.maximum.value->setObjectName(name+"Maximum");
    // The bars must not breathe with their figures.
    grid->setColumnStretch(1,1);grid->setColumnMinimumWidth(2,ring.maximum.value->fontMetrics().horizontalAdvance(QStringLiteral("000.0 / 000.0 s")));
    ring.why=line(ring.body,name+"Why");column->addWidget(ring.why);
    return ring;
}
void SignalStatusPanel::translate() {
    controllers_->setAccessibleName(text_("editorSignalStatus"));
    for(auto* r:{&one_,&two_[0],&two_[1]}){r->minimum.name->setText(text_("editorRingMinimum"));r->passage.name->setText(text_("editorRingPassage"));r->maximum.name->setText(text_("editorRingMaximum"));}
    phases_->setHorizontalHeaderLabels({text_("editorActuatedPhase"),text_("editorPhaseState"),text_("editorPhaseOccupied")});
    scenario_=nullptr; // the next frame rebuilds the words
}
void SignalStatusPanel::setTimer(Timer& timer,double value,double limit,const QString& words) {
    setWords(timer.value,words);
    timer.bar->setValue(limit>0?static_cast<int>(1000*std::clamp(value/limit,0.,1.)):value>0?1000:0);
}
void SignalStatusPanel::showRing(Ring& view,const SimState& state,std::size_t controller,std::size_t r,const std::function<QString(std::size_t)>& name) {
    const auto& c=state.scenario->actuatedControllers[controller];const auto& all=state.actuated[controller];const auto& s=all.rings[r];
    const bool two=all.rings.size()>1,green=s.interval==PhaseInterval::green;
    const auto seconds=[&](std::uint64_t ticks){return static_cast<double>(ticks)*state.scenario->timeStep;};
    const auto figure=[](double v){return editorDesign::formatValue(v,1);};
    const auto of=[&](double value,double limit){return text_("editorSecondsOf").arg(figure(value),figure(limit));};
    const double elapsed=seconds(state.tick-s.since);const auto next=green || s.interval==PhaseInterval::red?nextCalled(c,all,r):s.next;
    const QString idle=QStringLiteral("–");
    const auto shown=s.phase==noPhase || s.interval==PhaseInterval::red?QString():name(s.phase);
    const auto title=two?text_("editorRingName").arg(r+1)+(shown.isEmpty()?QString():" · "+shown):shown;setLine(view.phase,title,title);
    setWords(view.state,text_(green?"editorSignalGreen":s.interval==PhaseInterval::amber?"editorSignalAmber":s.interval==PhaseInterval::allRed?"editorAllRed":"editorSignalRed")+
        " "+text_("editorSeconds").arg(figure(elapsed)));
    for(auto* label:{view.phase,view.state})setStatus(label,green?"ok":s.interval==PhaseInterval::amber?"warning":"stop");
    if(!green) {
        for(auto* timer:{&view.minimum,&view.passage,&view.maximum})setTimer(*timer,0,1,idle);
        const auto follows=s.interval==PhaseInterval::red && !all.crossing?noPhase:s.next; // waiting at the barrier, or nothing to show
        if(follows==noPhase)setLine(view.why,text_("editorRingStaysRedShort"),text_("editorRingStaysRed"));
        else setLine(view.why,text_("editorPhaseNextShort").arg(name(follows)),text_("editorPhaseFollows").arg(name(follows)));
        return;
    }
    const auto& phase=c.phases[s.phase];
    const double empty=seconds(state.tick-s.lastPresence),waited=s.conflictSince?seconds(state.tick-*s.conflictSince):0;
    const double limit=maxGreenAt(c,phase,state.time); // the one in effect now (SIGNAL_ACTUATION §14)
    const bool extends=phase.recall!=PhaseRecall::maximum;
    setTimer(view.minimum,elapsed,phase.minGreen,of(std::min(elapsed,phase.minGreen),phase.minGreen));
    setTimer(view.passage,extends?empty:0,phase.passage,extends?of(std::min(empty,phase.passage),phase.passage):idle);
    setTimer(view.maximum,waited,limit,s.conflictSince?of(std::min(waited,limit),limit):idle);
    const double toMax=std::max({0.,limit-waited,phase.minGreen-elapsed});
    const double toGap=std::max({0.,std::max(phase.passage,seconds(1))-empty,phase.minGreen-elapsed});
    const bool gaps=extends && toGap<toMax,across=two && (next==noPhase || c.phases[next].side!=all.side);
    // The line gives the span the green can still end in; its tooltip says what decides.
    const auto ends=text_(gaps?"editorEndsBetween":"editorEndsIn");
    const auto span=gaps?ends.arg(figure(toGap),figure(toMax)):ends.arg(figure(toMax));
    if(next==s.phase)setLine(view.why,text_("editorPhaseRestsShort"),text_("editorPhaseRests"));
    else if(!across)setLine(view.why,span+" → "+name(next),gaps?text_("editorPhaseGapsOut").arg(figure(toGap),name(next),figure(toMax)):text_("editorPhaseMaxesOut").arg(figure(toMax),name(next)));
    else if(s.ready || std::min(toMax,extends?toGap:toMax)<=0) { // done: only the other ring holds it
        const auto& other=all.rings[1-r];
        const auto holds=other.interval==PhaseInterval::green?other.phase:other.next;
        if(holds==noPhase)setLine(view.why,text_("editorEndsIn").arg(figure(0)),text_("editorRingMaxesOut").arg(figure(0)));
        else setLine(view.why,text_("editorRingReadyShort").arg(name(holds)),text_("editorRingReady").arg(name(holds)));
    } else setLine(view.why,span,gaps?text_("editorRingGapsOut").arg(figure(toGap),figure(toMax)):text_("editorRingMaxesOut").arg(figure(toMax)));
}
void SignalStatusPanel::show(const SimState& state) {
    tags_.clear();
    const auto* scenario=state.scenario.get();
    if(!scenario || state.actuated.empty()){scenario_=nullptr;setVisible(false);return;}
    const auto& document=document_();const AuthoringDefinition none;
    const auto& authored=(document.definition?*document.definition:none).signalControllers;
    if(scenario!=scenario_) {
        scenario_=scenario;
        const auto held=controllers_->currentData().toString();
        const QSignalBlocker block(controllers_);controllers_->clear();
        for(const auto& c:scenario->actuatedControllers) {
            QString label=QString::fromStdString(c.id);
            for(const auto& a:authored)if(a.id==c.id && !a.name.empty())label=QString::fromStdString(a.name);
            controllers_->addItem(label,QString::fromStdString(c.id));
        }
        controllers_->setCurrentIndex(std::max(0,controllers_->findData(held)));
    }
    setVisible(true);
    const auto at=static_cast<std::size_t>(std::max(0,controllers_->currentIndex()));
    const auto& c=scenario->actuatedControllers[at];const auto& all=state.actuated[at];
    const SignalController* source=nullptr;for(const auto& a:authored)if(a.id==c.id)source=&a;
    const auto name=[&](std::size_t p) {
        if(!source || p>=source->groups.size())return QString::fromStdString(c.phases[p].id);
        const auto& g=source->groups[p];return QString::number(g.number)+(g.name.empty()?QString():" "+QString::fromStdString(g.name));
    };
    const std::size_t rings=all.rings.size();const bool two=rings>1;
    one_.body->setVisible(!two);phases_->setVisible(!two);for(auto& r:two_)r.body->setVisible(two);cross_->setVisible(two);grid_->setVisible(two);
    // What each ring shows next: the phase after its clearance, or after its green on the calls of now.
    std::vector<std::size_t> next;
    for(std::size_t r=0;r<rings;++r) {
        const auto& s=all.rings[r];
        next.push_back(s.interval==PhaseInterval::green?nextCalled(c,all,r):s.interval==PhaseInterval::red && !all.crossing?noPhase:s.next);
        showRing(two?two_[r]:one_,state,at,r,name);
    }
    const auto shows=[&](std::size_t p){return std::any_of(all.rings.begin(),all.rings.end(),[&](const auto& r){return r.phase==p && r.interval!=PhaseInterval::red;});};
    const auto follows=[&](std::size_t p){return !shows(p) && std::find(next.begin(),next.end(),p)!=next.end();};
    if(two) {
        QStringList entered;QString dual;
        const bool leaving=std::none_of(next.begin(),next.end(),[&](std::size_t p){return p!=noPhase && c.phases[p].side==all.side;});
        for(const auto p:next)if(leaving && p!=noPhase) {
            entered<<name(p);if(!all.calls[p] && c.phases[p].recall==PhaseRecall::none)dual=" "+text_("editorRingDualNext").arg(name(p));
        }
        const auto phases=entered.join(" + ");
        if(entered.isEmpty())setLine(cross_,{},{});else setLine(cross_,text_("editorRingsCrossShort").arg(phases),text_("editorRingsCross").arg(phases)+dual);
    }
    const auto occupied=occupiedDetectorIds(state);std::vector<TableRow> rows;std::vector<RingPhaseGrid::Cell> cells;
    for(std::size_t p=0;p<c.phases.size();++p) {
        std::set<std::string> own;
        if(source && p<source->groups.size() && source->groups[p].actuation)
            own.insert(source->groups[p].actuation->detectorIds.begin(),source->groups[p].actuation->detectorIds.end());
        const auto on=std::count_if(own.begin(),own.end(),[&](const auto& id){return occupied.contains(id);});
        const auto colour=phaseColor(all,p);
        const bool calls=!std::any_of(all.rings.begin(),all.rings.end(),[&](const auto& r){return r.interval==PhaseInterval::green && r.phase==p;}) && (all.calls[p] || c.phases[p].recall!=PhaseRecall::none);
        QString words=text_(colour==SignalColor::green?"editorSignalGreen":colour==SignalColor::amber?"editorSignalAmber":"editorSignalRed");
        if(follows(p))words+=" · "+text_("editorPhaseNext");else if(calls)words+=" · "+text_("editorPhaseCalls");
        rows.push_back({c.phases[p].id,{name(p),words,QString::number(on)+" / "+QString::number(own.size())}});
        if(two)cells.push_back({source && p<source->groups.size()?source->groups[p].number:c.phases[p].ring*4+c.phases[p].side*2+1,name(p),words,
            text_("editorRingOccupied").arg(rows.back().cells.back()),colour,follows(p)});
        EditorCanvas::RunPhaseTag tag;tag.text=name(p)+" · "+(shows(p)?words.section(" · ",0,0):words.section(" · ",-1));tag.green=colour==SignalColor::green;
        tag.brief=source && p<source->groups.size()?QString::number(source->groups[p].number):QString::fromStdString(c.phases[p].id);
        for(const auto& h:scenario->signalHeads)if(h.programId==c.phases[p].id)tag.headIds.push_back(h.id);
        tags_.push_back(std::move(tag));
    }
    if(two){grid_->setCells(std::move(cells));return;}
    // Cell by cell, so a run repaints only what changed and a selected row stays.
    if(phases_->rowCount()!=static_cast<int>(rows.size()) || rowId(phases_,0)!=rows.front().id)
        showRows(phases_,{CellKind::text,CellKind::text,CellKind::number},rows);
    else for(int r=0;r<phases_->rowCount();++r)for(int column=0;column<3;++column)
        if(auto* cell=phases_->item(r,column);cell->text()!=rows[static_cast<std::size_t>(r)].cells[column])cell->setText(rows[static_cast<std::size_t>(r)].cells[column]);
}
}
