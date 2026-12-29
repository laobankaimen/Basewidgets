#include <basewidgets/Core/ResponsiveBreakpoint.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <QEvent>
#include <QWidget>

namespace basewidgets {

ResponsiveBreakpoint::ResponsiveBreakpoint(QWidget* container, int threshold, int hysteresis)
    : QObject(container), m_container(container),
      m_threshold(qBound(0, threshold, QWIDGETSIZE_MAX)),
      m_hysteresis(qBound(0, hysteresis, QWIDGETSIZE_MAX))
{
    if (!container) return;
    container->installEventFilter(this);
    UiScaleManager::instance()->bind(this, [this] { refresh(); });
}

bool ResponsiveBreakpoint::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_container && (event->type() == QEvent::Resize ||
            event->type() == QEvent::Show || event->type() == QEvent::ContentsRectChange))
        refresh();
    return false;
}

void ResponsiveBreakpoint::refresh()
{
    const int limit = m_threshold + (m_compact ? m_hysteresis : 0);
    const bool compact = m_container->contentsRect().width() < UiMetrics::dp(m_container, limit);
    if (compact == m_compact) return;
    m_compact = compact;
    emit compactChanged(compact);
}

} // namespace basewidgets
