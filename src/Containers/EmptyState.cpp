#include <basewidgets/Containers/EmptyState.h>
#include <basewidgets/Inputs/PushButton.h>
#include "../Widgets/FeedbackPainting_p.h"
#include <QLabel>
#include <QEvent>
#include <QVBoxLayout>

namespace basewidgets {
namespace {
class EmptyArtwork : public QWidget {
public:
    explicit EmptyArtwork(QWidget* parent) : QWidget(parent) { setFixedSize(88,72); }
    QIcon icon;
protected:
    void paintEvent(QPaintEvent*) override {
        auto* t=ThemeTokens::instance(); QPainter p(this); p.setRenderHint(QPainter::Antialiasing);
        if(!icon.isNull()) { icon.paint(&p,rect().adjusted(16,8,-16,-8),Qt::AlignCenter,isEnabled()?QIcon::Normal:QIcon::Disabled); return; }
        const QColor accent=isEnabled()?t->primary():t->textDisabled();
        p.setPen(Qt::NoPen); p.setBrush(feedbackPainting::blend(t->bg1(),accent,.1)); p.drawEllipse(QRectF(13,3,62,62));
        p.setPen(QPen(isEnabled()?t->textSecondary():t->textDisabled(),1.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin));
        p.setBrush(t->bg1()); p.drawRoundedRect(QRectF(28,14,32,37),3,3);
        p.setPen(QPen(t->border(),1.4,Qt::SolidLine,Qt::RoundCap)); p.drawLine(35,24,53,24); p.drawLine(35,30,49,30);
        QPainterPath tray; tray.moveTo(17,40); tray.lineTo(33,40); tray.lineTo(37,46); tray.lineTo(51,46);
        tray.lineTo(55,40); tray.lineTo(71,40); tray.lineTo(67,61); tray.lineTo(21,61); tray.closeSubpath();
        p.setPen(QPen(accent,1.6,Qt::SolidLine,Qt::RoundCap,Qt::RoundJoin)); p.setBrush(t->bg1()); p.drawPath(tray);
    }
};
}
EmptyState::EmptyState(QWidget* parent) : StyledWidget(parent),m_title(new QLabel(this)),m_description(new QLabel(this)),
    m_art(new EmptyArtwork(this)),m_action(new feedbackPainting::ActionButton(this)),m_secondary(new feedbackPainting::ActionButton(this))
{
    setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Preferred);
    auto* layout=new QVBoxLayout(this); layout->setContentsMargins(20,20,20,20); layout->setSpacing(10);
    layout->addStretch(); layout->addWidget(m_art,0,Qt::AlignHCenter);
    for(auto* label:{m_title,m_description}) {
        label->setTextFormat(Qt::PlainText); label->setWordWrap(true); label->setAlignment(Qt::AlignCenter);
        QSizePolicy wrapping(QSizePolicy::Ignored,QSizePolicy::Preferred); wrapping.setHeightForWidth(true);
        label->setSizePolicy(wrapping); layout->addWidget(label);
    }
    QFont heading; heading.setBold(true); m_title->setFont(heading);
    m_action->setObjectName("EmptyStateAction"); m_action->setAppearance(ButtonAppearance::Primary);
    m_secondary->setObjectName("EmptyStateSecondaryAction"); m_secondary->setAppearance(ButtonAppearance::Subtle);
    layout->addWidget(m_action,0,Qt::AlignHCenter); layout->addWidget(m_secondary,0,Qt::AlignHCenter); layout->addStretch();
    m_action->hide(); m_secondary->hide(); m_description->hide(); m_title->setText(tr("暂无数据")); setAccessibleName(m_title->text());
    connect(m_action,&QPushButton::clicked,this,&EmptyState::actionRequested);
    connect(m_secondary,&QPushButton::clicked,this,&EmptyState::secondaryActionRequested);
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,&EmptyState::updateColors); updateColors();
}
void EmptyState::changeEvent(QEvent* event)
{
    StyledWidget::changeEvent(event);
    if (event->type()==QEvent::LanguageChange && !m_title->property("_bwCustomTitle").toBool()) {
        m_title->setText(tr("暂无数据"));
        setAccessibleName(m_title->text());
    }
}
void EmptyState::setTitle(const QString& text) { m_title->setProperty("_bwCustomTitle",true); m_title->setText(text); m_title->setVisible(!text.isEmpty()); setAccessibleName(text); updateGeometry(); }
QString EmptyState::title() const { return m_title->text(); }
void EmptyState::setDescription(const QString& text) { m_description->setText(text); m_description->setVisible(!text.isEmpty()); setAccessibleDescription(text); updateGeometry(); }
QString EmptyState::description() const { return m_description->text(); }
void EmptyState::setArtworkVisible(bool visible) { m_art->setVisible(visible); }
bool EmptyState::isArtworkVisible() const { return !m_art->isHidden(); }
void EmptyState::setIcon(const QIcon& icon) { static_cast<EmptyArtwork*>(m_art)->icon=icon; m_art->update(); }
QIcon EmptyState::icon() const { return static_cast<EmptyArtwork*>(m_art)->icon; }
void EmptyState::setActionText(const QString& text) { static_cast<feedbackPainting::ActionButton*>(m_action)->setActionText(text); updateGeometry(); }
QString EmptyState::actionText() const { return m_action->text(); }
void EmptyState::setSecondaryActionText(const QString& text) { static_cast<feedbackPainting::ActionButton*>(m_secondary)->setActionText(text); updateGeometry(); }
QString EmptyState::secondaryActionText() const { return m_secondary->text(); }
void EmptyState::updateColors()
{
    auto* t=ThemeTokens::instance(); auto pal=m_title->palette();
    pal.setColor(QPalette::WindowText,t->textPrimary()); pal.setColor(QPalette::Disabled,QPalette::WindowText,t->textDisabled()); m_title->setPalette(pal);
    pal=m_description->palette(); pal.setColor(QPalette::WindowText,t->textSecondary()); pal.setColor(QPalette::Disabled,QPalette::WindowText,t->textDisabled()); m_description->setPalette(pal);
    m_art->update(); update();
}
}
