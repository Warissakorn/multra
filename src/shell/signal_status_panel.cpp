#include "signal_status_panel.hpp"
#include "row_table.hpp"
#include "../core/signal_actuation.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/network/detectors.hpp"
#include <QComboBox>
#include <QGridLayout>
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
void setStatus(QWidget* w,const QString& status) {
    if(w->property("status").toString()==status)return;
    w->setProperty("status",status);w->style()->unpolish(w);w->style()->polish(w);
}
}
SignalStatusPanel::SignalStatusPanel(QWidget* parent,ShellText text,std::function<const ProjectDocument&()> document)
    : QWidget(parent),text_(std::move(text)),document_(std::move(document)) {
    setObjectName("editorSignalStatus");
    auto* layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,editorDesign::space2);layout->setSpacing(editorDesign::space1);
    title_=new QLabel(this);layout->addWidget(title_);
    controllers_=new QComboBox(this);controllers_->setObjectName("editorSignalStatusController");layout->addWidget(controllers_);
    controllers_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);
    connect(controllers_,qOverload<int>(&QComboBox::currentIndexChanged),this,[this]{if(chosen)chosen();});
    phase_=new QLabel(this);phase_->setObjectName("editorSignalStatusPhase");phase_->setProperty("status",QStringLiteral("ok"));layout->addWidget(phase_);
    auto* grid=new QGridLayout;grid->setContentsMargins(0,0,0,0);grid->setHorizontalSpacing(editorDesign::space2);grid->setVerticalSpacing(2);layout->addLayout(grid);
    int row=0;
    for(auto* timer:{&minimum_,&passage_,&maximum_}) {
        timer->name=new QLabel(this);timer->value=new QLabel(this);timer->value->setFont(editorDesign::numericFont());
        timer->bar=new QProgressBar(this);timer->bar->setTextVisible(false);timer->bar->setRange(0,1000);timer->bar->setFixedHeight(6);
        grid->addWidget(timer->name,row,0);grid->addWidget(timer->value,row++,1,Qt::AlignRight);grid->addWidget(timer->bar,row++,0,1,2);
    }
    minimum_.value->setObjectName("editorSignalStatusMinimum");passage_.value->setObjectName("editorSignalStatusPassage");maximum_.value->setObjectName("editorSignalStatusMaximum");
    grid->setColumnStretch(0,1);
    why_=new QLabel(this);why_->setObjectName("editorSignalStatusWhy");why_->setWordWrap(true);
    why_->setMinimumHeight(2*why_->fontMetrics().lineSpacing());why_->setAlignment(Qt::AlignTop|Qt::AlignLeft);layout->addWidget(why_); // two lines always, so nothing below jumps
    phases_=makeRowTable(this,"editorSignalStatusPhases",3);layout->addWidget(phases_);
    phases_->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);phases_->horizontalHeader()->setSectionResizeMode(2,QHeaderView::ResizeToContents);phases_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    phases_->setFixedHeight(6*editorDesign::tableRowHeight);
    hide();
}
void SignalStatusPanel::translate() {
    title_->setText(text_("editorSignalStatus"));controllers_->setAccessibleName(text_("editorSignalStatus"));
    minimum_.name->setText(text_("editorMinGreen"));passage_.name->setText(text_("editorPassage"));maximum_.name->setText(text_("editorMaxGreen"));
    phases_->setHorizontalHeaderLabels({text_("editorActuatedPhase"),text_("editorPhaseState"),text_("editorPhaseOccupied")});
    scenario_=nullptr; // the next frame rebuilds the words
}
void SignalStatusPanel::setTimer(Timer& timer,double value,double limit,const QString& words) {
    setWords(timer.value,words);
    timer.bar->setValue(limit>0?static_cast<int>(1000*std::clamp(value/limit,0.,1.)):value>0?1000:0);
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
    const auto& s=all.rings.front();const auto& phase=c.phases[s.phase]; // two rings: SIGNAL_RINGS slice B1.3
    const SignalController* source=nullptr;for(const auto& a:authored)if(a.id==c.id)source=&a;
    const auto name=[&](std::size_t p) {
        if(!source || p>=source->groups.size())return QString::fromStdString(c.phases[p].id);
        const auto& g=source->groups[p];return QString::number(g.number)+(g.name.empty()?QString():" "+QString::fromStdString(g.name));
    };
    const auto seconds=[&](std::uint64_t ticks){return static_cast<double>(ticks)*scenario->timeStep;};
    const auto of=[&](double value,double limit){return text_("editorSecondsOf").arg(editorDesign::formatValue(value,1),editorDesign::formatValue(limit,1));};
    const bool green=s.interval==PhaseInterval::green;
    const double elapsed=seconds(state.tick-s.since);const auto next=green?nextCalled(c,all,0):s.next;
    setWords(phase_,name(s.phase)+" · "+text_(green?"editorSignalGreen":s.interval==PhaseInterval::amber?"editorSignalAmber":"editorAllRed")+
        " "+text_("editorSeconds").arg(editorDesign::formatValue(elapsed,1)));
    setStatus(phase_,green?"ok":s.interval==PhaseInterval::amber?"warning":"error");
    const QString idle=QStringLiteral("–");
    if(green) {
        const double empty=seconds(state.tick-s.lastPresence),waited=s.conflictSince?seconds(state.tick-*s.conflictSince):0;
        const bool extends=phase.recall!=PhaseRecall::maximum;
        setTimer(minimum_,elapsed,phase.minGreen,of(std::min(elapsed,phase.minGreen),phase.minGreen));
        setTimer(passage_,extends?empty:0,phase.passage,extends?of(std::min(empty,phase.passage),phase.passage):idle);
        setTimer(maximum_,waited,phase.maxGreen,s.conflictSince?of(std::min(waited,phase.maxGreen),phase.maxGreen):idle);
        const double toMax=std::max({0.,phase.maxGreen-waited,phase.minGreen-elapsed});
        const double toGap=std::max({0.,phase.passage-empty,phase.minGreen-elapsed});
        setWords(why_,next==s.phase?text_("editorPhaseRests")
            :extends && toGap<toMax?text_("editorPhaseGapsOut").arg(editorDesign::formatValue(toGap,1),name(next),editorDesign::formatValue(toMax,1))
            :text_("editorPhaseMaxesOut").arg(editorDesign::formatValue(toMax,1),name(next)));
    } else {
        for(auto* timer:{&minimum_,&passage_,&maximum_})setTimer(*timer,0,1,idle);
        setWords(why_,text_("editorPhaseFollows").arg(name(next)));
    }
    const auto occupied=occupiedDetectorIds(state);std::vector<TableRow> rows;
    for(std::size_t p=0;p<c.phases.size();++p) {
        std::set<std::string> own;
        if(source && p<source->groups.size() && source->groups[p].actuation)
            own.insert(source->groups[p].actuation->detectorIds.begin(),source->groups[p].actuation->detectorIds.end());
        const auto on=std::count_if(own.begin(),own.end(),[&](const auto& id){return occupied.contains(id);});
        const auto colour=phaseColor(all,p);
        const bool calls=!(green && p==s.phase) && (all.calls[p] || c.phases[p].recall!=PhaseRecall::none);
        QString words=text_(colour==SignalColor::green?"editorSignalGreen":colour==SignalColor::amber?"editorSignalAmber":"editorSignalRed");
        if(p==next && p!=s.phase)words+=" · "+text_("editorPhaseNext");else if(calls)words+=" · "+text_("editorPhaseCalls");
        rows.push_back({c.phases[p].id,{name(p),words,QString::number(on)+" / "+QString::number(own.size())}});
        EditorCanvas::RunPhaseTag tag;tag.text=name(p)+" · "+(p==s.phase?words.section(" · ",0,0):words.section(" · ",-1));tag.green=colour==SignalColor::green;
        for(const auto& h:scenario->signalHeads)if(h.programId==c.phases[p].id)tag.headIds.push_back(h.id);
        tags_.push_back(std::move(tag));
    }
    // Cell by cell, so a run repaints only what changed and a selected row stays.
    if(phases_->rowCount()!=static_cast<int>(rows.size()) || rowId(phases_,0)!=rows.front().id)
        showRows(phases_,{CellKind::text,CellKind::text,CellKind::number},rows);
    else for(int r=0;r<phases_->rowCount();++r)for(int column=0;column<3;++column)
        if(auto* cell=phases_->item(r,column);cell->text()!=rows[static_cast<std::size_t>(r)].cells[column])cell->setText(rows[static_cast<std::size_t>(r)].cells[column]);
}
}
