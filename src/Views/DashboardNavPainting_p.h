#pragma once
#include <QStyleOptionViewItem>
#include <basewidgets/Inputs/DashboardNavButton.h>

namespace basewidgets {
void paintDashboardEntry(QPainter* painter,const QStyleOptionViewItem& option,
                         DashboardNavButton::Kind kind,bool active,bool expanded);
}
