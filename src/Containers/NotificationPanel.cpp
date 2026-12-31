#include <basewidgets/Containers/NotificationPanel.h>
#include <basewidgets/Inputs/CheckBox.h>
#include <basewidgets/Inputs/ElidedLabel.h>
#include "../Inputs/InlineActionButton_p.h"
#include <basewidgets/Views/ListView.h>
#include <basewidgets/Inputs/PlainTextEdit.h>
#include "../Dialogs/DialogTextLabel_p.h"
#include "../Widgets/FeedbackPainting_p.h"
#include <QLabel>
#include <QApplication>
#include "../Views/NotificationText_p.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QStackedWidget>
#include <QScrollArea>
#include <QScrollBar>
#include <QSortFilterProxyModel>
#include <QStyledItemDelegate>
#include <QStyleOptionFocusRect>
#include <QDateTime>
#include <QTextLayout>
#include <QTextDocument>
#include <QEvent>
#include <QStylePainter>
#include <QKeyEvent>
#include <cmath>
namespace basewidgets {
namespace {
class UnreadProxy : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    bool unreadOnly=false;
    void setUnreadOnly(bool enabled) { unreadOnly=enabled; invalidateFilter(); }
protected:
    bool filterAcceptsRow(int row,const QModelIndex& parent) const override { return !unreadOnly||!sourceModel()->index(row,0,parent).data(NotificationModel::ReadRole).toBool(); }
};
int messageLineHeight(const QFont& font)
{
    // Chinese fallback fonts may be taller than QStyleOption's Latin fontMetrics.
    QTextLayout text(QStringLiteral("消息Ag"),font); text.beginLayout(); auto line=text.createLine(); line.setLineWidth(1000); text.endLayout();
    return int(std::ceil(line.height()))+1;
}
QStringList previewLines(const QString& text,const QFont& font,int width,Qt::LayoutDirection direction)
{
    if (text.isEmpty()) return {};
    const bool truncated=text.size()>1024;
    QString preview=text.left(1024);
    preview.replace('\n',QChar::LineSeparator);
    QTextLayout layout(preview,font);
    QTextOption option;
    option.setWrapMode(QTextOption::WrapAtWordBoundaryOrAnywhere);
    option.setTextDirection(direction);
    layout.setTextOption(option);
    QStringList lines;
    layout.beginLayout();
    for (int n=0;n<2;++n) {
        auto line=layout.createLine();
        if (!line.isValid()) break;
        line.setLineWidth(qMax(1,width));
        QString value=preview.mid(line.textStart(),line.textLength()).trimmed();
        if ((n==1 && line.textStart()+line.textLength()<preview.size()) ||
            (truncated && line.textStart()+line.textLength()>=preview.size())) {
            const QString ellipsis=QString(QChar(0x2026));
            value=QFontMetrics(font).elidedText(value+ellipsis,Qt::ElideRight,qMax(1,width));
        }
        lines.append(value);
    }
    layout.endLayout();
    return lines;
}
class MessageDelegate : public QStyledItemDelegate {
public:
    using QStyledItemDelegate::QStyledItemDelegate;
    QSize sizeHint(const QStyleOptionViewItem& option,const QModelIndex& index) const override {
        const auto* view=qobject_cast<const QListView*>(parent());
        const int width=view?view->viewport()->width():option.rect.width();
        const auto lines=previewLines(index.data(NotificationModel::BodyRole).toString(),option.font,width-41,option.direction);
        return QSize(120,messageLineHeight(option.font)*(2+lines.size())+24);
    }
    void paint(QPainter* p,const QStyleOptionViewItem& option,const QModelIndex& index) const override {
        auto* t=ThemeTokens::instance(); p->save(); p->setClipRect(option.rect); p->setRenderHint(QPainter::Antialiasing);
        const bool unread=!index.data(NotificationModel::ReadRole).toBool();
        const bool selected=option.state&QStyle::State_Selected,enabled=option.state&QStyle::State_Enabled;
        const auto tone=static_cast<FeedbackTone>(index.data(NotificationModel::ToneRole).toInt());
        const QColor background=selected?feedbackPainting::blend(t->bg1(),t->primary(),.18):
            enabled && option.state&QStyle::State_MouseOver?t->bgHover():t->bg1();
        p->fillRect(option.rect,background);
        QRect content=option.rect.adjusted(14,10,-12,-8); const int line=messageLineHeight(option.font);
        const bool rtl=option.direction==Qt::RightToLeft;
        p->setPen(QPen(unread&&enabled?t->primary():t->textDisabled(),1.2)); p->setBrush(unread?QBrush(enabled?t->primary():t->textDisabled()):Qt::NoBrush);
        const int x=rtl?content.right()-3:content.left()+3; p->drawEllipse(QPointF(x,content.top()+line/2.),unread?4:3,unread?4:3);
        if(rtl)content.adjust(0,0,-15,0); else content.adjust(15,0,0,0);
        QFont heading=option.font; heading.setBold(unread); p->setFont(heading); p->setPen(enabled?t->textPrimary():t->textDisabled());
        const int align=Qt::AlignVCenter|(rtl?Qt::AlignRight:Qt::AlignLeft);
        p->drawText(QRect(content.left(),content.top(),content.width(),line+2),align|Qt::TextSingleLine,p->fontMetrics().elidedText(index.data(NotificationModel::TitleRole).toString(),Qt::ElideRight,content.width()));
        p->setFont(option.font); p->setPen(enabled?t->textSecondary():t->textDisabled());
        const auto lines=previewLines(index.data(NotificationModel::BodyRole).toString(),option.font,content.width(),option.direction);
        int y=content.top()+line+3;
        for (const auto& text:lines) {
            p->drawText(QRect(content.left(),y,content.width(),line),align,text);
            y+=line;
        }
        NotificationMessage message; message.tone=tone; message.timestamp=index.data(NotificationModel::TimestampRole).toDateTime();
        const QString footer=(unread?NotificationPanel::tr("未读"):NotificationPanel::tr("已读"))+" · "+notificationSummary(message,QLocale());
        p->drawText(QRect(content.left(),y+3,content.width(),line),align,option.fontMetrics.elidedText(footer,Qt::ElideRight,content.width()));
        p->setPen(t->borderLight()); p->drawLine(option.rect.bottomLeft(),option.rect.bottomRight());
        if(option.state&QStyle::State_HasFocus) { p->setPen(QPen(t->primary(),1,Qt::DashLine)); p->setBrush(Qt::NoBrush); p->drawRect(option.rect.adjusted(2,2,-3,-3)); }
        p->restore();
    }
};
QLabel* textLabel(QWidget* parent) { auto* label=new QLabel(parent); label->setTextFormat(Qt::PlainText); label->setWordWrap(true); label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred); return label; }

// Keep the model's full caption available to assistive technology and the tooltip.
class DetailAction final : public InlineActionButton {
public:
    using InlineActionButton::InlineActionButton;
    QSize minimumSizeHint() const override { return QSize(0, sizeHint().height()); }
protected:
    void paintEvent(QPaintEvent*) override
    {
        QStyleOptionButton option;
        initStyleOption(&option);
        const int margin = style()->pixelMetric(QStyle::PM_ButtonMargin, &option, this);
        option.text = fontMetrics().elidedText(option.text.simplified(), Qt::ElideRight,
                                              qMax(0, width()-2*margin), Qt::TextShowMnemonic);
        QStylePainter painter(this);
        painter.drawControl(QStyle::CE_PushButton, option);
    }
};

void updateBackIcon(PushButton* back)
{
    if (!back) return;
    const bool rtl = back->isRightToLeft();
    QIcon icon(rtl ? QStringLiteral("bwicon:buttons/arrow_right.svg")
                   : QStringLiteral("bwicon:buttons/arrow_left.svg"));
    if (icon.pixmap(20).isNull())
        icon = back->style()->standardIcon(rtl ? QStyle::SP_ArrowRight : QStyle::SP_ArrowLeft, nullptr, back);
    back->setIcon(icon);
}
}

// Remain inside the popup: a modal dialog would take the popup's keyboard grab.
class NotificationPanel::ClearPrompt final : public QWidget {
public:
    explicit ClearPrompt(QWidget* parent) : QWidget(parent)
    {
        setObjectName("NotificationClearPrompt");
        auto* layout = new QVBoxLayout(this);
        layout->setContentsMargins(12,10,12,10);
        layout->setSpacing(8);
        setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Maximum);
        question = textLabel(this);
        auto wrapping=question->sizePolicy(); wrapping.setHeightForWidth(true);
        question->setSizePolicy(wrapping);
        question->setObjectName("NotificationClearQuestion");
        question->setAlignment(Qt::AlignLeading | Qt::AlignVCenter);
        layout->addWidget(question);
        actions = new QHBoxLayout;
        cancel = new InlineActionButton(this);
        cancel->setObjectName("NotificationClearCancel");
        confirm = new InlineActionButton(this);
        confirm->setObjectName("NotificationClearConfirm");
        confirm->setAppearance(ButtonAppearance::Danger);
        actions->setSpacing(8);
        actions->addWidget(cancel);
        actions->addWidget(confirm);
        layout->addLayout(actions);
        setFocusProxy(cancel);
    }
    void paintEvent(QPaintEvent*) override
    {
        auto* tokens=ThemeTokens::instance();
        QPainter painter(this);
        painter.setRenderHint(QPainter::Antialiasing);
        painter.setPen(tokens->borderLight());
        painter.setBrush(tokens->bg2());
        painter.drawRoundedRect(QRectF(rect()).adjusted(.5,.5,-.5,-.5),6,6);
    }
    QLabel* question;
    PushButton *cancel, *confirm;
    QHBoxLayout* actions;
};

NotificationPanel::NotificationPanel(QWidget* parent) : StyledWidget(parent)
{
    auto* layout=new QVBoxLayout(this); layout->setContentsMargins(12,12,12,12); layout->setSpacing(10);
    m_title=new ElidedLabel(this); m_title->setObjectName("NotificationTitle"); QFont bold=m_title->font(); bold.setBold(true); m_title->setFont(bold); m_title->setText(tr("消息中心")); layout->addWidget(m_title);
    auto* tools=new QHBoxLayout; tools->setObjectName("NotificationTools"); m_unread=new CheckBox(tr("仅未读"),this); m_unread->setObjectName("NotificationUnreadOnly");
    m_markAll=new InlineActionButton(tr("全部已读"),this); m_markAll->setObjectName("NotificationMarkAll"); m_markAll->setAppearance(ButtonAppearance::Subtle);
    tools->addWidget(m_unread,1); tools->addWidget(m_markAll); layout->addLayout(tools);
    m_stack=new QStackedWidget(this); m_stack->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Ignored); layout->addWidget(m_stack,1);
    m_listPage=new QWidget(m_stack); auto* listLayout=new QVBoxLayout(m_listPage); listLayout->setContentsMargins(0,0,0,0);
    m_list=new ListView(m_listPage); m_list->setObjectName("NotificationList"); m_list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_list->setFrameShape(QFrame::NoFrame); m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); m_list->setUniformItemSizes(false); m_list->setResizeMode(QListView::Adjust); m_list->setMouseTracking(true); m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setItemDelegate(new MessageDelegate(m_list)); m_list->setAccessibleName(tr("消息列表")); listLayout->addWidget(m_list);
    m_empty=textLabel(m_listPage); m_empty->setAlignment(Qt::AlignCenter); listLayout->addWidget(m_empty,1); m_stack->addWidget(m_listPage);
    m_detailPage=new QWidget(m_stack); auto* detail=new QVBoxLayout(m_detailPage); detail->setContentsMargins(0,0,0,0);
    auto* back=new InlineActionButton(m_detailPage);
    back->setObjectName("NotificationBack");
    back->setToolTip(tr("返回消息列表"));
    back->setAccessibleName(back->toolTip());
    back->setIconSize(QSize(20,20));
    back->setMinimumSize(36,36);
    updateBackIcon(back);
    detail->addWidget(back,0,Qt::AlignLeading);
    auto* detailScroll=new QScrollArea(m_detailPage); detailScroll->setObjectName("NotificationDetailScroll");
    detailScroll->setFrameShape(QFrame::NoFrame); detailScroll->setWidgetResizable(true);
    auto* detailContent=new QWidget(detailScroll); auto* detailContentLayout=new QVBoxLayout(detailContent);
    detailContentLayout->setContentsMargins(0,0,0,0); detailContentLayout->setSpacing(8);
    m_detailTitle=new DialogTextLabel({},detailContent); m_detailTitle->setObjectName("NotificationDetailTitle"); m_detailTitle->setFont(bold); detailContentLayout->addWidget(m_detailTitle);
    m_time=textLabel(detailContent); m_time->setObjectName("NotificationSummary"); detailContentLayout->addWidget(m_time);
    m_body=new PlainTextEdit(detailContent); m_body->setObjectName("NotificationBody"); m_body->setReadOnly(true); m_body->setFrameShape(QFrame::NoFrame); m_body->setAccessibleName(tr("消息正文")); m_body->setMinimumHeight(140); detailContentLayout->addWidget(m_body,1);
    m_action=new DetailAction(detailContent);
    m_action->setObjectName("NotificationAction");
    m_action->setAppearance(ButtonAppearance::Primary);
    m_action->setSizePolicy(QSizePolicy::Preferred,QSizePolicy::Fixed);
    detailContentLayout->addWidget(m_action,0,Qt::AlignLeading);
    detailScroll->setWidget(detailContent); detail->addWidget(detailScroll,1); m_stack->addWidget(m_detailPage);
    auto* footer=new QHBoxLayout; footer->setObjectName("NotificationFooter"); m_count=textLabel(this); m_count->setObjectName("NotificationCount"); footer->addWidget(m_count,1);
    m_clear=new InlineActionButton(tr("清空消息"),this); m_clear->setObjectName("NotificationClear"); footer->addWidget(m_clear); layout->addLayout(footer);
    m_confirmation=new ClearPrompt(this); layout->addWidget(m_confirmation); m_confirmation->hide();
    setFocusProxy(m_list); m_proxy=new UnreadProxy(this); m_proxy->setFilterRole(NotificationModel::ReadRole); m_list->setModel(m_proxy); m_owned=new NotificationModel(this);
    connect(m_unread,&QCheckBox::toggled,this,[this](bool enabled) { static_cast<UnreadProxy*>(m_proxy)->setUnreadOnly(enabled); refresh(); });
    connect(m_markAll,&QPushButton::clicked,this,[this] { if(m_model)m_model->markAllRead(); });
    connect(m_clear,&QPushButton::clicked,this,[this] {
        if (!m_model || m_stack->currentWidget() != m_listPage || m_model->rowCount() == 0) return;
        m_confirmation->show();
        refresh();
        m_confirmation->cancel->setFocus(Qt::OtherFocusReason);
    });
    connect(m_confirmation->cancel,&QPushButton::clicked,this,&NotificationPanel::cancelClear);
    connect(m_confirmation->confirm,&QPushButton::clicked,this,[this] {
        if (m_model && m_confirmation->isVisible()) m_model->clear();
    });
    auto activate=[this](const QModelIndex& index) { openMessage(index.data(NotificationModel::IdRole).toString()); };
    connect(qApp,&QApplication::focusChanged,this,[detailScroll,detailContent](QWidget*,QWidget* now) {
        if (now && detailContent->isAncestorOf(now)) detailScroll->ensureWidgetVisible(now);
    });
    connect(m_list,&QListView::clicked,this,activate); connect(m_list,&QListView::activated,this,activate);
    connect(back,&QPushButton::clicked,this,&NotificationPanel::showList);
    connect(m_action,&QPushButton::clicked,this,[this] { const QString id=m_current; if(!id.isEmpty())emit actionRequested(id); });
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,[this,back] { updateBackIcon(back); m_confirmation->update(); m_list->viewport()->update(); update(); }); setModel(m_owned);
}
void NotificationPanel::changeEvent(QEvent* event)
{
    StyledWidget::changeEvent(event);
    if (event->type()==QEvent::FontChange && m_body) {
        m_body->setMinimumHeight(qMax(140, m_body->fontMetrics().lineSpacing()*4+12));
        updateLayoutDirections();
    }
    if (event->type()==QEvent::LayoutDirectionChange && m_detailPage)
        updateBackIcon(m_detailPage->findChild<PushButton*>("NotificationBack"));
    if (event->type() != QEvent::LanguageChange) return;
    if (!m_customTitle) m_title->setText(tr("消息中心"));
    m_unread->setText(tr("仅未读"));
    m_markAll->setText(tr("全部已读"));
    if (auto* back = m_detailPage->findChild<QPushButton*>("NotificationBack")) {
        back->setToolTip(tr("返回消息列表"));
        back->setAccessibleName(back->toolTip());
    }
    m_clear->setText(tr("清空消息"));
    m_list->setAccessibleName(tr("消息列表"));
    m_body->setAccessibleName(tr("消息正文"));
    refresh();
}
NotificationModel* NotificationPanel::model() const { return m_model; }
void NotificationPanel::setModel(NotificationModel* model)
{
    if(!model)model=m_owned; if(m_model==model)return;
    m_confirmation->hide();
    if(m_model)disconnect(m_model,nullptr,this,nullptr); m_model=model; m_proxy->setSourceModel(model); m_current.clear(); m_returnMessageId.clear(); m_returnRow=-1; m_returnScroll=0; m_stack->setCurrentWidget(m_listPage);
    auto modelChanged = [this] {
        // Even replacing a message with the same ID invalidates a pending decision.
        if (!m_confirmation->isHidden()) cancelClear();
        else refresh();
    };
    connect(model,&QAbstractItemModel::dataChanged,this,modelChanged);
    connect(model,&QAbstractItemModel::rowsInserted,this,modelChanged);
    connect(model,&QAbstractItemModel::rowsRemoved,this,modelChanged);
    connect(model,&QAbstractItemModel::modelReset,this,modelChanged);
    if(model!=m_owned)connect(model,&QObject::destroyed,this,[this] { m_model=nullptr; setModel(m_owned); }); refresh();
}
void NotificationPanel::setTitle(const QString& title) { m_customTitle=true; m_title->setText(title); m_title->setToolTip(Qt::convertFromPlainText(title)); }
void NotificationPanel::setUnreadOnly(bool enabled) { m_unread->setChecked(enabled); }
bool NotificationPanel::unreadOnly() const { return m_unread->isChecked(); }
void NotificationPanel::refresh()
{
    if(!m_model)return;
    const int unread=m_model->unreadCount(), count=m_model->rowCount();
    const QString total=tr("%n 条消息",nullptr,count);
    const QString unreadText=tr("%n 条未读",nullptr,unread);
    // Existing applications may still supply a single translation for both counts.
    const QString legacy=tr("%1 条消息 · %2 条未读");
    m_count->setText(legacy!=QStringLiteral("%1 条消息 · %2 条未读") && total==QStringLiteral("%1 条消息").arg(count)
                     ? legacy.arg(count).arg(unread) : total+QStringLiteral(" · ")+unreadText);
    const bool listing = m_stack->currentWidget()==m_listPage;
    const bool confirming = !m_confirmation->isHidden();
    const bool listHadFocus = m_list->hasFocus();
    m_title->setVisible(listing);
    m_listPage->setEnabled(!confirming);
    m_unread->setEnabled(!confirming);
    m_unread->setVisible(listing);
    m_count->setVisible(listing && !confirming);
    m_markAll->setVisible(listing);
    m_markAll->setEnabled(!confirming && unread>0); m_clear->setEnabled(m_model->rowCount()>0);
    m_clear->setVisible(listing && !confirming);
    if (confirming) {
        QString prompt=tr("确定清空全部 %n 条消息吗？此操作无法撤销。",nullptr,count);
        if (prompt==QStringLiteral("确定清空全部 %1 条消息吗？此操作无法撤销。").arg(count) || prompt.contains("%1"))
            prompt=tr("确定清空全部 %1 条消息吗？此操作无法撤销。").arg(count);
        m_confirmation->question->setText(prompt);
        m_confirmation->cancel->setText(tr("取消"));
        m_confirmation->confirm->setText(tr("确认清空"));
        m_confirmation->cancel->setAccessibleDescription(prompt);
        m_confirmation->confirm->setAccessibleDescription(prompt);
    }
    updateLayoutDirections();
    const bool empty=m_proxy->rowCount()==0; m_empty->setText(unreadOnly()?tr("暂无未读消息"):tr("暂无消息")); m_empty->setVisible(empty); m_list->setVisible(!empty);
    if (confirming) setFocusProxy(m_confirmation->cancel);
    else setFocusProxy(listing ? (empty ? static_cast<QWidget*>(m_unread) : static_cast<QWidget*>(m_list)) : static_cast<QWidget*>(m_body));
    if (listing && empty && listHadFocus) m_unread->setFocus(Qt::OtherFocusReason);
    if(!m_current.isEmpty()) {
        const auto item=m_model->message(m_current); if(item.id.isEmpty()) { showList(); return; }
        m_detailTitle->setText(item.title); m_time->setText(notificationSummary(item,QLocale())); m_time->setVisible(true);
        if (m_body->toPlainText()!=item.body) {
            const int scroll=m_body->verticalScrollBar()->value();
            m_body->setPlainText(item.body);
            m_body->verticalScrollBar()->setValue(scroll);
        }
        m_action->setText(item.actionText); m_action->setAccessibleName(item.actionText);
        m_action->setToolTip(Qt::convertFromPlainText(item.actionText)); m_action->setVisible(!item.actionText.isEmpty());
    }
}
void NotificationPanel::openMessage(const QString& id)
{
    if(!m_model||id.isEmpty()||m_model->message(id).id.isEmpty()||m_current==id)return;
    m_confirmation->hide();
    int sourceRow=-1;
    for (int i=0;i<m_model->rowCount();++i)
        if (m_model->index(i,0).data(NotificationModel::IdRole).toString()==id) { sourceRow=i; break; }
    const QModelIndex proxyIndex=sourceRow>=0?m_proxy->mapFromSource(m_model->index(sourceRow,0)):QModelIndex();
    m_returnMessageId=id;
    m_returnRow=proxyIndex.isValid()?proxyIndex.row():qMax(0,m_list->currentIndex().row());
    m_returnScroll=m_list->verticalScrollBar()->value();
    m_current=id; const QPointer<NotificationPanel> self(this); m_model->markRead(id); if(!self)return;
    if(m_current!=id||!m_model||m_model->message(id).id.isEmpty())return;
    m_stack->setCurrentWidget(m_detailPage);
    refresh();
    m_body->setTextCursor(QTextCursor(m_body->document()));
    m_body->verticalScrollBar()->setValue(0);
    m_detailPage->findChild<QScrollArea*>("NotificationDetailScroll")->verticalScrollBar()->setValue(0);
    m_body->setFocus(Qt::OtherFocusReason);
    emit messageActivated(id);
}
void NotificationPanel::showList()
{
    m_confirmation->hide();
    m_current.clear();
    m_stack->setCurrentWidget(m_listPage);
    refresh();
    if (m_proxy->rowCount() > 0) {
        int row=-1;
        for (int i=0;i<m_proxy->rowCount();++i)
            if (m_proxy->index(i,0).data(NotificationModel::IdRole).toString()==m_returnMessageId) { row=i; break; }
        if (row<0) row=qBound(0,m_returnRow,m_proxy->rowCount()-1);
        const auto index=m_proxy->index(row,0);
        m_list->setCurrentIndex(index);
        m_list->verticalScrollBar()->setValue(m_returnScroll);
        m_list->scrollTo(index,QAbstractItemView::EnsureVisible);
    }
    m_returnMessageId.clear();
    if(isVisible()) {
        if (m_list->isVisible() && m_proxy->rowCount()>0) m_list->setFocus(Qt::OtherFocusReason);
        else if (m_unread->isVisible()) m_unread->setFocus(Qt::OtherFocusReason);
        else m_title->setFocus(Qt::OtherFocusReason);
    }
}

void NotificationPanel::cancelClear()
{
    if (m_confirmation->isHidden()) return;
    m_confirmation->hide();
    refresh();
    if (!isVisible()) return;
    if (m_clear->isEnabled()) m_clear->setFocus(Qt::OtherFocusReason);
    else m_unread->setFocus(Qt::OtherFocusReason);
}
void NotificationPanel::hideEvent(QHideEvent* event)
{
    cancelClear();
    StyledWidget::hideEvent(event);
}
void NotificationPanel::resizeEvent(QResizeEvent* event)
{
    StyledWidget::resizeEvent(event);
    updateLayoutDirections();
}
void NotificationPanel::updateLayoutDirections()
{
    const int space=width()-layout()->contentsMargins().left()-layout()->contentsMargins().right();
    auto* tools=findChild<QHBoxLayout*>("NotificationTools");
    if (tools) tools->setDirection(m_unread->sizeHint().width()+m_markAll->sizeHint().width()+tools->spacing()>space
                                  ? QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
    auto* footer=findChild<QHBoxLayout*>("NotificationFooter");
    if (footer) footer->setDirection(m_clear->sizeHint().width()+m_count->fontMetrics().horizontalAdvance(m_count->text())+footer->spacing()>space
                                     ? QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
    if (!m_confirmation->isHidden()) {
        const int needed=m_confirmation->cancel->sizeHint().width()+m_confirmation->confirm->sizeHint().width();
        const auto margins=m_confirmation->layout()->contentsMargins();
        m_confirmation->actions->setDirection(needed+m_confirmation->actions->spacing()+margins.left()+margins.right()>space
                                             ? QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
    }
}
void NotificationPanel::keyPressEvent(QKeyEvent* event)
{
    if (!m_confirmation->isHidden()
        && (event->key()==Qt::Key_Return || event->key()==Qt::Key_Enter)) {
        event->accept();
        if (!event->isAutoRepeat()) {
            if (m_confirmation->confirm->hasFocus()) m_confirmation->confirm->click();
            else cancelClear();
        }
        return;
    }
    if (event->key()==Qt::Key_Escape) {
        if (!m_confirmation->isHidden()) cancelClear();
        else if (m_stack->currentWidget()==m_detailPage) showList();
        else emit closeRequested();
        event->accept();
        return;
    }
    StyledWidget::keyPressEvent(event);
}
}
