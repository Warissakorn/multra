#pragma once
#include <QApplication>
#include <QImage>
#include <QWidget>
// D765: a field on a table cell reads as the cell's value until clicked (Excel-like): no frame, arrow or
// step buttons. `plain` reads a strip of the field's image (columns x0..x1) as one colour, the colour
// inside the field clear of frame and value.
namespace cellFields {
inline bool plain(const QImage& image,int x0,int x1) {
    const auto background=image.pixel(image.width()/2,image.height()/2);
    for(int x=x0;x<x1;++x)for(int y=2;y<image.height()-2;++y)if(image.pixel(x,y)!=background)return false;
    return true;
}
// A field that is not the focus draws no frame on its left edge.
inline bool idle(QWidget* field) { return field!=QApplication::focusWidget() && plain(field->grab().toImage(),0,2); }
}
