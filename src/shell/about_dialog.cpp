#include "about_dialog.hpp"
#include "../project/build_metadata.hpp"
#include <nlohmann/json.hpp>
#include <QDialog>
#include <QDialogButtonBox>
#include <QFile>
#include <QLabel>
#include <QPushButton>
#include <QTabWidget>
#include <QTextBrowser>
#include <QVBoxLayout>

namespace multra {
namespace {
QString resource(const char* name) {
    QFile file(QString(":/licences/") + name);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}
QTextBrowser* page(QWidget* parent, const char* object) {
    auto* browser = new QTextBrowser(parent);
    browser->setObjectName(object);
    browser->setOpenExternalLinks(true);
    return browser;
}
}
void showAboutDialog(QWidget* parent, const std::function<QString(const char*)>& text) {
    QDialog dialog(parent);
    dialog.setObjectName("editorAboutDialog");
    dialog.setWindowTitle(text("editorAbout"));
    auto* layout = new QVBoxLayout(&dialog);
    Json build; addBuildMetadata(build);
    auto* heading = new QLabel(QString("<b>MULTRA %1</b><br>%2 %3<br>%4<br>%5").arg(QStringLiteral(MULTRA_VERSION),
        text("editorAboutBuild"), QString::fromStdString(build.value("buildCommit", std::string{})),
        text("editorAboutLicence"), text("editorAboutNotValidated")), &dialog);
    heading->setObjectName("editorAboutHeading");
    heading->setWordWrap(true);
    layout->addWidget(heading);
    auto* tabs = new QTabWidget(&dialog);
    tabs->setObjectName("editorAboutTabs");
    auto* program = page(tabs, "editorAboutProgramLicence");
    program->setPlainText(resource("LICENSE"));
    tabs->addTab(program, text("editorAboutProgramTab"));
    auto* others = page(tabs, "editorAboutThirdParty");
    others->setMarkdown(resource("THIRD-PARTY-NOTICES.md") + "\n\n" + text("editorAboutLicenceFolder"));
    tabs->addTab(others, text("editorAboutThirdPartyTab"));
    layout->addWidget(tabs, 1);
    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, &dialog);
    buttons->button(QDialogButtonBox::Close)->setText(text("editorClose"));
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    layout->addWidget(buttons);
    dialog.resize(760, 620);
    dialog.exec();
}
}
