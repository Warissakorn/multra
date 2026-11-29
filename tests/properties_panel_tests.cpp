#include "panel_test_support.hpp"
#include "../src/shell/connector_panel.hpp"
#include "../src/shell/link_panel.hpp"
#include "../src/shell/background_panel.hpp"
#include "../src/shell/selection_summary.hpp"
#include "../src/shell/appearance_panel.hpp"
#include "../src/shell/road_behaviour_panel.hpp"
#include "../src/project/display.hpp"
#include <QFile>
#include <QImage>
#include <QTemporaryDir>
#include <QApplication>
#include <QCheckBox>
#include <QComboBox>
#include <QDialog>
#include <QDialogButtonBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLabel>
#include <QMessageBox>
#include <QSpinBox>
#include <QLineEdit>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <algorithm>
#include <fstream>
#include <iostream>
#include <stdexcept>
using namespace multra;
using namespace multra::test;
// D688-D691: the Properties pages built over FakeObjectTabContext and stand-in PropertiesHooks, with no
// EditorWindow. Split from object_tab_panel_tests.cpp (D691).
namespace {
// D689: stand-in Properties hooks: a plain labelled row named by its key, and records of what the page
// registered and reported.
struct StandIn {
    std::vector<std::function<void()>> validations; std::vector<std::string> translated; QString info;
    PropertiesHooks properties(std::function<void(const std::string&)> select) {
        return {[](QFormLayout* form, const std::string& key, QWidget* field) {
                    field->setObjectName(QString::fromStdString(key)); form->addRow(QString::fromStdString(key), field); },
                [this](QLabel*, const std::string& key) { translated.push_back(key); },
                [this](std::function<void()> validate) { validations.push_back(std::move(validate)); },
                std::move(select),
                [this](const QString& text) { info = text; }};
    }
};

// D688: the Connector Properties page over the fake context and stand-in hooks: what it shows for the
// selected connector, Apply's one step that keeps untouched stations, the widths check, intermediate
// points, the empty creation form, Create from a picked source, and Delete after its question.
void connectorPage(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto& network = [&]() -> const Network& { return fake.history.document().network; };
    StandIn hooks;
    ConnectorPanel panel(nullptr, fake.context(), hooks.properties([&](const std::string& id) { fake.selection = {id}; panel.refresh(); }),
                         [] { return std::string("editorConnectorCanvasHint"); });
    auto& validations = hooks.validations; auto& translated = hooks.translated; auto& info = hooks.info;
    fake.refresh = [&] { panel.refresh(); };
    const auto field = [&]<class T>(T*, const char* name) { auto* f = panel.findChild<T*>(name); require(f, name); return f; };
    auto* widths = field((QLineEdit*)nullptr, "editorConnectorWidths");
    auto* points = field((QSpinBox*)nullptr, "editorConnectorPoints");
    auto* fromCount = field((QSpinBox*)nullptr, "editorFromLaneCount");
    auto* hint = field((QLabel*)nullptr, "editorConnectorHint");
    require(validations.size() == 1 && translated.size() == 3, "The page did not register its check and labels through the hooks");

    // Nothing selected: the creation form only.
    panel.refresh();
    require(!panel.shown() && !fake.actions.at("editorApplyConnector")->isEnabled() && fake.actions.at("editorCreateConnector")->isEnabled(),
            "The empty page does not offer only Create");
    require(!widths->isEnabled() && !points->isEnabled() && fromCount->value() == 1, "The empty page is not a fresh creation form");
    require(hint->text() == "editorConnectorCanvasHint", "The hint does not follow the hook");

    // The selected connector is shown, with its counts, points and summary.
    fake.selection = {"connector-11"}; panel.refresh();
    const auto* shown = panel.shown();
    require(shown && shown->id == "connector-11" && fromCount->value() == shown->fromLaneCount, "The selected connector is not shown");
    require(points->value() == static_cast<int>(shown->geometry.size()) - 2 && !info.isEmpty(), "Points or the summary are not shown");
    require(fake.actions.at("editorApplyConnector")->isEnabled() && widths->isEnabled(), "The connector's actions are not offered");

    // The widths check: one width for two lanes is marked invalid; two are valid.
    widths->setText("3.5");
    require(widths->property("validationState").toString() == "invalid", "One width for two lanes is not marked");
    widths->setText("3.5, 3.25");
    require(widths->property("validationState").toString() == "valid", "Two widths for two lanes are marked");

    // Apply: one step; the widths are written and an untouched station is kept exactly.
    const auto before = *shown;
    fake.actions.at("editorApplyConnector")->trigger();
    const auto& applied = network().connectors.front();
    require(fake.history.undoName() == "editorApplyConnector" && applied.laneWidths == std::vector<double>{3.5, 3.25}, "Apply was not one step with the widths");
    require(applied.from == before.from && applied.to == before.to, "An untouched Apply rewrote an attachment");

    // Intermediate points: one step that re-lays the connector.
    points->setValue(points->value() + 1);
    require(fake.history.undoName() == "editorConnectorPoints" && network().connectors.front().geometry.size() == before.geometry.size() + 1,
            "Changing the points was not one step");

    // Delete asks first: No keeps it, Yes removes it in one step.
    for (const bool yes : {false, true}) {
        bool ran = false;
        QTimer::singleShot(0, [&] {
            auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget()); require(box, "Delete did not ask");
            box->button(yes ? QMessageBox::Yes : QMessageBox::No)->click(); ran = true;
        });
        fake.actions.at("editorDeleteConnector")->trigger();
        require(ran, "Delete did not ask");
        const bool gone = std::none_of(network().connectors.begin(), network().connectors.end(), [&](const auto& c) { return c.id == before.id; });
        require(gone == yes, yes ? "Yes did not delete the connector" : "No deleted the connector");
    }
    require(fake.history.undoName() == "editorDeleteConnector", "Delete was not one step");

    // Create from a picked source: one step, one lane, selected through the hook. While the deleted
    // connector is restored, the same lanes are a duplicate and are refused. The forcing first: it is back.
    fake.history.undo(); fake.selection.clear(); panel.refresh();
    require(network().connectors.front().id == before.id, "Undo did not restore the connector");
    const auto count = network().connectors.size(); const auto errors = fake.errors.size();
    panel.pickSource(before.from);
    require(fromCount->value() == 1, "A picked source did not start at one lane");
    panel.create(before.from, before.to);
    require(network().connectors.size() == count && fake.errors.size() == errors + 1 && fake.errors.back() == "DUPLICATE_CONNECTION",
            "A duplicate connection was not refused");
    fake.history.redo(); fake.refresh();
    panel.create(before.from, before.to);
    require(network().connectors.size() == count && fake.history.undoName() == "editorCreateConnector", "Create was not one step");
    require(panel.shown() && panel.shown()->id == network().connectors.back().id && panel.shown()->fromLaneCount == 1,
            "The created connector is not selected, or not one lane");
}
// D689: the Link Properties page over the fake context: the drawing lanes it reports and keeps, what it
// shows for the selected Link, Apply lanes (one width for every lane, a wrong count refused), a refused
// marking name, a geometry edit, and a split that selects the new Link.
void linkPage(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto& network = [&]() -> const Network& { return fake.history.document().network; };
    StandIn hooks; std::vector<std::pair<int, double>> drawn;
    LinkPanel panel(nullptr, fake.context(), hooks.properties([&](const std::string& id) { fake.selection = {id}; panel.refresh(); }),
                    LinkPanelHooks{[&](int lanes, double width) { drawn.push_back({lanes, width}); }});
    fake.refresh = [&] { panel.refresh(); };
    const auto field = [&]<class T>(T*, const char* name) { auto* f = panel.findChild<T*>(name); require(f, name); return f; };
    auto* widths = field((QLineEdit*)nullptr, "editorLaneWidths");
    auto* markings = field((QLineEdit*)nullptr, "editorLinkMarkings");
    auto* count = field((QSpinBox*)nullptr, "editorLaneCount");
    auto* split = field((QDoubleSpinBox*)nullptr, "editorSplitDistance");
    require(drawn.empty(), "The page reported lanes while being built");
    require(panel.laneCount() == 2 && panel.defaultWidth() == 3.5, "The drawing lanes do not start at two of 3.5 m");

    // The drawing lanes: set, kept and reported.
    panel.setDrawingLanes(3, 3.0);
    require(panel.laneCount() == 3 && panel.defaultWidth() == 3.0 && !drawn.empty() && drawn.back() == std::pair{3, 3.0},
            "Setting the drawing lanes was not kept or reported");

    // Nothing selected.
    panel.refresh();
    require(!panel.shown() && !fake.actions.at("editorApplyLanes")->isEnabled() && !widths->isEnabled(), "The empty page offers a Link edit");
    require(hooks.info == "editorNoSelection" && widths->text().isEmpty(), "The empty page is not cleared");

    // link-1 is shown.
    fake.selection = {"link-1"}; panel.refresh();
    const auto* link = panel.shown();
    require(link && link->id == "link-1" && count->value() == static_cast<int>(link->lanes.size()), "The selected Link is not shown");
    require(!widths->text().isEmpty() && !hooks.info.isEmpty() && hooks.info != "editorNoSelection", "Widths or the summary are not shown");
    const auto lanes = link->lanes.size();
    require(lanes >= 2, "link-1 needs two lanes");

    // Apply lanes: one width is every lane's, in one step.
    widths->setText("3.25");
    fake.actions.at("editorApplyLanes")->trigger();
    require(fake.history.undoName() == "editorApplyLanes", "Apply lanes was not one step");
    for (const auto& lane : network().links.front().lanes) require(lane.width == 3.25, "One width did not reach every lane");

    // A wrong count is marked and refused. The forcing first: the field is marked invalid.
    const auto kept = fake.history.revision(); auto errors = fake.errors.size();
    widths->setText("3, 3, 3, 3, 3");
    require(widths->property("validationState").toString() == "invalid", "Five widths for two lanes are not marked");
    fake.actions.at("editorApplyLanes")->trigger();
    require(fake.errors.size() == errors + 1 && fake.errors.back() == "EDIT_LANES" && fake.history.revision() == kept, "A wrong count was not refused");

    // An unknown marking name is refused and changes nothing.
    errors = fake.errors.size();
    markings->setText("zigzag");
    fake.actions.at("editorApplyLinkMarkings")->trigger();
    require(fake.errors.size() == errors + 1 && fake.history.revision() == kept, "An unknown marking was not refused");

    // A geometry edit on the shown Link: one step.
    panel.refresh();
    const auto points = network().links.front().geometry.size();
    fake.actions.at("editorAddLinkPoint")->trigger();
    require(fake.history.undoName() == "editorAddLinkPoint" && network().links.front().geometry.size() == points + 1, "Add point was not one step");

    // D690: the posted speed and Macro type act on every selected Link, as one step.
    auto* speed = field((QLineEdit*)nullptr, "editorLinkSpeed");
    auto* type = field((QComboBox*)nullptr, "editorLinkType");
    fake.selection = {"link-1", "link-20"}; panel.refresh();
    require(speed->isEnabled() && type->isEnabled(), "The type rows are disabled with Links selected");
    speed->setText("50"); emit speed->editingFinished();
    const auto speedOf = [&](const char* id) { for (const auto& l : network().links) if (l.id == id) return l.speedLimit; return std::optional<double>{}; };
    require(fake.history.undoName() == "editorApplyLinkSpeed" && speedOf("link-1") == 50 && speedOf("link-20") == 50,
            "The speed did not reach both Links in one step");
    errors = fake.errors.size(); const auto speedKept = fake.history.revision();
    speed->setText("fast"); emit speed->editingFinished();
    require(fake.errors.size() == errors + 1 && fake.errors.back() == "INVALID_LINK_SPEED" && fake.history.revision() == speedKept,
            "A speed that is not a number was not refused");
    require(speed->text() == "50", "A refused speed was not put back");
    require(type->count() >= 1 && type->itemData(0).toString().isEmpty(), "The type list does not start with none");
    require(type->count() > 1, "The installed link types are not listed"); // data/link-types ships several
    {
        type->setCurrentIndex(1); emit type->activated(1);
        const auto chosen = type->itemData(1).toString().toStdString();
        for (const auto* id : {"link-1", "link-20"})
            require(std::any_of(network().links.begin(), network().links.end(), [&](const auto& l) { return l.id == id && l.linkTypeId == chosen; }),
                    "The type did not reach both Links");
        require(fake.history.undoName() == "editorApplyLinkType", "The type was not one step");
    }
    fake.selection = {"link-1"}; panel.refresh();

    // Split: one step, and the new downstream Link becomes the selection.
    const auto linkCount = network().links.size();
    split->setValue(10);
    fake.actions.at("editorSplitHere")->trigger();
    require(fake.history.undoName() == "editorSplitHere" && network().links.size() == linkCount + 1, "Split was not one step");
    require(panel.shown() && panel.shown()->id != "link-1", "The split did not select the new Link");
}
// D691: the Background image page over the fake context: a cancelled choice does nothing, an image is
// imported as one step and the canvas fitted, a file Qt cannot read is refused, Apply writes the
// placement, refresh shows it, and Remove clears the image.
void backgroundPage(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto& background = [&]() -> const BackgroundImage& { return fake.history.document().background; };
    QTemporaryDir temp; require(temp.isValid(), "Temporary directory unavailable");
    const auto picture = temp.filePath("plan.png"), broken = temp.filePath("plan.txt");
    { QImage image(4, 3, QImage::Format_RGB32); image.fill(Qt::red); require(image.save(picture, "PNG"), "The test image was not written"); }
    { QFile f(broken); require(f.open(QIODevice::WriteOnly) && f.write("not an image") > 0, "The broken file was not written"); }
    StandIn hooks; QString chosen; int fitted = 0;
    BackgroundPanel panel(nullptr, fake.context(), hooks.properties([](const std::string&) {}),
                          BackgroundPanelHooks{[&] { return chosen; }, [&] { ++fitted; }});
    fake.refresh = [&] { panel.refresh(); };
    const auto field = [&](const char* name) { auto* f = panel.findChild<QDoubleSpinBox*>(name); require(f, name); return f; };
    require(background().pngBase64->empty(), "The fixture already has a background");

    // A cancelled choice writes nothing and fits nothing.
    const auto start = fake.history.revision();
    fake.actions.at("editorImportImage")->trigger();
    require(fake.history.revision() == start && fitted == 0, "A cancelled import did something");

    // An image: one step, stored as PNG, the canvas fitted.
    chosen = picture;
    fake.actions.at("editorImportImage")->trigger();
    require(fake.history.undoName() == "editorImportImage" && !background().pngBase64->empty() && fitted == 1, "The image was not imported in one step");
    const auto png = QByteArray::fromBase64(QByteArray::fromStdString(*background().pngBase64));
    require(QImage::fromData(png, "PNG").size() == QSize(4, 3), "The stored image is not the imported PNG");

    // A file Qt cannot read is refused. The forcing first: it is not an image.
    require(QImage(broken).isNull(), "The broken file reads as an image");
    const auto kept = fake.history.revision(); const auto errors = fake.errors.size();
    require(!panel.import(broken), "A broken file was imported");
    require(fake.errors.size() == errors + 1 && fake.errors.back() == "EDIT_BACKGROUND_INVALID" && fake.history.revision() == kept,
            "A broken file was not refused");

    // Apply writes the placement in one step; refresh shows the document's.
    field("editorImageX")->setValue(12.5); field("editorImageY")->setValue(-4); field("editorImageScale")->setValue(0.25);
    field("editorImageRotation")->setValue(30); field("editorImageOpacity")->setValue(0.8);
    fake.actions.at("editorApplyImage")->trigger();
    require(fake.history.undoName() == "editorApplyImage", "Apply was not one step");
    require(background().x == 12.5 && background().y == -4 && background().metresPerPixel == 0.25 && background().rotation == 30 &&
            background().opacity == 0.8, "Apply did not write the placement");
    fake.history.undo(); fake.refresh();
    require(field("editorImageX")->value() == 0 && field("editorImageScale")->value() == 1, "Refresh does not show the document's placement");
    fake.history.redo(); fake.refresh();

    // Remove clears the image and its placement.
    fake.actions.at("editorRemoveImage")->trigger();
    require(fake.history.undoName() == "editorRemoveImage" && background() == BackgroundImage{}, "Remove did not clear the background");
}
// D692: the summary block over the fake context: No. and Name follow the last selected object, a changed
// name is one step on a Link or a Connector, an unchanged one (focus leaving the field) is none.
void summaryBlock(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    SelectionSummary summary(nullptr, fake.context(), [](QFormLayout* form, const std::string& key, QWidget* field) {
        field->setObjectName(QString::fromStdString(key)); form->addRow(QString::fromStdString(key), field); });
    fake.refresh = [&] { summary.refresh(); };
    auto* id = summary.idField(); auto* name = summary.nameField();
    require(id->objectName() == "editorId" && name->objectName() == "editorName" && id->isReadOnly(), "The fields are not built through the row hook");
    summary.refresh();
    require(id->text().isEmpty() && !name->isEnabled(), "Nothing selected still shows an object");

    fake.selection = {"connector-11", "link-1"}; summary.refresh();
    require(id->text() == "link-1" && name->isEnabled() && name->text().toStdString() == network(fake).links.front().name,
            "No. and Name do not follow the last selected object");
    const auto start = fake.history.revision();
    emit name->editingFinished();
    require(fake.history.revision() == start, "An unchanged name made a step");
    name->setText("Renamed approach"); emit name->editingFinished();
    require(fake.history.undoName() == "editorName" && network(fake).links.front().name == "Renamed approach", "Renaming a Link was not one step");

    fake.selection = {"connector-11"}; summary.refresh();
    require(name->text() == "West taper", "A connector's name is not shown");
    name->setText("Taper"); emit name->editingFinished();
    require(network(fake).connectors.front().name == "Taper", "Renaming a Connector failed");

    summary.setInfo("12.00 m");
    require(summary.findChildren<QLabel*>().size() >= 1, "The summary has no line");
}
// D693: the Network and appearance section over the fake context and the installed display catalog:
// drivingSide is one step on change, Apply sets the shown Link's level and display type in one step,
// and the chosen values are what a newly drawn Link would get.
void appearanceSection(const std::filesystem::path& data) {
    test::FakeObjectTabContext fake(fixture(data), data);
    const auto catalog = loadDisplayCatalog(data);
    require(catalog.types.size() > 1, "The installed catalog needs two display types");
    StandIn hooks;
    AppearancePanel panel(nullptr, fake.context(), hooks.properties([](const std::string&) {}),
                          AppearancePanelHooks{[&]() -> const DisplayCatalog& { return catalog; }, [] { return std::string("en"); }});
    fake.refresh = [&] { panel.refresh(); };
    auto* side = panel.findChild<QComboBox*>("editorDrivingSide"); require(side, "No driving side");
    auto* display = panel.findChild<QComboBox*>("editorDisplayType"); require(display, "No display type");
    auto* apply = fake.actions.at("editorApplyDisplay");
    panel.translate(); panel.refresh();
    require(side->itemText(0) == "editorLeft" && side->itemText(1) == "editorRight", "The sides are not translated by key");
    require(display->count() == static_cast<int>(catalog.types.size()) && !apply->isEnabled(), "The catalog is not listed, or Apply is offered for nothing");

    // Apply: the shown Link's display type in one step; it is also what a new Link would get.
    fake.selection = {"link-1"}; panel.refresh();
    require(apply->isEnabled() && panel.displayType() == network(fake).links.front().displayType, "The shown Link's appearance is not shown");
    const int other = display->currentIndex() == 0 ? 1 : 0;
    display->setCurrentIndex(other);
    const auto chosen = display->itemData(other).toString().toStdString();
    require(panel.displayType() == chosen, "The chosen type is not what a new Link would get");
    apply->trigger();
    require(fake.history.undoName() == "editorApplyDisplay" && network(fake).links.front().displayType == chosen, "Apply was not one step");

    // drivingSide: one step on change.
    const auto before = network(fake).drivingSide;
    side->setCurrentIndex(before == DrivingSide::left ? 1 : 0);
    require(fake.history.undoName() == "editorDrivingSide" && network(fake).drivingSide != before, "Changing the side was not one step");
    fake.history.undo(); fake.refresh();
    require(side->currentIndex() == (before == DrivingSide::left ? 0 : 1), "Refresh does not show the document's side");
}
// D695: the road behaviour section: with external catalogs it is disabled and says why; over project-owned
// ones it lists the project's road types, Apply assigns one to every selected road in one step, and the
// line below lists the effective behaviours.
void roadBehaviourSection(const std::filesystem::path& data) {
    const auto row = [](QFormLayout* form, const std::string& key, QWidget* field) {
        field->setObjectName(QString::fromStdString(key)); form->addRow(QString::fromStdString(key), field); };
    {
        test::FakeObjectTabContext fake(fixture(data), data);
        RoadBehaviourPanel panel(nullptr, fake.context(), row);
        fake.selection = {"link-1"}; panel.refresh();
        auto* effective = panel.findChild<QLabel*>("editorEffectiveBehaviour"); require(effective, "No effective line");
        const auto& def = fake.history.document().definition;
        require(!def || def->externalBehaviours || def->externalVehicleTypes, "four-leg-signalised owns its catalogs now");
        require(!fake.actions.at("editorApplyBehaviourType")->isEnabled() && effective->text() == "EDIT_EXTERNAL_CATALOG",
                "External catalogs do not disable the section with a reason");
    }
    test::FakeObjectTabContext fake(fixture(data, "lateral-lab"), data);
    RoadBehaviourPanel panel(nullptr, fake.context(), row);
    fake.refresh = [&] { panel.refresh(); };
    auto* type = panel.findChild<QComboBox*>("editorBehaviourType"); require(type, "No behaviour type");
    auto* effective = panel.findChild<QLabel*>("editorEffectiveBehaviour");
    const auto& n = network(fake);
    require(n.links.size() >= 2 && fake.history.document().definition->linkBehaviourTypes.size() == 1, "lateral-lab changed shape");
    panel.refresh();
    require(!fake.actions.at("editorApplyBehaviourType")->isEnabled() && effective->text().isEmpty(), "Nothing selected still offers Apply");
    fake.selection = {n.links[0].id, "not-a-road", n.links[1].id}; panel.refresh();
    require(panel.selectedRoads() == std::vector<std::string>{n.links[0].id, n.links[1].id}, "The selected roads are not the Links, in order");
    require(type->count() >= 2 && fake.actions.at("editorApplyBehaviourType")->isEnabled(), "The project's road type is not offered");
    require(effective->text().startsWith("editorEffectiveBehaviour"), "The effective behaviours are not listed");
    const auto id = fake.history.document().definition->linkBehaviourTypes.front().id;
    const int index = type->findData(QString::fromStdString(id)); require(index > 0, "The road type is not in the list");
    const bool already = n.links[0].behaviourTypeId == id && n.links[1].behaviourTypeId == id;
    type->setCurrentIndex(already ? 0 : index);
    fake.actions.at("editorApplyBehaviourType")->trigger();
    const std::optional<std::string> want = already ? std::nullopt : std::optional(id);
    require(fake.history.undoName() == "editorApplyBehaviourType" && network(fake).links[0].behaviourTypeId == want &&
            network(fake).links[1].behaviourTypeId == want, "Apply did not reach both roads in one step");
}
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    try {
        require(argc > 1, "Expected data directory");
        const std::filesystem::path data(argv[1]);
        connectorPage(data);
        linkPage(data);
        backgroundPage(data);
        summaryBlock(data);
        appearanceSection(data);
        roadBehaviourSection(data);
        std::cout << "properties panel tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "properties panel tests failed: " << e.what() << "\n";
        return 1;
    }
}
