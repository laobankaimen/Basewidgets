#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Containers/DashboardPanel.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <QLabel>
#include <QVBoxLayout>
#include <QPainter>

namespace basewidgets {
DashboardPanel::DashboardPanel(const QString& title,QWidget* parent) : StyledWidget(parent)
{
    auto* outer=new QVBoxLayout(this);
    m_title=new QLabel(this); m_title->setTextFormat(Qt::PlainText); m_title->setWordWrap(true);
    m_title->setAlignment(Qt::AlignCenter);
    auto* header=new QHBoxLayout;
    header->addStretch(2);
    header->addWidget(m_title,5);
    m_actions=new QHBoxLayout;
    m_actions->addStretch();
    header->addLayout(m_actions,2);
    outer->addLayout(header);
    m_content=new QVBoxLayout; outer->addLayout(m_content,1); setTitle(title);
    UiLayout::bindMargins(outer, 12, 6, 12, 12);
    UiLayout::bindSpacing(outer, 18);
    UiLayout::bindSpacing(m_content, 10);
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,[this] { update(); });
}
void DashboardPanel::setTitle(const QString& title) { m_title->setText(title); m_title->setVisible(!title.isEmpty()); updateGeometry(); update(); }
QString DashboardPanel::title() const { return m_title->text(); }
void DashboardPanel::paintEvent(QPaintEvent*)
{
    auto* t=ThemeTokens::instance(); QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
    p.fillRect(rect(),t->bg1());
    p.setPen(t->border());
    if(!m_title->isHidden()) {
        const int y=m_title->geometry().bottom()+UiMetrics::dp(this,7);
        p.fillRect(0,0,width(),y,t->bgHover());
        p.drawLine(1,y,width()-2,y);
    }
    p.drawRect(QRectF(rect()).adjusted(.5,.5,-.5,-.5));
}
}
