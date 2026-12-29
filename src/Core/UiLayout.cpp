#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <QEvent>
#include <QLayout>
#include <QTimer>
#include <QWidget>

namespace basewidgets {
namespace {

// One subscription per target, independent of how often the page replaces a rule.
class LayoutBinding final : public QObject {
    Q_OBJECT
public:
    explicit LayoutBinding(QObject* target) : QObject(target)
    {
        connect(UiScaleManager::instance(), &UiScaleManager::metricsChanged, this, &LayoutBinding::apply);
        if (target->isWidgetType()) target->installEventFilter(this);
        // A nested layout may only acquire its host later in the same setup pass.
        if (auto* layout = qobject_cast<QLayout*>(target)) {
            if (!layout->parentWidget()) QTimer::singleShot(0, this, &LayoutBinding::apply);
        }
    }

    struct Axis {
        int minimum = -1;
        int maximum = -1;
        int previousMaximum = -1;
    };
    Axis width, height;
    int spacing = -1;
    QMargins margins{-1, -1, -1, -1};

    void apply()
    {
        if (auto* layout = qobject_cast<QLayout*>(parent())) {
            auto* host = layout->parentWidget();
            if (host != m_host) {
                if (m_host) m_host->removeEventFilter(this);
                m_host = host;
                if (host) host->installEventFilter(this);
            }
            if (spacing >= 0) layout->setSpacing(UiMetrics::dp(host, spacing));
            if (margins.left() >= 0) layout->setContentsMargins(UiMetrics::margins(host, margins));
            return;
        }
        auto* widget = qobject_cast<QWidget*>(parent());
        if (!widget) return;
        if (width.maximum >= 0) widget->setMaximumWidth(UiMetrics::dp(widget, width.maximum));
        if (width.minimum >= 0) widget->setMinimumWidth(UiMetrics::dp(widget, width.minimum));
        if (height.maximum >= 0) widget->setMaximumHeight(UiMetrics::dp(widget, height.maximum));
        if (height.minimum >= 0) widget->setMinimumHeight(UiMetrics::dp(widget, height.minimum));
    }

    bool eventFilter(QObject*, QEvent* event) override
    {
        // A whole page may be built off-window and shown later on another screen.
        if (event->type() == QEvent::ParentChange || event->type() == QEvent::Show) apply();
        return false;
    }
private:
    QPointer<QWidget> m_host;
};

LayoutBinding* binding(QObject* target)
{
    auto* existing = target->findChild<LayoutBinding*>(QString(), Qt::FindDirectChildrenOnly);
    return existing ? existing : new LayoutBinding(target);
}

void setAxis(QWidget* widget, Qt::Orientation direction, int minimum, int maximum = -1)
{
    if (!widget || minimum < 0 || minimum > QWIDGETSIZE_MAX || maximum > QWIDGETSIZE_MAX) return;
    auto* state = binding(widget);
    const bool horizontal = direction == Qt::Horizontal;
    auto& axis = horizontal ? state->width : state->height;
    // Replacing a bounded range with a minimum releases only our upper bound.
    if (maximum >= 0 && axis.maximum < 0)
        axis.previousMaximum = horizontal ? widget->maximumWidth() : widget->maximumHeight();
    if (maximum < 0 && axis.maximum >= 0) {
        if (horizontal) widget->setMaximumWidth(axis.previousMaximum);
        else widget->setMaximumHeight(axis.previousMaximum);
    }
    axis.minimum = minimum;
    axis.maximum = maximum;
    state->apply();
}

} // namespace

void UiLayout::bindMinimumWidth(QWidget* widget, int width) { setAxis(widget, Qt::Horizontal, width); }
void UiLayout::bindMinimumHeight(QWidget* widget, int height) { setAxis(widget, Qt::Vertical, height); }

void UiLayout::bindMinimumSize(QWidget* widget, int width, int height)
{
    if (width < 0 || height < 0 || width > QWIDGETSIZE_MAX || height > QWIDGETSIZE_MAX) return;
    bindMinimumWidth(widget, width);
    bindMinimumHeight(widget, height);
}

void UiLayout::bindWidthRange(QWidget* widget, int minimum, int maximum)
{
    if (maximum >= minimum) setAxis(widget, Qt::Horizontal, minimum, maximum);
}

void UiLayout::bindHeightRange(QWidget* widget, int minimum, int maximum)
{
    if (maximum >= minimum) setAxis(widget, Qt::Vertical, minimum, maximum);
}

void UiLayout::bindFixedSize(QWidget* widget, int width, int height)
{
    if (width < 0 || height < 0 || width > QWIDGETSIZE_MAX || height > QWIDGETSIZE_MAX) return;
    bindFixedWidth(widget, width);
    bindFixedHeight(widget, height);
}

void UiLayout::bindSpacing(QLayout* layout, int spacing)
{
    if (!layout || spacing < 0 || spacing > QWIDGETSIZE_MAX) return;
    auto* state = binding(layout);
    state->spacing = spacing;
    state->apply();
}

void UiLayout::bindMargins(QLayout* layout, int left, int top, int right, int bottom)
{
    if (!layout) return;
    for (int edge : {left, top, right, bottom})
        if (edge < 0 || edge > QWIDGETSIZE_MAX) return;
    auto* state = binding(layout);
    state->margins = QMargins(left, top, right, bottom);
    state->apply();
}

void UiLayout::unbind(QObject* target)
{
    if (target) delete target->findChild<LayoutBinding*>(QString(), Qt::FindDirectChildrenOnly);
}

} // namespace basewidgets

#include "UiLayout.moc"
