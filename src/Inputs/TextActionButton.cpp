#include <basewidgets/Inputs/TextActionButton.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <QHelpEvent>
#include <QKeyEvent>
#include <QPainter>
#include <QStyleOptionButton>
#include <QToolTip>

namespace basewidgets {
TextActionButton::TextActionButton(QWidget* parent) : TextActionButton(QString(),parent) {}
TextActionButton::TextActionButton(const QString& text,QWidget* parent) : PushButton(text,parent)
{
    setAutoDefault(false);
    setAppearance(ButtonAppearance::Subtle);
    setCursor(Qt::PointingHandCursor);
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,[this]{ update(); });
}
QSize TextActionButton::minimumSizeHint() const
{
    return QSize(qMin(40,sizeHint().width()),sizeHint().height());
}
void TextActionButton::keyPressEvent(QKeyEvent* event)
{
    if (event->key()==Qt::Key_Return || event->key()==Qt::Key_Enter) {
        event->accept();
        if (!event->isAutoRepeat()) click();
        return;
    }
    PushButton::keyPressEvent(event);
}
bool TextActionButton::event(QEvent* event)
{
    if (event->type()==QEvent::ToolTip && toolTip().isEmpty() && sizeHint().width()>width()) {
        QToolTip::showText(static_cast<QHelpEvent*>(event)->globalPos(),
                           QStringLiteral("<qt>%1</qt>").arg(text().toHtmlEscaped()),this);
        return true;
    }
    return PushButton::event(event);
}
void TextActionButton::paintEvent(QPaintEvent*)
{
    const auto* tokens=ThemeTokens::instance();
    const bool focus=hasFocus() && window()->testAttribute(Qt::WA_KeyboardFocusChange);
    QPainter painter(this);
    QFont link=font();
    link.setUnderline(isEnabled() && (underMouse() || isDown() || focus));
    painter.setFont(link);
    painter.setPen(!isEnabled() ? tokens->textDisabled() : isDown() ? tokens->textPrimary()
        : testAttribute(Qt::WA_SetPalette) ? palette().color(QPalette::ButtonText) : tokens->primary());
    const QRect area=rect().adjusted(4,0,-4,0);
    const QString visible=painter.fontMetrics().elidedText(text(),Qt::ElideRight,qMax(0,area.width()),Qt::TextShowMnemonic);
    const int mnemonic=style()->styleHint(QStyle::SH_UnderlineShortcut,nullptr,this) ? Qt::TextShowMnemonic : Qt::TextHideMnemonic;
    painter.drawText(area,Qt::AlignCenter | Qt::TextSingleLine | mnemonic,visible);
    if (focus) {
        painter.setPen(QPen(tokens->primary(),1,Qt::DashLine));
        painter.setBrush(Qt::NoBrush);
        painter.drawRoundedRect(rect().adjusted(1,1,-2,-2),4,4);
    }
}
}
