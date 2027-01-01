#include "table_grid.hpp"
#include "editor_interaction.hpp"
#include "conflicts_panel.hpp"
#include "gap_reduction_fields.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/right_of_way_commands.hpp"
#include "../commands/priority_marker_commands.hpp"
#include "../model/network/right_of_way.hpp"
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <cmath>
#include <tuple>
#include <QFormLayout>
#include <QHeaderView>
#include <QKeySequence>
#include <QLabel>
#include <QLineEdit>
#include <QMessageBox>
#include <QPushButton>
#include <QSignalBlocker>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>
#include <optional>

// M3.2.4: the Conflict areas tab. Every edit goes through the M3.2.2 commands inside
// execute(), so it is one Undo step and a refused edit changes nothing; keyboard (table, Enter,
// the dialog) and pointer (double-click, toolbar) submit the same command. Its own panel since D523;
// what it needs from the window is a ConflictsHooks entry.
namespace multra {
namespace {
// An automatic area's row carries its key (automaticConflicts), never an authored id.
bool isAutomaticKey(const std::string& id) { return id.rfind("auto/", 0) == 0; }
QString owner(const ControlPathRef& p) { return QString::fromStdString(p.connectorId.empty() ? p.linkId : p.connectorId); }
// The Stop/Yield control on the line where this area gives way (M3.2.5b), if any.
std::optional<StopMode> controlOf(const RightOfWay& row, const std::string& area) {
    for (const auto& c : row.stopControls)
        if (std::find(c.conflictAreaIds.begin(), c.conflictAreaIds.end(), area) != c.conflictAreaIds.end()) return c.mode;
    return std::nullopt;
}
}
ConflictsPanel::ConflictsPanel(QWidget* parent, ObjectTabContext context, ConflictsHooks hooks)
    : ObjectTabPanel(parent, std::move(context)), hooks_(std::move(hooks)) {
    auto* body = this; auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(body); layout->addWidget(bar);
    layout->addWidget(rowTable("editorConflictTable", {CellKind::id, CellKind::text, CellKind::text, CellKind::text,
        CellKind::number, CellKind::number, CellKind::text, CellKind::text, CellKind::text}));
    followCanvasClear(); // D522
    bar->addAction(action("editorAddCrossing", [this] { addCrossings(); }));
    bar->addAction(action("editorTakeOverMerge", [this] {
        const auto id = hooks_.selectedConnector(); if (id.empty()) return; const auto defaults = hooks_.priorityDefaults();
        if (context_.execute("editorTakeOverMerge", [&](auto& d) { takeOverMergesOf(d, id, defaults); }))
            context_.show(this);
    }));
    bar->addAction(editAction("editorEditConflict", [this](const auto& id) { edit(id); }));
    // P cycles the selected area's priority from the keyboard, as a second click does on the canvas.
    auto* cycle = action("editorCyclePriority", [this] { cyclePriority(selected()); });
    cycle->setShortcut(QKeySequence(Qt::Key_P)); cycle_ = cycle;
    cycle->setShortcutContext(Qt::WidgetWithChildrenShortcut); tab_.table->addAction(cycle); // the window adds it to the canvas
    bar->addAction(cycle);
    bar->addAction(action("editorRestorePriority", [this] {
        const auto id = selected(); if (id.empty()) return;
        context_.execute("editorRestorePriority", [&](auto& d) { restoreAutomaticPriorityOf(d, id); });
    }));
    // D594 (STOP_LINES §4): drop every stored line nobody made their own; the rest of the areas wait
    // at their default lines. One Undo step.
    bar->addAction(action("editorDeriveStopLines", [this] {
        context_.execute("editorDeriveStopLines", [&](auto& d) { deriveStopLines(d); }); }));
    bar->addAction(deleteAction("editorDeleteConflict", [this](const auto& ids) { // D617: areas and rules share the table
        if (!mayDelete("editorDeleteConflict", ids)) return;
        std::vector<std::string> rules, areas; // told apart before the change removes any
        for (const auto& id : ids) (isRule(id) ? rules : areas).push_back(id);
        context_.execute(areas.empty() ? "editorDeletePriorityRule" : "editorDeleteConflict", [&](auto& d) {
            for (const auto& id : rules) removePriorityRule(d, id);
            for (const auto& id : areas) removeConflictGroup(d, id);
        });
    }));
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] {
        hooks_.highlight(selected()); context_.selectionChanged(); });
}
void ConflictsPanel::translate() {
    tab_.table->setHorizontalHeaderLabels({text("editorColumnId"), text("editorColumnName"), text("editorConflictKind"),
        text("editorConflictPriority"), text("editorConflictGap"), text("editorConflictHeadway"), text("editorConflictStatus"),
        text("editorConflictControl"), text("editorConflictWaitsAt")});
    tab_.invalidate(); // translated cells are rebuilt on the next refresh
}
void ConflictsPanel::refresh() {
    if (!tab_.table) return;
    const auto& n = context_.document().network;
    const auto& row = n.rightOfWay;
    const auto keep = selectedIds(); auto kept = keep;
    // The automatic areas: derived from the drawing, so recomputed when it changes -- and only
    // while something shows them. Hidden, they are forgotten rather than left stale.
    const bool shown = hooks_.automaticShown();
    if (shown && automaticRevision_ != context_.revision()) { automatic_ = automaticConflicts(n); automaticRevision_ = context_.revision(); }
    if (!shown && automaticRevision_ != UINT64_MAX) { automatic_.clear(); automaticRevision_ = UINT64_MAX; }
    hooks_.showAutomatic(automatic_);
    const auto groups = conflictGroups(n, automatic_);
    if (stale(groups.size() + ruleCount())) {
        std::vector<TableRow> shown;
        const auto verdict = row.conflictAreas.empty() ? RightOfWayResolution{} : resolveRightOfWay(n, runtimeSections(n), {1, 1});
        for (const auto& g:groups) { // the groups; the rules follow (D617)
            std::vector<QStringList> members;std::vector<bool> editable;
            // STOP_LINES §5 (SL4): the line the yielding side waits at -- a placed stop line by name, or its default.
            const auto waitsAt=[&](const ConflictArea& a) {
                if(a.priority==ConflictPriority::undetermined)return QString();
                const auto& id=(a.priority==ConflictPriority::firstYields?a.first:a.second).waitingLineId;
                if(id.empty())return text("editorConflictDerivedLine");
                for(const auto& w:row.waitingLines)if(w.id==id && !w.name.empty())return QString::fromStdString(w.name);
                return QString::fromStdString(id);
            };
            QString blocked;
            for(const auto& id:g.areaIds) {
                const auto at=std::find_if(row.conflictAreas.begin(),row.conflictAreas.end(),[&](const auto& a){return a.id==id;});
                const auto& a=*at;
                const auto prefix="rightOfWay.conflictAreas["+std::to_string(at-row.conflictAreas.begin())+"]";
                for(const auto& issue:verdict.issues)if(issue.path==prefix || issue.path.rfind(prefix+".",0)==0) {
                    if(blocked.isEmpty()) {const auto t=text(issue.code);blocked=t.isEmpty()?QString::fromStdString(issue.code):t;}
                }
                const auto rule=std::find_if(row.priorityRules.begin(),row.priorityRules.end(),[&](const auto& x){return x.conflictAreaId==id;});
                const auto control=controlOf(row,id);
                editable.push_back(true);
                members.push_back({QString::fromStdString(a.name),a.priority==ConflictPriority::undetermined?text("editorConflictUndetermined"):
                    text("editorConflictGivesWay").arg(owner(a.priority==ConflictPriority::firstYields?a.first.path:a.second.path)),
                    rule==row.priorityRules.end()?QString():editorDesign::formatValue(rule->gapTime,1),
                    rule==row.priorityRules.end()?QString():editorDesign::formatValue(rule->headway,1),text("editorConflictRuns"),
                    !control?QString():text(*control==StopMode::stop?"editorControlStop":"editorControlYield"),
                    waitsAt(a)});
            }
            for(const auto& key:g.automaticKeys) {
                const auto at=std::find_if(automatic_.begin(),automatic_.end(),[&](const auto& a){return a.key==key;});
                const auto& a=*at;
                const bool branching=a.geometryKind==ConflictGeometryKind::branching;
                editable.push_back(!branching);
                members.push_back({QString(),branching?text("editorConflictOriginalOrder"):a.priority==ConflictPriority::undetermined?text("editorConflictPassive"):
                    text("editorConflictGivesWay").arg(owner(a.priority==ConflictPriority::firstYields?a.first.path:a.second.path)),
                    QString(),QString(),text(branching?"editorConflictBranchingStatus":a.kind==ConflictKind::crossing?"editorConflictPassiveStatus":"editorConflictAutomaticStatus"),QString(),QString()});
            }
            const auto common=[&](int column) {
                const bool hasEditable=std::find(editable.begin(),editable.end(),true)!=editable.end();
                std::optional<QString> value;
                for(std::size_t i=0;i<members.size();++i) {
                    if(column!=4 && hasEditable && !editable[i])continue;
                    if(value && members[i][column]!=*value)return text("editorConflictMixed");
                    value=members[i][column];
                }
                return value.value_or(QString());
            };
            QStringList kinds;
            for(const auto kind:g.kinds)kinds.push_back(text(kind==ConflictKind::branching?"editorConflictBranching":kind==ConflictKind::crossing?"editorConflictCrossing":"editorConflictMerge"));
            shown.push_back({g.key,{g.areaIds.empty()?QStringLiteral("\u2014"):QString::fromStdString(g.key),common(0),
                kinds.join(" / "),common(1),common(2),common(3),
                blocked.isEmpty()?common(4):blocked,common(5),common(6)},
                text("editorConflictGroupPairs").arg(g.areaIds.size()+g.automaticKeys.size())+
                    (std::find(g.kinds.begin(),g.kinds.end(),ConflictKind::branching)!=g.kinds.end()?"\n"+text("editorConflictGroupReadOnly"):QString())});
            // An edit can rename a group; its row stays selected by any member it kept.
            if(std::any_of(keep.begin(),keep.end(),[&](const auto& id){return conflictGroupContains(g,id);}))kept.push_back(g.key);
        }
        for (auto& rule : ruleRows()) shown.push_back(std::move(rule)); // D617
        // Undo names a group anew, with no member in common, and may move its row: it is the new group of the same two roads.
        for (const auto& was : rowGroups_) {
            if (std::find(keep.begin(), keep.end(), was.key) == keep.end() || std::any_of(groups.begin(), groups.end(), [&](const auto& g) { return conflictGroupContains(g, was.key); })) continue;
            for (const auto& g : groups)
                if (g.firstOwner == was.firstOwner && g.secondOwner == was.secondOwner && g.geometryKind == was.geometryKind &&
                    std::none_of(rowGroups_.begin(), rowGroups_.end(), [&](const auto& x) { return conflictGroupContains(x, g.key); })) { kept.push_back(g.key); break; }
        }
        rowGroups_ = groups;
        showRows(shown);
        const QSignalBlocker block(tab_.table);
        selectRowIds(tab_.table, kept);
    }
    hooks_.highlight(selected());
    // What each action needs: two roads to cross, a Connector to take over, a row to act on.
    const auto& sel = context_.selection();
    const auto road = [&](const std::string& id) {
        return std::any_of(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == id; }) ||
               std::any_of(n.connectors.begin(), n.connectors.end(), [&](const auto& c) { return c.id == id; });
    };
    actions_.at("editorAddCrossing")->setEnabled(sel.size() == 2 && road(sel[0]) && road(sel[1]));
    actions_.at("editorTakeOverMerge")->setEnabled(!hooks_.selectedConnector().empty());
    const auto chosen = selected();
    const bool automatic = isAutomaticKey(chosen);
    const auto group=std::find_if(groups.begin(),groups.end(),[&](const auto& g){return g.key==chosen;});
    const bool branching=group!=groups.end() && group->geometryKind==ConflictGeometryKind::branching;
    const bool rule = isRule(chosen); // D617: a priority rule row edits and deletes; it has no priority to cycle
    actions_.at("editorEditConflict")->setEnabled(!chosen.empty() && !branching);
    actions_.at("editorCyclePriority")->setEnabled(!chosen.empty() && !branching && !rule);
    actions_.at("editorRestorePriority")->setEnabled(!chosen.empty() && !automatic && !rule);
    const auto all = selectedIds();
    actions_.at("editorDeleteConflict")->setEnabled(!all.empty() && std::none_of(all.begin(), all.end(), isAutomaticKey));
    actions_.at("editorDeriveStopLines")->setEnabled(!row.waitingLines.empty());
}
void ConflictsPanel::authorConflict(const std::string& key) {
    for(const auto& g:conflictGroups(context_.document().network,automatic_))
        if(conflictGroupContains(g,key) && g.geometryKind==ConflictGeometryKind::branching){select(g.key);return;}
    const auto defaults = hooks_.priorityDefaults();
    std::string created;
    if (context_.execute("editorAuthorConflict", [&](auto& d) { created = authorConflictGroup(d, key, defaults); })) select(created);
}
void ConflictsPanel::cyclePriority(const std::string& id) {
    if (id.empty() || isRule(id)) return;
    if (isAutomaticKey(id)) { authorConflict(id); return; } // the first P on a passive area sets it
    const auto defaults = hooks_.priorityDefaults();
    context_.execute("editorCyclePriority", [&](auto& d) { cycleConflictGroupPriority(d, id, defaults); });
}
bool ConflictsPanel::select(const std::string& id) {
    if (id.empty() || !tab_.table) return false;
    const auto& row = context_.document().network.rightOfWay;
    std::string area = id;
    // D617: a marker rule's row, by its id or its line's.
    for (const auto& r : row.priorityRules) if (r.markerForm() && (r.id == id || r.waitingLineId == id)) { area = r.id; break; }
    for (const auto& r : row.priorityRules) if (r.id == id && !r.markerForm()) area = r.conflictAreaId;
    for (const auto& c : row.stopControls) if (c.id == id && !c.conflictAreaIds.empty()) area = c.conflictAreaIds.front();
    for (const auto& a : row.conflictAreas)
        if (a.first.waitingLineId == id || a.second.waitingLineId == id) { area = a.id; break; }
    for(const auto& g:conflictGroups(context_.document().network,automatic_))
        if(conflictGroupContains(g,area)){area=g.key;break;}
    for (int r = 0; r < tab_.table->rowCount(); ++r)
        if (tab_.table->item(r, 0)->data(Qt::UserRole).toString().toStdString() == area) {
            hooks_.reveal(); selectOneRow(tab_.table, r); return true;
        }
    return false;
}
void ConflictsPanel::edit(const std::string& id) {
    if (isRule(id)) { editRule(id); return; } // D617
    const auto defaults = hooks_.priorityDefaults();
    // An automatic row opens as it would be authored, on a copy: only a confirmed change makes it the user's (D894).
    const bool automatic = isAutomaticKey(id);
    auto shown = context_.document(); std::string at = id;
    if (automatic) try { at = authorConflictGroup(shown, id, defaults); }
        catch (const std::exception&) { authorConflict(id); return; } // refused there too, and told
    const auto& row = shown.network.rightOfWay;
    const auto a = std::find_if(row.conflictAreas.begin(), row.conflictAreas.end(), [&](const auto& x) { return x.id == at; });
    if (a == row.conflictAreas.end()) return;
    const auto rule = std::find_if(row.priorityRules.begin(), row.priorityRules.end(), [&](const auto& x) { return x.conflictAreaId == at; });
    QDialog dialog(this); dialog.setObjectName("editorConflictDialog"); dialog.setWindowTitle(text("editorEditConflict"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3,editorDesign::space3,editorDesign::space3,editorDesign::space3);
    form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);
    auto* name = new QLineEdit(QString::fromStdString(a->name), &dialog); name->setObjectName("editorConflictName");
    auto* priority = new QComboBox(&dialog); priority->setObjectName("editorConflictPriority");
    priority->addItem(text("editorConflictGivesWay").arg(owner(a->first.path)), static_cast<int>(ConflictPriority::firstYields));
    priority->addItem(text("editorConflictGivesWay").arg(owner(a->second.path)), static_cast<int>(ConflictPriority::secondYields));
    priority->addItem(text("editorConflictUndetermined"), static_cast<int>(ConflictPriority::undetermined));
    priority->setCurrentIndex(priority->findData(static_cast<int>(a->priority)));
    // Parameter names stay as the file spells them, so an author can find them there.
    auto* gap = new QDoubleSpinBox(&dialog); gap->setObjectName("editorConflictGap");
    gap->setRange(0.1, 60); gap->setDecimals(1); gap->setSuffix(" s");
    setFormNumber(gap, rule != row.priorityRules.end() ? rule->gapTime : std::max(0.1, defaults.gapTime));
    auto* headway = new QDoubleSpinBox(&dialog); headway->setObjectName("editorConflictHeadway");
    headway->setRange(0.1, 500); headway->setDecimals(1); headway->setSuffix(" m");
    setFormNumber(headway, rule != row.priorityRules.end() ? rule->headway : std::max(0.1, defaults.headway));
    // VISIBILITY (D607): how far short of its line the yielding driver judges the gap; 100 m when unset.
    auto* visibility = new QDoubleSpinBox(&dialog); visibility->setObjectName("editorConflictVisibility");
    visibility->setRange(1.1, 1000); visibility->setDecimals(1); visibility->setSuffix(" m");
    setFormNumber(visibility, rule != row.priorityRules.end() && rule->visibility ? *rule->visibility : AuthoredPriorityRule::kDefaultVisibility);
    std::size_t pairCount=1;
    bool hasBranching=false,automaticMembers=false,passive=false; // automatic pairs of the group are authored by an edit
    for(const auto& g:conflictGroups(context_.document().network,automatic_))if(conflictGroupContains(g,id)) {
        pairCount=g.areaIds.size();
        for(const auto& key:g.automaticKeys)for(const auto& a:automatic_)if(a.key==key) {
            if(a.kind==ConflictKind::branching)hasBranching=true;else {++pairCount;automaticMembers=true;passive=passive || a.priority==ConflictPriority::undetermined;}
        }
    }
    if(automatic && passive)priority->setCurrentIndex(priority->findData(static_cast<int>(ConflictPriority::undetermined)));
    form->addRow(new ReflowLabel(text("editorConflictGroupEdit").arg(pairCount), &dialog));
    if(hasBranching)form->addRow(new ReflowLabel(text("editorConflictGroupReadOnly"),&dialog));
    form->addRow(text("editorColumnName"), name);
    form->addRow(text("editorConflictPriority"), priority);
    form->addRow("gapTime", gap);
    form->addRow("headway", headway);
    form->addRow("visibility", visibility);
    const auto reduction = gapReductionFields(&dialog, form, rule != row.priorityRules.end() ? rule->gapReduction : std::nullopt, text("editorGapReduction"), "", "conflict/" + QString::fromStdString(id) + "/"); // D618
    // What a driver does at the line where the area gives way (M3.2.5b). The mode belongs to the
    // line, so it also applies to the other areas behind that line. Nothing to set while no side
    // gives way.
    auto* control = new QComboBox(&dialog); control->setObjectName("editorConflictControl");
    control->addItem(text("editorControlNone"), -1);
    control->addItem(text("editorControlYield"), static_cast<int>(StopMode::yield));
    control->addItem(text("editorControlStop"), static_cast<int>(StopMode::stop));
    const auto current = controlOf(row, at);
    control->setCurrentIndex(control->findData(current ? static_cast<int>(*current) : -1));
    const auto decided = [priority] {
        return static_cast<ConflictPriority>(priority->currentData().toInt()) != ConflictPriority::undetermined; };
    control->setEnabled(decided());
    connect(priority, &QComboBox::currentIndexChanged, control, [control, decided] { control->setEnabled(decided()); });
    form->addRow(text("editorConflictControl"), control);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    // Confirmed as it opened, it changes nothing. The numbers go to every area of the group, and a control set again would
    // cover every area at its line, so neither is written unless it was asked for (D893).
    const auto given = [&] { return std::tuple{name->text(), priority->currentIndex(), formNumber(gap), formNumber(headway), formNumber(visibility), reduction.value()}; };
    const auto opened = given(); const int openedControl = control->currentIndex(), openedPriority = priority->currentIndex();
    if (dialog.exec() != QDialog::Accepted || (given() == opened && control->currentIndex() == openedControl)) return;
    const bool controlChanged = control->currentIndex() != openedControl || priority->currentIndex() != openedPriority || (automaticMembers && !automatic);
    const auto chosen = static_cast<ConflictPriority>(priority->currentData().toInt());
    const int mode = control->currentData().toInt();
    const bool done = context_.execute("editorEditConflict", [&](auto& d) {
        if (automatic) at = authorConflictGroup(d, id, defaults);
        setConflictGroupControl(d, at, name->text().toStdString(), chosen, formNumber(gap), formNumber(headway));
        const double seen = formNumber(visibility); // the key is written only when it is not the default
        setConflictGroupVisibility(d, at, std::abs(seen - AuthoredPriorityRule::kDefaultVisibility) < 1e-9 ? std::nullopt : std::optional{seen});
        setConflictGroupGapReduction(d, at, reduction.value());
        if (controlChanged && chosen != ConflictPriority::undetermined)
            setConflictGroupStopControl(d, at, mode < 0 ? std::nullopt : std::optional{static_cast<StopMode>(mode)});
    });
    if (done && automatic) select(at);
}
void ConflictsPanel::addCrossings() {
    const auto sel = context_.selection();
    if (sel.size() != 2) return;
    const auto defaults = hooks_.priorityDefaults();
    QDialog dialog(this); dialog.setObjectName("editorCrossingDialog"); dialog.setWindowTitle(text("editorAddCrossing"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3,editorDesign::space3,editorDesign::space3,editorDesign::space3);
    form->setHorizontalSpacing(editorDesign::space2);form->setVerticalSpacing(editorDesign::space1);
    auto* yields = new QComboBox(&dialog); yields->setObjectName("editorCrossingYields");
    for (const auto& id : sel) yields->addItem(QString::fromStdString(id), QString::fromStdString(id));
    yields->setCurrentIndex(1); // the one selected last, as Vissim's second click marks the minor road
    // Say which lane pairs the gesture will create before it does (contract §1).
    auto preview = context_.document();
    std::size_t pairs = 0;
    try { pairs = addCrossingAreas(preview, sel[0], sel[1], sel[0], defaults).size(); } catch (const std::exception&) {}
    auto* count = new ReflowLabel(text("editorCrossingPairs").arg(pairs), &dialog); count->setObjectName("editorCrossingPairs");
    form->addRow(text("editorCrossingYields"), yields);
    form->addRow(count);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    const auto minor = yields->currentData().toString().toStdString();
    if (context_.execute("editorAddCrossing", [&](auto& d) { addCrossingAreas(d, sel[0], sel[1], minor, defaults); }))
        context_.show(this);
}
}
