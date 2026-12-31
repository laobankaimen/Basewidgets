#include <QTextDocument>
#include "../Core/ColorUtils_p.h"
#include <basewidgets/Gauges/DashboardMetrics.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <QPainter>
#include <QPainterPath>
#include <cmath>

namespace basewidgets {
namespace {
void bindMetrics(QWidget* w)
{
    w->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    ThemeTokens::instance()->bind(w,[w]{ w->update(); });
    UiScaleManager::instance()->bind(w,[w]{ w->updateGeometry(); w->update(); });
}

void drawText(QPainter& p, QRect box, const QString& text, QColor color, int px,
              int align=Qt::AlignLeft, bool bold=false)
{
    QFont f=p.font();
    f.setPixelSize(px);
    f.setBold(bold);
    p.setFont(f);
    p.setPen(color);
    p.drawText(box,align|Qt::AlignVCenter,p.fontMetrics().elidedText(text,Qt::ElideRight,box.width()));
}

void drawSymbol(QPainter& p, MetricCard::Symbol symbol, QRectF box)
{
    auto* t=ThemeTokens::instance();
    p.save();
    p.translate(box.topLeft());
    p.scale(box.width()/100,box.height()/100);
    const QColor blue=t->seriesColor(0);
    const bool flat=blue==t->primaryButton();
    const QColor shade=flat?colorUtils::blend(blue,t->bgCtrl(),.48):t->primaryButton();
    QLinearGradient g(0,0,0,100);
    g.setColorAt(0,blue);
    g.setColorAt(1,shade);
    p.setPen(Qt::NoPen);
    p.setBrush(g);
    switch(symbol) {
    case MetricCard::Symbol::Pie:
        p.drawEllipse(QRectF(5,5,90,90));
        if(blue==t->primary()) {
            p.setPen(QPen(t->bgCtrl(),1.8));
            p.setBrush(t->seriesColor(1));
        } else p.setBrush(t->primary());
        p.drawPie(QRectF(0,0,100,100),90*16,-95*16);
        break;
    case MetricCard::Symbol::Pulse:
        g.setColorAt(.5,blue);
        p.setPen(QPen(g,6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.drawPolyline(QPolygonF() << QPointF(2,50) << QPointF(20,50) << QPointF(24,40)
            << QPointF(29,58) << QPointF(38,14) << QPointF(55,87) << QPointF(71,13)
            << QPointF(78,57) << QPointF(82,50) << QPointF(98,50));
        break;
    case MetricCard::Symbol::Layers:
        for(int i=2;i>=0;--i) {
            if(flat) {
                p.setBrush(colorUtils::blend(blue,shade,i*.5));
                p.setPen(QPen(t->bgCtrl(),2,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
            }
            const int y=6+24*i;
            p.drawPolygon(QPolygon() << QPoint(50,y) << QPoint(96,y+20)
                          << QPoint(50,y+40) << QPoint(4,y+20));
        }
        break;
    case MetricCard::Symbol::Documents:
        p.save();
        for(int i=0;i<3;++i) {
            if(flat) {
                p.setBrush(colorUtils::blend(shade,blue,i*.5));
                p.setPen(QPen(t->bgCtrl(),1.5));
            } else p.setOpacity(.45+.27*i);
            p.drawPolygon(QPolygon() << QPoint(38,4) << QPoint(78,4) << QPoint(93,19)
                          << QPoint(93,74) << QPoint(38,74));
            p.translate(-12,11);
        }
        p.restore();
        for(int i=0;i<3;++i) p.fillRect(24+i*11,74-i*9,6,14+i*9,t->bg1());
        break;
    }
    p.restore();
}
}

MetricCard::MetricCard(QWidget* parent) : StyledWidget(parent) { bindMetrics(this); }
QSize MetricCard::minimumSizeHint() const { return UiMetrics::size(this,184,106); }
QSize MetricCard::sizeHint() const { return UiMetrics::size(this,340,154); }
void MetricCard::setMetric(const QString& title,const QString& value,const QString& unit,
                           const QString& detail,Symbol symbol)
{
    m_title=title;
    m_value=value;
    m_unit=unit;
    m_detail=detail;
    m_symbol=symbol;
    setAccessibleName(title+" "+value+" "+unit+" "+detail);
    setToolTip(Qt::convertFromPlainText(accessibleName()));
    update();
}
void MetricCard::paintEvent(QPaintEvent*)
{
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    auto* t=ThemeTokens::instance();
    const int w=width()-1,h=height()-1,c=w/2,d=UiMetrics::dp(this,8);
    QLinearGradient fill(0,0,0,h);
    fill.setColorAt(0,t->bgHover());
    fill.setColorAt(1,t->bgCtrl());
    p.setPen(t->border());
    p.setBrush(fill);
    p.drawPolygon(QPolygon()<<QPoint(d,1)<<QPoint(c-4*d,1)<<QPoint(c-4*d+5,5)
        <<QPoint(c+4*d-5,5)<<QPoint(c+4*d,1)<<QPoint(w-d,1)<<QPoint(w,d)
        <<QPoint(w,h-d)<<QPoint(w-d,h)<<QPoint(d,h)<<QPoint(1,h-d)<<QPoint(1,d));
    p.fillRect(c-3*d,1,6*d,2,t->primary());
    for(int x:{1,w-3}) p.fillRect(x,h/4,3,h/2,t->seriesColor(0));
    const int pad=qMin(w/14,3*d),side=qMin(h/2,w/4);
    drawSymbol(p,m_symbol,QRectF(w-pad-side,(h-side)/2,side,side));
    const int span=w-3*pad-side;
    drawText(p,{pad,h/10,span,h/4},m_title,t->textPrimary(),UiMetrics::sp(this,16));
    const int unitPx=UiMetrics::sp(this,15);
    QFont f=font();
    f.setPixelSize(unitPx);
    const int unitWidth=QFontMetrics(f).horizontalAdvance(m_unit)+d;
    f.setBold(true);
    int px=qMin(UiMetrics::sp(this,34),h/3);
    f.setPixelSize(px);
    while(px>unitPx && QFontMetrics(f).horizontalAdvance(m_value)+unitWidth>span)
        f.setPixelSize(--px);
    const int n=qMin(span-unitWidth,QFontMetrics(f).horizontalAdvance(m_value)+2);
    drawText(p,{pad,h/3,n,h/3},m_value,t->textPrimary(),px,Qt::AlignLeft,true);
    drawText(p,{pad+n+d/2,h/3+(px-unitPx)/2,unitWidth,h/3},m_unit,t->textPrimary(),unitPx);
    drawText(p,{pad,h*2/3,w-2*pad,h/4},m_detail,t->textSecondary(),UiMetrics::sp(this,14));
}

DistributionRing::DistributionRing(QWidget* parent) : StyledWidget(parent) { bindMetrics(this); }
QSize DistributionRing::minimumSizeHint() const
{
    return QSize(UiMetrics::dp(this,440),qMax(UiMetrics::dp(this,200),
        m_slices.size()*(fontMetrics().height()+3)));
}
QSize DistributionRing::sizeHint() const { return minimumSizeHint().expandedTo(UiMetrics::size(this,720,260)); }
bool DistributionRing::setDistribution(double total,const QVector<Slice>& slices,
                                       const QString& unit,const QString& caption)
{
    if(!std::isfinite(total)||total<=0) return false;
    double sum=0;
    QStringList lines;
    for(const auto& s:slices) {
        if(!std::isfinite(s.value)||s.value<0) return false;
        sum+=s.value;
        lines<<s.label+" "+locale().toString(s.value)+" "+unit;
    }
    if(sum>total) return false;
    m_percent=sum/total*100;
    m_slices=slices;
    m_caption=caption;
    m_unit=unit;
    m_total=total;
    lines.prepend(caption+" "+locale().toString(m_percent,'f',3)+"%");
    setAccessibleName(lines.join(", "));
    setToolTip(Qt::convertFromPlainText(lines.join("\n")));
    updateGeometry();
    update();
    return true;
}
void DistributionRing::paintEvent(QPaintEvent*)
{
    if(!m_total) return;
    QPainter p(this);
    p.setRenderHint(QPainter::Antialiasing);
    auto* t=ThemeTokens::instance();
    const int left=width()*2/5;
    const int d=qMin(qMin(left-12,height()-12),UiMetrics::dp(this,202)),stroke=d/10;
    QRect ring((left-d)/2,(height()-d)/2,d,d);
    auto arc=ring.adjusted(stroke/2,stroke/2,-stroke/2,-stroke/2);
    p.setPen(QPen(t->bgHover(),stroke));
    p.drawEllipse(arc);
    const int row=qMin(height()/qMax(1,m_slices.size()),qMax(fontMetrics().height()+3,UiMetrics::dp(this,23)));
    const int top=(height()-row*m_slices.size())/2;
    const int legend=left+qMax(0,(width()-UiMetrics::dp(this,630))/5);
    const int span=width()-legend-26;
    const int px=UiMetrics::sp(this,14);
    double start=0;
    for(int i=0;i<m_slices.size();++i) {
        const auto& s=m_slices[i];
        const double share=s.value/m_total*100;
        const QColor color=t->seriesColor(i);
        if(m_percent>0) {
            const double end=start+share/m_percent*5760;
            p.setPen(QPen(color,stroke,Qt::SolidLine,Qt::FlatCap));
            p.drawArc(arc,1440-qRound(start),qRound(start)-qRound(end));
            start=end;
        }
        const int y=top+i*row,x=legend+22;
        p.fillRect(legend,y+row/2-3,14,7,color);
        drawText(p,{x,y,span*4/10,row},s.label,t->textPrimary(),px);
        drawText(p,{x+span*4/10,y,span/3,row},locale().toString(s.value,'f',2)+m_unit,t->textPrimary(),px,Qt::AlignRight,true);
        const auto ink=colorUtils::contrastRatio(color,t->bg1())>=4.5?color:t->textSecondary();
        drawText(p,{x+span*3/4,y,span/4,row},locale().toString(share,'f',3)+"%",ink,px,Qt::AlignRight);
    }
    auto inside=ring.adjusted(stroke,stroke,-stroke,-stroke);
    drawText(p,inside.translated(0,-d/14),locale().toString(m_percent,'f',3)+"%",t->textPrimary(),qMin(d/7,2*px),Qt::AlignCenter,true);
    drawText(p,inside.translated(0,d/9),m_caption,t->textPrimary(),px,Qt::AlignCenter);
}
}
