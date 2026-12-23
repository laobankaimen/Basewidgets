#include <basewidgets/Inputs/RangeSlider.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <QCursor>
#include <QEvent>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLineF>
#include <QMouseEvent>
#include <QPainter>
#include <QPointer>
#include <QStyle>
#include <QStyleOption>
#include <QWheelEvent>
#include <QtGlobal>
#include <cmath>

namespace basewidgets {
namespace {
constexpr qreal kHandleRadius = 7.0;
constexpr qreal kGrooveThickness = 4.0;
constexpr int kHorizontalHeight = 30;
}

RangeSlider::RangeSlider(Qt::Orientation orientation, QWidget* parent)
    : QWidget(parent), m_orientation(orientation)
{
    setObjectName("RangeSlider");
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    setSizePolicy(m_orientation == Qt::Horizontal ? QSizePolicy::Expanding : QSizePolicy::Fixed,
                  m_orientation == Qt::Horizontal ? QSizePolicy::Fixed : QSizePolicy::Expanding);
    setCursor(m_orientation == Qt::Horizontal ? Qt::SizeHorCursor : Qt::SizeVerCursor);
    updateAccessibleText();
    connect(ThemeTokens::instance(), &ThemeTokens::tokensChanged, this, QOverload<>::of(&RangeSlider::update));
}

QSize RangeSlider::sizeHint() const
{
    return m_orientation == Qt::Horizontal ? QSize(220, kHorizontalHeight)
                                           : QSize(kHorizontalHeight, 220);
}

QSize RangeSlider::minimumSizeHint() const
{
    return m_orientation == Qt::Horizontal ? QSize(90, kHorizontalHeight)
                                           : QSize(kHorizontalHeight, 90);
}

qreal RangeSlider::handleRadius() const
{
    return kHandleRadius;
}

qreal RangeSlider::trackStart() const
{
    return handleRadius() + 2.0;
}

qreal RangeSlider::trackLength() const
{
    const qreal extent = m_orientation == Qt::Horizontal ? width() : height();
    return qMax<qreal>(1.0, extent - 2.0 * trackStart());
}

qreal RangeSlider::valueToPosition(int value) const
{
    const qint64 span = qint64(m_maximum) - m_minimum;
    const qreal ratio = span > 0 ? qreal(qint64(value) - m_minimum) / span : 0.0;
    qreal position = trackStart() + ratio * trackLength();
    if (m_orientation == Qt::Horizontal && layoutDirection() == Qt::RightToLeft)
        position = width() - position;
    return position;
}

int RangeSlider::positionToValue(qreal position) const
{
    if (m_orientation == Qt::Horizontal && layoutDirection() == Qt::RightToLeft)
        position = width() - position;
    const qreal ratio = qBound(0.0, (position - trackStart()) / trackLength(), 1.0);
    return int(qRound64(m_minimum + ratio * (qint64(m_maximum) - m_minimum)));
}

QPointF RangeSlider::handleCenter(Handle handle) const
{
    const int value = handle == Handle::Lower ? m_lower : m_upper;
    return m_orientation == Qt::Horizontal
        ? QPointF(valueToPosition(value), height() / 2.0)
        : QPointF(width() / 2.0, valueToPosition(value));
}

RangeSlider::Handle RangeSlider::nearestHandle(const QPoint& position) const
{
    const QPointF lower = handleCenter(Handle::Lower);
    const QPointF upper = handleCenter(Handle::Upper);
    const qreal dLower = QLineF(lower, position).length();
    const qreal dUpper = QLineF(upper, position).length();
    if (m_lower == m_upper) {
        const int value = positionToValue(m_orientation == Qt::Horizontal ? position.x() : position.y());
        if (value != m_lower) return value > m_lower ? Handle::Upper : Handle::Lower;
        return m_active;
    }
    return dLower <= dUpper ? Handle::Lower : Handle::Upper;
}

void RangeSlider::setLowerValue(int value)
{
    moveHandle(Handle::Lower, value);
}

void RangeSlider::setUpperValue(int value)
{
    moveHandle(Handle::Upper, value);
}

void RangeSlider::setValues(int lower, int upper)
{
    if (lower > upper) qSwap(lower, upper);
    lower = qBound(m_minimum, lower, m_maximum);
    upper = qBound(m_minimum, upper, m_maximum);
    if (lower > upper) qSwap(lower, upper);
    if (lower == m_lower && upper == m_upper) return;
    const bool lowerChanged = lower != m_lower;
    const bool upperChanged = upper != m_upper;
    m_lower = lower;
    m_upper = upper;
    update();
    updateAccessibleText();
    QPointer<RangeSlider> guard(this);
    if (lowerChanged) emit lowerValueChanged(m_lower);
    if (!guard) return;
    if (upperChanged) emit upperValueChanged(m_upper);
    if (guard) emit rangeChanged(m_lower, m_upper);
}

void RangeSlider::moveHandle(Handle handle, int value)
{
    const int target = handle == Handle::Lower
        ? qBound(m_minimum, value, m_upper)
        : qBound(m_lower, value, m_maximum);
    setValues(handle == Handle::Lower ? target : m_lower,
              handle == Handle::Upper ? target : m_upper);
}

void RangeSlider::setMinimum(int value)
{
    setRange(value, m_maximum);
}

void RangeSlider::setMaximum(int value)
{
    setRange(qMin(m_minimum, value), value);
}

void RangeSlider::setRange(int minimum, int maximum)
{
    if (minimum > maximum) maximum = minimum;
    if (minimum == m_minimum && maximum == m_maximum) return;
    m_minimum = minimum;
    m_maximum = maximum;
    update();
    setValues(m_lower, m_upper);
}

void RangeSlider::setSingleStep(int step)
{
    if (step <= 0) return;
    m_singleStep = step;
}

void RangeSlider::setPageStep(int step)
{
    if (step <= 0) return;
    m_pageStep = step;
}

void RangeSlider::paintEvent(QPaintEvent*)
{
    auto* tokens = ThemeTokens::instance();
    const bool enabled = isEnabled();
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);

    const qreal length = trackLength();
    const qreal minPos = valueToPosition(m_minimum);
    const qreal maxPos = valueToPosition(m_maximum);
    const qreal lowerPos = valueToPosition(m_lower);
    const qreal upperPos = valueToPosition(m_upper);
    QRectF groove;
    QRectF fill;
    if (m_orientation == Qt::Horizontal) {
        const qreal center = height() / 2.0;
        groove = QRectF(qMin(minPos, maxPos), center - kGrooveThickness / 2.0, length, kGrooveThickness);
        const qreal from = qMin(lowerPos, upperPos);
        const qreal to = qMax(lowerPos, upperPos);
        fill = QRectF(from, groove.top(), to - from, groove.height());
    } else {
        const qreal center = width() / 2.0;
        groove = QRectF(center - kGrooveThickness / 2.0, qMin(minPos, maxPos), kGrooveThickness, length);
        const qreal from = qMin(lowerPos, upperPos);
        const qreal to = qMax(lowerPos, upperPos);
        fill = QRectF(groove.left(), from, groove.width(), to - from);
    }

    p.setPen(Qt::NoPen);
    p.setBrush(enabled ? tokens->bgPressed() : tokens->borderLight());
    p.drawRoundedRect(groove, kGrooveThickness / 2.0, kGrooveThickness / 2.0);
    if (fill.width() > 0 && fill.height() > 0) {
        p.setBrush(enabled ? tokens->primary() : tokens->borderLight());
        p.drawRoundedRect(fill, kGrooveThickness / 2.0, kGrooveThickness / 2.0);
    }

    // 鼠标最近的一端绘制悬停强化；按下的一端始终强调。
    Handle hovered = Handle::Lower;
    bool hasHover = false;
    if (enabled && m_hovered) {
        hovered = nearestHandle(mapFromGlobal(QCursor::pos()));
        hasHover = true;
    }
    for (Handle handle : {Handle::Lower, Handle::Upper}) {
        const QPointF center = handleCenter(handle);
        const bool emphasized = enabled
            && ((m_pressed && m_dragging == handle) || (hasHover && hovered == handle));
        p.setPen(QPen(enabled ? tokens->primary() : tokens->textDisabled(), 2));
        p.setBrush(!enabled ? tokens->bg2()
                            : emphasized ? tokens->primary() : tokens->bg1());
        p.drawEllipse(center, kHandleRadius - 1, kHandleRadius - 1);
        if (emphasized) {
            p.setPen(Qt::NoPen);
            p.setBrush(tokens->switchKnob());
            p.drawEllipse(center, 2, 2);
        }
    }

    QStyleOption option;
    option.initFrom(this);
    if (enabled && hasFocus() && (option.state & QStyle::State_KeyboardFocusChange)) {
        p.setBrush(Qt::NoBrush);
        p.setPen(QPen(tokens->primary(), 1));
        p.drawRoundedRect(QRectF(rect()).adjusted(1, 1, -1, -1), 5, 5);
        p.drawEllipse(handleCenter(m_active), kHandleRadius + 1, kHandleRadius + 1);
    }
}

void RangeSlider::mousePressEvent(QMouseEvent* event)
{
    if (!isEnabled() || event->button() != Qt::LeftButton) {
        QWidget::mousePressEvent(event);
        return;
    }
    const QPoint position = event->pos();
    m_active = m_dragging = nearestHandle(position);
    const QPointF center = handleCenter(m_dragging);
    const qreal distance = QLineF(center, position).length();
    m_pressed = true;
    updateAccessibleText();
    update();
    event->accept();
    if (distance > handleRadius() * 1.5)
        moveHandle(m_dragging, positionToValue(m_orientation == Qt::Horizontal ? position.x() : position.y()));
}

void RangeSlider::mouseMoveEvent(QMouseEvent* event)
{
    if (m_pressed && isEnabled()) {
        if (!(event->buttons() & Qt::LeftButton)) {
            m_pressed = false;
            update();
            event->ignore();
            return;
        }
        if (m_lower == m_upper) m_active = m_dragging = nearestHandle(event->pos());
        event->accept();
        moveHandle(m_dragging, positionToValue(m_orientation == Qt::Horizontal ? event->pos().x()
                                                                              : event->pos().y()));
        return;
    }
    update();
    QWidget::mouseMoveEvent(event);
}

void RangeSlider::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == Qt::LeftButton && m_pressed) {
        m_pressed = false;
        update();
        event->accept();
        emit sliderReleased();
        return;
    }
    QWidget::mouseReleaseEvent(event);
}

void RangeSlider::wheelEvent(QWheelEvent* event)
{
    // 未获得焦点时交给外层滚动区域，避免在页面里误改区间。
    if (!isEnabled() || !hasFocus()) {
        event->ignore();
        return;
    }
    const int steps = event->angleDelta().y() / 120;
    if (steps == 0) {
        event->ignore();
        return;
    }
    event->accept();
    const qint64 target = (m_active == Handle::Lower ? m_lower : m_upper) + qint64(steps) * m_singleStep;
    moveHandle(m_active, int(qBound<qint64>(m_minimum, target, m_maximum)));
}

void RangeSlider::keyPressEvent(QKeyEvent* event)
{
    if (!isEnabled()) {
        QWidget::keyPressEvent(event);
        return;
    }
    int delta = 0;
    const bool rtl = layoutDirection() == Qt::RightToLeft;
    switch (event->key()) {
    case Qt::Key_Space:
        if (!event->isAutoRepeat()) {
            m_active = m_active == Handle::Lower ? Handle::Upper : Handle::Lower;
            window()->setAttribute(Qt::WA_KeyboardFocusChange);
            updateAccessibleText();
            update();
        }
        event->accept();
        return;
    case Qt::Key_Left:
        delta = m_orientation == Qt::Horizontal ? (rtl ? m_singleStep : -m_singleStep) : 0;
        break;
    case Qt::Key_Right:
        delta = m_orientation == Qt::Horizontal ? (rtl ? -m_singleStep : m_singleStep) : 0;
        break;
    case Qt::Key_Up:
        delta = m_orientation == Qt::Vertical ? -m_singleStep : m_singleStep;
        break;
    case Qt::Key_Down:
        delta = m_orientation == Qt::Vertical ? m_singleStep : -m_singleStep;
        break;
    case Qt::Key_PageUp:
        delta = m_pageStep;
        break;
    case Qt::Key_PageDown:
        delta = -m_pageStep;
        break;
    case Qt::Key_Home:
        event->accept();
        moveHandle(m_active, m_minimum);
        return;
    case Qt::Key_End:
        event->accept();
        moveHandle(m_active, m_maximum);
        return;
    default:
        QWidget::keyPressEvent(event);
        return;
    }
    event->accept();
    const qint64 target = qint64(m_active == Handle::Lower ? m_lower : m_upper) + delta;
    if (delta != 0) moveHandle(m_active, int(qBound<qint64>(m_minimum, target, m_maximum)));
}

void RangeSlider::keyReleaseEvent(QKeyEvent* event)
{
    if (!isEnabled() || event->isAutoRepeat()) {
        QWidget::keyReleaseEvent(event);
        return;
    }
    switch (event->key()) {
    case Qt::Key_Left:
    case Qt::Key_Right:
    case Qt::Key_Up:
    case Qt::Key_Down:
    case Qt::Key_PageUp:
    case Qt::Key_PageDown:
    case Qt::Key_Home:
    case Qt::Key_End:
        event->accept();
        emit sliderReleased();
        return;
    default:
        QWidget::keyReleaseEvent(event);
    }
}

void RangeSlider::focusInEvent(QFocusEvent* event)
{
    QWidget::focusInEvent(event);
    if (event->reason() == Qt::TabFocusReason) m_active = Handle::Lower;
    if (event->reason() == Qt::BacktabFocusReason) m_active = Handle::Upper;
    updateAccessibleText();
    update();
}

bool RangeSlider::focusNextPrevChild(bool next)
{
    if (hasFocus() && ((next && m_active == Handle::Lower) || (!next && m_active == Handle::Upper))) {
        m_active = next ? Handle::Upper : Handle::Lower;
        window()->setAttribute(Qt::WA_KeyboardFocusChange);
        updateAccessibleText();
        update();
        return true;
    }
    return QWidget::focusNextPrevChild(next);
}

void RangeSlider::enterEvent(QEvent* event)
{
    m_hovered = true;
    update();
    QWidget::enterEvent(event);
}

void RangeSlider::leaveEvent(QEvent* event)
{
    m_hovered = false;
    update();
    QWidget::leaveEvent(event);
}

void RangeSlider::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type() == QEvent::EnabledChange && !isEnabled()) m_pressed = false;
    if (event->type() == QEvent::EnabledChange || event->type() == QEvent::FontChange) update();
}

bool RangeSlider::event(QEvent* event)
{
    if (m_pressed && (event->type() == QEvent::Hide || event->type() == QEvent::UngrabMouse ||
                      event->type() == QEvent::WindowDeactivate)) {
        m_pressed = false;
        update();
    }
    return QWidget::event(event);
}

void RangeSlider::updateAccessibleText()
{
    setAccessibleDescription(tr("%1 至 %2；正在调整%3").arg(m_lower).arg(m_upper)
                             .arg(m_active == Handle::Lower ? tr("下限") : tr("上限")));
}
} // namespace basewidgets
