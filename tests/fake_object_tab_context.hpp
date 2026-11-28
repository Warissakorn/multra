#pragma once
#include "../src/commands/history.hpp"
#include "../src/shell/object_tab_context.hpp"
#include <QAction>
#include <QWidget>
#include <exception>
#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace multra::test {
// D685: the second adapter at the ObjectTabContext seam (D521). It builds an object tab's panel over a
// real History with no EditorWindow, so a panel test needs no canvas, clicks or waits. Text is the key
// itself; actions are plain QActions named by key; the canvas selection is a vector the test sets.
// As on the window (editor_window.cpp), every commit and selection change calls `refresh` (the test
// points it at the panel); execute() reports a throwing command and returns false; commitChange() lets it throw.
// `refuse` makes execute() refuse as the window does when a command throws.
struct FakeObjectTabContext {
    History history;
    std::vector<std::string> selection;
    std::filesystem::path data;
    ObjectSelection hub;
    QWidget actionOwner;
    std::map<std::string, QAction*> actions;
    std::vector<QWidget*> shown;
    std::vector<std::string> errors;
    std::function<void()> refresh = [] {};
    int selectionChanges{};
    bool refuse{};

    explicit FakeObjectTabContext(ProjectDocument document, std::filesystem::path dataDirectory = {})
        : data(std::move(dataDirectory)) { history.reset(std::move(document)); }
    FakeObjectTabContext(const FakeObjectTabContext&) = delete;
    FakeObjectTabContext& operator=(const FakeObjectTabContext&) = delete;

    ObjectTabContext context() {
        const auto commit = [this](const std::string& name, const std::function<void(ProjectDocument&)>& change, bool generated) {
            const bool changed = history.execute(name, change, generated); refresh(); return changed;
        };
        const auto execute = [this, commit](bool generated) {
            return [this, commit, generated](const std::string& name, const std::function<void(ProjectDocument&)>& change) {
                if (refuse) { errors.push_back("refused"); return false; }
                try { return commit(name, change, generated); }
                catch (const std::exception& e) { errors.push_back(e.what()); return false; }
            };
        };
        return {[this]() -> const ProjectDocument& { return history.document(); },
                [this] { return history.revision(); },
                [](const std::string& key) { return QString::fromStdString(key); },
                [this](const std::string& key, const std::function<void()>& run) {
                    auto* a = new QAction(QString::fromStdString(key), &actionOwner);
                    a->setObjectName(QString::fromStdString(key));
                    QObject::connect(a, &QAction::triggered, &actionOwner, [run] { run(); });
                    return actions[key] = a;
                },
                execute(false),
                [commit](const std::string& name, const std::function<void(ProjectDocument&)>& change) { return commit(name, change, false); },
                [this] { ++selectionChanges; refresh(); }, // the window's refresh(false)
                [this](QWidget* page) { shown.push_back(page); },
                data,
                [this]() -> const std::vector<std::string>& { return selection; },
                [this](const std::exception& e) { errors.push_back(e.what()); },
                &hub,
                execute(true)};
    }
};
}
