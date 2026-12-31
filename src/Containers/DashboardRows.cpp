#include <basewidgets/Containers/DashboardRows.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Inputs/ProgressBar.h>
#include <basewidgets/Inputs/PushButton.h>
#include <QBoxLayout>
#include <QLabel>
#include <cmath>

namespace basewidgets {
namespace {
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
    m_icon=label(row);
    auto* column=new QVBoxLayout;
    row->addLayout(column,1);
    m_title=label(column);
    m_first=label(column);
    m_second=label(column);
    auto* action=new PushButton(this);
    action->setAppearance(ButtonAppearance::Outline);
    m_action=action;
    row->addWidget(action);
    UiScaleManager::instance()->bind(this,[this] {
        m_icon->setPixmap(m_symbol.pixmap(UiMetrics::size(this,36,36)));
    });
}
void ActionSummary::setSummary(const QString& title,const QString& first,const QString& second,
                               const QString& action,const QIcon& icon)
{
    m_symbol=icon;
    m_icon->setPixmap(icon.pixmap(UiMetrics::size(this,36,36)));
    m_title->setText(title);
    m_first->setText(first);
    m_second->setText(second);
    m_action->setText(action);
}
}
