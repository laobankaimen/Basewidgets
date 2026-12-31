#include <QtMath>
#include "DashboardNavPainting_p.h"
#include "../Core/DashboardColors_p.h"
#include <QKeyEvent>
#include <QAbstractButton>
#include <basewidgets/Views/DashboardNavigation.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <QPainter>
#include <QStyledItemDelegate>

namespace basewidgets {
namespace {
enum { Header=Qt::UserRole+40, Expanded, Nested, Active, EntryId };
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
        QStyleOptionViewItem item(opt);
        initStyleOption(&item,index);
        const auto dp=[&](int n){return UiMetrics::dp(opt.widget,n);};
        item.rect=opt.rect.adjusted(dp(12),dp(index.row()==0?18:7),-dp(24),-dp(7));
        using Kind=DashboardNavButton::Kind;
        const auto kind=index.data(Header).toBool()?Kind::Group:index.data(Nested).toBool()?Kind::Child:Kind::Entry;
        paintDashboardEntry(p,item,kind,index.data(Active).toBool(),index.data(Expanded).toBool());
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
    auto* handle=new DashboardSidebarHandle(this);
    handle->setObjectName("SidebarHandle");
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
    static_cast<DashboardSidebarHandle*>(m_handle)->setChecked(collapsed);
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

    const QSize size=m_handle->sizeHint();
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
