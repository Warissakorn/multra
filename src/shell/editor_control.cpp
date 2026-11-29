#include "editor_window.hpp"
#include "signal_head_editor.hpp"
#include "form_values.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/demand_commands.hpp"
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QTableWidget>
#include <QSpinBox>
#include <QTimeEdit>
#include <QVBoxLayout>

namespace multra {
namespace {
QDoubleSpinBox* number(QDialog& dialog,double min,double max,double value,const char* name) {
    auto* field=new QDoubleSpinBox(&dialog);field->setObjectName(name);field->setDecimals(3);
    field->setRange(min,max);setFormNumber(field,value);return field;
}
}
void EditorWindow::editRunSettings() {
    const auto def=history_.document().definition.value_or(AuthoringDefinition{});
    FormDialog dialog(this);dialog.setObjectName("editorSettingsDialog");dialog.setWindowTitle(text("editorRunSettings"));
    auto* form=new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3,editorDesign::space3,editorDesign::space3,editorDesign::space3);
    form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);
    auto* duration=number(dialog,0.001,10000000,def.duration,"editorDuration");
    auto* dt=number(dialog,0.001,0.5,def.timeStep,"editorTimeStep");
    // M5.3: the warm-up before results are counted; 0 with no end clears the period.
    const auto period=def.evaluation.value_or(EvaluationPeriod{});
    auto* warmup=number(dialog,0,10000000,period.warmup,"editorWarmup");
    // M5.9: the cool-down after the demand ends; validation keeps it on the time grid.
    auto* cooldown=number(dialog,0,10000000,period.cooldown,"editorCooldown");
    form->addRow(text("editorDuration"),duration);form->addRow(text("editorTimeStep"),dt);form->addRow(text("editorWarmup"),warmup);
    form->addRow(text("editorCooldown"),cooldown);
    // S1.1 (STUDY_PERIODS §4): the clock time of run time 0; it places every study period.
    auto* clock=new QTimeEdit(QTime(0,0).addSecs(static_cast<int>(def.clockStart)%86400),&dialog);clock->setObjectName("editorClockStart");
    clock->setDisplayFormat("HH:mm:ss");form->addRow(text("editorClockStart"),clock);
    const QTime clockShown=clock->time();
    // INPUT_STREAMS §3 (D510): the run's random-number mapping, shown by its written values.
    auto* streams=new QComboBox(&dialog);streams->setObjectName("editorRandomStreams");
    streams->addItem(QStringLiteral("shared"),static_cast<int>(RandomStreams::shared));
    streams->addItem(QStringLiteral("perInput"),static_cast<int>(RandomStreams::perInput));
    streams->setCurrentIndex(streams->findData(static_cast<int>(def.randomStreams)));form->addRow(text("editorRandomStreams"),streams);
    // M3.2.8a.1 (MERGE_CLAMPS §3, D251; JOIN_ANTICIPATION §5, D255; LINE_APPROACH §7, D258): the clamp rules; lineRest is always on (LINE_STOP §8, D677), labelled with their keys like the behaviour rows.
    const auto rule=[&](const char* key,const char* name,bool on){auto* box=new QCheckBox(QString::fromUtf8(key),&dialog);box->setObjectName(name);
        box->setChecked(on);form->addRow(box);return box;};
    auto* leaderTravel=rule("leaderTravel","editorLeaderTravel",def.clampRules.leaderTravel);
    auto* sideEntry=rule("sideEntryAtLine","editorSideEntryAtLine",def.clampRules.sideEntryAtLine);
    auto* redLineStop=rule("redLineStop","editorRedLineStop",def.clampRules.redLineStop);
    auto* joinAnticipation=rule("joinAnticipation","editorJoinAnticipation",def.clampRules.joinAnticipation);
    auto* standingStopFloor=rule("standingStopFloor","editorStandingStopFloor",def.clampRules.standingStopFloor);
    // S2.4 (MACRO_NETWORK §7, D277): the Macro target gap in % and the iteration cap; defaults write nothing.
    const auto macro=def.macroSettings.value_or(kMacroDefaults);
    auto* gap=number(dialog,0.0001,99,macro.targetGap*100,"editorMacroTargetGap");gap->setDecimals(4);setFormNumber(gap,macro.targetGap*100);
    auto* cap=new QSpinBox(&dialog);cap->setObjectName("editorMacroMaxIterations");cap->setRange(1,100000);cap->setValue(macro.maxIterations);
    form->addRow(text("editorMacroTargetGap"),gap);form->addRow(text("editorMacroMaxIterations"),cap);
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);form->addRow(buttons);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    validateDialog(dialog,buttons,[&]{commitChange("editorRunSettings",[&](auto& d){
        const MacroSettings chosen{formNumber(gap)==macro.targetGap*100?macro.targetGap:formNumber(gap)/100,cap->value()};
        if(!(chosen==macro))changeMacroSettings(d,chosen==kMacroDefaults?std::nullopt:std::optional(chosen));
        changeRunSettings(d,formNumber(duration),formNumber(dt));
        changeEvaluationPeriod(d,formNumber(warmup),period.end,formNumber(cooldown));
        if(clock->time()!=clockShown)demand(d).clockStart=QTime(0,0).secsTo(clock->time()); // untouched keeps a value past midnight
        changeRandomStreams(d,static_cast<RandomStreams>(streams->currentData().toInt()));
        changeClampRules(d,{leaderTravel->isChecked(),sideEntry->isChecked(),redLineStop->isChecked(),joinAnticipation->isChecked(),standingStopFloor->isChecked(),def.clampRules.lineRest});});},[this](const char* key){return text(key);});
    dialog.exec();
}
// What a head shows, in words (signal_head_editor.hpp).
QString EditorWindow::signalLabel(const std::string& controllerId,int groupNumber,const std::string& programId) const {
    return multra::signalLabel(history_.document(),[this](const char* key){return text(key);},controllerId,groupNumber,programId);
}
}
