#include <basewidgets/Containers/Toast.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/PushButton.h>
#include "../Widgets/FeedbackPainting_p.h"
#include <QApplication>
#include <QCursor>
#include <QEvent>
#include <QHBoxLayout>
#include <QPointer>
#include <QTimer>
#include <algorithm>

namespace basewidgets {
namespace {
constexpr int kMargin = 20;      // 宿主窗口底部/左右留白。
constexpr int kSpacing = 10;     // 提示之间的垂直间距。
constexpr int kMaxVisible = 6;   // 同时显示的提示数量；超出时先关闭最早一条。
constexpr int kTickMs = 150;     // 倒计时检查间隔；只做计时，不触发重排。
}

quint64 Toast::s_order = 0;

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
    QPointer<Toast> toast = new Toast(host);
    toast->setAttribute(Qt::WA_DeleteOnClose);
    toast->showMessage(message, tone, durationMs);
    return toast;
}

void Toast::init()
{
    setObjectName("Toast");
    setFocusPolicy(Qt::NoFocus);
    // 显示浮层不抢焦点，内部动作仍允许键盘访问。
    setAttribute(Qt::WA_ShowWithoutActivating);
    setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    m_clock.start();

    m_message = new Label(this);
    m_message->setObjectName("ToastMessage");
    m_message->setWordWrap(true);
    m_message->setTextFormat(Qt::PlainText);
    QSizePolicy wrapping(QSizePolicy::Ignored,QSizePolicy::Preferred); wrapping.setHeightForWidth(true);
    m_message->setSizePolicy(wrapping);
    m_message->setFocusPolicy(Qt::NoFocus);

    m_symbol = new feedbackPainting::ToneSymbol(this);
    m_action = new feedbackPainting::ActionButton(this);
    m_action->setObjectName("ToastAction");
    m_action->setAppearance(ButtonAppearance::Subtle);
    m_action->setFocusPolicy(Qt::StrongFocus);
    m_action->hide();
    m_close = new feedbackPainting::CloseButton(this);
    m_close->setObjectName("ToastClose");
    m_close->setAccessibleName(tr("关闭提示"));
    m_close->setToolTip(tr("关闭提示"));
    m_close->setFocusPolicy(Qt::StrongFocus);

    auto* row = new QHBoxLayout(this);
    row->setSizeConstraint(QLayout::SetNoConstraint);
    row->setContentsMargins(14, 10, 10, 10);
    row->setSpacing(10);
    row->addWidget(m_symbol, 0, Qt::AlignTop);
    auto* content = new QBoxLayout(QBoxLayout::LeftToRight);
    content->setContentsMargins(0, 0, 0, 0);
    content->setSpacing(10);
    content->addWidget(m_message, 1, Qt::AlignVCenter);
    content->addWidget(m_action, 0, Qt::AlignVCenter);
    row->addLayout(content, 1);
    row->addWidget(m_close, 0, Qt::AlignTop);

    // 用“已显示时长”累计倒计时；暂停时不清零，也不重启整个计时。
    m_timer = new QTimer(this);
    m_timer->setInterval(kTickMs);
    connect(m_timer, &QTimer::timeout, this, &Toast::tick);

    connect(static_cast<QAbstractButton*>(m_close), &QAbstractButton::clicked, this, &Toast::dismiss);
    connect(m_action, &PushButton::clicked, this, [this] {
        QPointer<Toast> guard(this);
        const auto order = property("toastOrder");
        emit actionTriggered();
        // A direct handler may reuse this Toast for the result of the action.
        if (guard && m_dismissOnAction && property("toastOrder") == order) dismiss();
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
    static_cast<feedbackPainting::ActionButton*>(m_action)->setActionText(text);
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
    m_message->setText(text);
    setAccessibleName(text);
    setAccessibleDescription(tr("通知"));
    setTone(tone);
    m_close->setVisible(m_dismissible);
    if (!m_host) return;
    setProperty("toastOrder",QVariant::fromValue(++s_order));
    QWidget::show();
    raise();
    startTimer();
    place();
}

void Toast::dismiss()
{
    if (isHidden()) return;
    stopTimer();
    hide();
    scheduleRestack(m_host);
    if (testAttribute(Qt::WA_DeleteOnClose)) deleteLater();
    emit dismissed();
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
    for (auto* toast : m_host->findChildren<Toast*>(QString(), Qt::FindDirectChildrenOnly)) {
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
            restack(host);
        });
    }
    timer->start();
}

void Toast::place()
{
    restack(m_host);
}

void Toast::updateSize()
{
    if (!m_host) return;
    const int maxWidth = qMax(1, qMin(520, m_host->width() - kMargin * 2));
    const int closeWidth = m_dismissible ? m_close->sizeHint().width() + 10 : 0;
    const int contentWidth = qMax(1, maxWidth - 24 - 10 - m_symbol->width() - closeWidth);
    const bool hasAction = !m_action->isHidden();
    const int actionWidth = hasAction ? m_action->sizeHint().width() + 10 : 0;
    const bool actionBelow = hasAction && contentWidth - actionWidth < qMax(120, fontMetrics().averageCharWidth() * 12);
    auto* content = static_cast<QBoxLayout*>(layout()->itemAt(1)->layout());
    content->setDirection(actionBelow ? QBoxLayout::TopToBottom : QBoxLayout::LeftToRight);
    content->setAlignment(m_action, actionBelow ? Qt::AlignLeft : Qt::AlignVCenter);
    m_action->setMaximumWidth(contentWidth);
    const int textWidth = qMax(1, contentWidth - (actionBelow ? 0 : actionWidth));
    m_message->setFixedWidth(textWidth);
    const int textHeight = qMax(m_message->fontMetrics().height(), m_message->heightForWidth(textWidth));
    const int actionHeight = actionBelow ? m_action->sizeHint().height() + 10 : 0;
    const int availableHeight = qMax(1, m_host->height() - 2 * kMargin - 20 - actionHeight);
    m_message->setFixedHeight(qMin(textHeight, availableHeight));
    m_message->setToolTip(textHeight > availableHeight || m_message->minimumSizeHint().width() > textWidth
                         ? message() : QString());
    layout()->invalidate();
    resize(maxWidth, layout()->sizeHint().height());
    layout()->activate();
}

void Toast::restack(QWidget* host)
{
    if (!host) return;
    if (host->property("_bwToastRestacking").toBool()) {
        scheduleRestack(host);
        return;
    }
    host->setProperty("_bwToastRestacking", true);
    QPointer<QWidget> hostGuard(host);
    QList<QPointer<Toast>> visible;
    int totalHeight = 0;
    for (auto* toast : host->findChildren<Toast*>(QString(), Qt::FindDirectChildrenOnly)) {
        if (!toast->isVisible()) continue;
        toast->updateSize();
        visible.append(toast);
        totalHeight += toast->height() + kSpacing;
    }
    std::sort(visible.begin(), visible.end(), [](const QPointer<Toast>& a, const QPointer<Toast>& b) {
        return a->property("toastOrder").toULongLong() < b->property("toastOrder").toULongLong();
    });
    const int available = qMax(0, host->height() - 2 * kMargin);
    while (!visible.isEmpty() && (visible.size() > kMaxVisible || totalHeight - kSpacing > available)) {
        QPointer<Toast> oldest = visible.takeFirst();
        if (oldest) {
            totalHeight -= oldest->height() + kSpacing;
            oldest->dismiss();
            if (!hostGuard) return;
        }
    }
    int y = host->height() - kMargin;
    for (auto it = visible.crbegin(); it != visible.crend(); ++it) {
        if (!*it || !(*it)->isVisible()) continue;
        Toast* toast = it->data();
        y -= toast->height();
        toast->move(qMax(0, (host->width() - toast->width()) / 2), y);
        y -= kSpacing;
    }
    host->setProperty("_bwToastRestacking", false);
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
    if (event->type() == QEvent::FontChange) scheduleRestack(m_host);
    if (event->type() == QEvent::LanguageChange) {
        m_close->setAccessibleName(tr("关闭提示"));
        m_close->setToolTip(m_close->accessibleName());
        setAccessibleDescription(tr("通知"));
    }
}

bool Toast::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_host) {
        if (event->type() == QEvent::Resize) {
            scheduleRestack(m_host);
        } else if (event->type() == QEvent::Hide) {
            const QPointer<QObject> guard(watched);
            dismiss(); // 宿主隐藏时一并结束提示，避免下次显示残留旧消息。
            return guard.isNull();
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
