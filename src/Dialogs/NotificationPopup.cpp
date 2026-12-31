#include <basewidgets/Core/PopupPlacement.h>
#include <basewidgets/Dialogs/NotificationPopup.h>
#include <basewidgets/Containers/NotificationPanel.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QPainter>
#include <QMouseEvent>
#include <QCursor>
#include <QAbstractButton>
namespace basewidgets {
NotificationPopup::NotificationPopup(QWidget* parent) : QFrame(parent,Qt::Popup|Qt::FramelessWindowHint)
{
    setObjectName("NotificationPopup"); auto* layout=new QVBoxLayout(this); layout->setContentsMargins(1,1,1,1);
    layout->setSizeConstraint(QLayout::SetNoConstraint);
    m_panel=new NotificationPanel(this); m_panel->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Ignored); layout->addWidget(m_panel);
    connect(m_panel,&NotificationPanel::closeRequested,this,[this] {
        hide();
        if(m_anchor&&m_anchor->isVisible())m_anchor->setFocus(Qt::PopupFocusReason);
    });
    ThemeTokens::instance()->bind(this, [this] {
        auto colors = ThemeTokens::instance()->palette();
        colors.setColor(QPalette::Window, ThemeTokens::instance()->bg1());
        setPalette(colors);
        update();
    });
}
void NotificationPopup::setModel(NotificationModel* model) { m_panel->setModel(model); }
void NotificationPopup::popup(QWidget* anchor)
{
    if(!anchor||!anchor->isVisible()||anchor->window()==this)return;
    if(m_anchor && m_anchor!=anchor)if(auto* button=qobject_cast<QAbstractButton*>(m_anchor))button->setDown(false);
    m_anchor=anchor;
    reposition();
    m_panel->showList();
    show();
    if (!isVisible()) return;
    if(auto* button=qobject_cast<QAbstractButton*>(anchor))button->setDown(true);
    m_panel->setFocus(Qt::PopupFocusReason);
}
void NotificationPopup::reposition()
{
    PopupPlacement::attach(this, m_anchor, {{400,520}, Qt::AlignRight, 6, {300,360}});
}
bool NotificationPopup::eventFilter(QObject* watched,QEvent* event)
{
    // Keep the exported override for existing subclasses. PopupPlacement tracks the anchor.
    return QFrame::eventFilter(watched, event);
}
void NotificationPopup::mousePressEvent(QMouseEvent* event)
{
    if(!rect().contains(mapFromGlobal(event->globalPos()))) {
        // Qt otherwise replays this click to the bell and immediately reopens us.
        setAttribute(Qt::WA_NoMouseReplay);
        hide(); event->accept(); return;
    }
    QFrame::mousePressEvent(event);
}
void NotificationPopup::mouseDoubleClickEvent(QMouseEvent* event)
{
    mousePressEvent(event);
}
void NotificationPopup::hideEvent(QHideEvent* event)
{
    if(auto* button=qobject_cast<QAbstractButton*>(m_anchor)) {
        button->setDown(false);
        button->setAttribute(Qt::WA_UnderMouse,button->rect().contains(button->mapFromGlobal(QCursor::pos())));
        button->update();
    }
    QFrame::hideEvent(event);
}
void NotificationPopup::paintEvent(QPaintEvent*)
{
    QPainter p(this); p.fillRect(rect(),ThemeTokens::instance()->bg1()); p.setBrush(Qt::NoBrush); p.setPen(ThemeTokens::instance()->border()); p.drawRect(rect().adjusted(0,0,-1,-1));
}
void NotificationPopup::keyPressEvent(QKeyEvent* event)
{
    if(event->key()==Qt::Key_Escape) { hide(); if(m_anchor&&m_anchor->isVisible())m_anchor->setFocus(Qt::PopupFocusReason); event->accept(); return; }
    QFrame::keyPressEvent(event);
}
}
