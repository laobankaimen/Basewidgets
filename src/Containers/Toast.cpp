#include <basewidgets/Containers/Toast.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/PushButton.h>
#include "../Widgets/FeedbackPainting_p.h"
#include <QApplication>
#include <QCursor>
#include <QEvent>
#include <QHBoxLayout>
#include <QTimer>

namespace basewidgets {
namespace {
constexpr int kMargin = 20;      // 宿主窗口底部/左右留白。
constexpr int kSpacing = 10;     // 提示之间的垂直间距。
constexpr int kMaxVisible = 6;   // 同时显示的提示数量；超出时先关闭最早一条。
constexpr int kTickMs = 150;     // 倒计时检查间隔；只做计时，不触发重排。
}

int Toast::s_order = 0;

Toast::Toast(QWidget* host) : StyledWidget(host), m_host(host)
{
    init();
}

Toast::~Toast()
{
    if (m_host) m_host->removeEventFilter(this);
}

Toast* Toast::show(QWidget* host, const QString& message, FeedbackTone tone, int durationMs)
{
    if (!host) return nullptr;
    auto* toast = new Toast(host);
    toast->setAttribute(Qt::WA_DeleteOnClose);
    toast->setProperty("toastOrder", ++s_order);
    toast->showMessage(message, tone, durationMs);
    return toast;
}

void Toast::init()
{
    setObjectName("Toast");
    setFocusPolicy(Qt::NoFocus);
    // 浮层不参与布局，也不接收键盘焦点。
    setAttribute(Qt::WA_ShowWithoutActivating);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_clock.start();

    m_message = new Label(this);
    m_message->setObjectName("ToastMessage");
    m_message->setWordWrap(true);
    m_message->setTextFormat(Qt::PlainText);
    m_message->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_message->setFocusPolicy(Qt::NoFocus);

    m_symbol = new feedbackPainting::ToneSymbol(this);
    m_action = new PushButton(this);
    m_action->setObjectName("ToastAction");
    m_action->setAppearance(ButtonAppearance::Subtle);
    m_action->setFocusPolicy(Qt::NoFocus);
    m_action->hide();
    m_close = new feedbackPainting::CloseButton(this);
    m_close->setObjectName("ToastClose");
    m_close->setAccessibleName(tr("关闭提示"));
    m_close->setToolTip(tr("关闭提示"));
    m_close->setFocusPolicy(Qt::NoFocus);

    auto* row = new QHBoxLayout(this);
    row->setContentsMargins(14, 10, 10, 10);
    row->setSpacing(10);
    row->addWidget(m_symbol, 0, Qt::AlignTop);
    row->addWidget(m_message, 1, Qt::AlignVCenter);
    row->addWidget(m_action, 0, Qt::AlignVCenter);
    row->addWidget(m_close, 0, Qt::AlignTop);

    // 用“已显示时长”累计倒计时；暂停时不清零，也不重启整个计时。
    m_timer = new QTimer(this);
    m_timer->setInterval(kTickMs);
    connect(m_timer, &QTimer::timeout, this, &Toast::tick);

    connect(static_cast<QAbstractButton*>(m_close), &QAbstractButton::clicked, this, &Toast::dismiss);
    connect(m_action, &PushButton::clicked, this, [this] {
        emit actionTriggered();
        if (m_dismissOnAction) dismiss();
    });
    connect(ThemeTokens::instance(), &ThemeTokens::tokensChanged, this, &Toast::updateColors);
    if (m_host) m_host->installEventFilter(this);
    updateColors();
}

void Toast::setMessage(const QString& text)
{
    m_message->setText(text);
    setAccessibleName(text);
    setAccessibleDescription(tr("通知"));
    updateGeometry();
    if (isVisible()) place();
}

QString Toast::message() const
{
    return m_message->text();
}

void Toast::setTone(FeedbackTone tone)
{
    m_tone = tone;
    static_cast<feedbackPainting::ToneSymbol*>(m_symbol)->tone = tone;
    m_symbol->update();
    update();
}

void Toast::setDuration(int durationMs)
{
    m_durationMs = durationMs;
    if (isVisible()) startTimer();
    else m_timer->stop();
}

void Toast::setDismissible(bool dismissible)
{
    m_dismissible = dismissible;
    m_close->setVisible(dismissible);
    updateGeometry();
    if (isVisible()) place();
}

void Toast::setActionText(const QString& text)
{
    m_action->setText(text);
    m_action->setVisible(!text.isEmpty());
    m_action->setAccessibleName(text);
    updateGeometry();
    if (isVisible()) place();
}

QString Toast::actionText() const
{
    return m_action->isHidden() ? QString() : m_action->text();
}

void Toast::setDismissOnAction(bool enabled)
{
    m_dismissOnAction = enabled;
}

void Toast::showMessage(const QString& text, FeedbackTone tone, int durationMs)
{
    m_durationMs = durationMs;
    setMessage(text);
    setTone(tone);
    m_close->setVisible(m_dismissible);
    if (!m_host) return;
    QWidget::show();
    raise();
    place();
    startTimer();
    // 超出上限时先关闭最早的一条，避免提示堆到窗口顶部互相重叠。
    QList<Toast*> visible;
    for (auto* toast : m_host->findChildren<Toast*>())
        if (toast->isVisible()) visible.append(toast);
    while (visible.size() > kMaxVisible) {
        Toast* oldest = nullptr;
        for (auto* toast : visible) {
            if (toast == this) continue;
            if (!oldest || toast->property("toastOrder").toInt() < oldest->property("toastOrder").toInt())
                oldest = toast;
        }
        if (!oldest) break;
        visible.removeAll(oldest);
        oldest->dismiss();
    }
    // 一次同步摆放所有可见提示；place() 只在尺寸变化时布局，不会逐条重排。
    for (auto* toast : m_host->findChildren<Toast*>())
        if (toast->isVisible()) toast->place();
    scheduleRestack(m_host);
}

void Toast::dismiss()
{
    if (isHidden()) return;
    stopTimer();
    hide();
    emit dismissed();
    if (m_host) {
        for (auto* toast : m_host->findChildren<Toast*>())
            if (toast != this && toast->isVisible()) toast->place();
    }
    scheduleRestack(m_host);
    if (testAttribute(Qt::WA_DeleteOnClose)) deleteLater();
}

void Toast::startTimer()
{
    m_timer->stop();
    if (m_durationMs <= 0) return;
    m_remainingMs = m_durationMs;
    m_lastTick = m_clock.elapsed();
    m_timer->start();
}

void Toast::stopTimer()
{
    m_timer->stop();
}

void Toast::tick()
{
    if (m_durationMs <= 0) {
        m_timer->stop();
        return;
    }
    const qint64 now = m_clock.elapsed();
    const qint64 delta = now - m_lastTick;
    m_lastTick = now;
    if (interactionPaused()) return;
    m_remainingMs -= int(qMin<qint64>(delta, 600000));
    if (m_remainingMs <= 0) dismiss();
}

bool Toast::interactionPaused() const
{
    if (!m_host) return false;
    // 鼠标位于任意一条提示上，或提示内部有键盘焦点时，整组暂停；
    // 避免用户正在瞄准关闭按钮时，上一条自动消失导致提示位移而误点。
    const QWidget* focus = QApplication::focusWidget();
    const QPoint cursor = QCursor::pos();
    for (auto* toast : m_host->findChildren<Toast*>()) {
        if (!toast->isVisible()) continue;
        if (focus && toast->isAncestorOf(focus)) return true;
        if (toast->rect().contains(toast->mapFromGlobal(cursor))) return true;
    }
    return false;
}

void Toast::scheduleRestack(QWidget* host)
{
    if (!host) return;
    auto* timer = host->findChild<QTimer*>(QStringLiteral("ToastRestackTimer"), Qt::FindDirectChildrenOnly);
    if (!timer) {
        timer = new QTimer(host);
        timer->setObjectName(QStringLiteral("ToastRestackTimer"));
        timer->setSingleShot(true);
        timer->setInterval(0);
        QObject::connect(timer, &QTimer::timeout, host, [host] {
            const auto toasts = host->findChildren<Toast*>();
            for (auto* toast : toasts)
                if (toast->isVisible()) toast->place();
        });
    }
    timer->start();
}

void Toast::place()
{
    if (!m_host) return;
    const int maxWidth = qMax(200, qMin(520, m_host->width() - kMargin * 2));
    const int closeWidth = m_dismissible ? qMax(m_close->width(), m_close->sizeHint().width()) : 0;
    const int actionWidth = m_action->isVisible() ? m_action->sizeHint().width() + 10 : 0;
    const int chrome = 14 + 10 + 10 + 10 + actionWidth + closeWidth;
    const int textWidth = qMax(80, maxWidth - chrome - m_symbol->width());
    if (m_message->width() != textWidth) {
        m_message->setFixedWidth(textWidth);
        if (auto* toastLayout = layout()) toastLayout->activate();
    }
    QSize target = sizeHint();
    target.setWidth(qMin(target.width(), maxWidth));
    if (size() != target) resize(target);

    // 新提示在最底部，旧提示按顺序向上堆叠。
    const int order = property("toastOrder").toInt();
    int y = m_host->height() - kMargin - height();
    for (auto* toast : m_host->findChildren<Toast*>()) {
        if (toast == this || !toast->isVisible()) continue;
        if (toast->property("toastOrder").toInt() > order) y -= toast->height() + kSpacing;
    }
    y = qMax(kMargin, y);
    const QPoint targetPos(qMax(kMargin, (m_host->width() - width()) / 2), y);
    if (pos() != targetPos) move(targetPos);
}

void Toast::paintEvent(QPaintEvent*)
{
    auto* tokens = ThemeTokens::instance();
    const QColor accent = isEnabled() ? feedbackPainting::toneColor(m_tone) : tokens->textDisabled();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    p.setBrush(feedbackPainting::blend(tokens->bg1(), accent, .08));
    p.setPen(QPen(tokens->borderLight(), 1));
    p.drawRoundedRect(QRectF(rect()).adjusted(.5, .5, -.5, -.5), 8, 8);
}

void Toast::changeEvent(QEvent* event)
{
    StyledWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange) updateColors();
}

bool Toast::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_host) {
        if (event->type() == QEvent::Resize) {
            scheduleRestack(m_host);
        } else if (event->type() == QEvent::Hide) {
            dismiss(); // 宿主隐藏时一并结束提示，避免下次显示残留旧消息。
        }
    }
    return StyledWidget::eventFilter(watched, event);
}

void Toast::updateColors()
{
    auto* tokens = ThemeTokens::instance();
    QPalette palette = m_message->palette();
    const QColor color = isEnabled() ? tokens->textPrimary() : tokens->textDisabled();
    palette.setColor(QPalette::Active, QPalette::WindowText, color);
    palette.setColor(QPalette::Inactive, QPalette::WindowText, color);
    palette.setColor(QPalette::Disabled, QPalette::WindowText, color);
    m_message->setPalette(palette);
    update();
}
} // namespace basewidgets
