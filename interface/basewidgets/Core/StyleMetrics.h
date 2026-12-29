#pragma once
#include <basewidgets/Core/UiScaleManager.h>
#include <QFont>
#include <QFontMetrics>

namespace basewidgets {

/** 逻辑像素与字体层级。以应用字体为基准，保留像素字体和点数字体的单位。 */
struct StyleMetrics {
    enum class Density { Compact, Normal, Comfortable };
    enum class TextRole { Display, Heading, SectionTitle, Body, Caption };

    explicit constexpr StyleMetrics(Density density = Density::Normal) : density(density) {}
    const Density density;
    constexpr int adjustment() const {
        return density == Density::Compact ? -2 : density == Density::Comfortable ? 2 : 0;
    }
    constexpr int gap() const { return 8 + adjustment(); }
    constexpr int inset() const { return 12 + adjustment(); }
    /** 显式行高同时尊重设计下限和当前字体，字体高度已经是逻辑像素。 */
    static int rowHeight(const QWidget* widget, const QFontMetrics& font, int minimum, int padding) {
        return qMax(UiMetrics::dp(widget, minimum), font.height() + UiMetrics::dp(widget, padding));
    }
    int controlHeight(const QFontMetrics& font,const QWidget* widget=nullptr) const {
        return font.height() + UiMetrics::dp(widget,12 + 2 * adjustment());
    }
    static QFont font(QFont base, TextRole role) {
        if (role == TextRole::Body) return base;
        const qreal factor = role == TextRole::Display ? 1.6 : role == TextRole::Heading ? 1.2
                             : role == TextRole::Caption ? 0.9 : 1.0;
        if (base.pixelSize() > 0) base.setPixelSize(qMax(1, qRound(base.pixelSize() * factor)));
        else if (base.pointSizeF() > 0) base.setPointSizeF(base.pointSizeF() * factor);
        if (role != TextRole::Caption) base.setWeight(qMax(base.weight(), int(QFont::DemiBold)));
        return base;
    }
};

} // namespace basewidgets
