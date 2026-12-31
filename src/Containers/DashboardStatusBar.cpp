#include <basewidgets/Containers/DashboardUsage.h>
#include "../Core/DashboardColors_p.h"
#include <basewidgets/Containers/DashboardStatusBar.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Inputs/ProgressBar.h>
#include <QHBoxLayout>
#include <QLabel>
#include <QPainter>

namespace basewidgets {
DashboardStatusBar::DashboardStatusBar(QWidget* parent) : StatusBar(parent)
{
    m_leadingVersion=true;
    m_clockFormat=QStringLiteral("yyyy-MM-dd   HH:mm:ss");
    setSizeGripEnabled(false);
    m_metric=new DashboardUsage(this);
    addWidget(m_metric);
    m_metric->hide();
    UiScaleManager::instance()->bind(this,[this] {
        const int margin=UiMetrics::dp(this,19);
        setContentsMargins(margin,0,margin,0);
        auto f=font();
        f.setWeight(QFont::Normal);
        f.setPixelSize(UiMetrics::sp(this,12));
        setFont(f);
        setFixedHeight(qMax(UiMetrics::dp(this,28),fontMetrics().height()+8));
    });
    ThemeTokens::instance()->bind(this,[this]{update();});
}

DashboardUsage::DashboardUsage(QWidget* parent) : QWidget(parent)
{
    auto* layout=new QHBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    UiLayout::bindSpacing(layout,7);
    m_label=new QLabel;
    m_label->setTextFormat(Qt::PlainText);
    m_bar=new ProgressBar;
    UiLayout::bindFixedSize(m_bar,46,6);
    m_bar->setTextVisible(false);
    m_value=new QLabel;
    layout->addWidget(m_label);
    layout->addWidget(m_bar);
    layout->addWidget(m_value);
    setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Preferred);
    setUsage({},0);
    ThemeTokens::instance()->bind(this,[this] {
        auto pal=m_bar->palette();
        pal.setColor(QPalette::Highlight,ThemeTokens::instance()->seriesColor(0));
        pal.setColor(QPalette::AlternateBase,ThemeTokens::instance()->bgHover());
        m_bar->setPalette(pal);
        update();
    });
}

void DashboardStatusBar::setUtilization(const QString& label,int percent)
{
    if(percent<0) m_metric->hide();
    else if(m_metric->setUsage(label,percent)) m_metric->show();
}

bool DashboardUsage::setUsage(const QString& label,int percent)
{
    if(percent<0 || percent>100) return false;
    m_label->setText(label);
    m_bar->setAccessibleName(label);
    m_bar->setValue(percent);
    m_value->setText(QString::number(percent)+"%");
    return true;
}

void DashboardStatusBar::paintEvent(QPaintEvent* event)
{
    auto* t=ThemeTokens::instance();
    {
        QPainter p(this);
        const QColor light=dashboardColor("dashboardGlow");
        p.fillRect(rect(),dashboardColor("dashboardStatus",t->bg2()));
        p.setPen(t->seriesColor(0));
        p.drawLine(0,0,width(),0);
        const auto dp=[this](int v){return UiMetrics::dp(this,v);};
        if(width()>dp(900) && currentMessage().isEmpty()) {
            p.setRenderHint(QPainter::Antialiasing);
            p.translate(width()/2.,0);
            for(int side:{-1,1}) {
                p.save();
                p.scale(side,1);
                for(int offset:{0,20}) {
                    QLinearGradient glow(dp(42+offset),0,dp(70+offset),0);
                    glow.setColorAt(0,Qt::transparent);
                    QColor end=t->border();
                    if(light.isValid()) {
                        end=light;
                        end.setAlpha(offset?62:90);
                    }
                    glow.setColorAt(1,end);
                    p.setPen(Qt::NoPen);
                    p.setBrush(glow);
                    p.drawRoundedRect(QRectF(0,-dp(3),dp(70+offset),height()+dp(6)),height()*.65,height()*.65);
                }
                QLinearGradient line(dp(108),0,width()*.25,0);
                line.setColorAt(0,light.isValid()?light:t->seriesColor(0));
                line.setColorAt(1,Qt::transparent);
                p.setPen(QPen(line,1));
                p.drawLine(dp(108),dp(7),width()/4,dp(7));
                p.drawPolyline(QPolygon()<<QPoint(dp(112),dp(3))<<QPoint(dp(108),dp(7))<<QPoint(dp(112),dp(11)));
                p.setBrush(line);
                p.setPen(Qt::NoPen);
                p.drawEllipse(QPointF(dp(114),dp(7)),1.5,1.5);
                p.restore();
            }
        }
    }
    if(!currentMessage().isEmpty()) StatusBar::paintEvent(event);
}
}
