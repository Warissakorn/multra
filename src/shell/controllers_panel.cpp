#include "controllers_panel.hpp"
#include "table_paste.hpp"
#include "row_table.hpp"
#include "form_values.hpp"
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
ControllersPanel::ControllersPanel(QWidget* parent, ObjectTabContext context) : ObjectTabPanel(parent, std::move(context)) {
    followCanvasClear(); // as before: a cleared canvas selection clears the controller row
    auto* layout = new QVBoxLayout(this);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(this); layout->addWidget(bar);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<SignalController>& {
        static const std::vector<SignalController> none; return d.definition ? d.definition->signalControllers : none; };
    ObjectTableModel model{
        {{"id", "editorColumnId", CellKind::id, {}, {}},
         {"name", "editorColumnName", CellKind::text, fieldEdit<SignalController>(objects, [](auto& d, SignalController x) { putSignalController(d, std::move(x)); }, [](auto& x, const auto& v) { x.name = v.toStdString(); }), "editorEditController"},
         {"timing", "editorControllerTiming", CellKind::number, {}, {}}},
        [objects](const ProjectDocument& d) { return objects(d).size() + (d.definition ? d.definition->signalPrograms.size() : 0); }, [this](const ProjectDocument&) { return tableRows(); }};
    layout->addWidget(objectTable("editorProgramTable", std::move(model)));
    bar->addAction(action("editorAddController", [this] { edit({}); }));
    bar->addAction(editAction("editorEditController", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEachAsked("editorDeleteController", [](auto& d, const auto& id) { // the rows hold legacy programs too
        const auto& controllers = demand(d).signalControllers;
        if (std::any_of(controllers.begin(), controllers.end(), [&](const auto& c) { return c.id == id; })) deleteSignalController(d, id);
        else deleteProgram(d, id);
    }));
}
void ControllersPanel::translate() {
    objects_->translate();
}
void ControllersPanel::edit(const std::string& id) {
    const auto& def = context_.document().definition;
    if (!id.empty() && def && std::any_of(def->signalPrograms.begin(), def->signalPrograms.end(), [&](const auto& p) { return p.id == id; }))
        editProgram(id);
    else editController(id);
}
std::vector<TableRow> ControllersPanel::tableRows() const {
    std::vector<TableRow> shown;
    if (const auto& def = context_.document().definition) {
        for (const auto& c : def->signalControllers)
            shown.push_back({c.id, {QString::fromStdString(c.id), QString::fromStdString(c.name), c.actuated
                 ? text("editorControllerActuated").arg(static_cast<int>(c.groups.size()))
                 : text("editorControllerSummary").arg(c.cycle).arg(c.offset).arg(static_cast<int>(c.groups.size()))}});
        for (const auto& p : def->signalPrograms) {
            double cycle = 0; for (const auto& f : p.phases) cycle += f.duration;
            shown.push_back({p.id, {QString::fromStdString(p.id), text("editorLegacyProgram").arg(QString::fromStdString(p.id)),
                 text("editorControllerSummary").arg(cycle).arg(p.offset).arg(1)}});
        }
    }
    return shown;
}
void ControllersPanel::refresh() {
    refreshObjects();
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
    auto* remove=new QPushButton(text("editorJunctionRemovePhase"),&dialog);layout->addWidget(remove);
    removeRowsOn(remove,phases);pasteAddsRows(phases,add);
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
