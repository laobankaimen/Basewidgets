#include "../Views/DashboardNavPainting_p.h"
#include "../Core/DashboardColors_p.h"
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <QPainter>
#include <QPainterPath>
#include <QtMath>

namespace basewidgets {
DashboardNavButton::DashboardNavButton(QWidget* parent) : QAbstractButton(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setCheckable(true);
    setCursor(Qt::PointingHandCursor);
    setAttribute(Qt::WA_Hover);
    setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
    ThemeTokens::instance()->bind(this,[this]{update();});
    UiScaleManager::instance()->bind(this,[this]{updateGeometry(); update();});
}
QSize DashboardNavButton::sizeHint() const
{
    return UiMetrics::size(this,157,32).expandedTo(QSize(0,fontMetrics().height()+6));
}
void DashboardNavButton::setKind(Kind kind)
{
    m_kind=kind;
    update();
}
void DashboardNavButton::setExpanded(bool expanded)
{
    if(m_expanded==expanded) return;
    m_expanded=expanded;
    update();
    emit expandedChanged(expanded);
}
void DashboardNavButton::nextCheckState()
{
    if(m_kind==Kind::Group) setExpanded(!isExpanded());
    else QAbstractButton::nextCheckState();
}
void DashboardNavButton::paintEvent(QPaintEvent*)
{
    QStyleOptionViewItem option;
    option.initFrom(this);
    option.font=font();
    option.icon=icon();
    option.text=text();
    QPainter painter(this);
    paintDashboardEntry(&painter,option,m_kind,isChecked(),m_expanded);
}
void paintDashboardEntry(QPainter* p,const QStyleOptionViewItem& opt,
                         DashboardNavButton::Kind kind,bool active,bool expanded)
{
    const bool nested=kind==DashboardNavButton::Kind::Child;
    auto* t=ThemeTokens::instance();
    const auto dp=[&](int n){ return UiMetrics::dp(opt.widget,n); };
    const bool enabled=opt.state&QStyle::State_Enabled;
    const bool hover=enabled && (opt.state&QStyle::State_MouseOver);
    const auto box=opt.rect;
    p->save();
    QLinearGradient g(box.topLeft(),box.bottomRight());
    g.setColorAt(0,active?t->bgPressed():t->bgHover());
    g.setColorAt(1,active||hover?t->bgHover():t->bg2());
    const QColor surface=dashboardColor("dashboardNav");
    if(surface.isValid()) {
        const auto base=active||hover?dashboardColor("dashboardSelected",t->bgHover()):surface;
        g.setColorAt(0,nested?base:base.lighter(138));
        g.setColorAt(.52,base);
        g.setColorAt(1,base);
    }
    p->fillRect(box,g);
    p->setClipRect(box,Qt::IntersectClip);
    if(!nested) {
        QColor stripe=t->seriesColor(0);
        stripe.setAlpha(32);
        p->setPen(Qt::NoPen);
        p->setBrush(stripe);
        p->drawPolygon(QPolygon()<<box.topLeft()<<box.topLeft()+QPoint(dp(38),0)
            <<box.bottomLeft()+QPoint(dp(66),0)<<box.bottomLeft());
        stripe.setAlpha(14);
        p->setBrush(stripe);
        p->drawPolygon(QPolygon()<<box.topLeft()+QPoint(dp(38),0)<<box.topLeft()+QPoint(dp(56),0)
            <<box.bottomLeft()+QPoint(dp(84),0)<<box.bottomLeft()+QPoint(dp(66),0));
    }
    p->setBrush(Qt::NoBrush);
    if(surface.isValid()) {
        const int depth=dp(active?6:10);
        for(int i=1;i<=depth;++i) {
            QColor glow=active?t->primary():t->seriesColor(0);
            glow.setAlphaF((active?.43:.09)*qPow(1.-double(i-1)/depth,2));
            p->setPen(glow);
            p->drawRect(box.adjusted(i,i,-i,-i));
        }
    } else for(int i=1;i<=6;++i) {
        QColor glow=active?t->primary():t->seriesColor(0);
        glow.setAlpha((active?95:28)/i);
        p->setPen(glow);
        p->drawRect(box.adjusted(i,i,-i,-i));
    }
    p->setBrush(Qt::NoBrush);
    p->setPen(QPen(active?t->primary():t->border(),1,
                   opt.state&QStyle::State_HasFocus?Qt::DashLine:Qt::SolidLine));
    p->setRenderHint(QPainter::Antialiasing);
    p->drawRect(QRectF(box).adjusted(.5,.5,-.5,-.5));
    const int cy=box.center().y();
    p->setPen(enabled?t->textPrimary():t->textDisabled());
    if(kind==DashboardNavButton::Kind::Group) {
        p->save();
        p->translate(box.left()+dp(16),cy);
        if(expanded) p->rotate(90);
        p->setBrush(p->pen().color());
        p->setPen(Qt::NoPen);
        p->drawPolygon(QPolygon()<<QPoint(-dp(3),-dp(5))<<QPoint(dp(3),0)<<QPoint(-dp(3),dp(5)));
        p->restore();
    }
    int x=box.left()+dp(nested?55:31);
    if(!opt.icon.isNull()) {
        p->setPen(t->border());
        p->setBrush(t->bg1());
        p->drawRoundedRect(QRect(x,cy-dp(8),dp(16),dp(16)),2,2);
        p->setPen(enabled?t->textPrimary():t->textDisabled());
        const auto icon=opt.icon;
        icon.paint(p,QRect(x+dp(3),cy-dp(5),dp(10),dp(10)),Qt::AlignCenter,enabled?QIcon::Normal:QIcon::Disabled);
        x+=dp(24);
    }
    const int span=qMax(0,box.right()-x-dp(3));
    auto font=opt.font;
    font.setPixelSize(UiMetrics::sp(opt.widget,14));
    font.setWeight(QFont::Normal);
    p->setFont(font);
    p->drawText(QRect(x,box.top(),span,box.height()),Qt::AlignVCenter|Qt::AlignLeft,
                p->fontMetrics().elidedText(opt.text,Qt::ElideRight,span));
    p->restore();
}

DashboardSidebarHandle::DashboardSidebarHandle(QWidget* parent) : QAbstractButton(parent)
{
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setCheckable(true);
    setAccessibleName(tr("收起导航"));
    setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);
    connect(this,&QAbstractButton::toggled,this,[this](bool collapsed){
        setAccessibleName(collapsed?tr("展开导航"):tr("收起导航"));
    });
    ThemeTokens::instance()->bind(this,[this]{update();});
    UiScaleManager::instance()->bind(this,[this]{updateGeometry(); update();});
}
QSize DashboardSidebarHandle::sizeHint() const { return UiMetrics::size(this,22,86); }
void DashboardSidebarHandle::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    auto* t=ThemeTokens::instance();
    p.scale(width()/22.,height()/86.);
    p.setPen(underMouse() || hasFocus()?t->primary():t->border());
    p.setBrush(t->bg1());
    const QPolygon edge=QPolygon()<<QPoint(11,0)<<QPoint(21,12)<<QPoint(21,74)<<QPoint(11,86);
    QPainterPath tab;
    tab.addPolygon(edge);
    tab.lineTo(-2,86);
    tab.lineTo(-2,0);
    p.fillPath(tab,t->bg1());
    if(dashboardColor("dashboardGlow").isValid()) {
        p.save();
        p.setClipPath(tab);
        for(int i=6;i>0;--i) {
            auto glow=t->seriesColor(0);
            glow.setAlpha(10+i);
            p.setPen(QPen(glow,2*i));
            p.drawPolyline(edge);
        }
        p.restore();
    }
    p.drawPolyline(edge);
    p.setPen(Qt::NoPen);
    if(isChecked()) { p.translate(22,0); p.scale(-1,1); }
    for(int i:{0,6}) {
        QLinearGradient arrow(i,0,i+15,0);
        arrow.setColorAt(0,isDown()?t->primary():t->seriesColor(0));
        arrow.setColorAt(1,Qt::transparent);
        p.setBrush(arrow);
        p.drawPolygon(QPolygon()<<QPoint(i+1,43)<<QPoint(i+14,30)<<QPoint(i+14,56));
    }

}
}
