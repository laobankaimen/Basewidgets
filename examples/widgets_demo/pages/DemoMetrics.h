#pragma once

#include <basewidgets/Core/UiScaleManager.h>
#include <QWidget>

namespace widgets_demo {
inline void bindMinimumHeight(QWidget* widget, int designHeight)
{
    basewidgets::UiScaleManager::instance()->bind(widget,[widget,designHeight] {
        widget->setMinimumHeight(basewidgets::UiMetrics::dp(widget,designHeight));
    });
}
}
