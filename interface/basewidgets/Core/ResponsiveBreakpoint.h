#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
#include <QObject>
class QWidget;

namespace basewidgets {

/** 观察容器内容区的宽度，单位为 100% 设计尺寸。由容器持有。
 * 小于 threshold 进入紧凑状态，达到 threshold + hysteresis 后退出。
 * 创建后读取 isCompact()，随后仅在状态切换时收到通知。
 */
class ACSS_UI_EXPORT ResponsiveBreakpoint final : public QObject {
    Q_OBJECT
public:
    explicit ResponsiveBreakpoint(QWidget* container, int threshold, int hysteresis = 0);
    bool isCompact() const { return m_compact; }
signals:
    void compactChanged(bool compact);
protected:
    bool eventFilter(QObject* watched, QEvent* event) override;
private:
    void refresh();
    QWidget* const m_container;
    const int m_threshold;
    const int m_hysteresis;
    bool m_compact = false;
};

} // namespace basewidgets
