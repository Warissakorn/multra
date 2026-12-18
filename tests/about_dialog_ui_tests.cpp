// D844: Help -> About MULTRA shows the version, the program's licence and the third-party notices,
// compiled into the program, in both languages.
#include "../src/shell/editor_window.hpp"
#include "ui_test_storage.hpp"
#include <QAction>
#include <QApplication>
#include <QDialog>
#include <QMenu>
#include <QTabWidget>
#include <QTextBrowser>
#include <QTimer>
#include <filesystem>
#include <iostream>
#include <stdexcept>

namespace {
void require(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
}
int main(int argc, char** argv) {
    QApplication app(argc, argv);
    useTestStorage();
    try {
        require(argc >= 2, "Expected data directory");
        const std::filesystem::path data(argv[1]);
        for (const char* language : {"en", "th"}) {
            multra::EditorWindow w(data, language);
            auto* help = w.findChild<QMenu*>("editorHelpMenu");
            require(help, "Help menu missing");
            QAction* about = nullptr;
            for (auto* a : help->actions()) if (a->objectName() == "editorAbout") about = a;
            require(about && !about->text().isEmpty() && about->text() != "editorAbout", "About MULTRA not in the Help menu");
            bool seen = false;
            QTimer::singleShot(0, [&] {
                auto* d = qobject_cast<QDialog*>(QApplication::activeModalWidget());
                require(d && d->objectName() == "editorAboutDialog", "About dialog did not open");
                const auto* program = d->findChild<QTextBrowser*>("editorAboutProgramLicence");
                const auto* others = d->findChild<QTextBrowser*>("editorAboutThirdParty");
                require(program && program->toPlainText().contains("GNU GENERAL PUBLIC LICENSE"), "Program licence not shown");
                require(others && others->toPlainText().contains("Qt 6") && others->toPlainText().contains("SUMO"),
                        "Third-party notices not shown");
                require(d->findChild<QTabWidget*>("editorAboutTabs")->count() == 2, "Expected two licence tabs");
                seen = true;
                d->reject();
            });
            about->trigger();
            require(seen, "About dialog not inspected");
        }
        std::cout << "about dialog UI tests passed\n";
        return 0;
    } catch (const std::exception& e) {
        std::cerr << "FAIL: " << e.what() << '\n';
        return 1;
    }
}
