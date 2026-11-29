#include "controllers_panel.hpp"
#include "form_values.hpp"
#include "table_layout.hpp"
#include "../commands/demand_commands.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QComboBox>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>

// D699: the Signal controllers tab, moved off EditorWindow (editor_demand.cpp; the legacy program dialog
// was in editor_control.cpp) behind ObjectTabContext. Its behaviour is unchanged.
namespace multra {
namespace {
QDoubleSpinBox* number(QDialog& dialog,double min,double max,double value,const char* name) {
    auto* field=new QDoubleSpinBox(&dialog);field->setObjectName(name);field->setDecimals(3);
    field->setRange(min,max);setFormNumber(field,value);return field;
}
}
ControllersPanel::ControllersPanel(QWidget* parent, ObjectTabContext context, std::function<void(const std::string&)> remove)
    : ObjectTabPanel(parent, std::move(context)), remove_(std::move(remove)) {
    followCanvasClear(); // as before: a cleared canvas selection clears the controller row
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(this); layout->addWidget(bar);
    tab_.table = new QTableWidget(0, 3, this); tab_.table->setObjectName("editorProgramTable");
    tab_.table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    tab_.table->setSelectionBehavior(QAbstractItemView::SelectRows);
    tab_.table->setSelectionMode(QAbstractItemView::SingleSelection);
    tab_.table->horizontalHeader()->setStretchLastSection(true); tab_.table->verticalHeader()->hide();
    layout->addWidget(tab_.table);
    bar->addAction(action("editorAddController", [this] { edit({}); }));
    bar->addAction(action("editorEditController", [this] { const auto id = selected(); if (!id.empty()) edit(id); }));
    bar->addAction(action("editorDeleteController", [this] { const auto id = selected(); if (!id.empty()) remove_(id); }));
    connect(tab_.table, &QTableWidget::cellDoubleClicked, this, [this](int, int) { edit(selected()); });
}
void ControllersPanel::translate() {
    tab_.table->setHorizontalHeaderLabels({text("editorColumnId"), text("editorColumnName"), text("editorControllerTiming")});
}
std::string ControllersPanel::selected() const {
    const auto* cell = tab_.table->item(tab_.table->currentRow(), 0);
    return cell && !tab_.table->selectedItems().isEmpty() ? cell->data(Qt::UserRole).toString().toStdString() : std::string{};
}
void ControllersPanel::edit(const std::string& id) {
    const auto& def = context_.document().definition;
    if (!id.empty() && def && std::any_of(def->signalPrograms.begin(), def->signalPrograms.end(), [&](const auto& p) { return p.id == id; }))
        editProgram(id);
    else editController(id);
}
void ControllersPanel::refresh() {
    const QSignalBlocker block(tab_.table);
    const auto keep = selected();
    tab_.table->setRowCount(0);
    const auto put = [this](const QStringList& values, const std::string& id) {
        const int n = tab_.table->rowCount(); tab_.table->insertRow(n);
        for (int c = 0; c < values.size(); ++c) {
            auto* cell = new QTableWidgetItem(values[c]); cell->setData(Qt::UserRole, QString::fromStdString(id));
            if (c == 0 || c == 2) editorDesign::setNumericText(cell, c == 2);
            tab_.table->setItem(n, c, cell);
        }
    };
    if (const auto& def = context_.document().definition) {
        for (const auto& c : def->signalControllers)
            put({QString::fromStdString(c.id), QString::fromStdString(c.name),
                 text("editorControllerSummary").arg(c.cycle).arg(c.offset).arg(static_cast<int>(c.groups.size()))}, c.id);
        for (const auto& p : def->signalPrograms) {
            double cycle = 0; for (const auto& f : p.phases) cycle += f.duration;
            put({QString::fromStdString(p.id), text("editorLegacyProgram").arg(QString::fromStdString(p.id)),
                 text("editorControllerSummary").arg(cycle).arg(p.offset).arg(1)}, p.id);
        }
    }
    selectRow(keep);
    fitTableColumns(tab_.table);
}
void ControllersPanel::editProgram(const std::string& id) {
    SignalProgram value{id,0,{{30,SignalColor::red},{30,SignalColor::green},{3,SignalColor::amber}}};
    if(context_.document().definition)for(const auto& p:context_.document().definition->signalPrograms)if(p.id==id)value=p;
    FormDialog dialog(this);dialog.setObjectName("editorProgramDialog");dialog.setWindowTitle(text("editorEditProgram"));
    auto* layout=new QVBoxLayout(&dialog);layout->setContentsMargins(editorDesign::space3,editorDesign::space3,editorDesign::space3,editorDesign::space3);layout->setSpacing(editorDesign::space2);
    auto* form=new QFormLayout;form->setContentsMargins(0,0,0,0);form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);layout->addLayout(form);
    auto* offset=number(dialog,-10000000,10000000,value.offset,"editorProgramOffset");form->addRow(text("editorProgramOffset"),offset);
    auto* phases=new QTableWidget(0,2,&dialog);phases->setObjectName("editorPhases");
    phases->setHorizontalHeaderLabels({text("editorPhaseDuration"),text("editorPhaseColor")});
    phases->horizontalHeader()->setStretchLastSection(true);layout->addWidget(phases);
    const auto append=[&](SignalPhase phase){
        const int row=phases->rowCount();phases->insertRow(row);
        phases->setCellWidget(row,0,number(dialog,0.001,10000000,phase.duration,"editorPhaseDuration"));
        auto* color=new QComboBox(phases);color->addItem(text("editorRed"),static_cast<int>(SignalColor::red));
        color->addItem(text("editorAmber"),static_cast<int>(SignalColor::amber));color->addItem(text("editorGreen"),static_cast<int>(SignalColor::green));
        color->setCurrentIndex(color->findData(static_cast<int>(phase.color)));phases->setCellWidget(row,1,color);
    };
    for(const auto& phase:value.phases)append(phase);
    auto* add=new QPushButton(text("editorAddPhase"),&dialog);layout->addWidget(add);
    connect(add,&QPushButton::clicked,&dialog,[&]{append({10,SignalColor::red});});
    auto* remove=new QPushButton(text("editorRemoveLast"),&dialog);layout->addWidget(remove);
    connect(remove,&QPushButton::clicked,&dialog,[&]{if(phases->rowCount())phases->removeRow(phases->rowCount()-1);});
    auto* buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    std::string created;
    validateDialog(dialog,buttons,[&]{
        auto candidate=value;candidate.offset=formNumber(offset);candidate.phases.clear();
        for(int row=0;row<phases->rowCount();++row)candidate.phases.push_back({
            formNumber(qobject_cast<QDoubleSpinBox*>(phases->cellWidget(row,0))),
            static_cast<SignalColor>(qobject_cast<QComboBox*>(phases->cellWidget(row,1))->currentData().toInt())});
        context_.commitChange("editorEditProgram",[&](auto& d){created=putProgram(d,candidate);});
    },[this](const char* key){return text(key);});
    if(dialog.exec()==QDialog::Accepted){context_.show(this);selectRow(created);}
}
}
