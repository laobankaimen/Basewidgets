// Private color math shared by the painter style and theme tokens. Not installed.
#ifndef BASEWIDGETS_COLORUTILS_P_H
#define BASEWIDGETS_COLORUTILS_P_H

#include <QColor>
#include <cmath>

namespace basewidgets {
namespace colorUtils {

inline double linearChannel(double value)
{
    return value <= .04045 ? value / 12.92 : std::pow((value + .055) / 1.055, 2.4);
}

inline double relativeLuminance(const QColor& color)
{
    return .2126 * linearChannel(color.redF())
        + .7152 * linearChannel(color.greenF())
        + .0722 * linearChannel(color.blueF());
}

inline double contrastRatio(const QColor& first, const QColor& second)
{
    const double firstLuminance = relativeLuminance(first);
    const double secondLuminance = relativeLuminance(second);
    return (qMax(firstLuminance, secondLuminance) + .05) / (qMin(firstLuminance, secondLuminance) + .05);
}

/** RGB blend that preserves the base color's alpha. */
inline QColor blend(const QColor& base, const QColor& accent, qreal amount)
{
    return QColor::fromRgbF(base.redF() * (1 - amount) + accent.redF() * amount,
                            base.greenF() * (1 - amount) + accent.greenF() * amount,
                            base.blueF() * (1 - amount) + accent.blueF() * amount,
                            base.alphaF());
}

/** 0 for dark ink, 255 for light ink; the historical luminance threshold for badge text. */
inline int inkTarget(const QColor& ink)
{
    return relativeLuminance(ink) > .179 ? 0 : 255;
}

} // namespace colorUtils
} // namespace basewidgets

#endif // BASEWIDGETS_COLORUTILS_P_H
