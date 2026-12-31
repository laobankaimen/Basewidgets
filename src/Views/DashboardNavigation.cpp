#include <QKeyEvent>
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
        p.drawPolygon(QPolygon()<<QPoint(11,1)<<QPoint(21,13)<<QPoint(21,73)
                      <<QPoint(11,85)<<QPoint(-2,85)<<QPoint(-2,1));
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
    QSize sizeHint(const QStyleOptionViewItem& opt,const QModelIndex&) const override
    {
        return {0,qMax(UiMetrics::dp(opt.widget,46),opt.fontMetrics.height()+18)};
    }
    void paint(QPainter* p,const QStyleOptionViewItem& opt,const QModelIndex& index) const override
    {
        auto* t=ThemeTokens::instance();
        const auto dp=[&](int n){ return UiMetrics::dp(opt.widget,n); };
        const bool active=index.data(Active).toBool();
        const bool enabled=opt.state&QStyle::State_Enabled;
        const bool hover=enabled && (opt.state&QStyle::State_MouseOver);
        const auto box=opt.rect.adjusted(dp(12),dp(7),-dp(24),-dp(7));
        p->save();
        QLinearGradient g(box.topLeft(),box.bottomRight());
        g.setColorAt(0,active?t->bgPressed():t->bgHover());
        g.setColorAt(1,active||hover?t->bgHover():t->bg2());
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
        for(int i=1;i<=6;++i) {
            QColor glow=active?t->primary():t->seriesColor(0);
            glow.setAlpha((active?95:28)/i);
            p->setPen(glow);
            p->drawRect(box.adjusted(i,i,-i-1,-i-1));
        }
        p->setBrush(Qt::NoBrush);
        p->setPen(QPen(active?t->primary():t->border(),1,
                       opt.state&QStyle::State_HasFocus?Qt::DashLine:Qt::SolidLine));
        p->drawRect(box.adjusted(0,0,-1,-1));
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
        icon.paint(p,QRect(x+dp(2),cy-dp(6),dp(12),dp(12)),Qt::AlignCenter,enabled?QIcon::Normal:QIcon::Disabled);
        x+=dp(24);
        const int span=box.right()-x-dp(3);
        p->drawText(QRect(x,box.top(),span,box.height()),Qt::AlignVCenter|Qt::AlignLeft,
                    opt.fontMetrics.elidedText(index.data().toString(),Qt::ElideRight,span));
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
    const int top=UiMetrics::dp(this,10);
    if(viewportMargins().top()!=top) setViewportMargins(0,top,0,0);
    const QSize size=UiMetrics::size(this,22,86);
    m_handle->resize(size);
    m_handle->move(width()-size.width(),(height()-size.height())/2);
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
    if(!m_collapsed) NavigationList::paintEvent(event);
    if(!m_sidebarWidth) return;
    auto* t=ThemeTokens::instance();
    QPainter p(viewport());
    const QRect frame=viewport()->rect().adjusted(0,0,-UiMetrics::dp(this,10),-1);
    if(m_collapsed) p.fillRect(viewport()->rect(),t->bg0());
    else p.fillRect(QRect(frame.right()+1,0,width(),height()),t->bg0());
    for(int i=0;i<7;++i) {
        auto color=t->seriesColor(0);
        color.setAlpha(i?70/i:145);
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
