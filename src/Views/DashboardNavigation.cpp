#include "../Core/DashboardColors_p.h"
#include <QKeyEvent>
#include <QtMath>
#include <QPainterPath>
#include <QAbstractButton>
#include <basewidgets/Views/DashboardNavigation.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <QPainter>
#include <QStyledItemDelegate>

namespace basewidgets {
namespace {
enum { Header=Qt::UserRole+40, Expanded, Nested, Active, EntryId };
class SidebarHandle : public QAbstractButton {
public:
    explicit SidebarHandle(QWidget* parent):QAbstractButton(parent)
    {
        setCursor(Qt::PointingHandCursor);
        setFocusPolicy(Qt::StrongFocus);
        setCheckable(true);
    }
    void paintEvent(QPaintEvent*) override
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
};
class SectionDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem& opt,const QModelIndex& index) const override
    {
        const int inset=index.row()==0?UiMetrics::dp(opt.widget,11):0;
        return {0,inset+qMax(UiMetrics::dp(opt.widget,46),opt.fontMetrics.height()+18)};
    }
    void paint(QPainter* p,const QStyleOptionViewItem& opt,const QModelIndex& index) const override
    {
        auto* t=ThemeTokens::instance();
        const auto dp=[&](int n){ return UiMetrics::dp(opt.widget,n); };
        const bool active=index.data(Active).toBool();
        const bool enabled=opt.state&QStyle::State_Enabled;
        const bool hover=enabled && (opt.state&QStyle::State_MouseOver);
        const auto box=opt.rect.adjusted(dp(12),dp(index.row()==0?18:7),-dp(24),-dp(7));
        p->save();
        QLinearGradient g(box.topLeft(),box.bottomRight());
        g.setColorAt(0,active?t->bgPressed():t->bgHover());
        g.setColorAt(1,active||hover?t->bgHover():t->bg2());
        const QColor surface=dashboardColor("dashboardNav");
        if(surface.isValid()) {
            const auto base=active||hover?dashboardColor("dashboardSelected",t->bgHover()):surface;
            g.setColorAt(0,index.data(Nested).toBool()?base:base.lighter(138));
            g.setColorAt(.52,base);
            g.setColorAt(1,base);
        }
        p->fillRect(box,g);
        p->setClipRect(box);
        if(!index.data(Nested).toBool()) {
            QColor stripe=t->seriesColor(0);
            stripe.setAlpha(28);
            p->setPen(Qt::NoPen);
            p->setBrush(stripe);
            p->drawPolygon(QPolygon()<<box.topLeft()<<box.topLeft()+QPoint(dp(38),0)
                <<box.bottomLeft()+QPoint(dp(66),0)<<box.bottomLeft());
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
        p->drawRect(box);
        const int cy=box.center().y();
        p->setPen(enabled?t->textPrimary():t->textDisabled());
        if(index.data(Header).toBool()) {
            p->save();
            p->translate(box.left()+dp(16),cy);
            if(index.data(Expanded).toBool()) p->rotate(90);
            p->setBrush(p->pen().color());
            p->setPen(Qt::NoPen);
            p->drawPolygon(QPolygon()<<QPoint(-dp(3),-dp(5))<<QPoint(dp(3),0)<<QPoint(-dp(3),dp(5)));
            p->restore();
        }
        int x=box.left()+dp(index.data(Nested).toBool()?55:31);
        p->setPen(t->border());
        p->setBrush(t->bg1());
        p->drawRoundedRect(QRect(x,cy-dp(8),dp(16),dp(16)),2,2);
        p->setPen(enabled?t->textPrimary():t->textDisabled());
        const auto icon=qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
        icon.paint(p,QRect(x+dp(3),cy-dp(5),dp(10),dp(10)),Qt::AlignCenter,enabled?QIcon::Normal:QIcon::Disabled);
        x+=dp(24);
        const int span=box.right()-x-dp(3);
        auto font=opt.font;
        font.setPixelSize(UiMetrics::sp(opt.widget,14));
        font.setWeight(QFont::Normal);
        p->setFont(font);
        p->drawText(QRect(x,box.top(),span,box.height()),Qt::AlignVCenter|Qt::AlignLeft,
                    p->fontMetrics().elidedText(index.data().toString(),Qt::ElideRight,span));
        p->restore();
    }
};
}

DashboardNavigation::DashboardNavigation(QWidget* parent) : NavigationList(parent)
{
    setItemDelegate(new SectionDelegate(this));
    setMouseTracking(true);
    setVerticalScrollMode(QAbstractItemView::ScrollPerPixel);
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    connect(this,&QListWidget::itemClicked,this,[this](QListWidgetItem* it) {
        if(it->data(Header).toBool() && (it->flags()&Qt::ItemIsEnabled))
            expandSection(row(it),!it->data(Expanded).toBool());
    });
    connect(this,&NavigationList::buttonActivated,this,[this](int id){ selectEntry(id); });
    auto* handle=new SidebarHandle(this);
    handle->setObjectName("SidebarHandle");
    handle->setAccessibleName(tr("收起导航"));
    handle->hide();
    m_handle=handle;
    connect(handle,&QAbstractButton::clicked,this,&DashboardNavigation::setCollapsed);
    UiScaleManager::instance()->bind(this,[this]{ layoutSidebar(); doItemsLayout(); });
}
void DashboardNavigation::setSidebarWidth(int designWidth)
{
    if(designWidth<48 || designWidth>QWIDGETSIZE_MAX) return;
    m_sidebarWidth=designWidth;
    layoutSidebar();
}
void DashboardNavigation::setCollapsed(bool collapsed)
{
    if(!m_sidebarWidth || collapsed==m_collapsed) return;
    m_collapsed=collapsed;
    static_cast<SidebarHandle*>(m_handle)->setChecked(collapsed);
    m_handle->setAccessibleName(collapsed?tr("展开导航"):tr("收起导航"));
    viewport()->setAttribute(Qt::WA_TransparentForMouseEvents,collapsed);
    setFocusPolicy(collapsed?Qt::NoFocus:Qt::StrongFocus);
    setVerticalScrollBarPolicy(collapsed?Qt::ScrollBarAlwaysOff:Qt::ScrollBarAsNeeded);
    layoutSidebar();
    viewport()->update();
}
void DashboardNavigation::layoutSidebar()
{
    if(!m_sidebarWidth) return;
    setFixedWidth(UiMetrics::dp(this,m_collapsed?24:m_sidebarWidth));

    const QSize size=UiMetrics::size(this,22,86);
    m_handle->resize(size);
    m_handle->move(width()-size.width(),qBound(0,(height()-size.height())/2+UiMetrics::dp(this,16),qMax(0,height()-size.height())));
    m_handle->show();
    m_handle->raise();
}
void DashboardNavigation::resizeEvent(QResizeEvent* event)
{
    NavigationList::resizeEvent(event);
    layoutSidebar();
}
void DashboardNavigation::paintEvent(QPaintEvent* event)
{
    const QColor light=dashboardColor("dashboardGlow");
    if(light.isValid() && m_sidebarWidth) {
        QPainter background(viewport());
        background.fillRect(viewport()->rect(),ThemeTokens::instance()->bg1());
    }
    if(!m_collapsed) NavigationList::paintEvent(event);
    if(!m_sidebarWidth) return;
    auto* t=ThemeTokens::instance();
    QPainter p(viewport());
    const QRect frame=viewport()->rect().adjusted(0,0,-UiMetrics::dp(this,10),-1);
    if(m_collapsed) p.fillRect(viewport()->rect(),t->bg0());
    else p.fillRect(QRect(frame.right()+1,0,width(),height()),t->bg0());
    for(int i=0;i<7;++i) {
        auto color=t->seriesColor(0);
        if(light.isValid()) {
            color=light;
            color.setAlpha(i?int(72*qPow(1.-i/7.,2)):150);
        } else color.setAlpha(i?70/i:145);
        p.setPen(color);
        p.drawRect(frame.adjusted(i,i,-i,-i));
    }
}
void DashboardNavigation::keyPressEvent(QKeyEvent* e)
{
    auto* it=currentItem();
    if(it && it->data(Header).toBool() && (it->flags()&Qt::ItemIsEnabled)
       && (e->key()==Qt::Key_Space || e->key()==Qt::Key_Return || e->key()==Qt::Key_Enter)) {
        if(!e->isAutoRepeat()) expandSection(currentRow(),!it->data(Expanded).toBool());
        e->accept();
        return;
    }
    NavigationList::keyPressEvent(e);
}
void DashboardNavigation::expandSection(int header,bool expand)
{
    item(header)->setData(Expanded,expand);
    for(int i=header+1;i<count()&&!item(i)->data(Header).toBool();++i)
        item(i)->setHidden(!expand);
}
void DashboardNavigation::addSection(const QString& title,const QIcon& icon)
{
    auto* it=new QListWidgetItem(icon,title,this);
    it->setData(Header,true);
}
void DashboardNavigation::addEntry(const QString& title,int id,const QIcon& icon)
{
    const int n=count();
    addButton(title,id,icon);
    if(count()==n) return;
    item(n)->setData(EntryId,id);
    for(int i=n-1;i>=0;--i) if(item(i)->data(Header).toBool()) {
        item(n)->setData(Nested,true);
        item(n)->setHidden(!item(i)->data(Expanded).toBool());
        break;
    }
}
void DashboardNavigation::selectEntry(int id)
{
    int owner=-1,target=-1;
    for(int i=0;i<count();++i) {
        if(item(i)->data(Header).toBool()) owner=i;
        else if(item(i)->data(EntryId).toInt()==id) { target=i; break; }
    }
    if(target<0) return;
    for(int i=0;i<count();++i) {
        item(i)->setData(Active,i==target||i==owner);
        if(item(i)->data(Header).toBool()) expandSection(i,i==owner);
    }
    setCurrentButton(id);
}
}
