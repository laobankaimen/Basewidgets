#pragma once
#include <basewidgets/Core/StyledWidget.h>
#include <QColor>
#include <QVector>
#include <QMetaType>
class QScrollBar;
namespace basewidgets {
struct ACSS_UI_EXPORT StorageSegment { QString name; quint64 bytes=0; QColor color; };
/** 容量分布仪表，输入都是 bytes，显示使用 IEC KiB/MiB/GiB。
 * total=0/空分段表示未知；各分段和不能超总量。剩余量=total-已分配，不伪造磁盘采样。
 * 点击色块/图例同一目标释放或按方向键后 Enter/Space 发出索引/名称/字节数。
 * index=-1 表示空闲区；不足以容纳的图例可以滚动；业务可关联目录或文件列表。
 */
class ACSS_UI_EXPORT StorageCapacityMeter : public StyledWidget {
    Q_OBJECT
public:
    explicit StorageCapacityMeter(QWidget* parent=nullptr);
    bool setCapacity(quint64 totalBytes,const QVector<StorageSegment>& segments);
    quint64 totalBytes() const { return m_total; }
    quint64 usedBytes() const { return m_used; }
    quint64 freeBytes() const { return m_total-m_used; }
    bool setWarningPercent(double percent);
    double warningPercent() const { return m_warning; }
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;
signals:
    void segmentSelected(int index,const QString& name,quint64 bytes);
protected:
    void paintEvent(QPaintEvent*) override;
    void mousePressEvent(QMouseEvent*) override;
    void mouseMoveEvent(QMouseEvent*) override;
    void mouseReleaseEvent(QMouseEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void wheelEvent(QWheelEvent*) override;
    void resizeEvent(QResizeEvent*) override;
    bool event(QEvent*) override;
private:
    struct Layout {
        QRectF title,usage,bar,status,legend;
        int columns=1,rowHeight=24;
    };
    int legendCount() const;
    int targetAt(int position) const;
    int legendPosition(int target) const;
    Layout layoutForWidth(int width,bool scroll) const;
    Layout layoutGeometry() const;
    QRectF legendRect(const Layout&,int position) const;
    QRectF barRect(const Layout&,int target) const;
    void refreshLayout();
    void ensureSelectedVisible();
    int hit(const QPoint& point) const;
    QString targetName(int target) const;
    quint64 targetBytes(int target) const;
    void refreshAccessibleDescription();
    QScrollBar* m_scroll=nullptr;
    int m_selected=-2,m_pressed=-2,m_hovered=-2;
    QVector<StorageSegment> m_segments;
    quint64 m_total=0,m_used=0;
    double m_warning=90;
};
}

Q_DECLARE_METATYPE(basewidgets::StorageSegment)
Q_DECLARE_METATYPE(QVector<basewidgets::StorageSegment>)
