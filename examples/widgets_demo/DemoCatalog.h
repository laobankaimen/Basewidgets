#pragma once
#include "DemoPageIds.h"
#include <QStringList>
#include <QVector>
namespace widgets_demo {
class DemoMainWindow;
struct DemoLocation { DemoPage::Index top; int sub=-1; QString objectName; };
struct CatalogEntry { QString id, title; QStringList aliases; DemoLocation target; };
const QVector<CatalogEntry>& demoCatalog();
QVector<CatalogEntry> findComponents(const QString& query);
bool navigateTo(DemoMainWindow& window, const DemoLocation& target);
void installCatalogSearch(DemoMainWindow& window);
}
