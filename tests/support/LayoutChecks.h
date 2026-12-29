#pragma once
#include <QScrollArea>
#include <QScrollBar>
#include <QtTest>

namespace bwtests {

// Use only on page containers expected to reflow. Data grids may scroll horizontally.
inline void checkReflow(const QScrollArea* area)
{
    QVERIFY(area && area->isVisible());
    const QString context = QString("%1 viewport=%2x%3 horizontal=%4")
            .arg(area->objectName()).arg(area->viewport()->width()).arg(area->viewport()->height())
            .arg(area->horizontalScrollBar()->maximum());
    QVERIFY2(!area->viewport()->size().isEmpty(), qPrintable(context));
    QVERIFY2(area->horizontalScrollBar()->maximum() == 0, qPrintable(context));
}

inline void checkMinimumSize(const QWidget* widget)
{
    QVERIFY(widget && widget->isVisible());
    const auto minimum = widget->minimumSizeHint().expandedTo(widget->minimumSize());
    const QString context = QString("%1 %2 size=%3x%4 minimum=%5x%6")
            .arg(widget->metaObject()->className()).arg(widget->objectName())
            .arg(widget->width()).arg(widget->height()).arg(minimum.width()).arg(minimum.height());
    QVERIFY2(widget->width() >= minimum.width() && widget->height() >= minimum.height(), qPrintable(context));
}

} // namespace bwtests
