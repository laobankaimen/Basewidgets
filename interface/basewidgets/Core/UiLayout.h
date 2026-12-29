#pragma once
#include <basewidgets/QtAdvancedUIExport.h>
class QLayout;
class QObject;
class QWidget;

namespace basewidgets {

/** BaseWidgets 布局中的显式尺寸，按 100% 设计值绑定。仅在 GUI 线程调用。
 * 重复绑定同一方向会替换原规则；布局间距和边距分别绑定。负值或倒置区间忽略。
 * 优先使用自然尺寸，确实需要约束时再绑定。目标负责绑定的生命周期。
 */
struct ACSS_UI_EXPORT UiLayout {
    static void bindMinimumWidth(QWidget* widget, int width);
    static void bindMinimumHeight(QWidget* widget, int height);
    static void bindMinimumSize(QWidget* widget, int width, int height);
    static void bindWidthRange(QWidget* widget, int minimum, int maximum);
    static void bindHeightRange(QWidget* widget, int minimum, int maximum);
    static void bindFixedWidth(QWidget* widget, int width) { bindWidthRange(widget, width, width); }
    static void bindFixedHeight(QWidget* widget, int height) { bindHeightRange(widget, height, height); }
    static void bindFixedSize(QWidget* widget, int width, int height);
    static void bindSpacing(QLayout* layout, int spacing);
    static void bindMargins(QLayout* layout, int left, int top, int right, int bottom);
    static void bindMargins(QLayout* layout, int all) { bindMargins(layout, all, all, all, all); }
    /** 停止目标上的 UiLayout 绑定，保留最后一次应用的逻辑尺寸。 */
    static void unbind(QObject* target);
};

} // namespace basewidgets
