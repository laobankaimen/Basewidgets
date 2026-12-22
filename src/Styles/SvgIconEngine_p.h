#pragma once
#include <QIcon>
namespace acss {
class QtAdvancedStylesheet;
QIcon createSvgIcon(const QByteArray& data, QtAdvancedStylesheet* manager);
void updateSvgIcons();
}
