#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
#include <QRect>

class QWidget;

namespace basewidgets {

/** BaseWidgets 弹出层定位。只负责几何与跟随，焦点和弹出时机由调用方管理。 */
struct ACSS_UI_EXPORT PopupPlacement {
    struct Options {
        QSize size{0,0};                          ///< 100% 设计尺寸，某一维为 0 时采用 sizeHint。
        Qt::Alignment alignment = Qt::AlignLeft;  ///< 水平对齐方式。
        int gap = 0;                              ///< 100% 设计间距。
        QSize sideMinimum;                        ///< 设为正尺寸时，垂直空间不足可侧向展开。
        bool matchAnchorWidth = false;            ///< 至少与锚点等宽。
    };

    /** 纯几何计算。所有输入和返回值均为 Qt 逻辑像素，两个矩形使用同一全局坐标系。 */
    static QRect geometry(const QRect& anchor, const QRect& available, QSize preferred,
                          Qt::Alignment alignment = Qt::AlignLeft, int gap = 0, QSize sideMinimum = {});
    /** 在 show() 前调用。换锚点时替换旧绑定，隐藏后停止跟随，下次显示前重新调用。 */
    static void attach(QWidget* popup, QWidget* anchor, const Options& options);
};

} // namespace basewidgets
