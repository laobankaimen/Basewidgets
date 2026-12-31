#include <basewidgets/Core/PopupPlacement.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Core/WindowPlacement.h>
#include <QEvent>
#include <QGuiApplication>
#include <QPointer>
#include <QScreen>
#include <QWidget>

namespace basewidgets {

QRect PopupPlacement::geometry(const QRect& anchor, const QRect& available, QSize preferred,
                               Qt::Alignment alignment, int gap, QSize sideMinimum)
{
    if (anchor.isEmpty() || available.isEmpty() || preferred.isEmpty()) return {};
    preferred = preferred.boundedTo(available.size());
    gap = qBound(0, gap, QWIDGETSIZE_MAX);
    const int below = anchor.bottom() + 1 + gap;
    const int above = anchor.top() - gap;
    const int belowSpace = available.bottom() + 1 - below;
    const int aboveSpace = above - available.top();
    const bool down = belowSpace >= preferred.height() || belowSpace >= aboveSpace;
    const int vertical = down ? belowSpace : aboveSpace;
    const int leftSpace = anchor.left() - gap - available.left();
    const int rightSpace = available.right() - anchor.right() - gap;

    int x = anchor.left(), y = 0;
    const int minimumHeight = sideMinimum.isEmpty() ? preferred.height()
                                                    : qMin(preferred.height(), sideMinimum.height());
    if (!sideMinimum.isEmpty() && vertical < minimumHeight &&
        qMax(leftSpace, rightSpace) >= sideMinimum.width()) {
        preferred.setWidth(qMin(preferred.width(), qMax(leftSpace, rightSpace)));
        x = rightSpace >= leftSpace ? anchor.right() + 1 + gap : anchor.left() - gap - preferred.width();
        y = anchor.center().y() - preferred.height() / 2;
    } else {
        if (vertical >= minimumHeight) preferred.setHeight(qMin(preferred.height(), vertical));
        if (alignment.testFlag(Qt::AlignRight)) x += anchor.width() - preferred.width();
        else if (alignment.testFlag(Qt::AlignHCenter)) x += (anchor.width() - preferred.width()) / 2;
        y = down ? below : above - preferred.height();
    }
    return QRect(QPoint(qBound(available.left(), x, available.right() + 1 - preferred.width()),
                        qBound(available.top(), y, available.bottom() + 1 - preferred.height())), preferred);
}

namespace {
class PopupTracker final : public QObject {
    Q_OBJECT
public:
    explicit PopupTracker(QWidget* popup) : QObject(popup), m_popup(popup)
    {
        popup->installEventFilter(this);
        connect(UiScaleManager::instance(), &UiScaleManager::metricsChanged, this, &PopupTracker::place);
    }

    void attach(QWidget* anchor, const PopupPlacement::Options& options)
    {
        detach();
        m_options = options;
        m_anchor = anchor;
        // A scroll or window move need not generate a move event on the anchor itself.
        for (auto* item = anchor; item; item = item->parentWidget()) {
            item->installEventFilter(this);
            m_ancestors.append(item);
            if (item->isWindow()) break;
        }
        m_destroyed = connect(anchor, &QObject::destroyed, m_popup, &QWidget::hide);
        place();
    }

private:
    void detach()
    {
        disconnect(m_destroyed);
        for (const auto& item : m_ancestors)
            if (item) item->removeEventFilter(this);
        m_ancestors.clear();
        m_anchor.clear();
    }

    bool eventFilter(QObject* watched, QEvent* event) override
    {
        const auto type = event->type();
        if (watched == m_popup) {
            if (type == QEvent::Hide) detach();
            else if (type == QEvent::Show || type == QEvent::LayoutRequest) place();
        } else if (type == QEvent::Hide || type == QEvent::ParentAboutToChange) {
            detach();
            m_popup->hide();
        } else if (type == QEvent::Move || type == QEvent::Resize || type == QEvent::ScreenChangeInternal) {
            place();
        }
        return false;
    }

    void place()
    {
        if (!m_anchor) return;
        QRect rect(m_anchor->mapToGlobal(QPoint()),m_anchor->size());
        for (const auto& ancestor:m_ancestors) {
            if (!ancestor) return;
            rect=rect.intersected(QRect(ancestor->mapToGlobal(QPoint()),ancestor->size()));
        }
        if (rect.isEmpty()) {
            if (m_popup->isVisible()) m_popup->hide();
            return;
        }
        auto* screen = QGuiApplication::screenAt(rect.center());
        if (!screen) screen = WindowPlacement::screenFor(m_anchor);
        if (!screen) return;
        // The toolbar can straddle monitors. Its button may be on a different
        // screen from the one currently assigned to the top-level window.
        const qreal factor = UiScaleManager::instance()->scaleFactorForScreen(screen);
        const auto& design = m_options.size;
        QSize size = design * factor;
        if (!design.width()) size.setWidth(m_popup->sizeHint().width());
        if (!design.height()) size.setHeight(m_popup->sizeHint().height());
        if (m_options.matchAnchorWidth) size.setWidth(qMax(size.width(), rect.width()));
        size = size.expandedTo(m_popup->minimumSize()).boundedTo(m_popup->maximumSize());
        const auto target = PopupPlacement::geometry(rect, screen->availableGeometry(), size, m_options.alignment,
                qRound(m_options.gap * factor), m_options.sideMinimum.isEmpty() ? QSize() : m_options.sideMinimum * factor);
        if (target.isValid() && target != m_popup->geometry()) m_popup->setGeometry(target);
    }

    QWidget* const m_popup;
    QPointer<QWidget> m_anchor;
    QVector<QPointer<QWidget>> m_ancestors;
    QMetaObject::Connection m_destroyed;
    PopupPlacement::Options m_options;
};
} // namespace

void PopupPlacement::attach(QWidget* popup, QWidget* anchor, const Options& options)
{
    if (!popup || !popup->isWindow() || !anchor || anchor->window() == popup ||
        !options.size.isValid() || options.gap < 0 || options.gap > QWIDGETSIZE_MAX ||
        options.size.width() > QWIDGETSIZE_MAX || options.size.height() > QWIDGETSIZE_MAX ||
        options.sideMinimum.width() > QWIDGETSIZE_MAX || options.sideMinimum.height() > QWIDGETSIZE_MAX) return;
    auto* tracker = popup->findChild<PopupTracker*>(QString(), Qt::FindDirectChildrenOnly);
    if (!tracker) tracker = new PopupTracker(popup);
    tracker->attach(anchor, options);
}

} // namespace basewidgets

#include "PopupPlacement.moc"
