#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Core/NativeStyle.h>
#include <basewidgets/Core/ButtonAppearance.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <QAbstractButton>
#include <QAbstractSlider>
#include <QAbstractSpinBox>
#include <QComboBox>
#include <QDynamicPropertyChangeEvent>
#include <QLineEdit>
#include <QPainter>
#include <QPainterPath>
#include <QStyleOption>
#include <QTabBar>
#include <QSlider>
#include "ColorUtils_p.h"

namespace basewidgets {
NativeStyle::NativeStyle() : NativeStyle(StyleMetrics::Density::Normal) {}

NativeStyle::NativeStyle(StyleMetrics::Density density) : QProxyStyle(QStringLiteral("Fusion"))
{
    setObjectName(QStringLiteral("BaseWidgetsNative"));
    setProperty("_bwDensity", int(density));
}

StyleMetrics NativeStyle::metrics() const
{
    return StyleMetrics(static_cast<StyleMetrics::Density>(property("_bwDensity").toInt()));
}

QRect NativeStyle::subElementRect(SubElement element, const QStyleOption* option, const QWidget* widget) const
{
    QRect area = QProxyStyle::subElementRect(element, option, widget);
    if (element == SE_LineEditContents) {
        const auto* edit = qobject_cast<const QLineEdit*>(widget);
        if (edit && edit->hasFrame() && edit->textMargins().isNull()) {
            const int pad = qMin(UiMetrics::dp(widget,metrics().gap()) - 2, qMax(0, (area.width() - 16) / 2));
            area.adjust(pad, 0, -pad, 0);
        }
    }
    return area;
}

void NativeStyle::polish(QWidget* widget)
{
    QProxyStyle::polish(widget);
    if (qobject_cast<QAbstractButton*>(widget) || qobject_cast<QAbstractSlider*>(widget)
        || qobject_cast<QComboBox*>(widget) || qobject_cast<QAbstractSpinBox*>(widget)
        || qobject_cast<QLineEdit*>(widget) || qobject_cast<QTabBar*>(widget)) {
        if (!widget->testAttribute(Qt::WA_Hover)) {
            widget->setProperty("_bwNativeHover", true);
            widget->setAttribute(Qt::WA_Hover);
        }
    }
    widget->installEventFilter(this);
}

void NativeStyle::unpolish(QWidget* widget)
{
    widget->removeEventFilter(this);
    if (widget->property("_bwNativeHover").toBool()) {
        widget->setAttribute(Qt::WA_Hover, false);
        widget->setProperty("_bwNativeHover", QVariant());
    }
    QProxyStyle::unpolish(widget);
}

bool NativeStyle::eventFilter(QObject* object, QEvent* event)
{
    if (event->type() == QEvent::DynamicPropertyChange) {
        const QByteArray name = static_cast<QDynamicPropertyChangeEvent*>(event)->propertyName();
        if (name == "bwPrimary" || name == "primary" || name == "active" || name == "bwAppearance" || name == "bwWindowControl" || name == "bwFrameHoverEnabled")
            if (auto* widget = qobject_cast<QWidget*>(object)) widget->update();
    }
    return QProxyStyle::eventFilter(object, event);
}

int NativeStyle::pixelMetric(PixelMetric metric, const QStyleOption* option, const QWidget* widget) const
{
    switch (metric) {
    case PM_DefaultFrameWidth: return 1;
    case PM_ButtonMargin: return UiMetrics::dp(widget,metrics().inset());
    case PM_LayoutHorizontalSpacing: case PM_LayoutVerticalSpacing: return UiMetrics::dp(widget,metrics().gap());
    case PM_HeaderDefaultSectionSizeVertical:
        if (widget) return metrics().controlHeight(widget->fontMetrics(),widget) - 4;
        return QProxyStyle::pixelMetric(metric, option, widget);
    case PM_SmallIconSize: case PM_LargeIconSize: case PM_ToolBarIconSize:
    case PM_ButtonIconSize: case PM_ListViewIconSize: case PM_IconViewIconSize:
        return UiMetrics::dp(widget,QProxyStyle::pixelMetric(metric, option, widget));
    case PM_IndicatorWidth: case PM_IndicatorHeight:
    case PM_ExclusiveIndicatorWidth: case PM_ExclusiveIndicatorHeight: return UiMetrics::dp(widget,16);
    case PM_CheckBoxLabelSpacing: case PM_RadioButtonLabelSpacing: return UiMetrics::dp(widget,6);
    case PM_SliderLength: case PM_SliderControlThickness: return UiMetrics::dp(widget,22);
    case PM_SliderThickness: return UiMetrics::dp(widget,26);
    case PM_ScrollBarExtent: return UiMetrics::dp(widget,14);
    case PM_ScrollBarSliderMin: return UiMetrics::dp(widget,24);
    case PM_TabBarTabHSpace: return UiMetrics::dp(widget,28);
    case PM_TabBarTabVSpace: return UiMetrics::dp(widget,16);
    case PM_ToolBarItemSpacing: return UiMetrics::dp(widget,6);
    case PM_ToolBarItemMargin: return UiMetrics::dp(widget,3);
    case PM_ToolBarFrameWidth: return 0;
    case PM_ToolBarSeparatorExtent: return UiMetrics::dp(widget,16);
    case PM_ToolBarExtensionExtent: return UiMetrics::dp(widget,28);
    case PM_MenuBarPanelWidth: return 0;
    case PM_MenuBarItemSpacing: return UiMetrics::dp(widget,2);
    case PM_MenuBarHMargin: return UiMetrics::dp(widget,8);
    case PM_MenuBarVMargin: return UiMetrics::dp(widget,2);
    default: return QProxyStyle::pixelMetric(metric, option, widget);
    }
}

int NativeStyle::styleHint(StyleHint hint, const QStyleOption* option,
                           const QWidget* widget, QStyleHintReturn* returnData) const
{
    if (hint == SH_DialogButtonBox_ButtonsHaveIcons) return 0;
    return QProxyStyle::styleHint(hint,option,widget,returnData);
}

QSize NativeStyle::sizeFromContents(ContentsType type, const QStyleOption* option,
                                  const QSize& size, const QWidget* widget) const
{
    QSize result = QProxyStyle::sizeFromContents(type, option, size, widget);
    if (type == CT_PushButton || type == CT_ToolButton || type == CT_LineEdit
        || type == CT_ComboBox || type == CT_SpinBox)
        result.setHeight(qMax(result.height(), metrics().controlHeight(option->fontMetrics,widget)));
    if (type == CT_ComboBox || type == CT_SpinBox)
        result.rwidth() += UiMetrics::dp(widget,metrics().gap());
    if (type == CT_GroupBox) {
        const auto* group = qstyleoption_cast<const QStyleOptionGroupBox*>(option);
        if (group && !group->text.isEmpty() && !(group->features & QStyleOptionFrame::Flat))
            result.rwidth() += 2 * UiMetrics::dp(widget,metrics().gap());
    }
    if (type == CT_HeaderSection) {
        const auto* header = qstyleoption_cast<const QStyleOptionHeader*>(option);
        if (header && header->orientation == Qt::Horizontal)
            result.setHeight(qMax(result.height(), metrics().controlHeight(option->fontMetrics,widget)));
    }
    if(type==CT_MenuBarItem) {
        if(const auto* item=qstyleoption_cast<const QStyleOptionMenuItem*>(option))
            result.setWidth(qMax(result.width(),option->fontMetrics.size(Qt::TextShowMnemonic,item->text).width()+UiMetrics::dp(widget,20)));
        result.setHeight(qMax(result.height(),option->fontMetrics.height()+UiMetrics::dp(widget,8)));
    }
    if (type == CT_ToolButton) {
        const auto* tool=qstyleoption_cast<const QStyleOptionToolButton*>(option);
        // Reserve a full-height trailing arrow slot, including large fonts and icon-only buttons.
        if (tool && (tool->features & QStyleOptionToolButton::HasMenu))
            result.rwidth() += qMax(20,option->fontMetrics.height()+4);
    }
    return result;
}

QRect NativeStyle::subControlRect(ComplexControl control, const QStyleOptionComplex* option,
                                 SubControl subControl, const QWidget* widget) const
{
    if (control == CC_ToolButton) {
        const auto* tool=qstyleoption_cast<const QStyleOptionToolButton*>(option);
        if (tool && (tool->features & QStyleOptionToolButton::MenuButtonPopup)) {
            const int width=qMin(option->rect.width(),qMax(20,option->fontMetrics.height()+4));
            QRect logical=option->rect;
            if (subControl==SC_ToolButtonMenu) logical.setLeft(logical.right()-width+1);
            else if (subControl==SC_ToolButton) logical.setRight(logical.right()-width);
            else return QRect();
            return visualRect(option->direction,option->rect,logical);
        }
    }
    const QRect original = QProxyStyle::subControlRect(control, option, subControl, widget);
    if (control == CC_GroupBox) {
        const auto* group = qstyleoption_cast<const QStyleOptionGroupBox*>(option);
        if (group && !group->text.isEmpty() && !(group->features & QStyleOptionFrame::Flat)) {
            const int gap = UiMetrics::dp(widget,metrics().gap());
            if (subControl == SC_GroupBoxContents) return original.adjusted(0, gap, 0, 0);
            if (subControl == SC_GroupBoxFrame) return option->rect;
            if (subControl == SC_GroupBoxLabel || subControl == SC_GroupBoxCheckBox) {
                const int offset = group->textAlignment & Qt::AlignHCenter ? 0 :
                    (visualAlignment(option->direction, group->textAlignment) & Qt::AlignRight ? -gap : gap);
                QRect moved = original.translated(offset, gap);
                if (subControl == SC_GroupBoxLabel) {
                    if (offset < 0) moved.adjust(-4, 0, 0, 0);
                    else moved.adjust(0, 0, 4, 0);
                }
                return moved.intersected(option->rect);
            }
        }
    }
    if (((control == CC_ComboBox && subControl == SC_ComboBoxEditField) ||
         (control == CC_SpinBox && subControl == SC_SpinBoxEditField)) && original.width() > 24) {
        const int pad = UiMetrics::dp(widget,metrics().gap()) / 2;
        return original.adjusted(pad, 0, -pad, 0);
    }
    const auto* slider = qstyleoption_cast<const QStyleOptionSlider*>(option);
    if (control != CC_Slider || !slider) return original;
    const bool horizontal = slider->orientation == Qt::Horizontal;
    QRect handle = QProxyStyle::subControlRect(control, option, SC_SliderHandle, widget);
    if (horizontal) {
        handle.setHeight(qMin(UiMetrics::dp(widget,22), option->rect.height()));
        handle.moveCenter(QPoint(handle.center().x(), option->rect.center().y()));
    } else {
        handle.setWidth(qMin(UiMetrics::dp(widget,22), option->rect.width()));
        handle.moveCenter(QPoint(option->rect.center().x(), handle.center().y()));
    }
    if (subControl == SC_SliderHandle) return handle;
    if (subControl == SC_SliderGroove) {
        const QRect r = option->rect;
        return horizontal ? QRect(r.left() + UiMetrics::dp(widget,11), handle.center().y() - 2, qMax(0, r.width() - UiMetrics::dp(widget,22)), 4)
                          : QRect(handle.center().x() - 2, r.top() + UiMetrics::dp(widget,11), 4, qMax(0, r.height() - UiMetrics::dp(widget,22)));
    }
    return original;
}

QStyle::SubControl NativeStyle::hitTestComplexControl(ComplexControl control,
    const QStyleOptionComplex* option, const QPoint& point, const QWidget* widget) const
{
    if (control == CC_ToolButton) {
        const auto* tool=qstyleoption_cast<const QStyleOptionToolButton*>(option);
        if (tool && (tool->features & QStyleOptionToolButton::MenuButtonPopup)) {
            if (subControlRect(control,option,SC_ToolButtonMenu,widget).contains(point)) return SC_ToolButtonMenu;
            if (subControlRect(control,option,SC_ToolButton,widget).contains(point)) return SC_ToolButton;
            return SC_None;
        }
    }
    if (control == CC_Slider) {
        if (subControlRect(control, option, SC_SliderHandle, widget).contains(point)) return SC_SliderHandle;
        if (subControlRect(control, option, SC_SliderGroove, widget).contains(point)) return SC_SliderGroove;
        return SC_None;
    }
    return QProxyStyle::hitTestComplexControl(control, option, point, widget);
}

QIcon NativeStyle::standardIcon(StandardPixmap icon,const QStyleOption* option,const QWidget* widget) const
{
    if(icon==SP_ToolBarHorizontalExtensionButton || icon==SP_ToolBarVerticalExtensionButton)
        return StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/titlebar/more.svg");
    return QProxyStyle::standardIcon(icon,option,widget);
}

}
