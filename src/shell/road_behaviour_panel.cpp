#include "road_behaviour_panel.hpp"
#include "editor_interaction.hpp"
#include "../editor/ui_design_tokens.hpp"
#include "../commands/behaviour_commands.hpp"
#include "../project/behaviour_library.hpp"
#include <QAction>
#include <QComboBox>
#include <QFormLayout>
#include <QSignalBlocker>
#include <QStringList>
#include <algorithm>

// D695: the road behaviour section, moved off EditorWindow (editor_behaviour.cpp and the window's
// refresh) behind ObjectTabContext and the window's row hook. Its behaviour is unchanged.
namespace multra {
RoadBehaviourPanel::RoadBehaviourPanel(QWidget* parent,ObjectTabContext context,std::function<void(QFormLayout*,const std::string&,QWidget*)> row)
    : QWidget(parent),context_(std::move(context)) {
    auto* form = new QFormLayout(this); form->setContentsMargins(0, 0, 0, 0); form->setRowWrapPolicy(QFormLayout::WrapLongRows);
    form->setHorizontalSpacing(editorDesign::space2); // the shared Properties column (D195)
    type_ = new QComboBox(this); row(form, "editorBehaviourType", type_);
    auto* apply = new ElidingToolButton(this); apply->setToolButtonStyle(Qt::ToolButtonTextOnly);
    apply_ = context_.action("editorApplyBehaviourType", [this] {
        const auto roads = selectedRoads();
        const auto chosen = type_->currentData().toString().toStdString();
        const auto value = chosen.empty() ? std::optional<std::string>{} : std::optional<std::string>(chosen);
        context_.execute("editorApplyBehaviourType", [&](auto& d) { for (const auto& id : roads) assignBehaviourType(d, id, value); });
    });
    apply->setDefaultAction(apply_); form->addRow(apply);
    auto* effective = new ReflowLabel(this); effective->setObjectName("editorEffectiveBehaviour");
    effective->setWordWrap(true); form->addRow(effective); effective_ = effective;
}
std::vector<std::string> RoadBehaviourPanel::selectedRoads() const {
    std::vector<std::string> roads;
    const auto& n = context_.document().network;
    for (const auto& id : context_.selection())
        if (std::any_of(n.links.begin(), n.links.end(), [&](const auto& l) { return l.id == id; }) ||
            std::any_of(n.connectors.begin(), n.connectors.end(), [&](const auto& c) { return c.id == id; }))
            roads.push_back(id);
    return roads;
}
void RoadBehaviourPanel::refresh() {
    const auto& doc = context_.document();
    const auto roads = selectedRoads();
    const bool owned = doc.definition && !doc.definition->externalBehaviours && !doc.definition->externalVehicleTypes;
    std::optional<std::string> current;
    for (const auto& l : doc.network.links) if (!roads.empty() && l.id == roads.front()) current = l.behaviourTypeId;
    for (const auto& c : doc.network.connectors) if (!roads.empty() && c.id == roads.front()) current = c.behaviourTypeId;
    {
        const QSignalBlocker block(type_);
        type_->clear(); type_->addItem(context_.text("editorBehaviourInherit"), QString());
        if (doc.definition) for (const auto& t : doc.definition->linkBehaviourTypes)
            type_->addItem(t.name.empty() ? QString::fromStdString(t.id)
                                          : QString::fromStdString(t.name + " (" + t.id + ")"), QString::fromStdString(t.id));
        const auto value = QString::fromStdString(current.value_or(""));
        if (type_->findData(value) < 0) type_->addItem(value + " " + context_.text("editorBehaviourMissing"), value);
        type_->setCurrentIndex(type_->findData(value));
    }
    const bool usable = owned && !roads.empty();
    type_->setEnabled(usable); apply_->setEnabled(usable);
    if (roads.empty()) { effective_->clear(); return; }
    if (!owned) { effective_->setText(context_.text("EDIT_EXTERNAL_CATALOG")); return; }
    // Effective vs inherited, by the same precedence the compiler uses.
    QStringList lines;
    try {
        for (const auto& r : effectiveRoadBehaviours(*doc.definition, current)) {
            const char* source = r.source == BehaviourSource::classOverride ? "editorBehaviourSourceOverride"
                               : r.source == BehaviourSource::typeDefault ? "editorBehaviourSourceDefault" : "editorBehaviourSourceInherited";
            lines << QString::fromStdString(r.vehicleTypeId + ": " + r.behaviourId) + " · " + context_.text(source);
        }
    } catch (const std::exception& e) { lines << context_.text(e.what()); }
    effective_->setText(context_.text("editorEffectiveBehaviour") + "\n" + lines.join("\n"));
}
}
