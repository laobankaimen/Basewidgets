#include <basewidgets/Containers/ResultState.h>
#include <basewidgets/Containers/EmptyState.h>
#include <basewidgets/Inputs/BusyIndicator.h>
#include <QEvent>
#include <QVBoxLayout>

namespace basewidgets {
ResultState::ResultState(QWidget* parent) : QWidget(parent),m_empty(new EmptyState(this)),m_busy(new BusyIndicator(this))
{
    auto* layout=new QVBoxLayout(this);
    layout->setContentsMargins(0,0,0,0);
    layout->setSpacing(0);
    m_busy->setFixedSize(28,28);
    layout->addStretch();
    layout->addWidget(m_busy,0,Qt::AlignCenter);
    layout->addWidget(m_empty);
    layout->addStretch();
    connect(m_empty,&EmptyState::actionRequested,this,[this] {
        if (m_state==State::Failed) emit retryRequested();
        else if (m_state==State::NoMatch) emit clearFilterRequested();
    });
    refresh();
}
void ResultState::setState(State state)
{
    if (state==m_state || state<State::Loading || state>State::Failed) return;
    m_state=state;
    setDescription({});
    refresh();
}
void ResultState::setDescription(const QString& text) { m_empty->setDescription(text); }
QString ResultState::description() const { return m_empty->description(); }
void ResultState::refresh()
{
    const bool loading=m_state==State::Loading;
    m_empty->setArtworkVisible(!loading);
    m_busy->setVisible(loading);
    if (loading) m_busy->start(); else m_busy->stop();
    QString title, action;
    switch (m_state) {
    case State::Loading: title=tr("正在加载…"); break;
    case State::Empty: title=tr("暂无数据"); break;
    case State::NoMatch: title=tr("没有匹配的结果"); action=tr("清除筛选"); break;
    case State::Failed: title=tr("加载失败"); action=tr("重试"); break;
    }
    m_empty->setTitle(title);
    m_empty->setActionText(action);
    setAccessibleName(title);
}
void ResultState::changeEvent(QEvent* event)
{
    QWidget::changeEvent(event);
    if (event->type()==QEvent::LanguageChange) refresh();
}
}
