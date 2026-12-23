#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
#include <QWidget>

namespace basewidgets {

/** 双端范围滑块：一个控件同时给出下限和上限，适合时间窗、频段、阈值区间。
 * 数值语义与 QSlider 一致：整数、含边界、步进可配置；下限不允许超过上限。
 * 鼠标拖动最近的一端，点击轨道时最近端跳到点击位置；键盘方向键移动最近操作的一端，
 * Tab/Shift+Tab 依次访问两端后移出控件，空格切换活动端；Home/End 到两端，
 * PageUp/PageDown 按页面步进。焦点只在键盘操作时绘制。
 * 不访问业务数据，也不自动触发查询；所有 API 在 GUI 线程调用。
 */
class ACSS_UI_EXPORT RangeSlider : public QWidget {
    Q_OBJECT
    Q_PROPERTY(int minimum READ minimum WRITE setMinimum)
    Q_PROPERTY(int maximum READ maximum WRITE setMaximum)
    Q_PROPERTY(int lowerValue READ lowerValue WRITE setLowerValue)
    Q_PROPERTY(int upperValue READ upperValue WRITE setUpperValue)
public:
    explicit RangeSlider(Qt::Orientation orientation = Qt::Horizontal, QWidget* parent = nullptr);

    int minimum() const { return m_minimum; }
    int maximum() const { return m_maximum; }
    int lowerValue() const { return m_lower; }
    int upperValue() const { return m_upper; }
    Qt::Orientation orientation() const { return m_orientation; }

    /** 只移动下限；超过上限时夹取到上限。 */
    void setLowerValue(int value);
    /** 只移动上限；低于下限时夹取到下限。 */
    void setUpperValue(int value);
    /** 原子设置两端：反序输入规范为 lower<=upper，再夹取到当前范围。 */
    void setValues(int lower, int upper);

    /** 最小/最大值；minimum>maximum 时把另一端拉齐。范围变化会夹取现有值。 */
    void setMinimum(int value);
    void setMaximum(int value);
    void setRange(int minimum, int maximum);

    /** 方向键步进，必须为正；非法值保持旧值。 */
    void setSingleStep(int step);
    int singleStep() const { return m_singleStep; }
    /** PageUp/PageDown 步进，必须为正；默认 10。 */
    void setPageStep(int step);
    int pageStep() const { return m_pageStep; }

    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

signals:
    void lowerValueChanged(int value);
    void upperValueChanged(int value);
    /** 任一端变化后发送一次；lower/upper 为变化后的完整区间。 */
    void rangeChanged(int lower, int upper);
    /** 鼠标拖动结束或键盘操作松开后发送，适合提交查询。 */
    void sliderReleased();

protected:
    bool event(QEvent* event) override;
    void paintEvent(QPaintEvent* event) override;
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusInEvent(QFocusEvent* event) override;
    bool focusNextPrevChild(bool next) override;
    void enterEvent(QEvent* event) override;
    void leaveEvent(QEvent* event) override;
    void changeEvent(QEvent* event) override;

private:
    enum class Handle { Lower, Upper };

    qreal valueToPosition(int value) const;
    int positionToValue(qreal position) const;
    qreal trackStart() const;
    qreal trackLength() const;
    qreal handleRadius() const;
    QPointF handleCenter(Handle handle) const;
    Handle nearestHandle(const QPoint& position) const;
    void moveHandle(Handle handle, int value);
    void updateAccessibleText();

private:
    Qt::Orientation m_orientation = Qt::Horizontal;
    int m_minimum = 0;
    int m_maximum = 100;
    int m_lower = 0;
    int m_upper = 100;
    int m_singleStep = 1;
    int m_pageStep = 10;
    Handle m_active = Handle::Lower;
    Handle m_dragging = Handle::Lower;
    bool m_pressed = false;
    bool m_hovered = false;
};

} // namespace basewidgets
