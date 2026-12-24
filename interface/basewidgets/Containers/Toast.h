#pragma once
#include <basewidgets/Core/FeedbackTone.h>
#include <basewidgets/Core/StyledWidget.h>
#include <basewidgets/QtAdvancedUIExport.h>
#include <QElapsedTimer>

class QLabel;
class QTimer;

namespace basewidgets {

/** 窗口内浮层提示：显示在宿主窗口底部居中，自动消失，可带关闭按钮。
 * 不激活窗口、不抢焦点；多个提示向上堆叠，宿主缩放时重新定位。
 * durationMs<=0 表示不自动关闭。文字按纯文本处理，线程限定 GUI 线程。
 * 淡入淡出刻意不做：自绘页面上透明度动画会掉帧，这里只做位置与可见性变化。
 *
 * 倒计时用“已显示时长”而不是一次性定时器：鼠标位于任一提示上、或提示内部
 * 有键盘焦点时整体暂停，离开后从剩余时间继续；避免点击关闭按钮瞬间被定时器
 * 抢先而误点到下一条。最多同时显示 6 条；数量或宿主高度不足时关闭最早的提示。
 * 动作和关闭按钮可通过 Tab 访问，但显示提示不会自动夺取焦点。
 */
class ACSS_UI_EXPORT Toast : public StyledWidget {
    Q_OBJECT
public:
    explicit Toast(QWidget* host);
    ~Toast() override;

    /** 创建并显示提示；返回对象由宿主窗口持有，关闭后自动 deleteLater。 */
    static Toast* show(QWidget* host, const QString& message,
                       FeedbackTone tone = FeedbackTone::Info, int durationMs = 3000);

    void setMessage(const QString& text);
    QString message() const;
    void setTone(FeedbackTone tone);
    FeedbackTone tone() const { return m_tone; }
    /** 重新计时；durationMs<=0 时停止计时并保持显示。 */
    void setDuration(int durationMs);
    int duration() const { return m_durationMs; }
    void setDismissible(bool dismissible);
    bool isDismissible() const { return m_dismissible; }

    /** 可选的单行动作，例如“撤销”“查看”；空字符串隐藏。点击后发出 actionTriggered。 */
    void setActionText(const QString& text);
    QString actionText() const;
    /** 动作点击后是否自动关闭，默认 true。槽内调用 showMessage 展示的新消息不受本次关闭影响。 */
    void setDismissOnAction(bool enabled);
    bool dismissesOnAction() const { return m_dismissOnAction; }

    /** 显示在宿主底部并开始计时；重复调用刷新文字、计时和显示顺序。 */
    void showMessage(const QString& text, FeedbackTone tone = FeedbackTone::Info, int durationMs = 3000);

public slots:
    /** 隐藏并发出 dismissed；宿主销毁时自动停止计时。 */
    void dismiss();

signals:
    void dismissed();
    /** 动作按钮被点击；控件不执行业务动作，只通知调用方。 */
    void actionTriggered();

protected:
    void paintEvent(QPaintEvent*) override;
    void changeEvent(QEvent*) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    void init();
    void startTimer();
    void stopTimer();
    void tick();
    bool interactionPaused() const;
    void place();
    void updateSize();
    static void restack(QWidget* host);
    void updateColors();
    /** 同一事件循环内合并所有提示的重排，避免新增/关闭时逐条互相触发。 */
    static void scheduleRestack(QWidget* host);

private:
    QWidget* m_host = nullptr;
    QLabel* m_message = nullptr;
    QWidget* m_symbol = nullptr;
    class PushButton* m_action = nullptr;
    QWidget* m_close = nullptr;
    QTimer* m_timer = nullptr;
    QElapsedTimer m_clock;
    qint64 m_lastTick = 0;
    int m_remainingMs = 0;
    FeedbackTone m_tone = FeedbackTone::Info;
    int m_durationMs = 3000;
    bool m_dismissible = true;
    bool m_dismissOnAction = true;
    static quint64 s_order;
};

} // namespace basewidgets
