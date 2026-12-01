#pragma once
#include <QDockWidget>
#include <QTabWidget>
#include <stdexcept>

namespace multra::test {
// Tables may be direct tab pages or nested inside body widgets. Resolve actual ownership,
// never a visual index or an assumed number of parentWidget() hops.
inline QWidget* tabPage(QTabWidget* tabs, QWidget* content) {
    if(tabs && content)for(int i=0;i<tabs->count();++i) {
        auto* page=tabs->widget(i);
        if(page==content || page->isAncestorOf(content))return page;
    }
    throw std::runtime_error("Content has no page in the requested tab widget");
}
// D709: each task group of object tables is its own dock with its own page strip
// ("editorObjectGroup<Group>Tabs"). The strip that holds `content`:
inline QTabWidget* objectStrip(QWidget* content) {
    for(auto* widget=content;widget;widget=widget->parentWidget())
        if(auto* strip=qobject_cast<QTabWidget*>(widget);strip&&strip->objectName().startsWith("editorObjectGroup"))return strip;
    throw std::runtime_error("Content is in no object dock");
}
// Brings `content`'s page forward in its strip and shows and raises its dock, as a user would.
inline void showObjectPage(QWidget* content) {
    auto* strip=objectStrip(content);strip->setCurrentWidget(tabPage(strip,content));
    for(QWidget* widget=strip;widget;widget=widget->parentWidget())
        if(auto* dock=qobject_cast<QDockWidget*>(widget)){dock->show();dock->raise();return;}
}
}
