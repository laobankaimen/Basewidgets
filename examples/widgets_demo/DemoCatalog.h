#pragma once
#include "DemoPageIds.h"
#include <QStringList>
#include <QVector>
namespace widgets_demo {
class DemoMainWindow;
enum class WindowPart { None, Title, Action, Navigation, Entry, Handle, Status, Usage };
struct DemoLocation {
    DemoPage::Index top;
    int sub=-1;
    QString objectName;
    WindowPart part=WindowPart::None;
    static DemoLocation inWindow(WindowPart part) { return {DemoPage::Count,-1,{},part}; }
};
struct CatalogEntry { QString id, title; QStringList aliases; DemoLocation target; };
const QVector<CatalogEntry>& demoCatalog();
QVector<CatalogEntry> findComponents(const QString& query);
bool navigateTo(DemoMainWindow& window, const DemoLocation& target);
void installCatalogSearch(DemoMainWindow& window);
}
