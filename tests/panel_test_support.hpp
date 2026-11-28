#pragma once
#include "fake_object_tab_context.hpp"
#include "../src/project/document.hpp"
#include <nlohmann/json.hpp>
#include <QApplication>
#include <QDialog>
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
}
