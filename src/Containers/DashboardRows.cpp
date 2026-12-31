#include <basewidgets/Containers/DashboardRows.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Inputs/ProgressBar.h>
#include <basewidgets/Inputs/PushButton.h>
#include <QBoxLayout>
#include <QLabel>
#include <QPainter>
#include <basewidgets/Core/ThemeTokens.h>
#include <cmath>

namespace basewidgets {
namespace {
class ActionIcon : public QLabel {
public:
    QIcon symbol;
    void paintEvent(QPaintEvent*) override
    {
        auto* t=ThemeTokens::instance();
        QPainter p(this);
        p.setRenderHint(QPainter::Antialiasing);
        const auto box=QRectF(rect()).adjusted(4,4,-4,-4);
        QLinearGradient gradient(box.topLeft(),box.bottomLeft());
        gradient.setColorAt(0,t->bgCtrl());
        gradient.setColorAt(1,t->bg1());
        p.setBrush(gradient);
        p.setPen(t->border());
        p.drawEllipse(box);
        p.setPen(QPen(t->seriesColor(0),1.5));
        p.setBrush(Qt::NoBrush);
        for(int angle:{-32,148}) p.drawArc(box.adjusted(-3,-3,3,3),angle*16,64*16);
        const int pad=width()/4;
        symbol.paint(&p,rect().adjusted(pad,pad,-pad,-pad));
    }
};
QLabel* label(QBoxLayout* layout)
{
    auto* l=new QLabel;
    l->setTextFormat(Qt::PlainText);
    layout->addWidget(l);
    return l;
}
}

ShareRow::ShareRow(QWidget* parent) : StyledWidget(parent)
{
    auto* row=new QHBoxLayout(this);
    row->setContentsMargins(0,0,0,0);
    m_name=label(row);
    UiLayout::bindMinimumWidth(m_name,116);
    m_bar=new ProgressBar;
    m_bar->setRange(0,10000);
    m_bar->setTextVisible(false);
    ThemeTokens::instance()->bind(m_bar,[this] {
        auto* t=ThemeTokens::instance();
        auto palette=m_bar->palette();
        palette.setColor(QPalette::Highlight,t->seriesColor(0));
        palette.setColor(QPalette::AlternateBase,t->bgCtrl());
        m_bar->setPalette(palette);
    });
    UiLayout::bindFixedHeight(m_bar,8);
    row->addWidget(m_bar,1);
    m_amount=label(row);
    m_amount->setAlignment(Qt::AlignRight|Qt::AlignVCenter);
    UiLayout::bindMinimumWidth(m_amount,116);
}

bool ShareRow::setShare(const QString& name,const QString& amount,double percent)
{
    if(!std::isfinite(percent)||percent<0||percent>100) return false;
    m_name->setText(name);
    m_bar->setAccessibleName(name);
    m_bar->setValue(qRound(percent*100));
    m_amount->setText(amount+"    "+locale().toString(percent,'f',1)+"%");
    return true;
}

ActionSummary::ActionSummary(QWidget* parent) : StyledWidget(parent)
{
    auto* row=new QHBoxLayout(this);
    row->setContentsMargins(0,0,0,0);
    m_icon=new ActionIcon;
    row->addWidget(m_icon);
    UiLayout::bindFixedSize(m_icon,66,66);
    ThemeTokens::instance()->bind(m_icon,[this] { m_icon->update(); });
    auto* column=new QVBoxLayout;
    row->addLayout(column,1);
    m_title=label(column);
    m_first=label(column);
    m_second=label(column);
    auto* action=new PushButton(this);
    action->setAppearance(ButtonAppearance::Outline);
    m_action=action;
    row->addWidget(action);

}
void ActionSummary::setSummary(const QString& title,const QString& first,const QString& second,
                               const QString& action,const QIcon& icon)
{
    static_cast<ActionIcon*>(m_icon)->symbol=icon;
    m_icon->setVisible(!icon.isNull());
    m_icon->update();
    m_title->setText(title);
    m_first->setText(first);
    m_second->setText(second);
    m_action->setText(action);
}
}
