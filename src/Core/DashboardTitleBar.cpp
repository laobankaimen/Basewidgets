#include <basewidgets/Core/DashboardTitleBar.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <QPainter>
#include <QLabel>
#include "DashboardColors_p.h"

namespace basewidgets {
DashboardTitleBar::DashboardTitleBar(QWidget* parent) : CustomTitleBar(parent)
{
    applyTo(*this);
}
void DashboardTitleBar::applyTo(CustomTitleBar& bar)
{
    bar.setIconPlacement(IconPlacement::WithTitle);
    bar.setTitleAlignment(TitleAlignment::Center);
    bar.setDecoration(Decoration::Technical);
    bar.setProminentTitle(true);
}

void CustomTitleBar::paintDashboardBackground(QPainter& painter)
{
    auto* t=ThemeTokens::instance();
    const auto dp=[this](int n){return UiMetrics::dp(this,n);};
    const int baseline=height()-dp(12);
    painter.fillRect(rect(),t->bg0());
    QLinearGradient band(0,0,0,baseline);
    band.setColorAt(0,t->titleBarBackground());
    band.setColorAt(dashboardColor("dashboardGlow").isValid()?.46:.65,t->titleBarBackground());
    band.setColorAt(1,t->titleBarGradientEnd());
    painter.fillRect(0,0,width(),baseline,band);
    painter.setRenderHint(QPainter::Antialiasing);
    painter.translate(width()/2.,0);
    const QColor light=dashboardColor("dashboardGlow");
    for(int side:{-1,1}) {
        painter.save();
        painter.scale(side,1);
        if(light.isValid()) {
            painter.save();
            painter.translate(width()*.31,baseline);
            painter.scale(width()*.23,dp(13));
            QRadialGradient flare(0,0,1);
            flare.setColorAt(0,light);
            flare.setColorAt(.32,QColor(light.red(),light.green(),light.blue(),95));
            flare.setColorAt(1,Qt::transparent);
            painter.fillRect(QRectF(-1,-1,2,1),flare);
            painter.restore();
            painter.setPen(t->border());
            QLinearGradient rail(dp(166),0,width()/2,0);
            rail.setColorAt(0,t->titleBarAccent());
            rail.setColorAt(1,t->border());
            painter.setPen(QPen(rail,1));
            painter.drawLine(dp(165),baseline-dp(6),width()/2,baseline-dp(6));
        }
        QLinearGradient glow(0,baseline,0,height());
        glow.setColorAt(0,t->titleBarGradientEnd());
        glow.setColorAt(1,t->border());
        painter.setBrush(glow);
        painter.setPen(Qt::NoPen);
        painter.drawPolygon(QPolygon()<<QPoint(0,baseline-1)<<QPoint(dp(148),baseline-1)
            <<QPoint(dp(125),height())<<QPoint(0,height()));
        if(light.isValid()) {
            QLinearGradient beam(0,baseline-dp(9),0,height());
            beam.setColorAt(0,t->bg0());
            beam.setColorAt(.78,t->border());
            beam.setColorAt(1,t->titleBarAccent());
            painter.setBrush(beam);
            painter.drawPolygon(QPolygon()<<QPoint(0,baseline-dp(9))
                <<QPoint(dp(110),height())<<QPoint(0,height()));
            painter.fillRect(0,height()-dp(2),dp(119),dp(2),t->titleBarAccent());
            painter.fillRect(dp(185),baseline-dp(7),dp(35),dp(2),t->titleBarAccent());
        }
        QLinearGradient edge(dp(120),0,width()/2,0);
        edge.setColorAt(0,t->titleBarAccent());
        edge.setColorAt(.4,t->textPrimary());
        edge.setColorAt(1,light.isValid()?light:t->titleBarAccent());
        painter.setPen(QPen(edge,1));
        painter.drawPolyline(QPolygon()<<QPoint(0,height()-1)<<QPoint(dp(125),height()-1)
            <<QPoint(dp(147),baseline)<<QPoint(width()/2+1,baseline));
        painter.drawLine(dp(150),baseline,dp(167),baseline-dp(6));
        painter.drawLine(dp(167),baseline-dp(6),dp(220),baseline-dp(6));
        for(int x:{117,157,244,286})
            painter.fillRect(dp(x),x==117?height()-dp(3):baseline-dp(2),dp(4),dp(4),t->textPrimary());
        if(width()>=dp(1200) && m_alignment==TitleAlignment::Center && m_titleLabel->width()<dp(216)) {
            for(int i=0;i<6;++i) {
                QColor stripe=t->seriesColor(0);
                stripe.setAlpha(225-i*34);
                painter.setPen(QPen(stripe,dp(5),Qt::SolidLine,Qt::FlatCap));
                painter.drawLine(dp(122+i*11),dp(35),dp(130+i*11),dp(22));
            }
            for(int i=0;i<7;++i) {
                QColor tick=t->seriesColor(0);
                tick.setAlpha(45+30*i);
                painter.fillRect(dp(212),dp(15+i*3),dp(6),dp(2),tick);
            }
        }
        painter.restore();
    }
}
}
