#include "actuated_form.hpp"
#include "form_values.hpp"
#include "phase_range_view.hpp"
#include "row_table.hpp"
#include "table_layout.hpp"
#include "table_paste.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../model/demand/signal_control.hpp"
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QListWidget>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <set>

namespace multra {
namespace {
enum Column { number, name, minimum, maximum, passage, amber, allRed, recall, lock, count, columns };
constexpr double blank=-.1; // the spin box's lowest value, shown as "enter a value"
template<class T> T* cell(const QTableWidget* t,int row,int column) { return qobject_cast<T*>(t->cellWidget(row,column)); }
}
ActuatedForm::ActuatedForm(QWidget* parent,ShellText text,const ProjectDocument& document)
    : QWidget(parent),text_(std::move(text)),document_(document) {
    setObjectName("editorActuatedForm");
    auto* layout=new QVBoxLayout(this);layout->setContentsMargins(0,0,0,0);layout->setSpacing(editorDesign::space2);
    auto* note=new QLabel(text_("editorActuatedNote"),this);note->setWordWrap(true);layout->addWidget(note);
    phases_=new QTableWidget(0,columns,this);phases_->setObjectName("editorActuatedPhases");
    phases_->setHorizontalHeaderLabels({text_("editorGroupNumber"),text_("editorActuatedPhase"),text_("editorMinGreen"),text_("editorMaxGreen"),
        text_("editorPassage"),text_("editorAmber"),text_("editorAllRed"),text_("editorRecall"),text_("editorLockCalls"),text_("editorPhaseDetectors")});
    phases_->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    phases_->horizontalHeader()->setSectionResizeMode(name,QHeaderView::Stretch);
    phases_->verticalHeader()->hide();layout->addWidget(phases_,1);fitHeaderWidths(phases_);
    auto* row=new QHBoxLayout;row->setContentsMargins(0,0,0,0);row->setSpacing(editorDesign::space1);layout->addLayout(row);
    const auto button=[&](const char* key){auto* b=new QPushButton(text_(key),this);b->setObjectName(key);row->addWidget(b);return b;};
    auto* add=button("editorAddActuatedPhase");auto* remove=button("editorRemoveActuatedPhase");
    auto* up=button("editorActuatedPhaseUp");auto* down=button("editorActuatedPhaseDown");row->addStretch();
    connect(add,&QPushButton::clicked,this,[this]{
        int next=1;for(const auto& g:groups())next=std::max(next,g.number+1);
        append({next,text_("editorGroupDefaultName").arg(next).toStdString(),0,0,3},true);
        selectOneRow(phases_,phases_->rowCount()-1);refresh();
    });
    removeRowsOn(remove,phases_,[this]{refresh();});pasteAddsRows(phases_,add);
    connect(up,&QPushButton::clicked,this,[this]{move(-1);});connect(down,&QPushButton::clicked,this,[this]{move(1);});
    auto* below=new QHBoxLayout;below->setSpacing(editorDesign::space3);layout->addLayout(below);
    auto* left=new QVBoxLayout;left->setSpacing(editorDesign::space1);below->addLayout(left,1);
    title_=new QLabel(this);left->addWidget(title_);
    detectors_=new QListWidget(this);detectors_->setObjectName("editorPhaseDetectorList");title_->setBuddy(detectors_);left->addWidget(detectors_);
    detectors_->setMinimumHeight(5*editorDesign::controlHeight);
    auto* right=new QVBoxLayout;right->setSpacing(editorDesign::space1);below->addLayout(right,1);
    right->addWidget(new QLabel(text_("editorPhaseRanges"),this));
    ranges_=new PhaseRangeView(this);ranges_->setLegend({text_("editorMinGreen"),text_("editorGreenExtension"),text_("editorSignalAmber"),text_("editorAllRed")});
    right->addWidget(ranges_);right->addStretch();
    connect(phases_,&QTableWidget::itemSelectionChanged,this,[this]{if(!loading_)showDetectors();});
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
void ActuatedForm::append(const SignalGroup& g,bool drawn) {
    const auto a=g.actuation.value_or(PhaseActuation{});
    const int r=phases_->rowCount();phases_->insertRow(r);
    const auto tell=[this]{refresh();};
    auto* n=new QSpinBox(phases_);n->setRange(1,999);n->setValue(g.number);phases_->setCellWidget(r,number,n);
    auto* title=new QLineEdit(QString::fromStdString(g.name),phases_);phases_->setCellWidget(r,name,title);
    connect(n,qOverload<int>(&QSpinBox::valueChanged),this,tell);connect(title,&QLineEdit::textChanged,this,tell);
    // Blank until someone enters it; `drawn` rows (added by hand) have no plan to take anything from.
    const bool unset=drawn || a.minGreen<=0;
    const auto second=[&](int column,double value,bool empty) {
        auto* f=new QDoubleSpinBox(phases_);f->setDecimals(1);f->setRange(column==amber?0:blank,3600);
        if(column!=amber)f->setSpecialValueText(text_("editorEnterValue"));
        setFormNumber(f,empty?blank:value);phases_->setCellWidget(r,column,f);
        connect(f,qOverload<double>(&QDoubleSpinBox::valueChanged),this,tell);
    };
    second(minimum,a.minGreen,unset);second(maximum,a.maxGreen,a.maxGreen<=0);second(passage,a.passage,unset);
    second(amber,g.amber,false);second(allRed,a.allRed,drawn || std::isnan(a.allRed));
    auto* calls=new QComboBox(phases_);
    calls->addItem(text_("editorRecallNone"),static_cast<int>(PhaseRecall::none));
    calls->addItem(text_("editorRecallMinimum"),static_cast<int>(PhaseRecall::minimum));
    calls->addItem(text_("editorRecallMaximum"),static_cast<int>(PhaseRecall::maximum));
    calls->setCurrentIndex(calls->findData(static_cast<int>(a.recall)));phases_->setCellWidget(r,recall,calls);
    connect(calls,qOverload<int>(&QComboBox::currentIndexChanged),this,tell);
    auto* held=new QWidget(phases_);auto* centre=new QHBoxLayout(held);centre->setContentsMargins(0,0,0,0);centre->setAlignment(Qt::AlignCenter);
    auto* box=new QCheckBox(held);box->setChecked(a.lockCalls);box->setAccessibleName(text_("editorLockCalls"));centre->addWidget(box);
    held->setFocusProxy(box);phases_->setCellWidget(r,lock,held);connect(box,&QCheckBox::toggled,this,tell);
    auto* detectors=new QTableWidgetItem;detectors->setFlags(Qt::ItemIsEnabled|Qt::ItemIsSelectable);
    detectors->setData(Qt::UserRole,QVariant::fromValue(g));phases_->setItem(r,count,detectors);
}
SignalGroup ActuatedForm::group(int r,bool blanks) const {
    auto g=phases_->item(r,count)->data(Qt::UserRole).value<SignalGroup>();
    auto a=g.actuation.value_or(PhaseActuation{});
    g.number=cell<QSpinBox>(phases_,r,number)->value();g.name=cell<QLineEdit>(phases_,r,name)->text().toStdString();
    g.amber=formNumber(cell<QDoubleSpinBox>(phases_,r,amber));
    bool whole=true;
    const auto seconds=[&](int column){const double v=formNumber(cell<QDoubleSpinBox>(phases_,r,column));if(v<0)whole=false;return v;};
    a.minGreen=seconds(minimum);a.maxGreen=seconds(maximum);a.passage=seconds(passage);a.allRed=seconds(allRed);
    a.recall=static_cast<PhaseRecall>(cell<QComboBox>(phases_,r,recall)->currentData().toInt());
    a.lockCalls=phases_->cellWidget(r,lock)->findChild<QCheckBox*>()->isChecked();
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
void ActuatedForm::load(const SignalController& c) {
    loading_=true;phases_->setRowCount(0);overlap_=false;
    for(std::size_t i=0;i<c.groups.size();++i) {
        auto g=c.groups[i];auto a=g.actuation.value_or(PhaseActuation{});
        if(a.minGreen<=0 && a.maxGreen<=0) {
            const auto seed=phaseSeed(c,i);
            a.maxGreen=seed.maxGreen;a.allRed=seed.allRed.value_or(std::nan(""));overlap_=overlap_ || plansOverlap(c);
        }
        g.actuation=a;append(g,false);
        if(std::isnan(a.allRed)) { // not a value to keep: the field is blank
            g.actuation->allRed=0;phases_->item(phases_->rowCount()-1,count)->setData(Qt::UserRole,QVariant::fromValue(g));
        }
    }
    loading_=false;
    if(phases_->rowCount())selectOneRow(phases_,0);
    showDetectors();refresh();
}
void ActuatedForm::move(int by) {
    const int r=current(),to=r+by;
    if(r<0 || to<0 || to>=phases_->rowCount())return;
    std::vector<SignalGroup> all;
    for(int i=0;i<phases_->rowCount();++i)all.push_back(group(i,true));
    std::swap(all[static_cast<std::size_t>(r)],all[static_cast<std::size_t>(to)]);
    loading_=true;phases_->setRowCount(0);
    for(const auto& g:all) {
        append(g,false);const int at=phases_->rowCount()-1;
        // append() reads an unset actuation; here every field shows exactly what it showed.
        const auto& a=*g.actuation;
        for(const auto& [column,value]:{std::pair{minimum,a.minGreen},std::pair{maximum,a.maxGreen},std::pair{passage,a.passage},std::pair{allRed,a.allRed}})
            setFormNumber(cell<QDoubleSpinBox>(phases_,at,column),value<0?blank:value);
    }
    loading_=false;selectOneRow(phases_,to);showDetectors();refresh();
}
QString ActuatedForm::phaseName(int r) const {
    const auto typed=cell<QLineEdit>(phases_,r,name)->text();
    return QString::number(cell<QSpinBox>(phases_,r,number)->value())+(typed.isEmpty()?QString():" "+typed);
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
    std::vector<PhaseRange> ranges;
    for(int r=0;r<phases_->rowCount();++r) {
        const auto g=group(r,true);const auto& a=*g.actuation;const auto known=[](double v){return std::max(0.,v);};
        ranges.push_back({phaseName(r),known(a.minGreen),known(a.maxGreen),g.amber,known(a.allRed)});
        phases_->item(r,count)->setText(a.detectorIds.empty()?text_("editorPhaseNoDetectors"):QString::number(a.detectorIds.size()));
    }
    ranges_->setRanges(std::move(ranges));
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
    if(overlap_)out<<text_("editorPlanOverlap");
    return out;
}
}
