#include "field_memory.hpp"
#include "recent_files.hpp"
#include "editor_window.hpp"
#include "macro_panel.hpp"
#include "meso_panel.hpp"
#include "nodes_panel.hpp"
#include "conflicts_panel.hpp"
#include "cross_sections_panel.hpp"
#include "street_segments_panel.hpp"
#include "editor_automation_state.hpp"
#include "editor_recovery_state.hpp"
#include "message_label.hpp"
#include "editor_storage.hpp"
#include "../project/evaluation_period.hpp"
#include "../editor/ui_design_tokens.hpp"
#include <nlohmann/json.hpp>
#include <QBuffer>
#include <QCloseEvent>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFileDialog>
#include <QImageReader>
#include <QInputDialog>
#include <QLabel>
#include <QMessageBox>
#include <QAbstractButton>
#include <QSaveFile>
#include <cmath>

namespace multra {
void EditorWindow::newFile() {
    auto document=newProjectDocument(); // Construct before discarding any current work.
    clearRecovery();clearRun();macro_->discard();meso_->discard();history_.reset(std::move(document));
    clearFieldMemory(); // kept unticked values belong to the project they were typed in (D676, D678)
    conflicts_->invalidate();
    crossSections_->invalidate();streetSegments_->invalidate();nodes_->invalidate();
    file_.clear();canvas_->select("");refresh();canvas_->fitNetwork();
}
void EditorWindow::openFile(const QString& file) {
    bool lineRestIgnored=false;
    auto document=readEditorDocument(file,&lineRestIgnored); // Decode and validate before touching the live document.
    clearRecovery(); clearRun(); macro_->discard(); meso_->discard(); history_.resetValidated(std::move(document));
    clearFieldMemory(); // kept unticked values belong to the project they were typed in (D676, D678)
    conflicts_->invalidate();
    crossSections_->invalidate();streetSegments_->invalidate();nodes_->invalidate();
    file_=file;loadSideFiles();error_->clear();canvas_->select("");refresh();canvas_->fitNetwork(); // S5.5a: its side files
    if(lineRestIgnored)error_->setText(text("EDIT_LINE_REST_IGNORED")); // D677: the file's lineRest off is not used
}
void EditorWindow::openFileOrReport(const QString& file) {
    try { openFile(file); rememberRecentFile(file); } catch (const std::exception& e) { showError(e); }
}
void EditorWindow::saveFile(const QString& file) {
    if(file==recoverySession_->file)throw std::runtime_error("EDIT_FILE_WRITE");
    validateDocument(history_.document());
    writeEditorDocument(file,documentJson(history_.document()));
    // S5.5a (D331): a new path has its own side files (none are copied; they would be stale by hash).
    const bool moved=file!=file_;
    clearRecovery();file_=file;if(moved)loadSideFiles();history_.markSaved();error_->clear();rememberRecentFile(file);refresh();
}
bool EditorWindow::saveDialog(bool as) {
    auto file=file_;
    if(as || file.isEmpty()) file=QFileDialog::getSaveFileName(this,text("editorSave"),file.isEmpty()?"network.traffic.json":file,text("editorFilter"));
    if(file.isEmpty()) return false;
    try{saveFile(file);return true;}catch(const std::exception& e){showError(e);return false;}
}
bool EditorWindow::confirmDiscard() {
    if(!history_.dirty()) return true;
    QMessageBox box(QMessageBox::Warning,text("editorTitle"),text("editorUnsaved"),QMessageBox::Save|QMessageBox::Discard|QMessageBox::Cancel,this);
    box.button(QMessageBox::Save)->setText(text("editorSave"));box.button(QMessageBox::Discard)->setText(text("editorDiscard"));
    box.button(QMessageBox::Cancel)->setText(text("editorCancel"));box.setDefaultButton(QMessageBox::Save);
    const auto answer=box.exec();
    if(answer==QMessageBox::Save)return saveDialog();
    return answer==QMessageBox::Discard;
}
void EditorWindow::closeEvent(QCloseEvent* event) {
    if(automationHost_->closing) {
        if(!automationHost_->closeReady){event->ignore();return;}
        clearRecovery();event->accept();return;
    }
    if(confirmDiscard()){clearRecovery();event->accept();}else event->ignore();
}
void EditorWindow::measure(Point a,Point b,bool calibrate) {
    const double distance=std::hypot(b.x-a.x,b.y-a.y);
    if(!calibrate){error_->setText(text("editorMeasured").arg(editorDesign::formatValue(distance,3)));return;}
    if(history_.document().background.pngBase64->empty()||distance<1e-9){showError(std::runtime_error("EDIT_BACKGROUND_INVALID"));return;}
    QInputDialog dialog(this);dialog.setWindowTitle(text("editorCalibrate"));dialog.setLabelText(text("editorKnownDistance"));
    dialog.setInputMode(QInputDialog::DoubleInput);dialog.setDoubleRange(0.001,1000000);dialog.setDoubleDecimals(3);dialog.setDoubleValue(distance);
    dialog.setOkButtonText(text("editorConfirm"));dialog.setCancelButtonText(text("editorCancel"));
    if(dialog.exec()!=QDialog::Accepted)return;
    const double metres=dialog.doubleValue();
    execute("editorCalibrate",[&](auto& d){auto& bg=d.background;const double ratio=metres/distance;
        bg.metresPerPixel*=ratio;bg.x=a.x+(bg.x-a.x)*ratio;bg.y=a.y+(bg.y-a.y)*ratio;
    });
}
}
