#include <QTimer>
#include <algorithm>
#include "editor_window.hpp"
#include "object_docks.hpp"
#include "network_tables.hpp"
#include "selection_summary.hpp"
#include "editor_recovery_state.hpp"
#include "object_export.hpp"
#include "example_menu.hpp"
#include "recent_files.hpp"
#include "../editor/path.hpp"
#include "utdf_export_dialog.hpp"
#include "image_export.hpp"
#include "editor_interaction.hpp"
#include "editor_style.hpp"
#include "presentation.hpp"
#include "workspace_layout.hpp"
#include "vehicle_color_dialog.hpp"
#include "behaviour_lab_window.hpp"
#include "about_dialog.hpp"
#include "../project/demand_catalog.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <QAction>
#include <QActionGroup>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDockWidget>
#include <QHeaderView>
#include <QLineEdit>
#include <QLayout>
#include <QLabel>
#include <QMenu>
#include <QMenuBar>
#include <QMessageBox>
#include <QResizeEvent>
#include <QSignalBlocker>
#include <QTabWidget>
#include <QTableWidget>
#include <QToolBar>
#include <QToolButton>
#include <QTreeWidget>
#include <initializer_list>
#include <set>

namespace {
// D431: with no central widget, Qt shares a window resize among all the docks. A panel's size is
// therefore remembered whenever it changes while the window keeps its size (a separator drag, a
// move, Reset), and resizeEvent gives it back afterwards, leaving the change to the canvas dock as
// the central widget used to take it.
struct KeepPanelSizes : QObject {
    using QObject::QObject;
    bool eventFilter(QObject* watched,QEvent* event) override {
        auto* dock=qobject_cast<QDockWidget*>(watched);
        if(event->type()==QEvent::Resize && dock && dock->objectName()!=QLatin1String("editorCanvasDock") && !dock->isFloating()) {
            auto* window=dock->parentWidget();
            if(!multra::dockInFront(dock))return false; // behind another tab: not the size the user sees (D712)
            if(window && !window->property("editorApplyingLayout").toBool() && !window->property("editorPaletteLayoutPending").toBool() && window->property("multraLaidOutSize").toSize()==window->size())dock->setProperty("multraPanelSize",dock->size());
        }
        return false;
    }
};
void sizeTables(multra::EditorWindow& window,const multra::ObjectDocks& docks) {
    if(window.property("editorWorkspacePreset").toInt()!=1)return;
    // D709: the object dock on screen in the bottom area; the docks tabbed with it share its height.
    window.layout()->activate(); // docks just opened have no place yet until the layout runs
    auto* view=window.findChild<QDockWidget*>("editorCanvasDock");QDockWidget* objects=nullptr;
    for(auto* dock:docks.docks())if(!objects&&multra::dockInFront(dock)&&!dock->isFloating()&&window.dockWidgetArea(dock)==Qt::BottomDockWidgetArea)objects=dock;
    if(!view->isVisible()||!objects||view->isFloating())return;
    window.layout()->activate();const int available=view->height()+objects->height();
    // D490: ten and a half rows of the current density, as far as the preview floor allows (350 px,
    // 250 below 1180 wide: the readable preview of EDITOR_WORKFLOW); the dock's chrome (title,
    // group strip, header) is measured, not assumed.
    const int preview=window.width()<1180?250:350;
    const int overhead=std::max(0,view->height()-window.canvas()->viewport()->height());
    auto* current=docks.shownPage();
    auto* page=qobject_cast<QTableView*>(current);if(!page&&current)page=current->findChild<QTableView*>();
    const int row=page?page->verticalHeader()->defaultSectionSize():multra::editorDesign::tableRowHeight;
    const int chrome=page&&page->viewport()->height()>0?std::max(60,objects->height()-page->viewport()->height()):100;
    const int wanted=chrome+row*21/2;
    const int tableHeight=std::max(180,std::min(wanted,available-overhead-preview));
    window.setProperty("editorApplyingLayout",true);
    multra::resizeDockHeight(window,view,objects,tableHeight);
    objects->setProperty("multraPanelSize",QSize(1,tableHeight));window.setProperty("editorApplyingLayout",false);
}
}
namespace multra {
// The bottom area just opened: Qt gave it what the canvas did not want, on a laptop the title and a strip of buttons
// (owner's check of package #202). It opens with four and a half rows, or as high as it was closed (D891).
void EditorWindow::openTablesUsable() {
    auto* view=findChild<QDockWidget*>("editorCanvasDock");QDockWidget* dock=nullptr; // the one in front: several may have opened together
    for(auto* each:objectDocks_->docks())if(dockInFront(each)&&!each->isFloating()&&dockWidgetArea(each)==Qt::BottomDockWidgetArea)dock=each;
    if(changingWorkspace_||!dock||!view->isVisible()||view->isFloating())return;
    layout()->activate();
    QTableView* table=nullptr;for(auto* each:dock->findChildren<QTableView*>())if(each->isVisible()&&(!table||each->width()>table->width()))table=each;
    const int most=dock->height()+view->height()-(width()<1180?250:350);
    if(tablesHeight_>0){resizeDockHeight(*this,view,dock,tablesHeight_);return;} // Qt keeps the canvas its least height, as in a drag (D893)
    if(!table)return;
    const int rows=table->verticalHeader()->defaultSectionSize()*9/2;
    for(int pass=0;pass<4;++pass) { // a page shorter than its layout is clipped, so what is missing shows step by step
        const int missing=rows-table->viewport()->height();if(missing<=0)break;
        const int before=dock->height();
        resizeDockHeight(*this,view,dock,std::min(most,before+missing));layout()->activate();
        if(dock->height()<=before)break;
    }
}
void EditorWindow::buildWorkspace() {
    buildAutomationActions();
    action("editorExportImage",{},[this]{
        try{exportNetworkImageDialog(this,*canvas_,[this](const char* key){return text(key);},{file_,recoverySession_->file});}
        catch(const std::exception& error){showError(error);}
    });
    action("editorVehicleColors",{},[this]{
        try {
            const auto catalog=resolveDemandCatalog(history_.document().definition.value_or(AuthoringDefinition{}),data_,false);
            std::vector<std::string> ids;for(const auto& type:catalog.vehicleTypes)ids.push_back(type.id);
            if(editVehicleColors(this,displayCatalog_,ids,[this](const char* key){return text(key);})) {
                canvas_->setDisplayCatalog(displayCatalog_);
                if(lab_)lab_->canvas()->setDisplayCatalog(displayCatalog_);
            }
        }catch(const std::exception& error){showError(error);}
    });
    auto* commandPalette=action("editorCommandPalette",
#if defined(Q_OS_MACOS) || defined(Q_OS_MAC)
        QKeySequence("Meta+K"),[this]{showCommandPalette();});
#else
        QKeySequence("Ctrl+K"),[this]{showCommandPalette();});
#endif
    commandPalette->setShortcutContext(Qt::ApplicationShortcut);addAction(commandPalette);
    auto* palette=findChild<QDockWidget*>("editorPaletteDock");
    palette->setFeatures(QDockWidget::DockWidgetClosable|QDockWidget::DockWidgetMovable|QDockWidget::DockWidgetFloatable);
    actions_["editorNetworkObjects"]=palette->toggleViewAction();
    actions_.at("editorNetworkObjects")->setShortcut(QKeySequence("Ctrl+Shift+T"));
    auto* focus=action("editorFocusCanvas",QKeySequence("Ctrl+Shift+F"),[]{});focus->setCheckable(true);
    connect(focus,&QAction::toggled,this,&EditorWindow::focusCanvas);
    action("editorResetLayout",{},[this]{resetWorkspace();});
    // D431: the network view's title is its marker line, so floating also has a menu entry.
    auto* floatView=action("editorFloatCanvas",{},[this]{
        auto* view=findChild<QDockWidget*>("editorCanvasDock");view->setFloating(!view->isFloating());view->show();canvas_->setFocus();
    });
    floatView->setCheckable(true);
    connect(findChild<QDockWidget*>("editorCanvasDock"),&QDockWidget::topLevelChanged,floatView,&QAction::setChecked);
    action("editorShortcuts",QKeySequence::HelpContents,[this]{
        QMessageBox box(QMessageBox::Information,text("editorShortcuts"),text("editorKeyboardHelp")+"\n\n"+text("editorGestureHelp")+"\n\n"+text("editorRunStatusNote"),QMessageBox::Ok,this);
        box.setObjectName("editorShortcutsDialog");box.button(QMessageBox::Ok)->setText(text("editorClose")); // D782 L1
        box.exec();
    });
    action("editorAbout",QKeySequence(),[this]{showAboutDialog(this,[this](const char* key){return text(key);});}); // D844
    const auto menu=[&](const char* key,std::initializer_list<const char*> entries){
        auto* m=menuBar()->addMenu(QString());m->setObjectName(key);texts_[key]=m;
        for(const auto* entry:entries){if(!*entry)m->addSeparator();else m->addAction(actions_.at(entry));}
    };
    auto* files=findChild<QToolBar*>("editorFiles");
    for(const auto* key:{"editorRecover","editorEmbedCatalogs"})files->removeAction(actions_.at(key));
    menu("editorFileMenu",{"editorNew","editorOpen","editorSave","editorSaveAs","","editorRecover","editorEmbedCatalogs","editorExportImage"});
    // D498: the shipped examples, read from data/examples.json each time the menu opens so
    // it follows the language. An example opens untitled: Save must never write into the installed data.
    auto* examples=new QMenu(this);examples->setObjectName("editorOpenExample");texts_["editorOpenExample"]=examples;
    findChild<QMenu*>("editorFileMenu")->insertMenu(actions_.at("editorSave"),examples);
    const auto fillExamples=[this,examples]{
        try {
            fillExampleMenu(*examples,loadExampleProjects(data_),language_->currentData().toString(),[this](const std::filesystem::path& file){
                if(!confirmDiscard())return;
                try{openFile(displayPath(file));file_.clear();loadSideFiles();refresh();}catch(const std::exception& e){showError(e);}
            });
        } catch(const std::exception& e){examples->clear();showError(e);}
    };
    connect(examples,&QMenu::aboutToShow,this,fillExamples);fillExamples();
    // D504: the person's own recent projects, read each time the menu opens.
    auto* recent=new QMenu(this);recent->setObjectName("editorOpenRecent");texts_["editorOpenRecent"]=recent;
    findChild<QMenu*>("editorFileMenu")->insertMenu(actions_.at("editorSave"),recent);
    const auto fillRecent=[this,recent]{
        fillRecentMenu(*recent,loadRecentFiles(),text("editorRecentNone"),text("editorRecentClear"),[this](const QString& file){
            if(!confirmDiscard())return;
            try{openFile(file);rememberRecentFile(file);}catch(const std::exception& e){showError(e);}
        },[this]{clearRecentFiles();refreshRun();});
    };
    connect(recent,&QMenu::aboutToShow,this,fillRecent);fillRecent();
    auto* exports=new QMenu(this);exports->setObjectName("editorExportObjects");texts_["editorExportObjects"]=exports;
    findChild<QMenu*>("editorFileMenu")->addMenu(exports);
    for(const auto& [key,table]:{std::pair{"editorExportLinks",CsvTable::links},
        {"editorExportConnectors",CsvTable::connectors},{"editorExportInputs",CsvTable::inputs},
        {"editorExportRoutes",CsvTable::routes},{"editorExportDecisions",CsvTable::decisions}}) {
        exports->addAction(action(key,{},[this,table]{
            try {exportObjectTableDialog(this,history_.document(),table,[this](const char* name){return text(name);},{file_,recoverySession_->file});}
            catch(const std::exception& error){showError(error);}
        }));
    }
    // UTDF U2b (UTDF_EXPORT §7): report first, then the file; the document is only read.
    findChild<QMenu*>("editorFileMenu")->addAction(action("editorExportUtdf",{},[this]{
        try {exportUtdfDialog(this,history_.document(),[this](const char* name){return text(name);},{file_,recoverySession_->file});}
        catch(const std::exception& error){showError(error);}
    }));
    menu("editorEditMenu",{"editorUndo","editorRedo","","editorRotate","editorDeleteVertex","editorDeleteLink","editorDeleteSelected"});
    menu("editorViewMenu",{"editorFit","editorSnap","editorToggleBackground","editorToggleWireframe","editorVehicleColors","","editorNetworkObjects","editorPaletteIconsOnly","editorInspector","editorSignalStatus","editorObjects","editorHistory","","editorFocusCanvas","editorFloatCanvas","editorResetLayout"});
    menu("editorMapMenu",{"editorMapSettings","editorMapGoTo","editorMapRetry","editorToggleMap","editorRemoveMap"});
    menu("editorSimulationMenu",{"editorRun","editorStep","editorReset","editorRunSettings","editorRecheck","","editorBehaviourLab","","editorRunSeeds","editorCancelSeeds","","editorExportResults","editorCopyResults","editorCopyReport"});
    menu("editorHelpMenu",{"editorCommandPalette","editorShortcuts","","editorAutomationEnable","editorAutomationEndpoint","editorAutomationDisable","","editorAbout"});
    auto* layouts=findChild<QMenu*>("editorViewMenu")->addMenu(QString());texts_["editorWorkspaceMenu"]=layouts;
    auto* presets=new QActionGroup(this);int preset=0;
    for(const auto* key:{"editorWorkspaceDrawing","editorWorkspaceTables","editorWorkspaceResults"}) {
        auto* choose=action(key,{},[this,preset]{setWorkspacePreset(preset);});choose->setCheckable(true);presets->addAction(choose);layouts->addAction(choose);++preset;
    }
    installPresentationMenu(*this,[this](const char* key){return text(key);},[this]{setWorkspacePreset(property("editorWorkspacePreset").toInt());});
    for(const auto* key:{"editorDensityCompact","editorDensityComfortable","editorDensityLarge"})actions_[key]=findChild<QAction*>(key);
    // Menu alternatives keep widget controls reachable even at extreme toolbar widths.
    auto* languages=new QActionGroup(this);
    for(int index=0;index<language_->count();++index) {
        auto* choose=action(index==0?"english":"thai",{},[this,index]{language_->setCurrentIndex(index);});
        choose->setCheckable(true);languages->addAction(choose);
    }
    menu("language",{"english","thai"});
    connect(language_,&QComboBox::currentIndexChanged,this,[this](int index){actions_.at(index==0?"english":"thai")->setChecked(true);});
    actions_.at(language_->currentIndex()==0?"english":"thai")->setChecked(true);
    const std::pair<const char*,EditorIcon> icons[]={
        {"editorNew",EditorIcon::document},{"editorOpen",EditorIcon::open},{"editorSave",EditorIcon::save},
        {"editorUndo",EditorIcon::undo},{"editorRedo",EditorIcon::redo},{"editorFit",EditorIcon::fit},
        {"editorRotate",EditorIcon::rotate},{"editorDeleteSelected",EditorIcon::remove},
        {"editorSnap",EditorIcon::grid},{"editorRun",EditorIcon::run},{"editorStep",EditorIcon::step},
        {"editorReset",EditorIcon::reset},{"editorInspector",EditorIcon::inspector},{"editorObjects",EditorIcon::objects},
        {"editorFocusCanvas",EditorIcon::focus},{"editorNetworkObjects",EditorIcon::link}
    };
    for(const auto& [key,icon]:icons)actions_.at(key)->setIcon(editorIcon(icon));
    auto* workspace=addToolBar(QString());workspace->setObjectName("editorWorkspace");texts_["editorWorkspace"]=workspace;
    auto* spacer=new QWidget(workspace);spacer->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);workspace->addWidget(spacer);
    for(const auto* key:{"editorInspector","editorObjects","editorFocusCanvas"})workspace->addAction(actions_.at(key));
    workspace->addSeparator();workspace->addWidget(language_);
    for(auto* bar:findChildren<QToolBar*>(QString(),Qt::FindDirectChildrenOnly)) {
        bar->setMovable(false);bar->setFloatable(false);bar->setIconSize(QSize(editorDesign::iconSize,editorDesign::iconSize));bar->setToolButtonStyle(Qt::ToolButtonIconOnly);
    }
    auto* runBar=findChild<QToolBar*>("editorRunToolbar");
    if(auto* button=qobject_cast<QToolButton*>(runBar->widgetForAction(actions_.at("editorRun")))) {
        button->setObjectName("editorRunButton");button->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    }
    for(const auto* key:{"editorNetworkObjects","editorInspector","editorObjects","editorHistory","editorFocusCanvas","editorShortcuts"}) {
        actions_.at(key)->setObjectName(key);addAction(actions_.at(key));
    }
    visibleLevel_->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);visibleLevel_->setMinimumContentsLength(10);
    translateObjectPages();
    // D709: View > Objects and problems lists each group's dock.
    auto* groups=findChild<QMenu*>("editorViewMenu")->addMenu(QString());texts_["editorObjectsDock"]=groups;
    for(auto* dock:objectDocks_->docks())groups->addAction(dock->toggleViewAction());
    for(auto* number:findChildren<QAbstractSpinBox*>()) {
        number->setFont(editorDesign::numericFont());number->setProperty("numeric",true);
    }
    setTabOrder(palette_,findChild<QToolButton*>("editorPaletteViewButton"));setTabOrder(findChild<QToolButton*>("editorPaletteViewButton"),visibleLevel_);
    setTabOrder(visibleLevel_,findChild<QToolButton*>("editorBackgroundButton"));
    setTabOrder(findChild<QToolButton*>("editorBackgroundButton"),canvas_);
    setTabOrder(canvas_,summary_->idField());setTabOrder(summary_->idField(),summary_->nameField());
    setTabOrder(summary_->nameField(),objectDocks_->host("editorLinkTable"));
    QWidget* before=objectDocks_->host("editorLinkTable");
    for(auto* page:networkTables_->pages()){setTabOrder(before,page->filter());setTabOrder(page->filter(),page->table());before=page->table();}
    // D712: every panel's in-front state, before anything else listens to it (the group docks track theirs already).
    for(auto* dock:findChildren<QDockWidget*>(QString(),Qt::FindDirectChildrenOnly))trackInFront(dock);
    for(auto* dock:findChildren<QDockWidget*>(QString(),Qt::FindDirectChildrenOnly))
        connect(dock,&QDockWidget::visibilityChanged,this,[this,dock](bool visible){
            if(visible&&!changingWorkspace_&&actions_.at("editorFocusCanvas")->isChecked()) {
                actions_.at("editorFocusCanvas")->setChecked(false);dock->show();
            }
        });
    alignFormLabels(findChild<QDockWidget*>("editorInspectorDock")->widget()); // after every Properties page exists
    auto* keep=new KeepPanelSizes(this); // D431
    for(auto* dock:findChildren<QDockWidget*>(QString(),Qt::FindDirectChildrenOnly))dock->installEventFilter(keep);
    dragEdgeDocks(*this); // D862
    for(auto* dock:objectDocks_->docks())connect(dock,&QDockWidget::visibilityChanged,this,[this,dock](bool front){
        if(changingWorkspace_||!isVisible())return;
        if(!front){if(dock->isHidden()&&!dock->isFloating()&&dockWidgetArea(dock)==Qt::BottomDockWidgetArea)tablesHeight_=dock->height();return;}
        for(auto* other:objectDocks_->docks())if(other!=dock&&!other->isHidden()&&!other->isFloating())return; // a tab picked, not the area opened
        QTimer::singleShot(0,this,[this]{openTablesUsable();});
    });
    resetWorkspace();
}
void EditorWindow::layoutToolbars() {
    if(auto* run=findChild<QToolBar*>("editorRunToolbar")) {
        const bool stacked=width()<1180+80*editorDesign::presentationDensity();
        if(stacked!=toolBarBreak(run)){if(stacked)insertToolBarBreak(run);else removeToolBarBreak(run);}
        // The row above the panels ends in the same band the panels are parted by (QSS
        // QToolBar[editorLastRow]); a stacked first row is not above them. Qt's toolbar layout
        // does not count a bottom-only border, so the band is kept out of the toolbar's contents here.
        for(auto* bar:findChildren<QToolBar*>(QString(),Qt::FindDirectChildrenOnly)) {
            if(toolBarArea(bar)!=Qt::TopToolBarArea||bar->isFloating())continue;
            const bool last=!stacked||bar==run||bar->objectName()=="editorWorkspace";
            if(bar->property("editorLastRow").toBool()!=last||!bar->property("editorLastRow").isValid()) {
                bar->setProperty("editorLastRow",last);bar->style()->unpolish(bar);bar->style()->polish(bar);
            }
            const int band=last?editorDesign::toolbarBand:0;
            if(bar->contentsMargins().bottom()!=band)bar->setContentsMargins(0,0,0,band);
        }
    }
}
void EditorWindow::resizeEvent(QResizeEvent* event) {
    QMainWindow::resizeEvent(event);layoutToolbars();
    // D431: once the resize and any toolbar re-wrap have been laid out, give the panels back
    // their sizes so the canvas takes the change. Until then nothing is remembered as intended.
    if(property("multraRestorePending").toBool())return;
    setProperty("multraRestorePending",true);
    QTimer::singleShot(0,this,[this]{
        setProperty("multraRestorePending",false);
        auto* view=findChild<QDockWidget*>("editorCanvasDock");
        if(view && !view->isFloating() && view->isVisible()) {
            // Side panels keep their width and top/bottom panels their height. Qt hands space taken
            // from a panel straight back to the panels while no central widget is shown, so the
            // canvas is sized instead: it gains whatever the panels give back.
            QList<QDockWidget*> sides{view};QList<int> widths{view->width()};std::vector<std::pair<QDockWidget*,int>> ends;
            std::set<int> columns; // D863: the status panel stands in the Properties' column, whose width counts once
            for(auto* dock:findChildren<QDockWidget*>(QString(),Qt::FindDirectChildrenOnly)) {
                const auto kept=dock->property("multraPanelSize").toSize();
                if(dock==view || dock->isFloating() || !dockInFront(dock) || !kept.isValid())continue; // D712
                const auto area=dockWidgetArea(dock);
                if(area==Qt::LeftDockWidgetArea || area==Qt::RightDockWidgetArea) {
                    if(!columns.insert(dock->x()).second)continue;
                    sides.push_back(dock);widths.push_back(kept.width());widths[0]+=dock->width()-kept.width();
                } else ends.emplace_back(dock,kept.height());
            }
            if(sides.size()>1)resizeDocks(sides,widths,Qt::Horizontal);
            for(const auto& [dock,height]:ends)resizeDockHeight(*this,view,dock,height); // D862: in one request it fell short
        }
        setProperty("multraLaidOutSize",size());
        if(property("editorWorkspacePreset").toInt()==0&&property("editorAutoPalette").toBool()&&actions_.at("editorPaletteIconsOnly")->isChecked()!=(width()<editorDesign::namedPaletteMinWindowWidth)) {
            actions_.at("editorPaletteIconsOnly")->setChecked(width()<editorDesign::namedPaletteMinWindowWidth);showPaletteView();
        }
    });
}
void EditorWindow::focusCanvas(bool enabled) {
    changingWorkspace_=true;statusOpened_=false;
    if(enabled) {
        workspaceBeforeFocus_=saveState();
        for(auto* dock:findChildren<QDockWidget*>(QString(),Qt::FindDirectChildrenOnly))
            if(dock->objectName()!=QLatin1String("editorCanvasDock"))dock->hide(); // D431: the canvas stays
    } else if(!workspaceBeforeFocus_.isEmpty()) {restoreState(workspaceBeforeFocus_);workspaceBeforeFocus_.clear();}
    placeSignalStatus(); // a run may have started or ended meanwhile
    layoutToolbars();changingWorkspace_=false;canvas_->setFocus();
}
void EditorWindow::resetWorkspace() {
    changingWorkspace_=true;tablesHeight_=0;
    {const QSignalBlocker blocked(actions_.at("editorFocusCanvas"));actions_.at("editorFocusCanvas")->setChecked(false);}
    workspaceBeforeFocus_.clear();setProperty("editorAutoPalette",true);
    actions_.at("editorPaletteIconsOnly")->setChecked(false);translatePalette(); // the view is transient (B17)
    const auto dock=[this](const char* name){return findChild<QDockWidget*>(name);};
    auto* palette=dock("editorPaletteDock");auto* inspector=dock("editorInspectorDock");
    auto* history=dock("editorHistoryDock");auto* view=dock("editorCanvasDock");auto* status=dock("editorSignalStatusDock");
    for(auto* panel:{view,palette,status,inspector,history}){panel->setFloating(false);removeDockWidget(panel);}
    // D431: palette | canvas | Properties (History tabbed) across the top, Objects along the bottom.
    addDockWidget(Qt::LeftDockWidgetArea,palette);splitDockWidget(palette,view,Qt::Horizontal);
    addDockWidget(Qt::RightDockWidgetArea,status);splitDockWidget(status,inspector,Qt::Vertical);status->hide();statusClosed_=false;
    addDockWidget(Qt::RightDockWidgetArea,history);tabifyDockWidget(inspector,history);
    objectDocks_->arrange(); // D709: the group docks tabbed along the bottom, Network raised on Links
    for(auto* panel:{view,palette,inspector})panel->show();
    history->hide();inspector->raise();
    // D431: with no central widget the docks share any spare room, so the canvas is given it
    // explicitly; before the first show the window has no size yet, so the sizes apply again then.
    changingWorkspace_=false;setWorkspacePreset(0);
    if(!isVisible())QTimer::singleShot(0,this,[this]{setWorkspacePreset(0);});
    layoutToolbars();changingWorkspace_=false;canvas_->setFocus();
}
void EditorWindow::setWorkspacePreset(int preset) {
    if(changingWorkspace_)return;
    if(actions_.at("editorFocusCanvas")->isChecked())actions_.at("editorFocusCanvas")->setChecked(false);
    changingWorkspace_=true;setProperty("editorApplyingLayout",true);setProperty("editorWorkspacePreset",preset);statusOpened_=false;
    auto* palette=findChild<QDockWidget*>("editorPaletteDock");auto* inspector=findChild<QDockWidget*>("editorInspectorDock");
    auto* view=findChild<QDockWidget*>("editorCanvasDock");
    const bool results=preset==2,compact=property("editorAutoPalette").toBool()?width()<editorDesign::namedPaletteMinWindowWidth:actions_.at("editorPaletteIconsOnly")->isChecked();
    // An icons-only rail is capped at its own width; showing or hiding docks against that cap let Qt
    // hold the canvas dock at its old height and grow the window. resizePalette sets the cap again.
    if(palette->property("editorPaletteRail").toBool())palette->setMaximumWidth(QWIDGETSIZE_MAX);
    palette->setVisible(!results);inspector->setVisible(!results);view->setVisible(!results||view->isFloating());objectDocks_->setOpen(preset!=0);
    actions_.at("editorPaletteIconsOnly")->setChecked(compact);translatePalette();
    if(results)showObjectPage(objectPage("editorResultsTable"));
    const int left=compact?editorDesign::compactPaletteWidth:editorDesign::namedPaletteWidth+24*editorDesign::presentationDensity(),right=std::min(310,std::max(250,width()/4));
    if(!results&&!view->isFloating()) {
        resizePalette(*this,left,right);
    }
    palette->setProperty("multraPanelSize",QSize(left,1));inspector->setProperty("multraPanelSize",QSize(right,1));
    if(preset==1){sizeTables(*this,*objectDocks_);QTimer::singleShot(0,this,[this]{sizeTables(*this,*objectDocks_);});} // after page/feedback reflow
    int index=0;for(const auto* key:{"editorWorkspaceDrawing","editorWorkspaceTables","editorWorkspaceResults"})actions_.at(key)->setChecked(index++==preset);
    placeSignalStatus();setProperty("editorApplyingLayout",false);changingWorkspace_=false;layoutToolbars();
}

}
