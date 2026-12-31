#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <QWidget>

namespace basewidgets {
ResponsiveGridLayout::ResponsiveGridLayout(QWidget* parent, int minimumColumnWidth, int maximumColumns)
    : QLayout(parent), m_columnWidth(qMax(1, minimumColumnWidth)), m_maxColumns(qMax(1, maximumColumns))
{
    setContentsMargins(12,12,12,12);
    setSpacing(12);
}
ResponsiveGridLayout::ResponsiveGridLayout(QWidget* parent, DesignMetrics design, int maximumColumns)
    : ResponsiveGridLayout(parent, design.minimumColumnWidth, maximumColumns)
{
    setDesignMetrics(design.minimumColumnWidth, design.spacing);
}
void ResponsiveGridLayout::setDesignMetrics(int minimumColumnWidth, int spacing)
{
    if (minimumColumnWidth < 1 || minimumColumnWidth > QWIDGETSIZE_MAX ||
        spacing < 0 || spacing > QWIDGETSIZE_MAX) return;
    m_designWidth = true;
    m_columnWidth = minimumColumnWidth;
    UiLayout::bindSpacing(this, spacing);
    invalidate();
}
int ResponsiveGridLayout::columnWidth() const
{
    return m_designWidth ? UiMetrics::dp(parentWidget(), m_columnWidth) : m_columnWidth;
}
ResponsiveGridLayout::~ResponsiveGridLayout()
{
    while (auto* item = takeAt(0)) delete item;
}
bool ResponsiveGridLayout::setColumnWeights(const QList<int>& weights)
{
    if(!weights.isEmpty() && weights.size()!=m_maxColumns) return false;
    for(int weight:weights) if(weight<=0) return false;
    m_weights=weights;
    invalidate();
    return true;
}
void ResponsiveGridLayout::setStretchRows(bool enabled)
{
    if (m_stretchRows == enabled) return;
    m_stretchRows = enabled;
    invalidate();
}
void ResponsiveGridLayout::setMinimumColumnWidth(int width)
{
    width = qMax(1, width);
    if (!m_designWidth && m_columnWidth == width) return;
    m_designWidth = false;
    m_columnWidth = width;
    invalidate();
}
void ResponsiveGridLayout::addItem(QLayoutItem* item) { m_items.append(item); invalidate(); }
int ResponsiveGridLayout::count() const { return m_items.size(); }
QLayoutItem* ResponsiveGridLayout::itemAt(int index) const { return m_items.value(index); }
QLayoutItem* ResponsiveGridLayout::takeAt(int index)
{
    if (index < 0 || index >= m_items.size()) return nullptr;
    auto* item = m_items.takeAt(index); invalidate(); return item;
}
QSize ResponsiveGridLayout::minimumSize() const
{
    const QMargins m = contentsMargins();
    int width = m_designWidth ? 0 : m_columnWidth;
    int height = 0;
    int visible = 0;
    for (auto* item : m_items) {
        if (item->isEmpty()) continue;
        const QSize minimum = item->minimumSize();
        width = qMax(width, minimum.width());
        height = qMax(height, minimum.height());
        ++visible;
    }
    // 最小高度不累计单列行高，实际换行高度由 heightForWidth 提供。
    return QSize((visible ? width : 0) + m.left() + m.right(),
                 height + m.top() + m.bottom());
}
QSize ResponsiveGridLayout::sizeHint() const
{
    const QMargins m = contentsMargins();
    int visible = 0;
    for (auto* item : m_items) if (!item->isEmpty()) ++visible;
    const int columns = qMin(m_maxColumns, visible);
    const int margins = m.left() + m.right();
    const int width = margins + qMax(columnWidth(), minimumSize().width() - margins) * columns
                      + qMax(0, spacing()) * qMax(0, columns - 1);
    return QSize(width, heightForWidth(width));
}
int ResponsiveGridLayout::heightForWidth(int width) const { return arrange(QRect(0,0,width,0),false); }
void ResponsiveGridLayout::setGeometry(const QRect& rect)
{
    QLayout::setGeometry(rect);
    arrange(rect,true);
}
int ResponsiveGridLayout::arrange(const QRect& rect, bool apply) const
{
    const QMargins m = contentsMargins();
    const int gap = qMax(0, spacing());
    const int available = qMax(0, rect.width()-m.left()-m.right());
    QList<QLayoutItem*> visible;
    int required = columnWidth();
    for (auto* item : m_items) {
        if (item->isEmpty()) continue;
        visible.append(item);
        required = qMax(required,item->minimumSize().width());
    }
    if (visible.isEmpty()) return m.top()+m.bottom();
    const int columns = qMin(visible.size(), qBound(1,(available+gap)/(required+gap),m_maxColumns));
    const int cellWidth = qMax(0,(available-gap*(columns-1))/columns);
    QVector<int> widths(columns,cellWidth);
    if(columns==m_weights.size()) {
        qreal total=0;
        for(int weight:m_weights) total+=weight;
        const int usable=available-gap*(columns-1);
        int assigned=0;
        for(int i=0;i<columns;++i) {
            widths[i]=i+1==columns?usable-assigned:qRound(usable*(m_weights[i]/total));
            if(widths[i]<required) {
                widths.fill(cellWidth);
                break;
            }
            assigned+=widths[i];
        }
    }
    const int rows = (visible.size()+columns-1)/columns;
    int extra = apply && m_stretchRows ? qMax(0, rect.height()-heightForWidth(rect.width())) : 0;
    int y = rect.top()+m.top();
    for (int start=0; start<visible.size(); start+=columns) {
        int rowHeight = 0;
        for (int col=0; col<columns && start+col<visible.size(); ++col) {
            auto* item = visible[start+col];
            const int hint = item->hasHeightForWidth() ? item->heightForWidth(widths[col]) : item->sizeHint().height();
            rowHeight = qMax(rowHeight,qMax(hint,item->minimumSize().height()));
        }
        if (apply) {
            const int share = extra / (rows-start/columns);
            rowHeight += share;
            extra -= share;
            int logicalX=0;
            for (int col=0; col<columns && start+col<visible.size(); ++col) {
                const int x = parentWidget() && parentWidget()->layoutDirection()==Qt::RightToLeft
                    ? available-logicalX-widths[col] : logicalX;
                visible[start+col]->setGeometry(QRect(rect.left()+m.left()+x,y,widths[col],rowHeight));
                logicalX+=widths[col]+gap;
            }
        }
        y += rowHeight+gap;
    }
    return y-gap-rect.top()+m.bottom();
}
}
