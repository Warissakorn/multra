#include "table_grid.hpp"
#include "street_segments_panel.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/street_segment_commands.hpp"
#include "../project/street_segment_codec.hpp"
#include "../project/link_type_codec.hpp"
#include "../project/junction_template_codec.hpp"
#include "junction_cross_section_dialog.hpp"
#include <QAction>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QHeaderView>
#include <QLineEdit>
#include <QPushButton>
#include <QSignalBlocker>
#include <QSpinBox>
#include <QTableWidget>
#include <QToolBar>
#include <QVBoxLayout>
#include <algorithm>

// S3.3b (D307, docs/reference/STREET_SEGMENTS.md §16): the StreetSegment tool's commit and the StreetSegments tab. The tool's
// Enter draws a StreetSegment with the template the tab's combo names and applies it in the same Undo step
// (owner, 2026-10-22); with no template it draws a StreetSegment without Links. Edit, Apply template (every
// selected row, D385) and Delete are one History step each. Its own panel since D521. A StreetSegment whose template gives more
// directions than it still generates is shown as partly detached, in the table and on the canvas.
namespace multra {
namespace {
const CrossSection* findSection(const std::vector<CrossSection>& rows, const std::optional<std::string>& id) {
    if (!id) return nullptr;
    const auto found = std::find_if(rows.begin(), rows.end(), [&](const auto& s) { return s.id == *id; });
    return found == rows.end() ? nullptr : &*found;
}
}
StreetSegmentStatus streetSegmentStatus(const StreetSegment& road, const std::vector<CrossSection>& sections) {
    if (!road.crossSectionId) return StreetSegmentStatus::noTemplate; // a joined StreetSegment has Links but no template yet
    const auto* section = findSection(sections, road.crossSectionId);
    if (!section) return StreetSegmentStatus::unknownTemplate;
    if (road.links.empty()) return StreetSegmentStatus::notApplied;
    return static_cast<int>(road.links.size()) < section->directions ? StreetSegmentStatus::detached : StreetSegmentStatus::applied;
}
StreetSegmentsPanel::StreetSegmentsPanel(QWidget* parent, ObjectTabContext context, StreetSegmentsHooks hooks)
    : ObjectTabPanel(parent, std::move(context)), hooks_(std::move(hooks)) {
    auto* body = this; auto* layout = new QVBoxLayout(body);
    layout->setContentsMargins(0, 0, 0, 0); layout->setSpacing(editorDesign::space1);
    auto* bar = new QToolBar(body); layout->addWidget(bar);
    template_ = new QComboBox(body); template_->setObjectName("editorStreetSegmentTemplate");
    template_->setSizeAdjustPolicy(QComboBox::AdjustToContents); bar->addWidget(template_);
    const auto objects = [](const ProjectDocument& d) -> const std::vector<StreetSegment>& { return d.network.streetSegments; };
    ObjectTableModel model{
        {{"id", "editorColumnId", CellKind::id, {}, {}},
         {"name", "editorColumnName", CellKind::text, fieldEdit<StreetSegment>(objects, [](auto& d, StreetSegment x) { putStreetSegment(d, std::move(x)); }, [](auto& x, const auto& v) { x.name = v.toStdString(); }), "editorEditStreetSegment"},
         {"template", "editorStreetSegmentTemplateColumn", CellKind::text, {}, {}},
         {"lanes", "editorStreetSegmentLanes", CellKind::text, {}, {}},
         {"links", "editorStreetSegmentLinks", CellKind::number, {}, {}},
         {"status", "editorStreetSegmentStatus", CellKind::text, {}, {}}},
        [objects](const ProjectDocument& d) { return objects(d).size(); }, [this](const ProjectDocument&) { return tableRows(); }};
    layout->addWidget(objectTable("editorStreetSegmentTable", std::move(model)));
    // Every selected row in table order, one Undo step; one refusal leaves the whole Command unapplied (D385).
    bar->addAction(action("editorApplyTemplate", [this] {
        const auto ids = selectedIds(); if (ids.empty()) return;
        const auto installed = hooks_.crossSectionRows();
        context_.execute("editorApplyTemplate", [&](auto& d) { for (const auto& id : ids) applyTemplate(d, id, installed); });
    }));
    // S3.4 (D308): the two Links selected on the canvas, the first the forward one.
    bar->addAction(action("editorJoinOppositeLinks", [this] {
        const auto links = selectedLinks(); if (links.size() != 2) return;
        std::string id;
        if (context_.execute("editorJoinOppositeLinks", [&](auto& d) { id = joinOppositeLinks(d, links[0], links[1]); })) {
            context_.show(this);
            selectRow(id);
        }
    }));
    // The combo's template on every selected row, without generating a Link; "(no template)" clears it.
    bar->addAction(action("editorAssignTemplate", [this] {
        const auto ids = selectedIds(); if (ids.empty()) return;
        const auto installed = hooks_.crossSectionRows();
        context_.execute("editorAssignTemplate", [&](auto& d) { assignTemplate(d, ids, chosenTemplate(d, installed), installed); });
    }));
    bar->addAction(action("editorFindCrossings", [this] { hooks_.findCrossings(); })); // S3.5 (D309)
    bar->addAction(action("editorSeamChecks", [this] { hooks_.seamChecks(); })); // S3.7 (D312)
    bar->addAction(action("editorJunctionCrossSection",[this] {
        const auto id=selected();if(id.empty())return;
        try {
            const auto& d=context_.document();const auto& roads=d.network.streetSegments;
            const auto r=std::find_if(roads.begin(),roads.end(),[&](const auto& r){return r.id==id;});if(r==roads.end())return;
            NodeFillCatalogs catalogs{hooks_.crossSectionRows(),{},hooks_.priorityDefaults()};
            for(const auto& t:resolveLinkTypes(d.definition.value_or(AuthoringDefinition{}),context_.data))catalogs.types.push_back(t.type);
            for(const auto& t:resolveJunctionTemplates(d.definition.value_or(AuthoringDefinition{}),context_.data))catalogs.junctionTemplates.push_back(t.type);
            const auto changed=editJunctionCrossSection(this,*r,catalogs.templates,[this](const char* key){return text(key);});if(!changed)return;
            const auto preview=junctionCrossSectionPreview(context_.document(),{*changed},catalogs);
            if(!confirmJunctionEdit(this,preview,[this](const char* key){return text(key);}))return;
            context_.executeGenerated("editorJunctionCrossSection",[&](auto& x){changeJunctionCrossSections(x,{*changed},catalogs);});
        }catch(const std::exception& e){context_.showError(e);}
    }));
    bar->addAction(editAction("editorEditStreetSegment", [this](const auto& id) { edit(id); }));
    bar->addAction(deleteEach("editorDeleteStreetSegment", [](auto& d, const auto& id) { deleteStreetSegment(d, id); }));
    // D433: the Links the chosen template would generate along the centreline being drawn.
    connect(template_, &QComboBox::currentIndexChanged, this, [this] { hooks_.redraw(); });
    connect(tab_.table, &QTableWidget::itemSelectionChanged, this, [this] { context_.selectionChanged(); });
}
void StreetSegmentsPanel::translate() {
    objects_->translate();
    actions_.at("editorJoinOppositeLinks")->setToolTip(text("editorJoinOppositeLinksHelp"));
    template_->setToolTip(text("editorStreetSegmentTemplateHelp")); template_->setAccessibleName(text("editorStreetSegmentTemplateHelp"));
    tab_.invalidate();
}
std::vector<std::string> StreetSegmentsPanel::selectedLinks() const {
    std::vector<std::string> links;
    const auto& n = context_.document().network;
    for (const auto& id : context_.selection())
        if (std::any_of(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == id; })) links.push_back(id);
    return links;
}
std::vector<TableRow> StreetSegmentsPanel::tableRows() const {
    const auto sections = hooks_.crossSectionRows();
    std::vector<TableRow> shown;
    for (const auto& road : context_.document().network.streetSegments) {
        const auto* section = findSection(sections, road.crossSectionId);
        QString lanes = QStringLiteral("—");
        if (section) {
            const int forward = road.overrides.lanesForward.value_or(section->lanesForward);
            lanes = section->directions == 2 ? QStringLiteral("%1 + %2").arg(forward).arg(road.overrides.lanesBackward.value_or(section->lanesBackward))
                                             : QString::number(forward);
        }
        QString status;
        switch (streetSegmentStatus(road, sections)) {
        case StreetSegmentStatus::noTemplate: status = text("editorStreetSegmentStatusNoTemplate"); break;
        case StreetSegmentStatus::unknownTemplate: status = text("STREET_SEGMENT_CROSS_SECTION_UNKNOWN"); break;
        case StreetSegmentStatus::notApplied: status = text("editorStreetSegmentStatusNotApplied"); break;
        case StreetSegmentStatus::applied: status = text("editorStreetSegmentStatusApplied"); break;
        case StreetSegmentStatus::detached: status = text("editorStreetSegmentStatusDetached").arg(road.links.size()).arg(section->directions); break;
        }
        shown.push_back({road.id, {QString::fromStdString(road.id), QString::fromStdString(road.name),
            QString::fromStdString(road.crossSectionId.value_or("")), lanes, QString::number(road.links.size()), status}});
    }
    return shown;
}
void StreetSegmentsPanel::refresh() {
    const auto& roads = context_.document().network.streetSegments;
    const auto sections = hooks_.crossSectionRows();
    if (stale()) {
        {
            // The template the tool draws with: kept by id across a refresh, "(none)" when it went.
            const auto chosen = template_->currentData().toString();
            const QSignalBlocker block(template_);
            // D433: Default first and chosen unless the author picks another; "(no template)" still draws a bare centreline.
            template_->clear(); template_->addItem(hooks_.defaultTemplateLabel(), QStringLiteral("@default"));
            template_->addItem(text("editorStreetSegmentNoTemplate"), QString());
            for (const auto& s : sections)
                template_->addItem(QString::fromStdString(s.name.empty() ? s.id : s.name + " (" + s.id + ")"), QString::fromStdString(s.id));
            template_->setCurrentIndex(std::max(0, template_->findData(chosen.isNull() ? QStringLiteral("@default") : chosen)));
        }
        tab_.revision = context_.revision();
    }
    refreshObjects();
    const auto id = selected();
    const auto road = std::find_if(roads.begin(), roads.end(), [&](const auto& x) { return x.id == id; });
    hooks_.highlight(road == roads.end() ? std::string{} : id,
                                road != roads.end() && streetSegmentStatus(*road, sections) == StreetSegmentStatus::detached);
    actions_.at("editorJunctionCrossSection")->setEnabled(road != roads.end());
    for (const auto* key : {"editorApplyTemplate", "editorAssignTemplate"}) actions_.at(key)->setEnabled(!selectedIds().empty());
    actions_.at("editorJoinOppositeLinks")->setEnabled(selectedLinks().size() == 2);
}
void StreetSegmentsPanel::edit(const std::string& id) {
    const auto& roads = context_.document().network.streetSegments;
    const auto found = std::find_if(roads.begin(), roads.end(), [&](const auto& r) { return r.id == id; });
    if (found == roads.end()) return;
    auto road = *found;
    const auto sections = hooks_.crossSectionRows();
    QDialog dialog(this); dialog.setObjectName("editorStreetSegmentDialog"); dialog.setWindowTitle(text("editorEditStreetSegment"));
    auto* form = new QFormLayout(&dialog);
    form->setContentsMargins(editorDesign::space3, editorDesign::space3, editorDesign::space3, editorDesign::space3);
    auto* name = new QLineEdit(QString::fromStdString(road.name), &dialog); name->setObjectName("editorStreetSegmentName");
    auto* section = new QComboBox(&dialog); section->setObjectName("editorStreetSegmentSection");
    section->addItem(text("editorStreetSegmentNoTemplate"), QString());
    for (const auto& s : sections) section->addItem(QString::fromStdString(s.name.empty() ? s.id : s.name + " (" + s.id + ")"), QString::fromStdString(s.id));
    const auto current = QString::fromStdString(road.crossSectionId.value_or(""));
    if (section->findData(current) < 0) section->addItem(current + " " + text("editorBehaviourMissing"), current);
    section->setCurrentIndex(section->findData(current));
    // An override left at its lowest value shows "from template" and stores nothing.
    const auto fromTemplate = text("editorStreetSegmentFromTemplate");
    const auto count = [&](const char* object, const std::optional<int>& value) {
        auto* box = new QSpinBox(&dialog); box->setObjectName(object); box->setRange(0, 12);
        box->setSpecialValueText(fromTemplate); box->setValue(value.value_or(0)); return box;
    };
    const auto metres = [&](const char* object, const std::optional<double>& value, double low, double high) {
        auto* box = new QDoubleSpinBox(&dialog); box->setObjectName(object); box->setRange(low, high); box->setDecimals(2);
        box->setSingleStep(0.25); box->setSuffix(" m"); box->setSpecialValueText(fromTemplate); box->setValue(value.value_or(low)); return box;
    };
    auto* forward = count("editorStreetSegmentLanesForward", road.overrides.lanesForward);
    auto* backward = count("editorStreetSegmentLanesBackward", road.overrides.lanesBackward);
    auto* width = metres("editorStreetSegmentLaneWidth", road.overrides.laneWidth, 0, 10);
    auto* median = metres("editorStreetSegmentMedian", road.overrides.median, -0.01, 100);
    form->addRow(text("editorColumnName"), name); form->addRow(text("editorStreetSegmentTemplateColumn"), section);
    form->addRow(text("editorStreetSegmentLanesForward"), forward); form->addRow(text("editorStreetSegmentLanesBackward"), backward);
    form->addRow(text("editorStreetSegmentLaneWidth"), width); form->addRow(text("editorStreetSegmentMedian"), median);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, &dialog);
    buttons->button(QDialogButtonBox::Ok)->setText(text("editorConfirm"));
    buttons->button(QDialogButtonBox::Cancel)->setText(text("editorCancel"));
    form->addRow(buttons);
    connect(buttons, &QDialogButtonBox::accepted, &dialog, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    if (dialog.exec() != QDialog::Accepted) return;
    road.name = name->text().toStdString();
    const auto chosen = section->currentData().toString().toStdString();
    road.crossSectionId = chosen.empty() ? std::nullopt : std::optional(chosen);
    const auto lanes = [](QSpinBox* box) { return box->value() == box->minimum() ? std::nullopt : std::optional(box->value()); };
    const auto length = [](QDoubleSpinBox* box) { return box->value() == box->minimum() ? std::nullopt : std::optional(box->value()); };
    road.overrides = {lanes(forward), lanes(backward), length(width), length(median)};
    context_.execute("editorEditStreetSegment", [&](auto& d) { putStreetSegment(d, road); });
}
std::optional<std::string> StreetSegmentsPanel::chosenTemplate(ProjectDocument& d, const std::vector<CrossSection>& installed) const {
    const auto chosen = template_->currentData().toString().toStdString();
    if (chosen.empty()) return std::nullopt;
    if (chosen != "@default") return chosen;
    // D433: reuse a catalog template with exactly the Default's lanes and width, else add one.
    auto wanted = hooks_.defaultCrossSection();
    for (const auto& s : installed) {
        auto same = s; same.id.clear();
        if (same == wanted) return s.id;
    }
    return putCrossSection(d, std::move(wanted), installed);
}
std::vector<Link> StreetSegmentsPanel::preview(const std::vector<Point>& centreline) const {
    std::vector<Link> links;
    const auto chosen = template_->currentData().toString().toStdString();
    if (chosen.empty()) return links; // "(no template)": a bare centreline
    try {
        const bool fallbackChosen = chosen == "@default";
        const StreetSegment road{"", "", centreline, fallbackChosen ? std::nullopt : std::optional(chosen), 0, {}, {}};
        const auto installed = hooks_.crossSectionRows();
        const auto fallback = hooks_.defaultCrossSection();
        const auto* section = fallbackChosen ? &fallback : streetSegmentTemplate(context_.document(), road, installed);
        if (!section) return links;
        for (const auto& generated : templateLinks(context_.document().network, road, *section)) {
            Link link{"", generated.geometry, {}};
            for (std::size_t k = 0; k < generated.widths.size(); ++k) link.lanes.push_back({"preview-" + std::to_string(k), generated.widths[k]});
            links.push_back(std::move(link));
        }
    } catch (const std::exception&) { links.clear(); }
    return links;
}
bool StreetSegmentsPanel::commitTool(std::vector<Point> centreline, int level) {
    const auto installed = hooks_.crossSectionRows();
    std::string id;
    if (!context_.execute("editorStreetSegmentTool", [&](auto& d) {
            const auto section = chosenTemplate(d, installed); // D433: Default is added in this Undo step
            id = putStreetSegment(d, StreetSegment{"", "", std::move(centreline), section, level, {}, {}});
            if (section) applyTemplate(d, id, installed);
        })) return false;
    context_.show(this);
    selectRow(id);
    return true;
}
}
