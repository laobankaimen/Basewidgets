#include "../Core/DashboardColors_p.h"
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Inputs/NotificationBell.h>
#include <basewidgets/Views/NotificationModel.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <QPainter>
#include <QEvent>
#include "../Core/ColorUtils_p.h"
namespace basewidgets {
NotificationBell::NotificationBell(QWidget* parent) : ToolButton(parent)
{
    setAutoRaise(true); setAppearance(ButtonAppearance::Subtle); setFocusPolicy(Qt::StrongFocus); setToolButtonStyle(Qt::ToolButtonIconOnly);
    setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed); setToolTip(tr("消息：暂无未读")); setAccessibleName(toolTip());
    UiScaleManager::instance()->bind(this,[this] { setIconSize(UiMetrics::size(this,20,20)); });
    auto refreshIcon=[this] {
        setIcon(StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/titlebar/bell.svg"));
        update();
    };
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,refreshIcon);
    refreshIcon();
}
NotificationModel* NotificationBell::model() const { return m_model; }
void NotificationBell::setModel(NotificationModel* model)
{
    if(m_model==model) { if(!model)setUnreadCount(0); return; }
    if(m_model)disconnect(m_model,nullptr,this,nullptr); m_model=model;
    if(model) {
        connect(model,&NotificationModel::unreadCountChanged,this,&NotificationBell::setUnreadCount);
        connect(model,&QObject::destroyed,this,[this] { m_model=nullptr; setUnreadCount(0); });
    }
    setUnreadCount(model?model->unreadCount():0);
}
void NotificationBell::setUnreadCount(int count)
{
    count=qMax(0,count); if(m_unread==count)return; m_unread=count;
    setToolTip(count?tr("消息：%1 条未读").arg(count):tr("消息：暂无未读")); setAccessibleName(toolTip()); update(); emit unreadCountChanged(count);
}
void NotificationBell::changeEvent(QEvent* event)
{
    ToolButton::changeEvent(event);
    if (event->type()==QEvent::LanguageChange) {
        const QString label=m_unread?tr("消息：%1 条未读").arg(m_unread):tr("消息：暂无未读");
        setToolTip(label);
        setAccessibleName(label);
    }
}
void NotificationBell::setDotOnly(bool enabled) { m_dotOnly=enabled; update(); }
QSize NotificationBell::sizeHint() const { const int side=qMax(UiMetrics::dp(this,36),fontMetrics().height()+UiMetrics::dp(this,14)); return QSize(side,side); }
void NotificationBell::paintEvent(QPaintEvent* event)
{
    ToolButton::paintEvent(event); auto* t=ThemeTokens::instance(); QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    if(!m_unread)return;
    const QString text=m_unread>99?QStringLiteral("99+"):QString::number(m_unread);
    QFont badge=font(); badge.setPixelSize(UiMetrics::sp(this,10)); badge.setBold(true); p.setFont(badge);
    const int h=UiMetrics::dp(this,m_dotOnly?8:14),w=m_dotOnly?h:qMax(h,p.fontMetrics().horizontalAdvance(text)+6);
    QRectF area(width()-w-2,2,w,h); if(layoutDirection()==Qt::RightToLeft)area.moveLeft(2);
    // Use a readable text/background pair; muted when the entry is disabled.
    const QColor alert=property("dashboardBell").toBool()?dashboardColor("dashboardNotification",t->danger()):t->danger();
    const QColor bg=isEnabled()?alert:t->textDisabled();
    p.setBrush(bg); p.setPen(Qt::NoPen); p.drawRoundedRect(area,h/2.,h/2.);
    if(!m_dotOnly) { const int ink=colorUtils::inkTarget(bg); p.setPen(QColor(ink,ink,ink)); p.drawText(area,Qt::AlignCenter,text); }
}
}
