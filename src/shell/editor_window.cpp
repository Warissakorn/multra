#include "recent_files.hpp"
#include "table_paste.hpp"
#include "confirm.hpp"
#include "editor_interaction.hpp"
#include "form_values.hpp"
#include "presentation.hpp"
#include "automation_server.hpp"
#include "editor_window.hpp"
#include "object_docks.hpp"
#include "network_tables.hpp"
#include "signal_head_editor.hpp"
#include "connector_panel.hpp"
#include "link_panel.hpp"
#include "background_panel.hpp"
#include "selection_summary.hpp"
#include "appearance_panel.hpp"
#include "road_behaviour_panel.hpp"
#include "nodes_panel.hpp"
#include "conflicts_panel.hpp"
#include "study_periods_panel.hpp"
#include "modes_panel.hpp"
#include "od_panel.hpp"
#include "speed_decisions_panel.hpp"
#include "speed_areas_panel.hpp"
#include "counters_panel.hpp"
#include "controllers_panel.hpp"
#include "decisions_panel.hpp"
#include "detectors_panel.hpp"
#include "inputs_panel.hpp"
#include "routes_panel.hpp"
#include "signal_status_panel.hpp"
#include "../commands/detector_commands.hpp"
#include "sections_panel.hpp"
#include "link_types_panel.hpp"
#include "zones_panel.hpp"
#include "cross_sections_panel.hpp"
#include "street_segments_panel.hpp"
#include "editor_automation_state.hpp"
#include "editor_recovery_state.hpp"
#include "editor_run_state.hpp"
#include "editor_batch_state.hpp"
#include "message_label.hpp"
#include "macro_panel.hpp"
#include "meso_panel.hpp"
#include "behaviour_lab_window.hpp"
#include "../editor/path.hpp"
#include "editor_style.hpp"
#include "vehicle_color_dialog.hpp"
#include "../project/evaluation_period.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <set>
#include <QApplication>
#include <QMenu>
#include <QAction>
#include <QComboBox>
#include <QDockWidget>
#include <QFile>
#include <QFontDatabase>
#include <QJsonDocument>
#include <QLabel>
#include <QLineEdit>
#include <QLocale>
#include <QLockFile>
#include <QSpinBox>
#include <QDoubleSpinBox>
#include <QFont>
#include <QSignalBlocker>
#include <QStatusBar>
#include <QHeaderView>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <QFileDialog>
#include <QAbstractButton>
#include <QStyle>
#include <cmath>

namespace multra {
EditorWindow::EditorWindow(const std::filesystem::path& data,const QString& language,QWidget* parent,bool deferRecovery) : QMainWindow(parent), data_(data), deferRecovery_(deferRecovery) {
    batchSession_=std::make_unique<BatchSession>();runSession_=std::make_unique<RunSession>();recoverySession_=std::make_unique<RecoverySession>();automationHost_=std::make_unique<AutomationHost>();
    // D717: the batch worker posts back to this window's thread; a post outlived by the window is dropped.
    batches_=std::make_unique<SeedBatches>([this](std::function<void()> f){QMetaObject::invokeMethod(this,std::move(f),Qt::QueuedConnection);},
        [this]{refreshBatch();},[this](const std::string& error){if(!error.empty())showError(std::runtime_error(error));refreshRun();});
    // Numbers are data a user reads back into the project file, so every widget shows Latin
    // digits whatever the system locale. setLocale as well as setDefault: the QMainWindow base has
    // already resolved the system locale, and every child and dialog inherits the window's.
    QLocale::setDefault(QLocale::c());setLocale(QLocale::c());
    setObjectName("networkEditor");displayCatalog_=loadDisplayCatalog(data);
    loadVehicleColorPreferences(displayCatalog_);
    setFont(loadEditorFont(data));
    for(const auto* code:{"en","th"}) {
        QFile f(displayPath(data/"locales"/(std::string(code)+".json")));
        if(!f.open(QIODevice::ReadOnly)) throw std::runtime_error("Cannot load locale");
        locales_[code]=QJsonDocument::fromJson(f.readAll()).object();
    }
    setPasteTexts(this,[this](const std::string& key){return text(key);});
    language_=new QComboBox(this); language_->setObjectName("editorLanguage");
    language_->addItem(locales_.at("en").value("english").toString(),"en");
    language_->addItem(locales_.at("en").value("thai").toString(),"th"); language_->setCurrentIndex(language=="th"?1:0);
    applyEditorStyle(this);
    setAnimated(false); // Docks and toolbars snap into place; the editor has no motion (D81).
    auto* central=new QWidget(this); auto* layout=new QVBoxLayout(central);
    layout->setContentsMargins(editorDesign::space1,0,editorDesign::space1,editorDesign::space1);
    layout->setSpacing(2);
    auto* scope=new ElidedLabel(central); scope->setObjectName("editorScope"); texts_["editorScopeCompact"]=scope;
    canvas_=new EditorCanvas(central);canvas_->setDisplayCatalog(displayCatalog_); layout->addWidget(canvas_,1);
    error_=new MessageLabel(central); error_->setObjectName("editorError"); // D429: one row, closable
    layout->addWidget(error_);
    // D431: the canvas, with its status and message lines, is a dock like the other panels, so it
    // can move to any side or float onto another screen. It cannot close. The central widget is a
    // hidden placeholder, so the docks share the whole window.
    canvasHost_=central;central->setObjectName("editorCanvasHost");
    auto* canvasDock=new QDockWidget(this);canvasDock->setObjectName("editorCanvasDock");texts_["editorCanvas"]=canvasDock;
    canvasDock->setFeatures(QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable);canvasDock->setWidget(central);
    canvasDock->setTitleBarWidget(scope); // the validation marker is its title bar: drag it to move, double-click to float
    auto* placeholder=new QWidget(this);placeholder->setObjectName("editorCentralPlaceholder");setCentralWidget(placeholder);placeholder->hide();
    setDockNestingEnabled(true);addDockWidget(Qt::LeftDockWidgetArea,canvasDock);
    auto* files=addToolBar(QString());texts_["editorFiles"]=files; files->setObjectName("editorFiles");
    files->addAction(action("editorNew",QKeySequence::New,[this]{ if(confirmDiscard())newFile(); }));
    files->addAction(action("editorOpen",QKeySequence::Open,[this]{
        if(!confirmDiscard()) return;
        const auto file=QFileDialog::getOpenFileName(this,text("editorOpen"),{},text("editorFilter"));
        if(!file.isEmpty()) try{openFile(file);rememberRecentFile(file);}catch(const std::exception& e){showError(e);}
    }));
    files->addAction(action("editorSave",QKeySequence::Save,[this]{saveDialog();}));
    action("editorSaveAs",QKeySequence::SaveAs,[this]{saveDialog(true);});
    files->addSeparator();
    files->addAction(action("editorUndo",QKeySequence::Undo,[this]{clearRun();history_.undo();error_->clear();rejected_.clear();refresh();}));
    files->addAction(action("editorRedo",QKeySequence::Redo,[this]{clearRun();history_.redo();error_->clear();rejected_.clear();refresh();}));
    buildHistory();
    auto* tools=addToolBar(QString());texts_["editorTools"]=tools; tools->setObjectName("editorTools");
    tool_=new QComboBox(this); tool_->setObjectName("editorTool");
    for(int i=0;i<17;++i) tool_->addItem("",i);
    tool_->hide();
    tools->addAction(action("editorFit",QKeySequence(Qt::Key_F),[this]{canvas_->fitNetwork();}));
    tools->addAction(action("editorRotate",QKeySequence(Qt::CTRL|Qt::SHIFT|Qt::Key_R),[this]{rotateSelection();}));
    action("editorDeleteVertex",{},[this]{canvas_->removeVertex();});
    action("editorDeleteLink",{},[this]{
        const auto id=canvas_->selected(); if(id.empty()) return;
        if(confirmed("editorDeleteLink",text("editorDeleteWarning")))execute("editorDeleteLink",[&](auto& d){deleteLink(d,id);});
    });
    auto* snap=action("editorSnap",{},[this]{canvas_->snap=actions_.at("editorSnap")->isChecked();});
    snap->setCheckable(true); snap->setChecked(false); tools->addAction(snap); // D428: off by default
    grid_=new QDoubleSpinBox(this); grid_->setRange(0.1,100); grid_->setValue(1); grid_->setSuffix(" m"); grid_->setObjectName("editorGrid");grid_->setMaximumWidth(86); tools->addWidget(grid_);
    coordinates_=new ReflowLabel(this);coordinates_->setObjectName("editorCoordinates");
    coordinates_->setProperty("numeric",true);coordinates_->setFont(editorDesign::numericFont());
    statusBar()->addPermanentWidget(coordinates_);
    buildInspector();
    tools->addSeparator();tools->addAction(action("editorDeleteSelected",{},[this]{deleteSelected();})); // destructive, trailing
    buildObjectTables();
    connect(language_,&QComboBox::currentIndexChanged,this,[this]{translate();});
    connect(tool_,&QComboBox::currentIndexChanged,this,[this](int index){
        canvas_->setTool(static_cast<EditorCanvas::Tool>(index));
        showProperties();
        if (index==9 || index==15) showConflicts(); // the tool edits what that tab lists
        else if (index==16) showObjectPage(detectors_);
        else if (index==10) showObjectPage(counters_);
        else if (index==11) showObjectPage(sections_);
        else if (index==12) showObjectPage(zones_); // M8.6a
        else if (index==13) showNodes(); // S0.1
        else if (index==14) showObjectPage(streetSegments_); // S3.3b
    });
    connect(grid_,&QDoubleSpinBox::valueChanged,this,[this](double n){canvas_->grid=n;canvas_->redraw();});
    canvas_->hooks.selectionChanged=[this]{refresh(false);};
    canvas_->hooks.cursorMoved=[this](Point p){coordinates_->setText(QString("x %1 m   y %2 m").arg(editorDesign::formatValue(p.x,2),9).arg(editorDesign::formatValue(p.y,2),9));};
    canvas_->hooks.createLink=[this](const auto& points){
        std::string created; if(execute("editorDraw",[&](auto& d){created=addLink(d,points,linkPanel_->laneCount(),linkPanel_->defaultWidth());
            changeAppearance(d,created,appearance_->level(),appearance_->displayType());})) canvas_->select(created);
    };
    canvas_->hooks.editGeometry=[this](const auto& id,const auto& points){
        const bool connector=canvas_->selectedConnector()!=nullptr;
        executeMove("editorGeometry",[&](auto& d){
            if (connector) changeConnectorGeometry(d,id,points); else changeGeometry(d,id,points);
        });
    };
    canvas_->hooks.createConnector=[this](const auto& from,const auto& to){connectorPanel_->create(from,to);};
    canvas_->hooks.moveConnectorEndpoint=[this](bool leading,LaneReference ref){
        const auto* connector=canvas_->selectedConnector();if(!connector)return;
        const auto id=connector->id;
        const LaneReference from=leading?ref:connector->from, to=leading?connector->to:ref;
        execute("editorMoveConnectorEnd",[&](auto& d){changeConnectorEndpoints(d,id,from,to);});
    };
    canvas_->hooks.connectorSourcePicked=[this](const auto& lane){connectorPanel_->pickSource(lane);};
    canvas_->hooks.connectorDraftChanged=[this]{connectorPanel_->updateHint();};
    canvas_->hooks.splitAt=[this](const auto& id,double distance){
        std::string created; if(execute("editorSplit",[&](auto& d){created=splitLink(d,id,distance);})) canvas_->select(created);
    };
    canvas_->hooks.deleteRequested=[this]{deleteSelected();};
    canvas_->hooks.createLinkGesture=[this](const auto& points){createLinkDialog(points);};
    canvas_->hooks.createRangeGesture=[this](auto from,auto to,const auto& points){createRangeDialog(from,to,points);};
    canvas_->hooks.resizeRangeRequested=[this](int from,int to,bool leading){
        execute("editorApplyConnector",[&](auto& d){changeConnectorRange(d,canvas_->selected(),from,to,leading,true);});
    };
    canvas_->hooks.resizeLinkRequested=[this](int count,bool leading){
        execute("editorApplyLanes",[&](auto& d){resizeLinkLanes(d,canvas_->selected(),count,leading);});
    };
    canvas_->hooks.creationRejected=[this]{showError(std::invalid_argument("EDIT_CREATION_TARGET"));};
    canvas_->hooks.duplicateRequested=[this](Point delta){
        const auto ids=canvas_->selection();if(ids.empty())return;
        std::vector<std::string> copied;
        if(execute("editorDuplicate",[&](auto& d){copied=duplicateObjects(d,ids,delta);}))canvas_->setSelection(copied);
    };
    canvas_->hooks.translateRequested=[this](Point delta){
        const auto ids=canvas_->selection();if(ids.empty())return;
        executeMove("editorMove",[&](auto& d){translateObjects(d,ids,delta);});
    };
    canvas_->hooks.rotateRequested=[this](Point pivot,double degrees){
        const auto ids=canvas_->selection();
        executeMove("editorRotate",[&](auto& d){rotateObjects(d,ids,pivot,degrees);});
    };
    canvas_->hooks.headPlaced=[this](const HeadPlacement& placed){heads_->edit({},placed);};
    canvas_->hooks.headMoved=[this](const std::string& id,double station){
        execute("editorMoveHead",[&](auto& d){moveSignalHead(d,id,station);});
    };
    canvas_->hooks.detectorPlaced=[this](const NetworkDetector& d){detectors_->place(d);};
    canvas_->hooks.detectorChanged=[this](const std::string& id,double position,double length){
        execute("editorMoveDetector",[&](auto& d){for(auto x:d.network.detectors)if(x.id==id){x.position=position;x.length=length;putDetector(d,x);break;}});
    };
    canvas_->hooks.measured=[this](Point a,Point b,bool calibration){measure(a,b,calibration);};
    buildDemandTables(); buildRouting(); buildRunControls(); buildBehaviourLab(); buildResults(); buildDetectors(); buildConflicts(); counters_=new CountersPanel(objectDocks_->host("editorCounterTable"),objectTabContext());objectDocks_->add(counters_,"editorCounterTable"); canvas_->hooks.counterDraftCommitted=[this](std::vector<MeasurementLine> lines){counters_->add(std::move(lines));}; sections_=new SectionsPanel(objectDocks_->host("editorSectionTable"),objectTabContext());objectDocks_->add(sections_,"editorSectionTable"); canvas_->hooks.sectionCommitted=[this](SectionLine start,SectionLine end){sections_->commitTool(start,end);}; speedDecisions_=new SpeedDecisionsPanel(objectDocks_->host("editorSpeedDecisionTable"),objectTabContext());objectDocks_->add(speedDecisions_,"editorSpeedDecisionTable"); speedAreas_=new SpeedAreasPanel(objectDocks_->host("editorReducedSpeedAreaTable"),objectTabContext());objectDocks_->add(speedAreas_,"editorReducedSpeedAreaTable"); zones_=new ZonesPanel(objectDocks_->host("editorZoneTable"),objectTabContext(),{[this](const std::string& id){editLot(id);},[this]{return selectedStreetSegment();}});objectDocks_->add(zones_,"editorZoneTable"); canvas_->hooks.zoneCommitted=[this](std::vector<Point> polygon){return zones_->commitTool(std::move(polygon));}; buildNodes(); od_=new OdPanel(objectDocks_->host("editorOdTable"),objectTabContext(),{[this]{return compositionChoices();},[this]{return periodChoices();},[this]{return modeChoices();}});objectDocks_->add(od_,"editorOdTable"); periods_=new StudyPeriodsPanel(objectDocks_->host("editorPeriodTable"),objectTabContext());objectDocks_->add(periods_,"editorPeriodTable"); modes_=new ModesPanel(objectDocks_->host("editorModeTable"),objectTabContext(),[this]{return compositionChoices();});objectDocks_->add(modes_,"editorModeTable"); linkTypes_=new LinkTypesPanel(objectDocks_->host("editorLinkTypeTable"),objectTabContext());objectDocks_->add(linkTypes_,"editorLinkTypeTable"); streetSegments_=new StreetSegmentsPanel(objectDocks_->host("editorStreetSegmentTable"),objectTabContext(),{[this]{return crossSectionRows();},[this]{return defaultCrossSection();},[this]{return defaultTemplateLabel();},[this]{return priorityDefaults();},[this]{findCrossingsDialog();},[this]{seamChecksDialog();},[this]{canvas_->redraw();},[this](std::string id,bool detached){canvas_->setHighlightedStreetSegment(std::move(id),detached);}});objectDocks_->add(streetSegments_,"editorStreetSegmentTable"); canvas_->hooks.streetSegmentPreview=[this](const std::vector<Point>& centreline){return streetSegments_->preview(centreline);}; canvas_->hooks.streetSegmentCommitted=[this](std::vector<Point> centreline){const int level=visibleLevel_&&visibleLevel_->currentData().isValid()?visibleLevel_->currentData().toInt():0;return streetSegments_->commitTool(std::move(centreline),level);}; crossSections_=new CrossSectionsPanel(objectDocks_->host("editorCrossSectionTable"),objectTabContext(),[this]{return crossSectionRows();});objectDocks_->add(crossSections_,"editorCrossSectionTable"); buildRecovery(); buildPalette();
    buildMapActions();resize(1440,900);buildWorkspace();
    history_.reset(newProjectDocument()); translate(); refresh();canvas_->centerOn(0,0);
}
QAction* EditorWindow::action(const std::string& key,const QKeySequence& shortcut,const std::function<void()>& run) {
    auto* a=new QAction(this); a->setObjectName(QString::fromStdString(key)); a->setShortcut(shortcut);
    actions_[key]=a; connect(a,&QAction::triggered,this,[run]{run();}); return a;
}
QString EditorWindow::text(const std::string& key) const { return locales_.at(language_->currentData().toString()).value(QString::fromStdString(key)).toString(); }
void EditorWindow::translate() {
    const auto restoreDraft=preserveFormDraft(findChild<QDockWidget*>("editorInspectorDock"));
    for(const auto& [key,a]:actions_) a->setText(text(key));
    refreshAutomationActions();
    for(const auto& [key,w]:texts_) {
        if(auto* label=qobject_cast<QLabel*>(w)) {
            auto title=text(key);const bool english=language_->currentData().toString()=="en";
            if(english&&label->property("editorEyebrow").toBool())title=title.toUpper();
            if(label->property("editorEyebrow").toBool()) {
                label->setProperty("englishLabels",english);label->style()->unpolish(label);label->style()->polish(label);
                auto groupFont=label->font();editorDesign::styleGroupLabel(groupFont,english);label->setFont(groupFont);
            }
            label->setText(title);
        }
        else if(auto* dock=qobject_cast<QDockWidget*>(w)) {
            const bool english=language_->currentData().toString()=="en";
            dock->setProperty("englishLabels",english);dock->style()->unpolish(dock);dock->style()->polish(dock);
            auto title=text(key);if(english)title=title.toUpper();dock->setWindowTitle(title);
        }
        else if(auto* bar=qobject_cast<QToolBar*>(w)) bar->setWindowTitle(text(key));
        else if(auto* menu=qobject_cast<QMenu*>(w)) menu->setTitle(text(key));
    }
    for(const auto& refreshValidation:validationRefresh_)refreshValidation();
    const char* modes[]={"editorSelect","editorDraw","editorSplit","editorMeasure","editorCalibrate","editorConnect","editorRouteTable","editorInputTable","editorSignalTable","editorConflictTool","editorCounterTool","editorSectionTool","editorZoneTool","editorNodeTool","editorStreetSegmentTool","editorStopLineTool","editorDetectorTool"};
    for(int i=0;i<17;++i) tool_->setItemText(i,text(modes[i]));
    appearance_->translate();
    translateObjectPages();retranslateTables();
    const bool english=language_->currentData().toString()=="en";
    for(auto* table:findChildren<QTableWidget*>()) {
        auto* header=table->horizontalHeader();header->setProperty("englishLabels",english);
        header->style()->unpolish(header);header->style()->polish(header);
        auto headerFont=header->font();editorDesign::styleGroupLabel(headerFont,english);header->setFont(headerFont);
        if(english)for(int column=0;column<table->columnCount();++column)
            if(auto* item=table->horizontalHeaderItem(column))item->setText(item->text().toUpper());
    }
    translateDemand(); translateResults(); translateConflicts(); counters_->translate(); detectors_->translate(); signalStatus_->translate(); sections_->translate(); speedDecisions_->translate(); speedAreas_->translate(); zones_->translate(); nodes_->translate(); od_->translate(); periods_->translate(); modes_->translate(); linkTypes_->translate(); streetSegments_->translate(); crossSections_->translate(); translatePalette(); refreshToolHint();
    if (lab_) lab_->retranslate();
    canvas_->setDemandLabels(text("editorInputRateUnit"),text("editorInputCanvasPeriods"));
    canvas_->setAccessibleName(text("editorTitle")); grid_->setAccessibleName(text("editorGrid"));
    language_->setAccessibleName(text("language"));
    // D463: the banner is one short line; the full limits are its tooltip and accessible description.
    texts_.at("editorScopeCompact")->setToolTip(text("editorScope"));texts_.at("editorScopeCompact")->setAccessibleDescription(text("editorScope"));
    error_->setMoreText(text("editorMessageMore"));error_->setCloseText(text("editorMessageClose"));
    buildMapTranslation();translatePresentationMenu(*this,[this](const char* key){return text(key);});error_->clear(); refresh();restoreDraft();
    for(const auto& validate:validationRefresh_)validate();
}
bool EditorWindow::commitChange(const std::string& name,const std::function<void(ProjectDocument&)>& change,bool generatedCommand) {
    const bool changed=history_.execute(name,change,generatedCommand);if(changed)clearRun();error_->clear();rejected_.clear();refresh();return changed;
}
bool EditorWindow::execute(const std::string& name,const std::function<void(ProjectDocument&)>& change,bool generatedCommand) {
    try {return commitChange(name,change,generatedCommand);}
    // Cleared first: each refused edit is said, also with the words the user just closed (D891).
    catch(const std::exception& e){error_->clear();showError(e);canvas_->setDocument(&history_.document());return false;}
}
// NETWORK_EDITOR_CONNECTORS: an edit that moves a road deletes the Connectors whose end it leaves off the carriageway.
// Which ones is said, with the way back (D888).
bool EditorWindow::executeMove(const std::string& name,const std::function<void(ProjectDocument&)>& change) {
    const auto before=history_.document().network.connectors;
    if(!execute(name,change))return false;
    std::set<std::string> kept;for(const auto& c:history_.document().network.connectors)kept.insert(c.id);
    QStringList dropped;for(const auto& c:before)if(!kept.contains(c.id))dropped<<QString::fromStdString(c.name.empty()?c.id:c.name);
    if(!dropped.isEmpty())error_->setText(text("editorConnectorsDropped").arg(dropped.size()).arg(dropped.join(", ")));
    return true;
}
bool EditorWindow::confirmed(const std::string& title,const QString& question) {
    return confirm(this,[this](const std::string& key){return text(key);},title,question);
}
void EditorWindow::deleteSelected() {
    const auto ids=canvas_->selection();
    if (ids.empty()) return;
    if(confirmed("editorDeleteSelected",text("editorDeleteSelectedWarning")))execute("editorDeleteSelected",[&](auto& d){deleteObjects(d,ids);});
}
void EditorWindow::showError(const std::exception& e) {
    // Keep the structured issues instead of collapsing them into one line: the red label says
    // what went wrong, the Problems tab says which objects it happened to.
    rejected_.clear();
    if (const auto* invalid=dynamic_cast<const ValidationError*>(&e))
        for (const auto& issue : invalid->issues) {
            const auto& network=history_.document().network;
            auto object=objectIdForPath(network,issue.path);
            auto select=selectableFor(network,object);
            rejected_.push_back({issue.code,issue.path,std::move(object),std::move(select),DiagnosticSeverity::draft});
        }
    auto translated=text(e.what());
    if(translated.isEmpty()&&rejected_.size()==1)translated=text(rejected_.front().code); // one issue in words; more keep the list, a line each
    error_->setText(translated.isEmpty()?text("editorError")+" "+QString::fromUtf8(e.what()):translated);
    refreshDiagnostics();
    if (!rejected_.empty()) showObjectPage(objectPage("editorProblemTable"));
}
void EditorWindow::refresh(bool modelChanged) {
    // A revision is unique only inside one document; Open/New/Recover start another generation.
    const auto generation=QVariant::fromValue<qulonglong>(history_.generation());
    if(property("editorViewGeneration")!=generation) {
        const bool replacing=property("editorViewGeneration").isValid();setProperty("editorViewGeneration",generation);
        diagnosticRevision_=UINT64_MAX;networkTables_->invalidate();conflicts_->invalidate();detectors_->invalidate();counters_->invalidate();sections_->invalidate();
        speedDecisions_->invalidate();speedAreas_->invalidate();zones_->invalidate();crossSections_->invalidate();streetSegments_->invalidate();nodes_->invalidate();
        periods_->invalidate();modes_->invalidate();od_->invalidate();linkTypes_->invalidate();
        routes_->invalidate();inputs_->invalidate();decisions_->invalidate();controllers_->invalidate();
        diagnostics_.clear();rejected_.clear();readiness_.clear();readinessChecked_=false;
        if(replacing)error_->clear();
        for(auto* table:findChildren<QTableWidget*>()) {
            const QSignalBlocker block(table);table->clearSelection();table->setCurrentItem(nullptr);
        }
    }
    refreshMapActions();
    if(modelChanged) canvas_->setDocument(&history_.document());
    setWindowTitle(text("editorTitle")+" — "+(file_.isEmpty()?text("editorUntitled"):file_)+(history_.dirty()?" *":""));
    actions_.at("editorUndo")->setEnabled(history_.canUndo());actions_.at("editorRedo")->setEnabled(history_.canRedo());
    refreshHistory();
    const auto selected=canvas_->selected(); const Link* link=nullptr;
    for(const auto& l:history_.document().network.links) if(l.id==selected) link=&l;
    summary_->refresh(); // D692
    actions_.at("editorDeleteLink")->setEnabled(link);
    actions_.at("editorDeleteVertex")->setEnabled(link || canvas_->selectedConnector());
    linkPanel_->refresh();connectorPanel_->refresh();appearance_->refresh();roadBehaviour_->refresh();
    backgroundPanel_->refresh();showProperties(); // D863: a page of the kind selected writes the summary's line
    // Property edits always act on the primary object, so say so rather than letting a
    // multi-selection look as if lane or geometry changes will apply to all of it.
    if (canvas_->selection().size()>1)
        summary_->setInfo(text("editorSelectionCount").arg(canvas_->selection().size()));
    // D589: a spin box sets its own text with its editor's signals blocked, so a value the
    // inspector puts in never reached the field's check; the owner saw a red border on a valid 3.
    for(const auto& validate:validationRefresh_)validate();
    actions_.at("editorDeleteSelected")->setEnabled(!canvas_->selection().empty());
    actions_.at("editorRotate")->setEnabled(canvas_->rotationPivot().has_value());
    networkTables_->refresh(modelChanged);
    actions_.at("editorEditHead")->setEnabled(selectedRow(networkTables_->heads())>=0);actions_.at("editorDeleteHead")->setEnabled(!selectedRowIds(networkTables_->heads()).empty());
    if(modelChanged)refreshDemand();
    conflicts_->refresh();detectors_->refresh();counters_->refresh();sections_->refresh();speedDecisions_->refresh();speedAreas_->refresh();zones_->refresh();nodes_->refresh();od_->refresh();periods_->refresh();modes_->refresh();linkTypes_->refresh();streetSegments_->refresh();crossSections_->refresh();refreshDiagnostics();refreshRun();
}
}
