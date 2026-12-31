#ifndef BASEWIDGETS_RESPONSIVEGRIDLAYOUT_H
#define BASEWIDGETS_RESPONSIVEGRIDLAYOUT_H
#include <QLayout>
#include <QList>
#include <basewidgets/QtAdvancedUIExport.h>

namespace basewidgets {
/** 等宽卡片布局：按宽度减少列数，支持 RTL、隐藏项及 heightForWidth。
 * addWidget 的控件所有权归父容器；布局仅负责 QLayoutItem 的生命周期。
 */
class ACSS_UI_EXPORT ResponsiveGridLayout : public QLayout
{
public:
    /** minimumColumnWidth 为逻辑像素期望值；maximumColumns 至少为 1。
     * 单项自身 minimumSize 更大时以其为准，因此过窄窗口应外包 QScrollArea。
     */
    explicit ResponsiveGridLayout(QWidget* parent = nullptr, int minimumColumnWidth = 320, int maximumColumns = 2);
    /** 按 100% 设计值换算换列宽度与间距。单列允许缩至子项实际最小宽度。 */
    struct DesignMetrics { int minimumColumnWidth; int spacing = 12; };
    ResponsiveGridLayout(QWidget* parent, DesignMetrics design, int maximumColumns = 2);
    void setDesignMetrics(int minimumColumnWidth, int spacing);
    ~ResponsiveGridLayout() override;
    void addItem(QLayoutItem* item) override;
    int count() const override;
    QLayoutItem* itemAt(int index) const override;
    /** 移除并返还布局项，调用方负责删除该项；不删除项中的 QWidget。 */
    QLayoutItem* takeAt(int index) override;
    QSize sizeHint() const override;
    QSize minimumSize() const override;
    bool hasHeightForWidth() const override { return true; }
    int heightForWidth(int width) const override;
    /** 默认关闭。开启后将多余高度平均分给可见行，保留各行的自然高度。 */
    void setStretchRows(bool enabled);
    // Relative widths apply only at the full column count and when all minima fit.
    bool setColumnWeights(const QList<int>& weights);
    bool stretchRows() const { return m_stretchRows; }
    /** 恢复逻辑像素列宽，已有的间距绑定保持独立。 */
    void setMinimumColumnWidth(int width);
    Qt::Orientations expandingDirections() const override {
        return m_stretchRows ? Qt::Horizontal | Qt::Vertical : Qt::Orientations(Qt::Horizontal);
    }
    void setGeometry(const QRect& rect) override;
private:
    int columnWidth() const;
    int arrange(const QRect& rect, bool apply) const;
    QList<int> m_weights;
    QList<QLayoutItem*> m_items;
    int m_columnWidth;
    int m_maxColumns;
    bool m_stretchRows = false;
    bool m_designWidth = false;
};
}
#endif
