#include "background_panel.hpp"
#include <QAction>
#include <QBuffer>
#include <QDoubleSpinBox>
#include <QFile>
#include <QFormLayout>
#include <QImage>
#include <QImageReader>
#include <memory>
#include <stdexcept>

// D691: the Background image page, moved off EditorWindow (editor_inspector.cpp, editor_files.cpp and
// the window's refresh) behind ObjectTabContext, PropertiesHooks and BackgroundPanelHooks. Its
// behaviour is unchanged.
namespace multra {
BackgroundPanel::BackgroundPanel(QWidget* parent,ObjectTabContext context,PropertiesHooks hooks,BackgroundPanelHooks backgroundHooks)
    : QWidget(parent),context_(std::move(context)),hooks_(std::move(hooks)),backgroundHooks_(std::move(backgroundHooks)) {
    section_=new PropertiesSection(this,context_.text,"editorBackground",false);auto* form=section_->form();
    const auto button=[&](const std::string& key,const std::function<void()>& run){actions_[key]=propertiesButton(form,context_,key,run);};
    const auto number=[this](double min,double max,double value,int decimals){
        auto* s=new QDoubleSpinBox(this);s->setDecimals(decimals);s->setRange(min,max);s->setValue(value);return s;
    };
    button("editorImportImage",[this]{const auto file=backgroundHooks_.chooseFile();if(!file.isEmpty())import(file);});
    propertiesHeading(form,hooks_,"editorPlacementHeading");
    x_=number(-1000000,1000000,0,4);hooks_.row(form,"editorImageX",x_);
    y_=number(-1000000,1000000,0,4);hooks_.row(form,"editorImageY",y_);
    scale_=number(0.000001,10000,1,6);hooks_.row(form,"editorImageScale",scale_);
    angle_=number(-360,360,0,4);hooks_.row(form,"editorImageRotation",angle_);
    opacity_=number(0,1,0.5,2);opacity_->setSingleStep(0.1);hooks_.row(form,"editorImageOpacity",opacity_);
    button("editorApplyImage",[this]{
        const double x=x_->value(),y=y_->value(),scale=scale_->value(),angle=angle_->value(),opacity=opacity_->value();
        context_.execute("editorApplyImage",[&](auto& d){auto& b=d.background;b.x=x;b.y=y;b.metresPerPixel=scale;b.rotation=angle;b.opacity=opacity;});
    });
    button("editorRemoveImage",[this]{context_.execute("editorRemoveImage",[](auto& d){d.background={};});});
}
bool BackgroundPanel::import(const QString& file) {
    try {
        QFile source(file);if(!source.open(QIODevice::ReadOnly)||source.size()>24*1024*1024)throw std::runtime_error("EDIT_BACKGROUND_INVALID");
        QImageReader reader(&source);const auto size=reader.size();
        if(!size.isValid()||static_cast<qint64>(size.width())*size.height()>32000000)throw std::runtime_error("EDIT_BACKGROUND_INVALID");
        const auto image=reader.read();if(image.isNull())throw std::runtime_error("EDIT_BACKGROUND_INVALID");
        QByteArray png;QBuffer buffer(&png);buffer.open(QIODevice::WriteOnly);
        if(!image.save(&buffer,"PNG"))throw std::runtime_error("EDIT_BACKGROUND_INVALID");
        const auto encoded=std::make_shared<const std::string>(png.toBase64().toStdString());
        // As before, the canvas is fitted even when the document refused the change.
        const bool changed=context_.execute("editorImportImage",[&](auto& d){d.background={};d.background.pngBase64=encoded;});
        backgroundHooks_.imported();
        return changed;
    }catch(const std::exception& e){context_.showError(e);return false;}
}
void BackgroundPanel::refresh() {
    const auto& b=context_.document().background;
    x_->setValue(b.x);y_->setValue(b.y);scale_->setValue(b.metresPerPixel);angle_->setValue(b.rotation);opacity_->setValue(b.opacity);
    section_->setValue(context_.text(b.pngBase64->empty()?"editorBackgroundNone":"editorBackgroundShown"));
}
}
