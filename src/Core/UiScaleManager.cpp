#include <basewidgets/Core/UiScaleManager.h>
#include <QApplication>
#include <QPointer>
#include <QWidget>
#include <QLayout>

namespace basewidgets {
UiScaleManager* UiScaleManager::instance()
{
    static QPointer<UiScaleManager> manager;
    if (!manager) manager = new UiScaleManager(qApp);
    return manager;
}

bool UiScaleManager::setScaleFactor(qreal factor)
{
    if (!(factor >= 0.9 && factor <= 2.0)) return false;
    if (qFuzzyCompare(factor, m_factor)) return true;
    if (m_factor == 1.0) m_baseFont = QApplication::font();
    m_factor = factor;
    QFont font = m_baseFont;
    if (factor != 1.0) {
        if (font.pixelSize() > 0) font.setPixelSize(UiMetrics::sp(font.pixelSize()));
        else if (font.pointSizeF() > 0) font.setPointSizeF(font.pointSizeF() * factor);
    }
    QApplication::setFont(font);
    emit scaleFactorChanged(factor);
    // 显式字体和取整后字号相同的控件也需要重新查询样式度量。
    for (auto* widget : QApplication::allWidgets()) {
        if (auto* layout = widget->layout()) layout->invalidate();
        widget->updateGeometry();
        widget->update();
    }
    return true;
}
}
