#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Gauges/StorageCapacityMeter.h>
#include <basewidgets/Core/ThemeTokens.h>
#include "GaugePainting_p.h"
#include <QMouseEvent>
#include <QKeyEvent>
#include <QWheelEvent>
#include <QResizeEvent>
#include <QScrollBar>
#include <QHelpEvent>
#include <QToolTip>
#include <QSet>
#include <cmath>
namespace basewidgets {
using namespace gaugePainting;
namespace {
constexpr int noTarget=-2;
QString byteText(quint64 bytes)
{
    double value=double(bytes); const QStringList units{"B","KiB","MiB","GiB","TiB","PiB","EiB"}; int index=0;
    while(value>=1024 && index+1<units.size()) { value/=1024; ++index; }
    return QString("%1 %2").arg(value,0,'f',index?1:0).arg(units[index]);
}
}
StorageCapacityMeter::StorageCapacityMeter(QWidget* parent) : StyledWidget(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setMouseTracking(true);
    m_scroll=new QScrollBar(Qt::Vertical,this);
    m_scroll->setFocusPolicy(Qt::NoFocus);
    m_scroll->hide();
    connect(m_scroll,&QScrollBar::valueChanged,this,[this] {
        m_hovered=noTarget; m_pressed=noTarget; update();
    });
    setMinimumSize(minimumSizeHint()); setAccessibleName(tr("存储容量分布"));
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,[this] { update(); });
}
QSize StorageCapacityMeter::sizeHint() const
{
    const auto geometry=layoutForWidth(UiMetrics::dp(this,380),false);
    const int rows=(legendCount()+geometry.columns-1)/geometry.columns;
    return QSize(UiMetrics::dp(this,380),qMax(UiMetrics::dp(this,210), qCeil(geometry.legend.top())+rows*geometry.rowHeight+8));
}
QSize StorageCapacityMeter::minimumSizeHint() const
{
    const auto geometry=layoutForWidth(UiMetrics::dp(this,260),false);
    return QSize(UiMetrics::dp(this,260),qMax(UiMetrics::dp(this,210),qCeil(geometry.legend.top())+geometry.rowHeight+8));
}
bool StorageCapacityMeter::setCapacity(quint64 total,const QVector<StorageSegment>& segments)
{
    if(segments.size()>16||(!total&&!segments.isEmpty())) return false;
    quint64 used=0; QSet<QString> names;
    for(const auto& segment:segments) {
        if(segment.name.isEmpty()||names.contains(segment.name)||segment.bytes>total-used) return false;
        used+=segment.bytes; names.insert(segment.name);
    }
    const QString previous=m_selected>=0&&m_selected<m_segments.size()?m_segments[m_selected].name:QString();
    const bool freeSelected=m_selected==-1;
    m_total=total; m_used=used; m_segments=segments;
    m_selected=noTarget;
    for(int i=0;i<m_segments.size();++i) if(m_segments[i].name==previous) m_selected=i;
    if(freeSelected&&freeBytes()>0) m_selected=-1;
    if(m_selected==noTarget && legendCount()>0) m_selected=targetAt(0);
    m_pressed=noTarget; m_hovered=noTarget;
    refreshAccessibleDescription();
    refreshLayout();
    updateGeometry(); update(); return true;
}
bool StorageCapacityMeter::setWarningPercent(double percent) { if(!std::isfinite(percent)||percent<0||percent>100)return false; m_warning=percent; update(); return true; }

int StorageCapacityMeter::legendCount() const
{
    return m_segments.size()+(freeBytes()>0 ? 1 : 0);
}
int StorageCapacityMeter::targetAt(int position) const
{
    if(position<0||position>=legendCount()) return noTarget;
    return position==m_segments.size() ? -1 : position;
}
int StorageCapacityMeter::legendPosition(int target) const
{
    return target==-1&&freeBytes()>0 ? m_segments.size() : target;
}
StorageCapacityMeter::Layout StorageCapacityMeter::layoutForWidth(int width,bool scroll) const
{
    const int line=fontMetrics().height();
    Layout result;
    const qreal contentWidth=qMax(0,width-24);
    result.title=QRectF(12,8,contentWidth,qMax(22,line+4));
    result.usage=QRectF(12,result.title.bottom()+4,contentWidth,qMax(34,line*2+4));
    result.bar=QRectF(12,result.usage.bottom()+18,contentWidth,qMax(20,line+4));
    result.status=QRectF(12,result.bar.bottom()+6,contentWidth,qMax(24,line+6));
    const int scrollWidth=scroll?m_scroll->sizeHint().width()+4:0;
    const qreal left=layoutDirection()==Qt::RightToLeft?12+scrollWidth:12;
    const qreal top=result.status.bottom()+4;
    result.legend=QRectF(left,top,qMax<qreal>(0,contentWidth-scrollWidth),qMax<qreal>(0,height()-top-8));
    result.rowHeight=qMax(24,line+8);
    const int minimumColumn=qMax(160,fontMetrics().horizontalAdvance(QStringLiteral("0000 MiB"))*2+36);
    result.columns=qMax(1,int(result.legend.width())/minimumColumn);
    return result;
}
StorageCapacityMeter::Layout StorageCapacityMeter::layoutGeometry() const
{
    return layoutForWidth(width(),!m_scroll->isHidden());
}
QRectF StorageCapacityMeter::legendRect(const Layout& geometry,int position) const
{
    if(position<0 || position>=legendCount()) return {};
    const int column=position%geometry.columns,row=position/geometry.columns;
    const qreal columnWidth=geometry.legend.width()/geometry.columns;
    const qreal x=layoutDirection()==Qt::RightToLeft
        ?geometry.legend.right()-(column+1)*columnWidth:geometry.legend.left()+column*columnWidth;
    return QRectF(x,geometry.legend.top()+row*geometry.rowHeight-m_scroll->value(),columnWidth,geometry.rowHeight);
}
QRectF StorageCapacityMeter::barRect(const Layout& geometry,int target) const
{
    if(!m_total||target==noTarget) return {};
    quint64 start=0;
    for(int i=0;i<m_segments.size();++i) {
        if(i==target) break;
        start+=m_segments[i].bytes;
    }
    const quint64 amount=target==-1?freeBytes():m_segments[target].bytes;
    const qreal x=geometry.bar.width()*double(start)/m_total;
    const qreal span=geometry.bar.width()*double(amount)/m_total;
    return QRectF(layoutDirection()==Qt::RightToLeft?geometry.bar.right()-x-span:geometry.bar.left()+x,
        geometry.bar.top(),span,geometry.bar.height());
}
void StorageCapacityMeter::refreshLayout()
{
    const auto natural=layoutForWidth(width(),false);
    const int rows=(legendCount()+natural.columns-1)/natural.columns;
    const bool scroll=rows*natural.rowHeight>natural.legend.height();
    m_scroll->setVisible(scroll);
    const auto geometry=layoutForWidth(width(),scroll);
    const int actualRows=(legendCount()+geometry.columns-1)/geometry.columns;
    m_scroll->setRange(0,qMax(0,actualRows*geometry.rowHeight-int(geometry.legend.height())));
    m_scroll->setSingleStep(geometry.rowHeight);
    m_scroll->setPageStep(qMax(1,int(geometry.legend.height())));
    if(scroll) {
        const int x=layoutDirection()==Qt::RightToLeft?12:width()-12-m_scroll->sizeHint().width();
        m_scroll->setGeometry(x,qRound(geometry.legend.top()),m_scroll->sizeHint().width(),qRound(geometry.legend.height()));
    }
    ensureSelectedVisible();
}
void StorageCapacityMeter::ensureSelectedVisible()
{
    const auto geometry=layoutGeometry();
    const auto box=legendRect(geometry,legendPosition(m_selected));
    if(box.isEmpty()) return;
    if(box.top()<geometry.legend.top()) m_scroll->setValue(m_scroll->value()-qCeil(geometry.legend.top()-box.top()));
    if(box.bottom()>geometry.legend.bottom()) m_scroll->setValue(m_scroll->value()+qCeil(box.bottom()-geometry.legend.bottom()));
}
QString StorageCapacityMeter::targetName(int target) const
{
    return target==-1?tr("空闲"):m_segments[target].name;
}
quint64 StorageCapacityMeter::targetBytes(int target) const
{
    return target==-1?freeBytes():m_segments[target].bytes;
}
void StorageCapacityMeter::refreshAccessibleDescription()
{
    QString description=m_total?tr("总量 %1，已用 %2，可用 %3").arg(byteText(m_total),byteText(m_used),byteText(freeBytes())):tr("容量未知");
    for(const auto& segment:m_segments) description+=QStringLiteral("\n%1: %2 B").arg(segment.name).arg(segment.bytes);
    setToolTip(description);
    if(m_selected!=noTarget) description+=tr("\n当前分类：%1，%2 B").arg(targetName(m_selected)).arg(targetBytes(m_selected));
    setAccessibleDescription(description);
}
void StorageCapacityMeter::paintEvent(QPaintEvent*)
{
    QPainter p(this); p.setRenderHint(QPainter::Antialiasing); auto* t=ThemeTokens::instance();
    const QColor foreground=isEnabled()?t->textPrimary():t->textDisabled();
    const auto geometry=layoutGeometry();
    const auto leading=layoutDirection()==Qt::RightToLeft?Qt::AlignRight:Qt::AlignLeft;
    const double percent=m_total?100.*double(m_used)/m_total:0;
    text(p,geometry.title,tr("存储容量 / 分类"),font(),t->textSecondary(),leading|Qt::AlignVCenter);
    QFont usage=font(); usage.setBold(true); usage.setPixelSize(qMax(UiMetrics::dp(this,24),fontMetrics().height()+UiMetrics::dp(this,8)));
    text(p,geometry.usage,m_total?tr("%1% 已用").arg(percent,0,'f',1):tr("容量未知"),usage,foreground,leading|Qt::AlignVCenter);
    p.setPen(Qt::NoPen); p.setBrush(t->bg2()); p.drawRoundedRect(geometry.bar,4,4);
    for(int position=0;position<m_segments.size();++position) {
        const auto& segment=m_segments[position];
        const QColor color=isEnabled()?(segment.color.isValid()?segment.color:t->seriesColor(position)):t->textDisabled();
        p.fillRect(barRect(geometry,position),color);
    }
    if(m_total) {
        const double offset=geometry.bar.width()*m_warning/100;
        const double warn=layoutDirection()==Qt::RightToLeft?geometry.bar.right()-offset:geometry.bar.left()+offset;
        p.setPen(QPen(t->warning(),2)); p.drawLine(QPointF(warn,geometry.bar.top()-3),QPointF(warn,geometry.bar.bottom()+3));
    }
    const QString status=m_total?tr("可用 %1 / %2%3").arg(byteText(freeBytes()),byteText(m_total),percent>=m_warning?tr(" · 达到警戒线"):QString()):tr("由业务传入磁盘或存储池快照");
    text(p,geometry.status,status,font(),foreground,leading|Qt::AlignVCenter);
    if(isEnabled() && (m_pressed!=noTarget || m_hovered!=noTarget)) {
        const auto box=barRect(geometry,m_pressed!=noTarget?m_pressed:m_hovered);
        if(box.width()>2) {
            p.setPen(QPen(t->textPrimary(),m_pressed!=noTarget?2:1)); p.setBrush(Qt::NoBrush); p.drawRect(box.adjusted(1,1,-1,-1));
        }
    }
    p.save(); p.setClipRect(geometry.legend);
    for(int position=0;position<legendCount();++position) {
        const int target=targetAt(position);
        const QRectF box=legendRect(geometry,position);
        if(!box.intersects(geometry.legend)) continue;
        const QColor color=!isEnabled()?t->textDisabled():target==-1?t->bg2():m_segments[target].color.isValid()?m_segments[target].color:t->seriesColor(target);
        if(isEnabled() && (m_pressed==target||m_hovered==target))
            p.fillRect(box,m_pressed==target?t->bgPressed():t->bgHover());
        const bool rtl=layoutDirection()==Qt::RightToLeft;
        const QRectF swatch(rtl?box.right()-12:box.left()+4,box.center().y()-4,8,8);
        p.fillRect(swatch,color);
        const auto value=targetName(target)+QStringLiteral(" · ")+byteText(targetBytes(target));
        const QRectF name=box.adjusted(rtl?4:18,0,rtl?-18:-4,0);
        p.setFont(font()); p.setPen(foreground);
        p.drawText(name,leading|Qt::AlignVCenter|Qt::TextSingleLine,fontMetrics().elidedText(value,Qt::ElideMiddle,qMax(0,qFloor(name.width()))));
        if(hasFocus()&&m_selected==target) {
            p.setPen(QPen(t->primary(),1,Qt::DashLine)); p.setBrush(Qt::NoBrush); p.drawRect(box.adjusted(1,1,-1,-1));
        }
    }
    p.restore();
}
int StorageCapacityMeter::hit(const QPoint& point) const
{
    const auto geometry=layoutGeometry();
    if(m_total&&geometry.bar.contains(point)) {
        for(int position=0;position<legendCount();++position) {
            const int target=targetAt(position);
            const auto box=barRect(geometry,target);
            if(box.width()>0&&box.contains(point)) return target;
        }
    }
    if(geometry.legend.contains(point))
        for(int position=0;position<legendCount();++position)
            if(legendRect(geometry,position).contains(point)) return targetAt(position);
    return noTarget;
}
void StorageCapacityMeter::mousePressEvent(QMouseEvent* event)
{
    const int target=hit(event->pos());
    if(event->button()==Qt::LeftButton&&isEnabled()&&target!=noTarget) {
        m_selected=target; setFocus(Qt::MouseFocusReason);
        ensureSelectedVisible();
        m_pressed=target; refreshAccessibleDescription(); update(); event->accept(); return;
    }
    StyledWidget::mousePressEvent(event);
}
void StorageCapacityMeter::mouseMoveEvent(QMouseEvent* event)
{
    m_hovered=isEnabled()?hit(event->pos()):noTarget;
    if(m_pressed!=noTarget && (!(event->buttons()&Qt::LeftButton)||m_hovered!=m_pressed)) m_pressed=noTarget;
    update(); StyledWidget::mouseMoveEvent(event);
}
void StorageCapacityMeter::mouseReleaseEvent(QMouseEvent* event)
{
    if(event->button()!=Qt::LeftButton) { StyledWidget::mouseReleaseEvent(event); return; }
    const int target=isEnabled()?hit(event->pos()):noTarget;
    const bool valid=target!=noTarget&&target==m_pressed;
    m_pressed=noTarget; update();
    if(valid) {
        event->accept(); emit segmentSelected(target,targetName(target),targetBytes(target)); return;
    }
    StyledWidget::mouseReleaseEvent(event);
}
void StorageCapacityMeter::keyPressEvent(QKeyEvent* event)
{
    if(!isEnabled()||legendCount()==0) { StyledWidget::keyPressEvent(event); return; }
    int position=qMax(0,legendPosition(m_selected));
    const bool rtl=layoutDirection()==Qt::RightToLeft;
    switch(event->key()) {
    case Qt::Key_Left: position+=rtl?1:-1; break;
    case Qt::Key_Right: position+=rtl?-1:1; break;
    case Qt::Key_Up: position-=layoutGeometry().columns; break;
    case Qt::Key_Down: position+=layoutGeometry().columns; break;
    case Qt::Key_Home: position=0; break;
    case Qt::Key_End: position=legendCount()-1; break;
    case Qt::Key_Enter: case Qt::Key_Return: case Qt::Key_Space:
        event->accept();
        if(!event->isAutoRepeat() && m_selected!=noTarget)
            emit segmentSelected(m_selected,targetName(m_selected),targetBytes(m_selected));
        return;
    default: StyledWidget::keyPressEvent(event); return;
    }
    m_selected=targetAt(qBound(0,position,legendCount()-1));
    refreshAccessibleDescription(); ensureSelectedVisible(); update(); event->accept();
}
void StorageCapacityMeter::wheelEvent(QWheelEvent* event)
{
    if(m_scroll->isHidden()||event->angleDelta().y()==0) { event->ignore(); return; }
    const int before=m_scroll->value();
    m_scroll->setValue(before-event->angleDelta().y()*m_scroll->singleStep()/120);
    if(m_scroll->value()!=before) event->accept(); else event->ignore();
}
void StorageCapacityMeter::resizeEvent(QResizeEvent* event)
{
    StyledWidget::resizeEvent(event); refreshLayout();
}
bool StorageCapacityMeter::event(QEvent* event)
{
    if(event->type()==QEvent::ToolTip && m_scroll) {
        auto* help=static_cast<QHelpEvent*>(event);
        const int target=hit(help->pos());
        if(target!=noTarget) {
            const auto content=QStringLiteral("%1 · %2 B").arg(targetName(target)).arg(targetBytes(target));
            QToolTip::showText(help->globalPos(),QStringLiteral("<qt>%1</qt>").arg(content.toHtmlEscaped()),this);
            return true;
        }
    }
    if(event->type()==QEvent::Leave || event->type()==QEvent::UngrabMouse ||
       event->type()==QEvent::Hide || event->type()==QEvent::WindowDeactivate ||
       (event->type()==QEvent::EnabledChange && !isEnabled())) {
        m_pressed=noTarget; m_hovered=noTarget; update();
    }
    if(event->type()==QEvent::FocusIn) { ensureSelectedVisible(); update(); }
    if(event->type()==QEvent::FocusOut) update();
    const bool result=StyledWidget::event(event);
    if(m_scroll && event->type()==QEvent::LanguageChange) {
        setAccessibleName(tr("存储容量分布"));
        refreshAccessibleDescription();
        update();
    }
    if(m_scroll && (event->type()==QEvent::FontChange || event->type()==QEvent::LayoutDirectionChange ||
                    event->type()==QEvent::StyleChange)) {
        setMinimumSize(minimumSizeHint()); refreshLayout(); updateGeometry(); update();
    }
    return result;
}
}
