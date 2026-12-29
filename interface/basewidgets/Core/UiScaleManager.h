#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
#include <QFont>
#include <QHash>
#include <QMargins>
#include <QObject>
#include <QPointer>
#include <QSize>

class QScreen;
class QSettings;
class QWidget;

namespace basewidgets {

/** QApplication 持有，仅 GUI 线程调用。省略控件时操作主屏，传入控件时操作其窗口所在屏。 */
class ACSS_UI_EXPORT UiScaleManager final : public QObject
{
    Q_OBJECT
public:
    static UiScaleManager* instance();
    /** 缩放与初始窗口尺寸共用的目标屏幕。 */
    static QScreen* screenFor(const QWidget* widget);
    static qreal recommendedScale(const QSize& logicalScreenSize);
    qreal scaleFactor() const { return m_factor; }
    qreal scaleFactor(const QWidget* widget) const;
    /** 按指定屏幕查询，适用于锚点和所属窗口跨屏的弹出层。空屏幕返回 1。 */
    qreal scaleFactorForScreen(QScreen* screen) const { return factorFor(screen); }
    bool isAutoScaleEnabled(const QWidget* widget=nullptr) const;
    /** 手动覆盖当前屏幕，范围 [0.9, 2.0]，非法值返回 false。 */
    bool setScaleFactor(qreal factor);
    bool setScaleFactor(qreal factor, const QWidget* widget);
    void setAutoScaleEnabled(bool enabled, const QWidget* widget=nullptr);
    void resetScale(const QWidget* widget=nullptr);
    /** 借用独立的设置对象。切换存储时重新加载偏好，nullptr 使用内存。 */
    void setSettings(QSettings* settings);
    /** 立即应用一次，随后在屏幕度量更新时重新计算，绑定随 context 销毁而解除。 */
    template<class Callback>
    void bind(QObject* context, Callback apply)
    {
        connect(this, &UiScaleManager::metricsChanged, context, apply);
        apply();
    }
signals:
    /** 主屏实际比例变化时发出。 */
    void scaleFactorChanged(qreal factor);
    /** 屏幕、比例或自动模式变化后发出，可用 scaleFactor(widget) 重新查询。 */
    void metricsChanged();
private:
    explicit UiScaleManager(QObject* parent);
    bool eventFilter(QObject* object, QEvent* event) override;
    void watch(QScreen* screen);
    void refresh();
    void scheduleRefresh();
    void forgetWindow(QObject* object);
    QString key(const QWidget* widget) const;
    qreal factorFor(QScreen* screen) const;
    QHash<QScreen*,QString> m_keys;
    QHash<QString,qreal> m_overrides;
    QHash<QObject*,QFont> m_originalFonts;
    QPointer<QSettings> m_settings;
    qreal m_factor = 1.0;
    QFont m_baseFont;
    bool m_pending=false;
};

/** 从 100% 设计值换算 Qt 逻辑像素，不重复乘 DPR。 */
struct UiMetrics {
    static int dp(int value) { return dp(nullptr,value); }
    static int sp(int pixels) { return sp(nullptr,pixels); }
    static QSize size(int w,int h) { return size(nullptr,w,h); }
    static int dp(const QWidget* widget,int value) {
        return qRound(value * UiScaleManager::instance()->scaleFactor(widget));
    }
    static int sp(const QWidget* widget,int pixels) { return qMax(1,dp(widget,pixels)); }
    static QSize size(const QWidget* widget,int w,int h) { return QSize(dp(widget,w),dp(widget,h)); }
    static QMargins margins(const QWidget* widget, const QMargins& design) {
        const qreal factor = UiScaleManager::instance()->scaleFactor(widget);
        return QMargins(qRound(design.left()*factor), qRound(design.top()*factor),
                        qRound(design.right()*factor), qRound(design.bottom()*factor));
    }
};
}
