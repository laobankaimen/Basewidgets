#include <QKeyEvent>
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
        const auto box=opt.rect.adjusted(dp(4),dp(7),-dp(4),-dp(7));
        p->save();
        QLinearGradient g(box.topLeft(),box.bottomRight());
        g.setColorAt(0,active?t->bgPressed():t->bgHover());
        g.setColorAt(1,active||hover?t->bgHover():t->bg2());
        p->fillRect(box,g);
        p->setPen(QPen(active?t->primary():t->border(),1,
                       opt.state&QStyle::State_HasFocus?Qt::DashLine:Qt::SolidLine));
        p->drawRect(box.adjusted(0,0,-1,-1));
        const int cy=box.center().y();
        p->setPen(enabled?t->textPrimary():t->textDisabled());
        if(index.data(Header).toBool())
            p->drawText(box.adjusted(dp(9),0,0,0),Qt::AlignVCenter|Qt::AlignLeft,
                        index.data(Expanded).toBool()?"▾":"▸");
        int x=box.left()+dp(index.data(Nested).toBool()?44:26);
        const auto icon=qvariant_cast<QIcon>(index.data(Qt::DecorationRole));
        icon.paint(p,QRect(x,cy-dp(8),dp(16),dp(16)),Qt::AlignCenter,enabled?QIcon::Normal:QIcon::Disabled);
        x+=dp(22);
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
    setFrameShape(QFrame::NoFrame);
    setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    connect(this,&QListWidget::itemClicked,this,[this](QListWidgetItem* it) {
        if(it->data(Header).toBool() && (it->flags()&Qt::ItemIsEnabled))
            expandSection(row(it),!it->data(Expanded).toBool());
    });
    connect(this,&NavigationList::buttonActivated,this,[this](int id){ selectEntry(id); });
    UiScaleManager::instance()->bind(this,[this]{ doItemsLayout(); });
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
