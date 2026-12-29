#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
#include <QFont>
#include <QObject>
#include <QSize>

namespace basewidgets {

/** GUI 线程使用。由 QApplication 持有，额外缩放独立于系统 DPI。 */
class ACSS_UI_EXPORT UiScaleManager final : public QObject
{
    Q_OBJECT
public:
    static UiScaleManager* instance();
    qreal scaleFactor() const { return m_factor; }
    /** 接受 [0.9, 2.0]，非法值返回 false。首次改变时记录应用基准字体。 */
    bool setScaleFactor(qreal factor);
    /** 立即应用一次，并在比例改变时更新，绑定随 context 销毁而解除。 */
    template<class Callback>
    void bind(QObject* context, Callback apply)
    {
        connect(this, &UiScaleManager::scaleFactorChanged, context, apply);
        apply();
    }
signals:
    /** 应用字体更新后发出，相同比例不重复通知。 */
    void scaleFactorChanged(qreal factor);
private:
    explicit UiScaleManager(QObject* parent) : QObject(parent) {}
    qreal m_factor = 1.0;
    QFont m_baseFont;
};

/** 从 100% 设计值换算 Qt 逻辑像素，调用方无需再乘 DPR。 */
struct UiMetrics {
    static int dp(int value) { return qRound(value * UiScaleManager::instance()->scaleFactor()); }
    static int sp(int pixels) { return qMax(1, dp(pixels)); }
    static QSize size(int w, int h) { return QSize(dp(w), dp(h)); }
};
}
