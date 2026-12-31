#pragma once
#include <QColor>
#include <basewidgets/Core/StyleManagerAdapter.h>

namespace basewidgets {
// Optional dashboard accents. Themes that omit them retain their standard tokens.
inline QColor dashboardColor(const QString& key, const QColor& fallback = {})
{
    const QColor color = StyleManagerAdapter::instance()->themeColor(key);
    return color.isValid() ? color : fallback;
}
}
