#include <basewidgets/Containers/NotificationPanel.h>
#include <basewidgets/Inputs/CheckBox.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Views/ListView.h>
#include <basewidgets/Inputs/PlainTextEdit.h>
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
#include <QEvent>
#include <QMenu>
#include <QMessageBox>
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
            value=QFontMetrics(font).elidedText(value,Qt::ElideRight,qMax(1,width-QFontMetrics(font).horizontalAdvance(ellipsis)))+ellipsis;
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
        p->drawText(QRect(content.left(),content.top(),content.width(),line+2),align,p->fontMetrics().elidedText(index.data(NotificationModel::TitleRole).toString(),Qt::ElideRight,content.width()));
        p->setFont(option.font); p->setPen(enabled?t->textSecondary():t->textDisabled());
        const auto lines=previewLines(index.data(NotificationModel::BodyRole).toString(),option.font,content.width(),option.direction);
        int y=content.top()+line+3;
        for (const auto& text:lines) {
            p->drawText(QRect(content.left(),y,content.width(),line),align,text);
            y+=line;
        }
        NotificationMessage message; message.tone=tone; message.timestamp=index.data(NotificationModel::TimestampRole).toDateTime();
        const QString footer=(unread?tr("未读"):tr("已读"))+" · "+notificationSummary(message,QLocale());
        p->drawText(QRect(content.left(),y+3,content.width(),line),align,option.fontMetrics.elidedText(footer,Qt::ElideRight,content.width()));
        p->setPen(t->borderLight()); p->drawLine(option.rect.bottomLeft(),option.rect.bottomRight());
        if(option.state&QStyle::State_HasFocus) { p->setPen(QPen(t->primary(),1,Qt::DashLine)); p->setBrush(Qt::NoBrush); p->drawRect(option.rect.adjusted(2,2,-3,-3)); }
        p->restore();
    }
};
QLabel* textLabel(QWidget* parent) { auto* label=new QLabel(parent); label->setTextFormat(Qt::PlainText); label->setWordWrap(true); label->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred); return label; }
}
NotificationPanel::NotificationPanel(QWidget* parent) : StyledWidget(parent)
{
    auto* layout=new QVBoxLayout(this); layout->setContentsMargins(12,12,12,12); layout->setSpacing(10);
    m_title=textLabel(this); QFont bold=m_title->font(); bold.setBold(true); m_title->setFont(bold); m_title->setText(tr("消息中心")); layout->addWidget(m_title);
    auto* tools=new QHBoxLayout; tools->setObjectName("NotificationTools"); m_unread=new CheckBox(tr("仅未读"),this); m_unread->setObjectName("NotificationUnreadOnly");
    m_markAll=new PushButton(tr("全部已读"),this); m_markAll->setObjectName("NotificationMarkAll"); m_markAll->setAppearance(ButtonAppearance::Subtle);
    tools->addWidget(m_unread,1); tools->addWidget(m_markAll); layout->addLayout(tools);
    m_stack=new QStackedWidget(this); m_stack->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Ignored); layout->addWidget(m_stack,1);
    m_listPage=new QWidget(m_stack); auto* listLayout=new QVBoxLayout(m_listPage); listLayout->setContentsMargins(0,0,0,0);
    m_list=new ListView(m_listPage); m_list->setObjectName("NotificationList"); m_list->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_list->setFrameShape(QFrame::NoFrame); m_list->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff); m_list->setUniformItemSizes(false); m_list->setResizeMode(QListView::Adjust); m_list->setMouseTracking(true); m_list->setSelectionMode(QAbstractItemView::SingleSelection);
    m_list->setItemDelegate(new MessageDelegate(m_list)); m_list->setAccessibleName(tr("消息列表")); listLayout->addWidget(m_list);
    m_empty=textLabel(m_listPage); m_empty->setAlignment(Qt::AlignCenter); listLayout->addWidget(m_empty,1); m_stack->addWidget(m_listPage);
    m_detailPage=new QWidget(m_stack); auto* detail=new QVBoxLayout(m_detailPage); detail->setContentsMargins(0,0,0,0);
    auto* back=new PushButton(tr("返回消息列表"),m_detailPage); back->setObjectName("NotificationBack"); back->setAppearance(ButtonAppearance::Subtle); detail->addWidget(back,0,Qt::AlignLeading);
    auto* detailScroll=new QScrollArea(m_detailPage); detailScroll->setObjectName("NotificationDetailScroll");
    detailScroll->setFrameShape(QFrame::NoFrame); detailScroll->setWidgetResizable(true);
    auto* detailContent=new QWidget(detailScroll); auto* detailContentLayout=new QVBoxLayout(detailContent);
    detailContentLayout->setContentsMargins(0,0,0,0); detailContentLayout->setSpacing(8);
    m_detailTitle=textLabel(detailContent); m_detailTitle->setFont(bold); detailContentLayout->addWidget(m_detailTitle);
    m_time=textLabel(detailContent); m_time->setObjectName("NotificationSummary"); detailContentLayout->addWidget(m_time);
    m_body=new PlainTextEdit(detailContent); m_body->setObjectName("NotificationBody"); m_body->setReadOnly(true); m_body->setFrameShape(QFrame::NoFrame); m_body->setAccessibleName(tr("消息正文")); m_body->setMinimumHeight(140); detailContentLayout->addWidget(m_body,1);
    m_action=new PushButton(detailContent); m_action->setObjectName("NotificationAction"); m_action->setAppearance(ButtonAppearance::Primary); detailContentLayout->addWidget(m_action,0,Qt::AlignLeading);
    detailScroll->setWidget(detailContent); detail->addWidget(detailScroll,1); m_stack->addWidget(m_detailPage);
    auto* footer=new QHBoxLayout; footer->setObjectName("NotificationFooter"); m_count=textLabel(this); footer->addWidget(m_count,1);
    m_clear=new PushButton(tr("清空"),this); m_clear->setObjectName("NotificationClear"); m_clear->setAppearance(ButtonAppearance::Subtle); footer->addWidget(m_clear); layout->addLayout(footer);
    setFocusProxy(m_list); m_proxy=new UnreadProxy(this); m_proxy->setFilterRole(NotificationModel::ReadRole); m_list->setModel(m_proxy); m_owned=new NotificationModel(this);
    connect(m_unread,&QCheckBox::toggled,this,[this](bool enabled) { static_cast<UnreadProxy*>(m_proxy)->setUnreadOnly(enabled); refresh(); });
    connect(m_markAll,&QPushButton::clicked,this,[this] { if(m_model)m_model->markAllRead(); });
    auto* clearMenu = new QMenu(m_clear);
    m_clearAllAction = clearMenu->addAction(QString());
    m_clear->setMenu(clearMenu);
    connect(m_clearAllAction,&QAction::triggered,this,[this] {
        if (!m_model || m_stack->currentWidget() != m_listPage || m_model->rowCount() == 0) return;
        const QPointer<NotificationPanel> self(this);
        const QPointer<NotificationModel> model(m_model);
        QStringList ids;
        for (int row = 0; row < model->rowCount(); ++row) ids.append(model->messageAt(row).id);
        const int count = ids.size();
        const QString question = tr("确定清空全部 %1 条消息吗？").arg(count);
        if (QMessageBox::question(this,tr("清空消息"),question,
                                  QMessageBox::Yes|QMessageBox::No,QMessageBox::No) != QMessageBox::Yes) return;
        if (!self || !model || m_model != model || model->rowCount() != count) return;
        for (int row = 0; row < count; ++row)
            if (model->messageAt(row).id != ids.at(row)) return;
        model->clear();
    });
    auto activate=[this](const QModelIndex& index) { openMessage(index.data(NotificationModel::IdRole).toString()); };
    connect(qApp,&QApplication::focusChanged,this,[detailScroll,detailContent](QWidget*,QWidget* now) {
        if (now && detailContent->isAncestorOf(now)) detailScroll->ensureWidgetVisible(now);
    });
    connect(m_list,&QListView::clicked,this,activate); connect(m_list,&QListView::activated,this,activate);
    connect(back,&QPushButton::clicked,this,&NotificationPanel::showList);
    connect(m_action,&QPushButton::clicked,this,[this] { const QString id=m_current; if(!id.isEmpty())emit actionRequested(id); });
    connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,this,[this] { m_list->viewport()->update(); update(); }); setModel(m_owned);
}
void NotificationPanel::changeEvent(QEvent* event)
{
    StyledWidget::changeEvent(event);
    if (event->type()==QEvent::FontChange && m_body) m_body->setMinimumHeight(qMax(140, m_body->fontMetrics().lineSpacing()*4+12));
    if (event->type() != QEvent::LanguageChange) return;
    if (!m_customTitle) m_title->setText(tr("消息中心"));
    m_unread->setText(tr("仅未读"));
    m_markAll->setText(tr("全部已读"));
    if (auto* back = m_detailPage->findChild<QPushButton*>("NotificationBack"))
        back->setText(tr("返回消息列表"));
    m_clear->setText(tr("清空"));
    m_list->setAccessibleName(tr("消息列表"));
    m_body->setAccessibleName(tr("消息正文"));
    refresh();
}
NotificationModel* NotificationPanel::model() const { return m_model; }
void NotificationPanel::setModel(NotificationModel* model)
{
    if(!model)model=m_owned; if(m_model==model)return;
    if(m_model)disconnect(m_model,nullptr,this,nullptr); m_model=model; m_proxy->setSourceModel(model); m_current.clear(); m_returnMessageId.clear(); m_returnRow=-1; m_returnScroll=0; m_stack->setCurrentWidget(m_listPage);
    connect(model,&QAbstractItemModel::dataChanged,this,[this] { refresh(); });
    connect(model,&QAbstractItemModel::rowsInserted,this,[this] { refresh(); });
    connect(model,&QAbstractItemModel::rowsRemoved,this,[this] { refresh(); });
    connect(model,&QAbstractItemModel::modelReset,this,[this] { refresh(); });
    if(model!=m_owned)connect(model,&QObject::destroyed,this,[this] { m_model=nullptr; setModel(m_owned); }); refresh();
}
void NotificationPanel::setTitle(const QString& title) { m_customTitle=true; m_title->setText(title); }
void NotificationPanel::setUnreadOnly(bool enabled) { m_unread->setChecked(enabled); }
bool NotificationPanel::unreadOnly() const { return m_unread->isChecked(); }
void NotificationPanel::refresh()
{
    if(!m_model)return;
    const int unread=m_model->unreadCount(); m_count->setText(tr("%1 条消息 · %2 条未读").arg(m_model->rowCount()).arg(unread));
    const bool listing = m_stack->currentWidget()==m_listPage;
    const bool listHadFocus = m_list->hasFocus();
    m_title->setVisible(listing);
    m_unread->setVisible(listing);
    m_count->setVisible(listing);
    m_markAll->setVisible(listing);
    m_markAll->setEnabled(unread>0); m_clear->setEnabled(m_model->rowCount()>0);
    m_clear->setVisible(listing);
    if (m_clearAllAction) m_clearAllAction->setText(tr("清空全部 %1 条消息…").arg(m_model->rowCount()));
    const bool empty=m_proxy->rowCount()==0; m_empty->setText(unreadOnly()?tr("暂无未读消息"):tr("暂无消息")); m_empty->setVisible(empty); m_list->setVisible(!empty);
    setFocusProxy(listing ? (empty ? static_cast<QWidget*>(m_unread) : static_cast<QWidget*>(m_list)) : static_cast<QWidget*>(m_body));
    if (listing && empty && listHadFocus) m_unread->setFocus(Qt::OtherFocusReason);
    if(!m_current.isEmpty()) {
        const auto item=m_model->message(m_current); if(item.id.isEmpty()) { showList(); return; }
        m_detailTitle->setText(item.title); m_time->setText(notificationSummary(item,QLocale())); m_time->setVisible(true);
        if(m_body->toPlainText()!=item.body)m_body->setPlainText(item.body);
        m_action->setText(item.actionText); m_action->setVisible(!item.actionText.isEmpty());
    }
}
void NotificationPanel::openMessage(const QString& id)
{
    if(!m_model||id.isEmpty()||m_model->message(id).id.isEmpty()||m_current==id)return;
    int sourceRow=-1;
    for (int i=0;i<m_model->rowCount();++i)
        if (m_model->index(i,0).data(NotificationModel::IdRole).toString()==id) { sourceRow=i; break; }
    const QModelIndex proxyIndex=sourceRow>=0?m_proxy->mapFromSource(m_model->index(sourceRow,0)):QModelIndex();
    m_returnMessageId=id;
    m_returnRow=proxyIndex.isValid()?proxyIndex.row():qMax(0,m_list->currentIndex().row());
    m_returnScroll=m_list->verticalScrollBar()->value();
    m_current=id; const QPointer<NotificationPanel> self(this); m_model->markRead(id); if(!self)return;
    if(m_current!=id||!m_model||m_model->message(id).id.isEmpty())return;
    m_stack->setCurrentWidget(m_detailPage); refresh(); m_body->setFocus(Qt::OtherFocusReason); emit messageActivated(id);
}
void NotificationPanel::showList()
{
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

void NotificationPanel::resizeEvent(QResizeEvent* event)
{
    StyledWidget::resizeEvent(event);
    auto* tools=findChild<QHBoxLayout*>("NotificationTools");
    if (tools) tools->setDirection(m_unread->sizeHint().width()+m_markAll->sizeHint().width()+36>width()
                                  ? QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
    auto* footer=findChild<QHBoxLayout*>("NotificationFooter");
    if (footer) footer->setDirection(m_clear->sizeHint().width()+m_count->fontMetrics().horizontalAdvance(m_count->text())+36>width()
                                     ? QBoxLayout::TopToBottom:QBoxLayout::LeftToRight);
}
void NotificationPanel::keyPressEvent(QKeyEvent* event)
{
    if (event->key()==Qt::Key_Escape) {
        if (m_stack->currentWidget()==m_detailPage) showList();
        else emit closeRequested();
        event->accept();
        return;
    }
    StyledWidget::keyPressEvent(event);
}
}
