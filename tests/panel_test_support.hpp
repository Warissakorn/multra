#pragma once
#include "fake_object_tab_context.hpp"
#include "../src/project/document.hpp"
#include <nlohmann/json.hpp>
#include <QApplication>
#include <QAction>
#include <QDialog>
#include <QMessageBox>
#include <QPushButton>
#include <QTableWidget>
#include <QTimer>
#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>

// D685, D691: what the panel suites share: a failing check, the shipped fixture, and an answer to the next dialog.
namespace multra::test {
inline const Network& network(const FakeObjectTabContext& fake) { return fake.history.document().network; }
inline void require(bool ok, const char* message) { if (!ok) { std::cerr << message << "\n"; throw std::runtime_error(message); } }
inline ProjectDocument fixture(const std::filesystem::path& data, const char* project = "four-leg-signalised") {
    std::ifstream in(data / "projects" / (std::string(project) + ".traffic.json"));
    require(in.good(), "Fixture missing");
    return parseDocument(nlohmann::json::parse(in));
}
// Answers the next modal dialog, which must be `name`; `ran` says it was reached.
inline void onDialog(const char* name, std::function<void(QDialog*)> answer, bool& ran) {
    QTimer::singleShot(0, [=, &ran] {
        auto* dialog = qobject_cast<QDialog*>(QApplication::activeModalWidget());
        require(dialog && dialog->objectName() == name, name);
        answer(dialog); ran = true;
    });
}
// A Delete that asks first (D851): nothing with no row, Cancel keeps the object, Confirm removes it in one step.
template <class Panel> void checkAskedDelete(FakeObjectTabContext& fake, Panel& panel, const std::string& id, const char* key) {
    const auto refresh = fake.refresh; fake.refresh = [&] { panel.refresh(); };
    const auto press = [&](bool yes) {
        bool asked = false;
        QTimer::singleShot(0, [&] {
            if (auto* box = qobject_cast<QMessageBox*>(QApplication::activeModalWidget())) {
                asked = true; require(box->button(QMessageBox::No) == box->defaultButton(), "Enter would confirm the delete");
                box->button(yes ? QMessageBox::Yes : QMessageBox::No)->click();
            }
        });
        fake.actions.at(key)->trigger(); QApplication::processEvents(); return asked;
    };
    const auto before = fake.history.revision();
    panel.clearSelection(); require(!press(true), "Delete with no row asked");
    require(panel.selectRow(id) && press(false), "Delete did not ask");
    require(fake.history.revision() == before && panel.selected() == id, "Cancel deleted the object or lost its row");
    require(press(true) && fake.history.undoName() == key, "Delete was not one step named after its action");
    require(!panel.selectRow(id), "The deleted object is still listed");
    fake.history.undo(); panel.refresh();
    require(panel.selectRow(id), "One Undo did not bring the object back");
    fake.refresh = refresh;
}
}
