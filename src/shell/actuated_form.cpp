#include "actuated_form.hpp"
#include "form_values.hpp"
#include "phase_range_view.hpp"
#include "ring_views.hpp"
#include "row_table.hpp"
#include "table_layout.hpp"
#include "table_paste.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/demand/signal_control.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QEvent>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollBar>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <ranges>
#include <set>

namespace multra {
namespace {
enum Column { number, place, name, minimum, maximum, second, passage, amber, allRed, recall, lock, dual, together, count, columns };
constexpr double blank=-.1; // the spin box's lowest value, shown as "enter a value"
constexpr auto byNumber=[](const auto& a,const auto& b){return a.group.number<b.group.number;};
template<class T> T* cell(const QTableWidget* t,int row,int column) { return qobject_cast<T*>(t->cellWidget(row,column)); }
}
ActuatedForm::ActuatedForm(QWidget* parent,ShellText text,const ProjectDocument& document)
    : QWidget(parent),text_(std::move(text)),document_(document) {
    setObjectName("editorActuatedForm");
    auto* layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);layout->setSpacing(editorDesign::space2);
    note_=new QLabel(this);note_->setWordWrap(true);layout->addWidget(note_);
    phases_=new QTableWidget(0,columns,this);phases_->setObjectName("editorActuatedPhases");
    for(int c=0;c<columns;++c)phases_->setHorizontalHeaderItem(c,new QTableWidgetItem);
    phases_->horizontalHeaderItem(dual)->setToolTip(text_("editorDualEntryHelp"));phases_->horizontalHeaderItem(together)->setToolTip(text_("editorSimultaneousGapOutHelp"));
    phases_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    // The name takes the room to spare, and is never cut under a field's own width: a Stretch section is, once the others fill the table.
    phases_->horizontalHeader()->setSectionResizeMode(name,QHeaderView::Fixed);phases_->viewport()->installEventFilter(this);
    connect(phases_->horizontalHeader(),&QHeaderView::sectionResized,this,[this](int column){if(column!=name)fitName();});
    phases_->verticalHeader()->hide();layout->addWidget(phases_,1);
    auto* row=new QHBoxLayout;row->setContentsMargins(0,0,0,0);row->setSpacing(editorDesign::space1);layout->addLayout(row);
    const auto button=[&](const char* key){auto* b=new QPushButton(text_(key),this);b->setObjectName(key);row->addWidget(b);return b;};
    add_=button("editorAddActuatedPhase");auto* remove=button("editorRemoveActuatedPhase");
    up_=button("editorActuatedPhaseUp");down_=button("editorActuatedPhaseDown");row->addStretch();
    connect(add_,&QPushButton::clicked,this,[this]{
        int next=1;
        if(rings_==1)for(const auto& g:groups())next=std::max(next,g.number+1);
        else for(const auto all=groups();std::any_of(all.begin(),all.end(),[&](const auto& g){return g.number==next;});)++next;
        SignalGroup g{next,text_("editorGroupDefaultName").arg(next).toStdString(),0,0,3};
        if(rings_==2){if(next>8)return;g.actuation.emplace();g.actuation->dualEntry=next%2==0;}
        const bool pasting=add_->property("multraPasting").toBool();
        if(pasting && rings_==2 && !pasted_) { // the paste fills rows by place, so they are ordered when it is done
            pasted_=true;
            const auto all=rows();const bool ordered=std::is_sorted(all.begin(),all.end(),byNumber);const auto before=all.size();
            QMetaObject::invokeMethod(this,[this,ordered,before]{pasted_=false;placeAdded(ordered,before);},Qt::QueuedConnection);
        }
        append(g,true,0);
        int at=phases_->rowCount()-1;
        if(rings_==2 && !pasting) { // to its place in number order, before the first higher number
            auto all=rows();const auto added=all.back();all.pop_back();
            const auto before=std::find_if(all.begin(),all.end(),[&](const auto& r){return r.group.number>next;});
            at=static_cast<int>(before-all.begin());all.insert(before,added);rebuild(all,at);
        } else {selectOneRow(phases_,at);refresh();showChosen();}
    });
    removeRowsOn(remove,phases_,[this]{refresh();});pasteAddsRows(phases_,add_);
    connect(up_,&QPushButton::clicked,this,[this]{move(-1);});connect(down_,&QPushButton::clicked,this,[this]{move(1);});
    auto* below=new QHBoxLayout;below->setSpacing(editorDesign::space3);layout->addLayout(below);
    auto* left=new QVBoxLayout;left->setSpacing(editorDesign::space1);below->addLayout(left,1);
    title_=new QLabel(this);left->addWidget(title_);
    detectors_=new QListWidget(this);detectors_->setObjectName("editorPhaseDetectorList");title_->setBuddy(detectors_);left->addWidget(detectors_);
    detectors_->setMinimumHeight(5*editorDesign::controlHeight);
    auto* right=new QVBoxLayout;right->setSpacing(editorDesign::space1);below->addLayout(right,1);
    plans_=new QLabel(this);right->addWidget(plans_);
    ranges_=new PhaseRangeView(this);ranges_->setLegend({text_("editorMinGreen"),text_("editorGreenExtension"),text_("editorSignalAmber"),text_("editorAllRed")});
    right->addWidget(ranges_);
    plan_=new RingPlanView(this,{text_("editorRingName"),text_("editorRingSideOf"),text_("editorRingNoPhase"),text_("editorMinGreen"),text_("editorGreenExtension"),
        text_("editorSignalAmber"),text_("editorAllRed"),text_("editorRingWaits"),text_("editorRingBarrier")});right->addWidget(plan_);
    partners_=new QLabel(this);partners_->setObjectName("editorRingPartners");partners_->setWordWrap(true);right->addWidget(partners_);right->addStretch();showRings();
    connect(phases_,&QTableWidget::itemSelectionChanged,this,[this]{if(!loading_){showDetectors();refresh();}});
    // A click into a field makes its row the chosen phase: cell widgets do not move the table's selection.
    connect(qApp,&QApplication::focusChanged,this,[this](QWidget*,QWidget* now){
        if(!now || !phases_->isAncestorOf(now) || now==phases_)return;
        for(int r=0;r<phases_->rowCount();++r)for(int c=0;c<columns;++c)
            if(auto* w=phases_->cellWidget(r,c);w && (w==now || w->isAncestorOf(now))){if(current()!=r)selectOneRow(phases_,r);return;}
    });
    connect(detectors_,&QListWidget::itemChanged,this,[this](QListWidgetItem*){
        const int r=current();if(r<0)return;
        auto g=phases_->item(r,count)->data(Qt::UserRole).value<SignalGroup>();
        if(!g.actuation)g.actuation.emplace();
        g.actuation->detectorIds.clear();
        for(int i=0;i<detectors_->count();++i)if(detectors_->item(i)->checkState()==Qt::Checked)
            g.actuation->detectorIds.push_back(detectors_->item(i)->data(Qt::UserRole).toString().toStdString());
        phases_->item(r,count)->setData(Qt::UserRole,QVariant::fromValue(g));refresh();
    });
}
int ActuatedForm::current() const { return selectedRow(phases_); }
void ActuatedForm::append(const SignalGroup& g,bool drawn,int origin) {
    const auto a=g.actuation.value_or(PhaseActuation{});
    const int r=phases_->rowCount();phases_->insertRow(r);
    const auto tell=[this]{refresh();};
    if(rings_==2) { // a list, so a phase goes to its number in one step, not through the ones between
        auto* n=new QComboBox(phases_);for(int k=1;k<=8;++k)n->addItem(QString::number(k),k);
        if(g.number>8)n->addItem(QString::number(g.number),g.number); // from one ring; the model's refusal names it
        n->setCurrentIndex(n->findData(g.number));n->setProperty("was",g.number);phases_->setCellWidget(r,number,n);
        connect(n,qOverload<int>(&QComboBox::currentIndexChanged),this,[this,n]{numberChosen(n,n->currentData().toInt());});
    } else {
        auto* n=new QSpinBox(phases_);n->setRange(1,999);n->setValue(g.number);phases_->setCellWidget(r,number,n);
        connect(n,qOverload<int>(&QSpinBox::valueChanged),this,tell);
    }
    auto* where=new QTableWidgetItem;where->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);phases_->setItem(r,place,where);
    auto* title=new QLineEdit(QString::fromStdString(g.name),phases_);showNameStart(title);phases_->setCellWidget(r,name,title);
    connect(title,&QLineEdit::textChanged,this,tell);
    // Blank until someone enters it; `drawn` rows (added by hand) have no plan to take anything from.
    const bool unset=drawn || a.minGreen<=0;
    const auto time=[&](int column,double value,bool empty) {
        auto* f=new QDoubleSpinBox(phases_);f->setDecimals(1);f->setRange(column==amber?0:blank,3600);
        if(column!=amber)f->setSpecialValueText(text_(column==second?"editorSecondMaxSame":"editorEnterValue"));
        setFormNumber(f,empty?blank:value);phases_->setCellWidget(r,column,f);
        connect(f,qOverload<double>(&QDoubleSpinBox::valueChanged),this,tell);
    };
    time(minimum,a.minGreen,unset);time(maximum,a.maxGreen,a.maxGreen<=0);time(second,a.secondMaxGreen,a.secondMaxGreen<=0);time(passage,a.passage,unset);
    time(amber,g.amber,false);time(allRed,a.allRed,drawn || std::isnan(a.allRed));
    auto* calls=new QComboBox(phases_);
    calls->addItem(text_("editorRecallNone"),static_cast<int>(PhaseRecall::none));
    calls->addItem(text_("editorRecallMinimum"),static_cast<int>(PhaseRecall::minimum));
    calls->addItem(text_("editorRecallMaximum"),static_cast<int>(PhaseRecall::maximum));
    calls->setCurrentIndex(calls->findData(static_cast<int>(a.recall)));phases_->setCellWidget(r,recall,calls);
    connect(calls,qOverload<int>(&QComboBox::currentIndexChanged),this,tell);
    const auto ticks=[&](int column,bool on,const char* key) {
        auto* held=new QWidget(phases_);auto* centre=new QHBoxLayout(held);centre->setContentsMargins(0,0,0,0);centre->setAlignment(Qt::AlignCenter);
        auto* box=new QCheckBox(held);box->setChecked(on);box->setAccessibleName(text_(key));centre->addWidget(box);
        held->setFocusProxy(box);phases_->setCellWidget(r,column,held);connect(box,&QCheckBox::toggled,this,tell);
    };
    ticks(lock,a.lockCalls,"editorLockCalls");ticks(dual,a.dualEntry,"editorDualEntry");ticks(together,a.simultaneousGapOut,"editorSimultaneousGapOut");
    auto* detectors=new QTableWidgetItem;detectors->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
    detectors->setData(Qt::UserRole,QVariant::fromValue(g));detectors->setData(Qt::UserRole+1,origin);phases_->setItem(r,count,detectors);
}
int ActuatedForm::numberAt(int r) const {
    if(const auto* list=cell<QComboBox>(phases_,r,number))return list->currentData().toInt();
    return cell<QSpinBox>(phases_,r,number)->value();
}
SignalGroup ActuatedForm::group(int r,bool blanks) const {
    auto g=phases_->item(r,count)->data(Qt::UserRole).value<SignalGroup>();
    auto a=g.actuation.value_or(PhaseActuation{});
    g.number=numberAt(r);g.name=cell<QLineEdit>(phases_,r,name)->text().toStdString();
    g.amber=formNumber(cell<QDoubleSpinBox>(phases_,r,amber));
    bool whole=true;
    const auto seconds=[&](int column){const double v=formNumber(cell<QDoubleSpinBox>(phases_,r,column));if(v<0)whole=false;return v;};
    a.minGreen=seconds(minimum);a.maxGreen=seconds(maximum);a.passage=seconds(passage);a.allRed=seconds(allRed);
    a.secondMaxGreen=std::max(0.,formNumber(cell<QDoubleSpinBox>(phases_,r,second)));
    a.recall=static_cast<PhaseRecall>(cell<QComboBox>(phases_,r,recall)->currentData().toInt());
    const auto on=[&](int column){return phases_->cellWidget(r,column)->findChild<QCheckBox*>()->isChecked();};
    a.lockCalls=on(lock);a.dualEntry=on(dual);a.simultaneousGapOut=on(together);
    if(!whole && !blanks) {
        PhaseActuation kept;kept.detectorIds=a.detectorIds;
        g.actuation=a.detectorIds.empty()?std::nullopt:std::optional(kept);
    } else g.actuation=a;
    return g;
}
std::vector<SignalGroup> ActuatedForm::groups() const {
    std::vector<SignalGroup> out;
    for(int r=0;r<phases_->rowCount();++r)out.push_back(group(r,false));
    return out;
}
void ActuatedForm::load(const SignalController& c,const std::vector<int>& origins) {
    loading_=true;phases_->setRowCount(0);overlap_=false;id_=c.id;crossingKnown_=false;rings_=c.rings==2?2:1;showRings();
    for(std::size_t i=0;i<c.groups.size();++i) {
        auto g=c.groups[i];auto a=g.actuation.value_or(PhaseActuation{});
        if(a.minGreen<=0 && a.maxGreen<=0) {
            const auto seed=phaseSeed(c,i);
            a.maxGreen=seed.maxGreen;a.allRed=seed.allRed.value_or(std::nan(""));overlap_=overlap_ || plansOverlap(c);
        }
        g.actuation=a;append(g,false,i<origins.size()?origins[i]:g.number);
        if(std::isnan(a.allRed)) { // not a value to keep: the field is blank
            g.actuation->allRed=0;phases_->item(phases_->rowCount()-1,count)->setData(Qt::UserRole,QVariant::fromValue(g));
        }
    }
    loading_=false;
    if(phases_->rowCount())selectOneRow(phases_,0);
    fitName();
    showDetectors();refresh();
}
void ActuatedForm::move(int by) {
    const int r=current(),to=r+by;
    if(r<0 || to<0 || to>=phases_->rowCount())return;
    auto all=rows();
    std::swap(all[static_cast<std::size_t>(r)],all[static_cast<std::size_t>(to)]);rebuild(all,to);
}
std::vector<ActuatedForm::Row> ActuatedForm::rows() const {
    std::vector<Row> all;
    for(int i=0;i<phases_->rowCount();++i)all.push_back({group(i,true),phases_->item(i,count)->data(Qt::UserRole+1).toInt()});
    return all;
}
void ActuatedForm::rebuild(const std::vector<Row>& all,int chosen) {
    loading_=true;phases_->setRowCount(0);
    for(const auto& [g,origin]:all) {
        append(g,false,origin);const int at=phases_->rowCount()-1;
        // append() reads an unset actuation; here every field shows exactly what it showed.
        const auto& a=*g.actuation;
        for(const auto& [column,value]:{std::pair{minimum,a.minGreen},std::pair{maximum,a.maxGreen},std::pair{passage,a.passage},std::pair{allRed,a.allRed}})
            setFormNumber(cell<QDoubleSpinBox>(phases_,at,column),value<0?blank:value);
    }
    loading_=false;if(chosen>=0 && chosen<phases_->rowCount())selectOneRow(phases_,chosen);
    showDetectors();refresh();showChosen();
}
void ActuatedForm::placeAdded(bool ordered,std::size_t before) {
    auto all=rows();if(rings_!=2 || before>=all.size())return;
    const int chosen=current()<0?0:numberAt(current());
    if(ordered)std::stable_sort(all.begin(),all.end(),byNumber);
    else { // a lagging order stays; each added phase goes before the first higher number
        const std::vector<Row> added(all.begin()+static_cast<std::ptrdiff_t>(before),all.end());all.resize(before);
        for(const auto& row:added)all.insert(std::find_if(all.begin(),all.end(),[&](const auto& r){return r.group.number>row.group.number;}),row);
    }
    const auto at=std::find_if(all.begin(),all.end(),[&](const auto& r){return r.group.number==chosen;});
    rebuild(all,at==all.end()?0:static_cast<int>(at-all.begin()));
}
void ActuatedForm::numberChosen(QWidget* field,int to) {
    const int was=field->property("was").toInt();if(loading_ || to==was)return;
    std::vector<int> before;
    // Dual entry is proposed by number: a tick still as its old number proposed it follows the new one (D861).
    const auto propose=[&](int r,int from,int now) {
        auto* tick=phases_->cellWidget(r,dual)->findChild<QCheckBox*>();
        if(rings_==2 && tick->isChecked()==(from%2==0))tick->setChecked(now%2==0);
    };
    for(int r=0;r<phases_->rowCount();++r) {
        auto* list=cell<QComboBox>(phases_,r,number);before.push_back(list->property("was").toInt());
        if(list==field)propose(r,was,to);
        if(list==field || list->currentData().toInt()!=to)continue;
        propose(r,to,was);
        const QSignalBlocker block(list);
        if(list->findData(was)<0)list->addItem(QString::number(was),was);
        list->setCurrentIndex(list->findData(was));list->setProperty("was",was);
    }
    field->setProperty("was",to);refresh();
    // Number order is serving order. A file may list a ring the other way (2 before 1); then the rows stay where they are.
    if(!std::is_sorted(before.begin(),before.end()))return;
    // Not from inside the list's own signal: the rows, this list among them, are made anew.
    QMetaObject::invokeMethod(this,[this,to] {
        auto all=rows();std::stable_sort(all.begin(),all.end(),byNumber);
        const auto at=static_cast<int>(std::find_if(all.begin(),all.end(),[&](const auto& r){return r.group.number==to;})-all.begin());
        rebuild(all,at);if(auto* list=phases_->cellWidget(at,number))list->setFocus();
    },Qt::QueuedConnection);
}
void ActuatedForm::setRings(int rings) {
    if(rings==rings_)return;
    auto all=rows();const int chosen=current();rings_=rings;
    if(rings==2) {
        if(std::none_of(all.begin(),all.end(),[](const auto& r){return r.group.actuation->dualEntry;}))
            for(auto& r:all)r.group.actuation->dualEntry=r.group.number%2==0;
    }
    showRings();rebuild(all,chosen);
}
void ActuatedForm::showRings() {
    const bool two=rings_==2;
    note_->setText(text_(two?"editorRingsNote":"editorActuatedNote"));plans_->setText(text_(two?"editorRingPlan":"editorPhaseRanges"));
    // Fourteen columns: a two-ring header stands on two lines, broken where the longer one is shortest.
    QStringList names{text_("editorGroupNumber"),text_("editorRingSide"),text_("editorActuatedPhase"),text_("editorMinGreen"),text_("editorMaxGreen"),text_("editorSecondMaxGreen"),
        text_("editorPassage"),text_("editorAmber"),text_("editorAllRed"),text_("editorRecall"),text_("editorLockCalls"),
        text_("editorDualEntry"),text_("editorSimultaneousGapOut"),text_("editorPhaseDetectors")};
    if(two){names[number]=text_("editorPhaseNumber");for(auto& n:names) {
        qsizetype at=-1;const auto longer=[&](qsizetype i){return std::max(i,n.size()-i-1);};
        if(!n.contains(QChar(0x00B7)))for(auto i=n.indexOf(' ');i>=0;i=n.indexOf(' ',i+1))if(at<0 || longer(i)<longer(at))at=i;
        if(at>=0)n[at]='\n';
    }}
    for(int c=0;c<columns;++c)phases_->horizontalHeaderItem(c)->setText(names[c]);
    auto* header=phases_->horizontalHeader();
    header->setMinimumHeight(two?2*header->fontMetrics().lineSpacing()+editorDesign::space2:0);fitHeaderWidths(phases_);
    // Three phases at least are in view, whatever else the dialog has to show.
    phases_->setMinimumHeight(std::max(header->minimumHeight(),header->sizeHint().height())+3*editorDesign::tableRowHeight+phases_->horizontalScrollBar()->sizeHint().height()+2*phases_->frameWidth());
    for(const int column:{place,dual,together})phases_->setColumnHidden(column,!two);
    phases_->setColumnHidden(second,!secondShown_);
    up_->setVisible(!two);down_->setVisible(!two);ranges_->setVisible(!two);plan_->setVisible(two);partners_->setVisible(two);
}
void ActuatedForm::fitName() {
    const auto* title=phases_->rowCount()?phases_->cellWidget(0,name):nullptr;
    const int others=phases_->horizontalHeader()->length()-phases_->columnWidth(name);
    // Its heading whole too, whatever the font (package #203's Linux job).
    const auto* header=phases_->horizontalHeader();const int heading=header->fontMetrics().horizontalAdvance(phases_->horizontalHeaderItem(name)->text())+2*editorDesign::space2+4;
    phases_->setColumnWidth(name,std::max({heading,title?title->sizeHint().width():0,phases_->viewport()->width()-others}));
}
void ActuatedForm::showChosen() {
    QMetaObject::invokeMethod(this,[this]{if(const int r=current();r>=0)phases_->scrollTo(phases_->model()->index(r,std::max(0,phases_->currentColumn())));},Qt::QueuedConnection);
}
bool ActuatedForm::eventFilter(QObject* watched,QEvent* event) {
    if(watched==phases_->viewport() && event->type()==QEvent::Resize){fitName();if(static_cast<QResizeEvent*>(event)->size().height()<static_cast<QResizeEvent*>(event)->oldSize().height())showChosen();}
    return QWidget::eventFilter(watched,event);
}
void ActuatedForm::showSecondMaximum(bool shown) {
    if(shown==secondShown_)return;
    secondShown_=shown;phases_->setColumnHidden(second,!shown);
}
std::vector<int> ActuatedForm::origins() const {
    std::vector<int> out;
    for(int r=0;r<phases_->rowCount();++r)out.push_back(phases_->item(r,count)->data(Qt::UserRole+1).toInt());
    return out;
}
std::map<int,int> ActuatedForm::renumbered() const {
    std::map<int,int> out;
    for(int r=0;r<phases_->rowCount();++r)if(const int from=phases_->item(r,count)->data(Qt::UserRole+1).toInt();from>0 && from!=numberAt(r))out[from]=numberAt(r);
    return out;
}
const std::vector<std::pair<int,int>>& ActuatedForm::crossing() const {
    std::map<int,int> now;SignalController c;c.id=id_;c.actuated=true;c.rings=rings_;
    for(int r=0;r<phases_->rowCount();++r){now[numberAt(r)]=phases_->item(r,count)->data(Qt::UserRole+1).toInt();c.groups.push_back({numberAt(r),{},0,0,0});}
    if(crossingKnown_ && now==crossingFor_)return crossing_; // geometry: only when a number changed
    auto heads=document_.network.signalHeads;const auto moved=renumbered();
    for(auto& h:heads)if(h.controllerId==id_)if(const auto to=moved.find(h.groupNumber);to!=moved.end())h.groupNumber=to->second;
    crossing_=id_.empty()?std::vector<std::pair<int,int>>{}:crossingPhases(document_.network,c,heads);
    crossingFor_=std::move(now);crossingKnown_=true;return crossing_;
}
QString ActuatedForm::phaseName(int r) const {
    const auto typed=cell<QLineEdit>(phases_,r,name)->text();
    return QString::number(numberAt(r))+(typed.isEmpty()?QString():" "+typed);
}
void ActuatedForm::showDetectors() {
    const QSignalBlocker block(detectors_);detectors_->clear();
    const int r=current();detectors_->setEnabled(r>=0);
    if(r<0){title_->setText(text_("editorPhaseDetectorsNone"));return;}
    title_->setText(text_("editorPhaseDetectorsOf").arg(phaseName(r)));
    const auto g=group(r,true);const auto& ids=g.actuation->detectorIds;
    // The phase's own first, then the others in the network's order.
    for(const bool own:{true,false})for(const auto& d:document_.network.detectors)if((std::find(ids.begin(),ids.end(),d.id)!=ids.end())==own) {
        auto* item=new QListWidgetItem(QString::fromStdString(d.name.empty()?d.id:d.name)+" · "+laneSlotLabel(document_.network,d.lane,d.connectorId,text_)+
            " · "+text_("editorDetectorAt").arg(editorDesign::formatValue(d.position,1)),detectors_);
        item->setData(Qt::UserRole,QString::fromStdString(d.id));
        item->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable|Qt::ItemIsUserCheckable);item->setCheckState(own?Qt::Checked:Qt::Unchecked);
    }
}
void ActuatedForm::refresh() {
    if(loading_)return;
    std::vector<PhaseRange> ranges;std::vector<RingPhase> plan;std::set<int> used;
    for(int r=0;r<phases_->rowCount();++r) {
        const auto g=group(r,true);const auto& a=*g.actuation;const auto known=[](double v){return std::max(0.,v);};
        ranges.push_back({phaseName(r),known(a.minGreen),known(a.maxGreen),g.amber,known(a.allRed)});
        plan.push_back({g.number,phaseName(r),known(a.minGreen),std::max(known(a.minGreen),known(a.maxGreen)),g.amber,known(a.allRed)});used.insert(g.number);
        if(rings_==2)phases_->item(r,place)->setText(g.number>8?QStringLiteral("–"):QString::number((g.number-1)/4+1)+" · "+((g.number-1)%4<2?"A":"B"));
        phases_->item(r,count)->setText(a.detectorIds.empty()?text_("editorPhaseNoDetectors"):QString::number(a.detectorIds.size()));
    }
    ranges_->setRanges(std::move(ranges));
    if(rings_==2) {
        const int chosen=current()<0?0:numberAt(current());plan_->setPhases(std::move(plan),chosen);
        add_->setEnabled(std::ranges::any_of(std::views::iota(1,9),[&](int k){return !used.contains(k);}));
        QString words;
        if(chosen>=1 && chosen<=8) {
            QStringList with,could,own,across;
            for(int k=1;k<=8;++k) {
                const bool sameRing=(k-1)/4==(chosen-1)/4,sameSide=(k-1)%4/2==(chosen-1)%4/2;const auto n=QString::number(k);
                if(k==chosen)continue;
                if(!sameSide)across<<n;else if(sameRing)own<<n;else{could<<n;if(used.contains(k))with<<n;}
            }
            words=with.isEmpty()?text_("editorRingNoPartner").arg(QString::number(chosen),could.join(text_("editorOr")))
                :text_("editorRingPartners").arg(QString::number(chosen),with.join(text_("editorOr")),own.join(" "),across.join(" "));
        }
        partners_->setText(words);
    } else add_->setEnabled(true);
    if(const int r=current();r>=0)title_->setText(text_("editorPhaseDetectorsOf").arg(phaseName(r)));
    if(changed)changed();
}
QStringList ActuatedForm::missing() const {
    QStringList out;
    const std::pair<int,const char*> fields[]={{minimum,"editorMinGreen"},{maximum,"editorMaxGreen"},{passage,"editorPassage"},{allRed,"editorAllRed"}};
    for(int r=0;r<phases_->rowCount();++r) {
        QStringList names;
        for(const auto& [column,key]:fields)if(formNumber(cell<QDoubleSpinBox>(phases_,r,column))<0)names<<text_(key);
        if(!names.isEmpty())out<<text_("editorPhaseMissing").arg(phaseName(r),names.join(", "));
    }
    return out;
}
QStringList ActuatedForm::warnings() const {
    QStringList out;
    for(int r=0;r<phases_->rowCount();++r)if(const auto g=group(r,true);g.actuation->detectorIds.empty() && g.actuation->recall==PhaseRecall::none)
        out<<text_("editorPhaseUncalled").arg(phaseName(r));
    if(rings_==2) {
        for(const int ring:{0,1}) {
            bool any=!phases_->rowCount();for(int r=0;r<phases_->rowCount();++r)any=any || (numberAt(r)-1)/4==ring;
            if(!any)out<<text_("editorRingEmpty").arg(ring+1);
        }
        QStringList pairs;for(const auto& [a,b]:crossing())pairs<<QString::number(a)+" + "+QString::number(b);
        if(!pairs.isEmpty())out<<text_("editorPhasesCross").arg(pairs.join(", "));
    } else if(overlap_)out<<text_("editorPlanOverlap");
    return out;
}
}
