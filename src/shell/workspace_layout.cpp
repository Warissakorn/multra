#include "workspace_layout.hpp"
#include <QDockWidget>
#include <QMainWindow>
#include <QLayout>
#include <QMouseEvent>
#include <QStyle>
#include <QTimer>
#include <QVariant>
#include <algorithm>
#include "../editor/ui_design_tokens.hpp"
namespace multra {
namespace {
constexpr const char* inFrontKey="multraInFront";
class EdgeDockDrag : public QObject {
public:
    explicit EdgeDockDrag(QMainWindow& window):QObject(&window),window_(window) {window.installEventFilter(this);}
    bool eventFilter(QObject*,QEvent* event) override {
        if(event->type()==QEvent::MouseButtonPress) {
            const auto* mouse=static_cast<QMouseEvent*>(event);
            dock_=nullptr;if(mouse->button()!=Qt::LeftButton || !find(mouse->position().toPoint()))return false;
            from_=mouse->globalPosition().toPoint().y();height_=dock_->height();return true;
        }
        if(!dock_)return false;
        if(event->type()==QEvent::MouseMove) {
            const int by=static_cast<QMouseEvent*>(event)->globalPosition().toPoint().y()-from_;
            resizeDockHeight(window_,other_,dock_,height_+(top_?by:-by));return true;
        }
        if(event->type()==QEvent::MouseButtonRelease){dock_=nullptr;return true;}
        return false;
    }
private:
    bool find(QPoint at) { // the edge dock and the side dock the separator at this point lies between
        const auto docks=window_.findChildren<QDockWidget*>(QString(),Qt::FindDirectChildrenOnly);
        const int band=window_.style()->pixelMetric(QStyle::PM_DockWidgetSeparatorExtent,nullptr,&window_);
        const auto touches=[&](const QDockWidget* d,bool below) { // the point is in the band below or above this dock
            const auto g=d->geometry();const int gap=below?at.y()-g.bottom():g.top()-at.y();
            return dockInFront(d) && !d->isFloating() && gap>0 && gap<=band+1;
        };
        for(auto* edge:docks) {
            const auto area=window_.dockWidgetArea(edge);top_=area==Qt::TopDockWidgetArea;
            if((!top_ && area!=Qt::BottomDockWidgetArea) || !touches(edge,top_) || at.x()<edge->geometry().left() || at.x()>edge->geometry().right())continue;
            other_=nullptr;
            for(auto* side:docks) { // the widest side dock beside it, the canvas as a rule
                const auto where=window_.dockWidgetArea(side);
                if((where==Qt::LeftDockWidgetArea || where==Qt::RightDockWidgetArea) && touches(side,!top_) && (!other_ || side->width()>other_->width()))other_=side;
            }
            if(other_){dock_=edge;return true;}
        }
        return false;
    }
    QMainWindow& window_;QDockWidget *dock_{},*other_{};int from_{},height_{};bool top_{};
};
}
void dragEdgeDocks(QMainWindow& window) { new EdgeDockDrag(window); }
void resizeDockHeight(QMainWindow& window,QDockWidget* other,QDockWidget* dock,int height) {
    const int available=other->height()+dock->height();
    height=std::clamp(height,1,std::max(1,available-1));
    // The group docks' own tab row (D709) sits inside the area but outside the dock, so each pass asks for what the last
    // one fell short by as well (measured: 232, 283, then 333). A near-shut dock ends up to 5 px off: Qt ignores the last step.
    int request=height;
    for(int pass=0,still=0;pass<8&&still<2&&std::abs(dock->height()-height)>2;++pass) { // still: as far as the docks go
        const int before=dock->height();
        window.resizeDocks({other,dock},{std::max(1,available-request),std::max(1,request)},Qt::Vertical);
        window.layout()->activate();
        still=dock->height()==before?still+1:0;request+=height-dock->height();
    }
}
void trackInFront(QDockWidget* dock) {
    if(dock->property(inFrontKey).isValid())return;
    dock->setProperty(inFrontKey,true);
    QObject::connect(dock,&QDockWidget::visibilityChanged,dock,[dock](bool front){dock->setProperty(inFrontKey,front);});
}
bool dockInFront(const QDockWidget* dock) {
    const auto front=dock->property(inFrontKey);
    // Floating a dock from behind a tab sends no visibilityChanged (it was "visible" all along), so
    // a visible floating dock is in front whatever was last reported; docked again, Qt reports anew.
    return dock->isVisible()&&(dock->isFloating()||!front.isValid()||front.toBool());
}
void resizePalette(QMainWindow& window,int requested,int inspectorWidth) {
    auto* dock=window.findChild<QDockWidget*>("editorPaletteDock");
    if(dock->isFloating())return;
    // Text/icon changes invalidate the body's minimum; use the new hint before resizing docks.
    dock->widget()->layout()->invalidate();dock->widget()->layout()->activate();dock->widget()->updateGeometry();
    dock->layout()->invalidate();dock->layout()->activate();
    auto* view=window.findChild<QDockWidget*>("editorCanvasDock");auto* inspector=window.findChild<QDockWidget*>("editorInspectorDock");
    const int desired=std::max(requested,dock->minimumSizeHint().width()),change=dock->width()-desired;
    if(!dock->property("editorPaletteMaximum").isValid())
        dock->setProperty("editorPaletteMaximum",dock->property("editorPaletteRail").toBool()?QWIDGETSIZE_MAX:dock->maximumWidth());
    dock->setProperty("editorPaletteRail",requested<=editorDesign::compactPaletteWidth);
    const int generation=window.property("editorPaletteLayoutGeneration").toInt()+1;window.setProperty("editorPaletteLayoutGeneration",generation);
    window.setProperty("editorPaletteLayoutPending",true);window.setProperty("editorApplyingLayout",true);dock->setMaximumWidth(desired);
    if(view&&!view->isFloating()) {
        QList<QDockWidget*> panels{dock,view};QList<int> sizes{desired,std::max(100,view->width()+change)};
        if(inspector&&!inspector->isFloating()&&inspector->isVisible()){
            const int wanted=inspectorWidth<0?inspector->width():inspectorWidth;
            sizes[1]+=inspector->width()-wanted;panels.push_back(inspector);sizes.push_back(wanted);
        }
        window.resizeDocks(panels,sizes,Qt::Horizontal);
    } else window.resizeDocks({dock},{desired},Qt::Horizontal);
    window.layout()->activate();dock->setProperty("multraPanelSize",QSize(desired,1));
    // Without a central widget Qt may share resizeDocks' requested width back among the docks.
    // Keep the bound through the posted layout, then release it so separator dragging still works.
    QTimer::singleShot(0,&window,[&window,dock,generation]{
        if(window.property("editorPaletteLayoutGeneration").toInt()!=generation)return;
        window.layout()->activate();
        // Icons only is a fixed rail: dragging its edge would only open empty space beside the icons.
        const bool rail=dock->property("editorPaletteRail").toBool();
        dock->setMaximumWidth(rail?dock->width():dock->property("editorPaletteMaximum").toInt());
        dock->setProperty("editorPaletteMaximum",{});window.setProperty("editorPaletteLayoutPending",false);window.setProperty("editorApplyingLayout",false);
    });
}
}
