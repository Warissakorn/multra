#include "editor_interaction.hpp"
#include "table_paste.hpp"
#include "row_table.hpp"
#include "table_layout.hpp"
#include "actuated_form.hpp"
#include "clock_spans.hpp"
#include "controllers_panel.hpp"
#include "confirm.hpp"
#include "../commands/demand_commands.hpp"
#include "form_values.hpp"
#include "dialog_fit.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "signal_timing_view.hpp"
#include "../model/demand/signal_control.hpp"
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QResizeEvent>
#include <QScrollArea>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QStyle>
#include <QTableWidget>
#include <QVBoxLayout>
#include <algorithm>
#include <cmath>
#include <map>
#include <optional>

namespace multra {
// M2.7b. A signal controller the way a timing sheet reads: a cycle, an offset, and per signal
// group the second its green starts and ends and its amber. The table is the input; the bars
// under it are the check. Nothing here computes a colour of its own -- the diagram and the run
// both follow signalGroupColorAt. An actuated controller shows ActuatedForm in their place (D855).
namespace {
enum Column { number, name, start, end, amber, green, columns };
// The bars at their full height while the dialog has it, else eight groups of them and a scroll bar: a plan of twenty
// pushed OK off a laptop's screen (D866).
class TimingScroll final : public QScrollArea {
public:
    TimingScroll(SignalTimingView* view,QWidget* parent) : QScrollArea(parent) {
        setObjectName("editorTimingScroll");setFrameShape(QFrame::NoFrame);setWidgetResizable(true);setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Maximum);setWidget(view);
    }
    void show(const SignalController& c) { static_cast<SignalTimingView*>(widget())->setController(c);updateGeometry(); }
    QSize sizeHint() const override { return widget()->sizeHint(); }
    QSize minimumSizeHint() const override { return {200,std::min(sizeHint().height(),224)}; }
};
// The messages, four lines of them at once and the rest a scroll away: a line or two for each of eight phases took the
// table's room while the phases were still being filled in (owner's check of package #202).
class StatusScroll final : public QScrollArea {
public:
    StatusScroll(QLabel* label,QWidget* parent) : QScrollArea(parent) {
        setObjectName("editorControllerStatusScroll");setFrameShape(QFrame::NoFrame);setWidgetResizable(true);setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);setWidget(label);label->installEventFilter(this);
    }
    QSize sizeHint() const override {
        const auto* label=static_cast<QLabel*>(widget());const int need=label->hasHeightForWidth()?label->heightForWidth(std::max(1,viewport()->width())):label->sizeHint().height();
        return {200,std::min(need,4*label->fontMetrics().lineSpacing()+editorDesign::space1)};
    }
    QSize minimumSizeHint() const override { return sizeHint(); }
protected:
    void resizeEvent(QResizeEvent* event) override { QScrollArea::resizeEvent(event);if(event->size().width()!=event->oldSize().width())updateGeometry(); }
    bool eventFilter(QObject* watched,QEvent* event) override { if(watched==widget() && event->type()==QEvent::LayoutRequest)updateGeometry();return QScrollArea::eventFilter(watched,event); }
};
// Green, 3 s amber and 2 s all-red per phase, one after another round the cycle.
SignalController fromTemplate(int phases, double green, const std::function<std::string(int)>& label) {
    SignalController c{{}, {}, phases * (green + 5), 0, {}};
    for (int k = 0; k < phases; ++k)
        c.groups.push_back({k + 1, label(k + 1), k * (green + 5), k * (green + 5) + green, 3});
    return c;
}
}
// Moved with the Signal controllers tab into ControllersPanel (D699).
std::string ControllersPanel::editController(const std::string& id) {
    const auto& def=context_.document().definition;
    const auto label=[this](int k){return text("editorGroupDefaultName").arg(k).toStdString();};
    SignalController value=fromTemplate(2,25,label);
    bool existing=false;
    if(def)for(const auto& c:def->signalControllers)if(c.id==id){value=c;existing=true;}
    FormDialog dialog(this);dialog.setObjectName("editorControllerDialog");
    dialog.setWindowTitle(text(existing?"editorEditController":"editorAddController"));
    auto* layout=new QVBoxLayout(scrollingBody(dialog));layout->setContentsMargins(0,0,0,0);layout->setSpacing(editorDesign::space2); // the messages and buttons stay below it
    auto* form=new QFormLayout;form->setContentsMargins(0,0,0,0);form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);layout->addLayout(form);
    auto* templates=new QComboBox(&dialog);templates->setObjectName("editorControllerTemplate");
    templates->addItem(text("editorTemplateTwoPhase"));templates->addItem(text("editorTemplateFourPhase"));
    templates->addItem(text("editorTemplateBlank"));
    if(!existing)form->addRow(text("editorTemplate"),templates);else templates->hide();
    auto* title=new QLineEdit(QString::fromStdString(value.name),&dialog);title->setObjectName("editorControllerName");
    auto* cycle=new QDoubleSpinBox(&dialog);cycle->setObjectName("editorControllerCycle");cycle->setRange(1,3600);cycle->setDecimals(1);
    auto* offset=new QDoubleSpinBox(&dialog);offset->setObjectName("editorControllerOffset");offset->setRange(0,3600);offset->setDecimals(1);
    // SIGNAL_ACTUATION §11.2: one controller, run by its fixed plan or by its detectors; both are kept.
    auto* mode=new QComboBox(&dialog);mode->setObjectName("editorControllerMode");
    mode->addItem(text("editorControllerFixed"));mode->addItem(text("editorControllerByDetectors"));
    auto* rings=new QComboBox(&dialog);rings->setObjectName("editorControllerRings"); // SIGNAL_RINGS §4.2
    rings->addItem(text("editorOneRing"));rings->addItem(text("editorTwoRings"));
    form->addRow(text("editorControllerName"),title);form->addRow(text("editorControllerMode"),mode);form->addRow(text("editorControllerRings"),rings);
    // SIGNAL_ACTUATION §14 (D870): when the second maximum greens hold; blank, and there is no column for them.
    auto* times=new QLineEdit(clockSpansText(value.secondMaxTimes),&dialog);times->setObjectName("editorSecondMaxTimes");times->setPlaceholderText("06:00-08:00, 16:00-18:00");times->setToolTip(text("editorSecondMaxTimesTip"));
    form->addRow(text("editorSecondMaxTimes"),times);form->addRow(text("editorControllerCycle"),cycle);
    form->addRow(text("editorControllerOffset"),offset);
    auto* fixed=new QWidget(&dialog);layout->addWidget(fixed);
    auto* actuated=new ActuatedForm(&dialog,[this](const char* key){return text(key);},context_.document());layout->addWidget(actuated);
    auto* fixedLayout=new QVBoxLayout(fixed);fixedLayout->setContentsMargins(0,0,0,0);fixedLayout->setSpacing(editorDesign::space2);
    auto* groups=new QTableWidget(0,columns,&dialog);groups->setObjectName("editorSignalGroups");
    groups->setHorizontalHeaderLabels({text("editorGroupNumber"),text("editorGroupName"),text("editorGreenStart"),
        text("editorGreenEnd"),text("editorAmber"),text("editorGreenTime")});
    groups->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    groups->horizontalHeader()->setSectionResizeMode(name,QHeaderView::Stretch);
    groups->verticalHeader()->hide();fixedLayout->addWidget(groups);fitHeaderWidths(groups); // D707
    auto* buttonsRow=new QHBoxLayout;buttonsRow->setContentsMargins(0,0,0,0);buttonsRow->setSpacing(editorDesign::space1);fixedLayout->addLayout(buttonsRow);
    auto* add=new QPushButton(text("editorAddGroup"),&dialog);add->setObjectName("editorAddGroup");
    auto* remove=new QPushButton(text("editorRemoveGroup"),&dialog);remove->setObjectName("editorRemoveGroup");
    buttonsRow->addWidget(add);buttonsRow->addWidget(remove);buttonsRow->addStretch();
    fixedLayout->addWidget(new ReflowLabel(text("editorTimingDiagram"),&dialog));
    auto* diagram=new SignalTimingView(&dialog);diagram->setStatusLabels(text("editorSignalGreen"),text("editorSignalAmber"),text("editorSignalRed"));auto* bars=new TimingScroll(diagram,&dialog);fixedLayout->addWidget(bars);
    auto* status=new ReflowLabel(&dialog);status->setObjectName("editorControllerStatus");status->setWordWrap(true);status->setAlignment(Qt::AlignLeft|Qt::AlignTop);auto* told=new StatusScroll(status,&dialog);addFooter(dialog,told);
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);addFooter(dialog,buttons);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));


    bool loading=false;
    const auto second=[&](double v){
        auto* f=new QDoubleSpinBox(groups);f->setRange(0,3600);f->setDecimals(1);setFormNumber(f,v);return f;
    };
    // What the table says, read back into a controller. The dialog never keeps a second copy.
    const auto read=[&]{
        auto c=value;c.actuated=mode->currentIndex()==1;c.rings=rings->currentIndex()+1;c.name=title->text().toStdString();c.cycle=formNumber(cycle);c.offset=formNumber(offset);
        c.secondMaxTimes=clockSpans(times->text()).value_or(value.secondMaxTimes);
        if(c.actuated){c.groups=actuated->groups();return c;}
        c.groups.clear();
        // The unused actuated timing stays with the row it came with, whatever number the row has now (D864).
        const auto kept=[&](int r){const int at=groups->cellWidget(r,number)->property("group").toInt();return at<0?std::optional<PhaseActuation>{}:value.groups[static_cast<std::size_t>(at)].actuation;};
        for(int r=0;r<groups->rowCount();++r)c.groups.push_back({
            qobject_cast<QSpinBox*>(groups->cellWidget(r,number))->value(),
            qobject_cast<QLineEdit*>(groups->cellWidget(r,name))->text().toStdString(),
            formNumber(qobject_cast<QDoubleSpinBox*>(groups->cellWidget(r,start))),
            formNumber(qobject_cast<QDoubleSpinBox*>(groups->cellWidget(r,end))),
            formNumber(qobject_cast<QDoubleSpinBox*>(groups->cellWidget(r,amber))),
            kept(r)});
        return c;
    };
    // Per group of the form on show, the number its heads show; 0 for an added one. Both forms carry it (D866).
    const auto origins=[&]{
        if(mode->currentIndex()==1)return actuated->origins();
        std::vector<int> out;for(int r=0;r<groups->rowCount();++r)out.push_back(groups->cellWidget(r,number)->property("origin").toInt());
        return out;
    };
    const auto renumbered=[&](const SignalController& c){
        std::map<int,int> out;const auto from=origins();
        for(std::size_t i=0;i<from.size();++i)if(from[i]>0 && from[i]!=c.groups[i].number)out[from[i]]=c.groups[i].number;
        return out;
    };
    std::function<void()> update;
    const auto append=[&](const SignalGroup& g,int from,int origin){ // `from`: its place in value.groups; -1 for an added one
        const int r=groups->rowCount();groups->insertRow(r);
        auto* n=new QSpinBox(groups);n->setRange(1,999);n->setValue(g.number);n->setProperty("group",from);n->setProperty("origin",origin);groups->setCellWidget(r,number,n);
        auto* title=new QLineEdit(QString::fromStdString(g.name),groups);showNameStart(title);groups->setCellWidget(r,name,title);
        groups->setCellWidget(r,start,second(g.greenStart));groups->setCellWidget(r,end,second(g.greenEnd));
        groups->setCellWidget(r,amber,second(g.amber));
        auto* derived=new QTableWidgetItem;derived->setFlags(Qt::ItemIsEnabled);editorDesign::setNumericText(derived,true);groups->setItem(r,green,derived);
        connect(n,qOverload<int>(&QSpinBox::valueChanged),&dialog,[&]{update();});
        connect(title,&QLineEdit::textChanged,&dialog,[&]{update();});
        for(int col:{start,end,amber})
            connect(qobject_cast<QDoubleSpinBox*>(groups->cellWidget(r,col)),qOverload<double>(&QDoubleSpinBox::valueChanged),&dialog,[&]{update();});
    };
    const auto load=[&](const SignalController& c,const std::vector<int>& known={}){
        loading=true;value.groups=c.groups;groups->setRowCount(0);setFormNumber(cycle,c.cycle);setFormNumber(offset,c.offset);
        const QSignalBlocker block(mode),other(rings);mode->setCurrentIndex(c.actuated?1:0);rings->setCurrentIndex(c.rings==2?1:0);
        form->setRowVisible(rings,c.actuated);form->setRowVisible(times,c.actuated);
        for(auto* field:{cycle,offset})form->setRowVisible(field,!c.actuated);
        fixed->setVisible(!c.actuated);actuated->setVisible(c.actuated);
        if(c.actuated)actuated->load(c,known);else for(std::size_t i=0;i<c.groups.size();++i)append(c.groups[i],static_cast<int>(i),i<known.size()?known[i]:c.groups[i].number);
        loading=false;update();
    };
    const QSize actuatedSize(1040,620),ringsSize(1180,760); // ten columns and the detector list; thirteen and eight phases
    const auto grow=[&](const QSize& wanted){dialog.layout()->activate();growOnScreen(dialog,wanted);};
    actuated->changed=[&]{update();};
    // The other form takes over what this one shows. The fixed plan's own times stay with each group.
    connect(mode,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[&](int chosen){
        const bool now=chosen==1;SignalController c;std::vector<int> known;
        {const QSignalBlocker block(mode);mode->setCurrentIndex(now?0:1);c=read();known=origins();mode->setCurrentIndex(chosen);}
        c.actuated=now;load(c,known);
        if(now)grow(c.rings==2?ringsSize:actuatedSize);
    });
    connect(rings,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[&](int chosen){
        actuated->setRings(chosen+1);update();if(chosen==1)grow(ringsSize);
    });
    // Every change redraws the bars and re-checks the timing, so a group that does not fit the
    // cycle is named before OK, not after.
    update=[&]{
        if(loading)return;
        const auto c=read();
        QStringList problems,warnings;
        if(c.actuated){problems=actuated->missing();warnings=actuated->warnings();
            const auto spans=clockSpans(times->text());actuated->showSecondMaximum(!spans || !spans->empty());
            if(!spans)problems<<text("editorSecondMaxTimesWrong");
            else if(!spans->empty()) {
                if(std::none_of(c.groups.begin(),c.groups.end(),[](const auto& g){return g.actuation && g.actuation->secondMaxGreen>0;}))warnings<<text("editorSecondMaxNone");
                // Told, not refused: the run's clock is set in Run settings, where it starts at midnight unless changed.
                const double from=def?std::fmod(def->clockStart,86400.):0,to=from+(def?def->duration:0);
                if(def && std::none_of(spans->begin(),spans->end(),[&](const auto& s){return (s.from<to && s.to>from) || s.from+86400.<to;}))
                    warnings<<text("editorSecondMaxOutside").arg(clockOfDay(from),clockOfDay(std::fmod(to,86400.)));
            }
        }
        else {
        for(int r=0;r<groups->rowCount();++r)
            groups->item(r,green)->setText(QString::number(signalGroupGreen(c,c.groups[static_cast<std::size_t>(r)]),'f',1));
        bars->show(c);
        }
        AuthoringDefinition probe;probe.timeStep=def?def->timeStep:0.1;probe.signalControllers={c};
        if(probe.signalControllers[0].id.empty())probe.signalControllers[0].id="new";
        Network known;known.detectors=context_.document().network.detectors; // what a phase may name
        if(problems.isEmpty())for(const auto& issue:signalControlIssues(known,probe))
            problems<<text(issue.code)+" ("+QString::fromStdString(issue.path.substr(issue.path.find('.')+1))+")";
        const auto lines=problems+warnings;
        status->setText(lines.isEmpty()?text(c.actuated?"editorActuatedOk":"editorTimingOk"):lines.join("\n"));told->updateGeometry();
        status->setProperty("status",!problems.isEmpty()?QStringLiteral("error"):warnings.isEmpty()?QStringLiteral("ok"):QStringLiteral("warning"));
        status->style()->unpolish(status);status->style()->polish(status);
        buttons->button(QDialogButtonBox::Ok)->setEnabled(problems.isEmpty());
    };
    connect(cycle,qOverload<double>(&QDoubleSpinBox::valueChanged),&dialog,[&]{update();});
    connect(offset,qOverload<double>(&QDoubleSpinBox::valueChanged),&dialog,[&]{update();});
    connect(title,&QLineEdit::textChanged,&dialog,[&]{update();});connect(times,&QLineEdit::textChanged,&dialog,[&]{update();});
    connect(templates,qOverload<int>(&QComboBox::currentIndexChanged),&dialog,[&](int index){
        auto c=index==0?fromTemplate(2,25,label):index==1?fromTemplate(4,25,label):SignalController{{},{},90,0,{}};
        c.actuated=mode->currentIndex()==1;c.rings=rings->currentIndex()+1;load(c);
    });
    connect(add,&QPushButton::clicked,&dialog,[&]{
        // The next free number, green right after the last group's amber and 2 s all-red.
        const auto c=read();int next=1;double from=0;
        for(const auto& g:c.groups){next=std::max(next,g.number+1);from=std::fmod(g.greenEnd+g.amber+2,c.cycle);}
        append({next,label(next),from,std::fmod(from+10,c.cycle),3},-1,0);update();
    });
    removeRowsOn(remove,groups,[&]{update();});pasteAddsRows(groups,add);
    load(value);
    dialog.resize(!value.actuated?QSize(860,480):value.rings==2?ringsSize:actuatedSize);
    // Eight phases typed in are not lost to one Esc (D896, package #209).
    const auto opened=read();const auto openedTimes=times->text();
    dialog.setLeave([&]{return (read()==opened && times->text()==openedTimes) || confirm(&dialog,[this](const std::string& key){return text(key.c_str());},"editorEditController",text("editorControllerDiscard"));});
    std::string created;
    validateDialog(dialog,buttons,[&]{const auto result=read();context_.commitChange("editorEditController",[&](auto& d){renumberSignalGroups(d,result.id,renumbered(result));created=putSignalController(d,result);});},[this](const char* key){return text(key);});
    if(dialog.exec()!=QDialog::Accepted)return {};
    context_.show(this);selectRow(created);return created;
}
}
