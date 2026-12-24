#include <basewidgets/Inputs/SearchEdit.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <QAction>
#include <QTimer>
#include <QKeyEvent>
#include <QPointer>
namespace basewidgets {
SearchEdit::SearchEdit(QWidget* parent) : LineEdit(parent)
{
    setPlaceholderText(tr("搜索…")); setAccessibleName(tr("搜索")); setClearButtonEnabled(true);
    setProperty("_bwSearchPlaceholder",placeholderText());
    m_searchAction=addAction(QIcon(),QLineEdit::LeadingPosition); m_searchAction->setText(tr("搜索")); m_searchAction->setToolTip(tr("立即搜索"));
    m_timer=new QTimer(this); m_timer->setSingleShot(true); m_timer->setInterval(300);
    connect(this,&QLineEdit::textChanged,this,[this] { m_timer->stop(); if(isEnabled()&&hasAcceptableInput())m_timer->start(); });
    connect(m_timer,&QTimer::timeout,this,&SearchEdit::requestSearch);
    connect(this,&QLineEdit::returnPressed,this,&SearchEdit::requestSearch);
    connect(m_searchAction,&QAction::triggered,this,&SearchEdit::requestSearch);
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,&SearchEdit::updateIcon); updateIcon();
}
void SearchEdit::updateIcon() { m_searchAction->setIcon(StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/titlebar/search.svg")); }
bool SearchEdit::setDebounceInterval(int milliseconds)
{
    if(milliseconds<0||milliseconds>60000)return false;
    m_timer->setInterval(milliseconds); return true;
}
int SearchEdit::debounceInterval() const { return m_timer->interval(); }
void SearchEdit::cancelPendingSearch() { m_timer->stop(); }
void SearchEdit::requestSearch()
{
    m_timer->stop(); if(!isEnabled()||!hasAcceptableInput())return;
    const QString query=text(); emit searchRequested(query);
}
void SearchEdit::keyPressEvent(QKeyEvent* event)
{
    if(event->key()==Qt::Key_Escape&&!isReadOnly()&&!text().isEmpty()) { clear(); event->accept(); return; }
    if(event->key()==Qt::Key_Return||event->key()==Qt::Key_Enter) {
        const QPointer<SearchEdit> self(this);
        // Let QLineEdit handle IME/completion and its validator before consuming the key.
        LineEdit::keyPressEvent(event);
        if (!self) return;
        event->accept();
        return;
    }
    LineEdit::keyPressEvent(event);
}
void SearchEdit::changeEvent(QEvent* event)
{
    LineEdit::changeEvent(event);
    if(event->type()==QEvent::EnabledChange && m_timer && !isEnabled())m_timer->stop();
    if (event->type()==QEvent::LanguageChange && m_searchAction) {
        if (placeholderText()==property("_bwSearchPlaceholder").toString()) setPlaceholderText(tr("搜索…"));
        setProperty("_bwSearchPlaceholder",tr("搜索…"));
        if (accessibleName()==m_searchAction->text()) setAccessibleName(tr("搜索"));
        m_searchAction->setText(tr("搜索"));
        m_searchAction->setToolTip(tr("立即搜索"));
    }
}
}
