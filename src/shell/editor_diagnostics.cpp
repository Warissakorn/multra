#include "editor_window.hpp"
#include "row_table.hpp"
#include "object_docks.hpp"
#include "nodes_panel.hpp"
#include "conflicts_panel.hpp"
#include "table_grid.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../project/macro_run.hpp"
#include "../model/network/right_of_way.hpp"
#include "../model/network/turn_on_red.hpp"
#include "../model/demand/signal_control.hpp"
#include <set>
#include <QComboBox>
#include <QToolButton>
#include <QHBoxLayout>
#include <QVBoxLayout>
#include <QAction>
#include <QHeaderView>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>

namespace multra {
void EditorWindow::buildDiagnostics() {
    // S4.2 (D313, READINESS §3): the tab's page holds the level and period above the table.
    auto* page=new QWidget(objectDocks_->host("editorProblemTable")); auto* layout=new QVBoxLayout(page);
    layout->setContentsMargins(0,0,0,0); layout->setSpacing(editorDesign::space1);
    auto* row=new QHBoxLayout; layout->addLayout(row);
    readinessLevel_=new QComboBox(page); readinessLevel_->setObjectName("editorReadinessLevel");
    for (int level=0; level<3; ++level) readinessLevel_->addItem(QString(),level);
    readinessPeriod_=new QComboBox(page); readinessPeriod_->setObjectName("editorReadinessPeriod");
    row->addWidget(readinessLevel_); row->addWidget(readinessPeriod_,1);
    auto* fill=new QToolButton(page); fill->setDefaultAction(action("editorFillDefaults",{},[this]{ fillDefaultsDialog(); })); // S4.3
    row->addWidget(fill);
    problemTable_=makeRowTable(page,"editorProblemTable",4);
    layout->addWidget(problemTable_);
    // The message earns the space here; the index path is a precise locator, not prose.
    problemTable_->horizontalHeader()->setStretchLastSection(false);
    problemTable_->horizontalHeader()->setSectionResizeMode(1,QHeaderView::Stretch);
    problemTable_->setWordWrap(false);
    objectDocks_->add(page,"editorProblemTable");
    // Selecting a row is the jump. refreshDiagnostics rebuilds under a QSignalBlocker, so a
    // jump that re-renders the list cannot come back round as a second jump.
    connect(problemTable_,&QTableWidget::itemSelectionChanged,this,[this]{
        if (const int row=selectedRow(problemTable_);row>=0) jumpTo(row);
    });
    // On demand, never on every refresh: compiling the document per mouse-up would be wasteful,
    // and a verdict that reappears on its own reads as a claim the editor has not re-earned.
    action("editorRecheck",{},[this]{ recheck(); showObjectPage(objectPage("editorProblemTable")); });
    // Choosing a level or period is asking for that check.
    connect(readinessLevel_,&QComboBox::activated,this,[this]{ recheck(); });
    connect(readinessPeriod_,&QComboBox::activated,this,[this]{ recheck(); });
}
void EditorWindow::recheck() {
    const auto sources=studyAreaSources(); // S5.5a (D331)
    const auto level=static_cast<ReadinessLevel>(readinessLevel_->currentData().toInt());
    if (level==ReadinessLevel::micro) {
        diagnostics_=runDiagnostics(history_.document(),data_,&sources);
        // D499: one advisory per place where two roads cross and nobody has authored an area. Such a
        // crossing is passive (M3.2.4c): it compiles to nothing and vehicles pass through each other.
        // Here, on demand, not in runDiagnostics: the CLI's and readiness's rows stay as they are.
        const auto& n=history_.document().network;
        const auto automatic=automaticConflicts(n);
        std::set<std::string> passive;
        for (const auto& a : automatic) if (a.kind==ConflictKind::crossing) passive.insert(a.key);
        for (const auto& g : conflictGroups(n,automatic))
            if (std::any_of(g.automaticKeys.begin(),g.automaticKeys.end(),[&](const auto& key){ return passive.contains(key); }))
                diagnostics_.push_back({"UNPROTECTED_CROSSING",g.key,g.firstOwner+" \u00d7 "+g.secondOwner,g.firstOwner,DiagnosticSeverity::advisory});
        // D791: an authored area shorter than the automatic minimum on both paths is kept, and named.
        for (const auto& area : n.rightOfWay.conflictAreas)
            if (area.kind==ConflictKind::crossing && belowConflictMinimum(area.first.exitStation-area.first.entryStation,area.second.exitStation-area.second.entryStation))
                diagnostics_.push_back({"CONFLICT_BELOW_MINIMUM",area.id,area.name.empty()?area.id:area.name,{},DiagnosticSeverity::advisory});
        // SIGNAL_RINGS §4.2: two phases that may be green together though their traffic meets.
        if (const auto& def=history_.document().definition) for (const auto& c : def->signalControllers) for (const auto& [a,b] : crossingPhases(n,c,n.signalHeads))
            diagnostics_.push_back({"SIGNAL_PHASES_CROSS",c.id,(c.name.empty()?c.id:c.name)+": "+std::to_string(a)+" + "+std::to_string(b),c.id,DiagnosticSeverity::advisory});
        // PERMITTED_TURNS §4 (D869): a turn with a second phase that nothing makes give way to traffic green with it.
        if (const auto& def=history_.document().definition) for (const auto& h : n.signalHeads)
            if (const auto crossings=unyieldedCrossings(n,def->signalControllers,h); !crossings.empty())
                diagnostics_.push_back({"PERMITTED_TURN_CROSSES",h.id,(h.name.empty()?h.id:h.name)+" \u00d7 "+crossings.front().otherHeadId,h.id,DiagnosticSeverity::advisory});
        // TURN_ON_RED §2 (D905): allowed on red, but no turn to the kerb side leaves past the head.
        for (const auto& h : n.signalHeads) if (h.turnOnRed>0 && kerbTurns(n,h).empty())
            diagnostics_.push_back({"TURN_ON_RED_NO_TURN",h.id,h.name.empty()?h.id:h.name,h.id,DiagnosticSeverity::advisory});
    } else diagnostics_.clear();
    readiness_.clear();
    for (auto& r : readiness(history_.document(),data_,level,readinessPeriod_->currentData().toString().toStdString(),&sources))
        if (level!=ReadinessLevel::micro || r.code.rfind("SEAM_",0)==0 || r.code=="MICRO_GENERATED_IN_AREA") // Micro's others are diagnostics_
            readiness_.push_back(std::move(r));
    diagnosticRevision_=history_.revision(); readinessChecked_=true;
    refreshDiagnostics();
}
void EditorWindow::refreshDiagnostics() {
    for (int level=0; level<3; ++level)
        readinessLevel_->setItemText(level,text(level==0?"editorSeamMicro":level==1?"editorSeamMeso":"editorSeamMacro"));
    // Macro's periods, kept in step with the document; the choice survives a refresh.
    {
        const QSignalBlocker block(readinessPeriod_);
        const auto keep=readinessPeriod_->currentData().toString();
        readinessPeriod_->clear();
        for (const auto& p : macroPeriods(history_.document())) {
            const auto name=QString::fromStdString(macroPeriodName(p));
            readinessPeriod_->addItem(name,name);
        }
        readinessPeriod_->setCurrentIndex(std::max(0,readinessPeriod_->findData(keep)));
        readinessPeriod_->setVisible(readinessLevel_->currentData().toInt()==2);
    }
    // Runtime findings are only true of the revision they were computed on: an edit since the last
    // check leaves one note saying so, not a list that claims to be current (RS4).
    const bool stale=history_.revision()!=diagnosticRevision_;
    if (stale) { diagnostics_.clear(); readiness_.clear(); }
    const QSignalBlocker block(problemTable_);
    std::vector<Diagnostic> rows=rejected_;
    if (stale && readinessChecked_) rows.push_back({"editorReadinessStale",{},{},{},DiagnosticSeverity::advisory});
    for (const auto& row : diagnostics_) rows.push_back(row);
    // Readiness rows; a refusal shows as Micro's runtime rows do, a seam warning as a warning.
    std::vector<QString> severities(rows.size()), messages(rows.size());
    for (const auto& r : readiness_) {
        auto message=text(r.code); // S5.5b (D332): MICRO_GENERATED_IN_AREA's counts by kind
        for (const auto count : r.counts) message=message.arg(count);
        messages.push_back(r.counts.empty()?QString():message);
        rows.push_back({r.code,r.path,r.objectId,r.selectId,r.severity==ReadinessSeverity::advisory?DiagnosticSeverity::advisory:DiagnosticSeverity::runtime});
        severities.push_back(text(r.severity==ReadinessSeverity::refusal?"editorRefusalSeverity":r.severity==ReadinessSeverity::warning?"editorSeamWarning":"editorAdvisorySeverity"));
    }
    problemTable_->setRowCount(static_cast<int>(rows.size()));
    setEmptyNote(problemTable_,rows.empty()?text("editorNoProblems"):QString()); // D863: not a row, which reads as a problem
    if (rows.empty()) { for (const int column : {0,2,3}) problemTable_->resizeColumnToContents(column); return; }
    for (int row=0; row<static_cast<int>(rows.size()); ++row) {
        const auto& item=rows[static_cast<std::size_t>(row)];
        const auto& message=messages[static_cast<std::size_t>(row)];
        const auto translated=message.isEmpty()?text(item.code):message;
        const auto severity=static_cast<std::size_t>(row)<severities.size()&&!severities[static_cast<std::size_t>(row)].isEmpty()
            ? severities[static_cast<std::size_t>(row)]
            : text(item.severity==DiagnosticSeverity::draft?"editorDraftSeverity":
                   item.severity==DiagnosticSeverity::advisory?"editorAdvisorySeverity":"editorRuntimeSeverity");
        const QStringList values{
            item.code=="editorReadinessStale"?QString():severity,
            translated.isEmpty()?QString::fromStdString(item.code):translated,
            QString::fromStdString(item.objectId),
            QString::fromStdString(item.path)};
        for (int column=0; column<4; ++column) {
            auto* cell=new QTableWidgetItem(values[column]);
            if(column==2||column==3)editorDesign::setNumericText(cell);
            cell->setData(Qt::UserRole,QString::fromStdString(item.selectId));
            cell->setData(Qt::UserRole+1,QString::fromStdString(item.objectId));
            if (item.selectId.empty()) cell->setToolTip(text("EDIT_UNKNOWN_OBJECT"));
            problemTable_->setItem(row,column,cell);
        }
    }
    for (const int column : {0,2,3}) problemTable_->resizeColumnToContents(column);
}
void EditorWindow::jumpTo(int row) {
    const auto* cell=problemTable_->item(row,0);
    if (!cell) return;
    const auto id=cell->data(Qt::UserRole).toString().toStdString();
    if (id.empty()) {
        const auto object=cell->data(Qt::UserRole+1).toString().toStdString();
        // S5.5b (D332): a Node's row selects it on the Nodes tab, which lights it (D288).
        if (nodes_->selectRow(object)) return;
        if (!conflicts_->select(object)) selectDemand(object); // M3.2.4: authored controls have a tab
        return;
    }
    canvas_->select(id);
    canvas_->frame(id);
}
}
