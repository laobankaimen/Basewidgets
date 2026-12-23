#include <basewidgets/Inputs/MultiSelectComboBox.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Views/ListView.h>
#include <basewidgets/Core/WindowPlacement.h>
#include <QStandardItemModel>
#include <QFrame>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>
#include <QKeyEvent>
#include <QKeySequence>
#include <QMouseEvent>
#include <QScreen>
#include <QStylePainter>
#include <QStyleOptionComboBox>
#include <QCoreApplication>
#include <QApplication>

namespace basewidgets {

MultiSelectComboBox::MultiSelectComboBox(QWidget* parent)
    : QAbstractButton(parent)
{
    setFocusPolicy(Qt::StrongFocus);
    setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Fixed);
    m_popup = new QFrame(this, Qt::Popup | Qt::FramelessWindowHint);
    m_popup->setFrameShape(QFrame::StyledPanel);
    auto* layout = new QVBoxLayout(m_popup);
    layout->setContentsMargins(6,6,6,6);
    m_search = new LineEdit(m_popup);
    m_search->setClearButtonEnabled(true);
    m_search->setPlaceholderText(tr("搜索…"));
    m_search->setAccessibleName(tr("搜索选项"));
    layout->addWidget(m_search);
    m_view = new ListView(m_popup);
    m_view->setEditTriggers(QAbstractItemView::NoEditTriggers);
    m_view->setTextElideMode(Qt::ElideMiddle);
    m_view->setAccessibleName(tr("可选项目"));
    m_model = new QStandardItemModel(this);
    m_view->setModel(m_model);
    layout->addWidget(m_view, 1);
    m_status = new QLabel(m_popup);
    m_status->setWordWrap(true);
    layout->addWidget(m_status);
    m_clear = new QPushButton(tr("取消可选项勾选"), m_popup);
    layout->addWidget(m_clear);
    for (auto* widget : {static_cast<QWidget*>(m_popup), static_cast<QWidget*>(m_search), static_cast<QWidget*>(m_view), m_view->viewport(), static_cast<QWidget*>(m_clear)})
        widget->installEventFilter(this);
    connect(m_search, &QLineEdit::textChanged, this, &MultiSelectComboBox::filterOptions);
    connect(m_clear, &QPushButton::clicked, this, [this] {
        const auto before = selectedOptions();
        setAllChecked(false);
        refresh(before);
    });
    connect(this, &QAbstractButton::clicked, this, &MultiSelectComboBox::showPopup);
    setOptions({});
}
MultiSelectComboBox::~MultiSelectComboBox() = default;

int MultiSelectComboBox::count() const { return m_model->rowCount(); }
void MultiSelectComboBox::setOptions(const QStringList& options)
{
    const auto before = selectedOptions();
    m_model->clear();
    if (m_showSelectAll) {
        auto* all = new QStandardItem(tr("全选"));
        all->setCheckable(true);
        all->setEditable(false);
        m_model->appendRow(all);
    }
    QStringList unique = options;
    unique.removeDuplicates();
    for (const auto& text : unique) {
        auto* item = new QStandardItem(text);
        item->setCheckable(true);
        item->setEditable(false);
        item->setToolTip(text);
        m_model->appendRow(item);
    }
    applyIconsAndDisabled();
    refresh(before);
}
QStringList MultiSelectComboBox::options() const
{
    QStringList out;
    for (int row = m_showSelectAll ? 1 : 0; row < count(); ++row) out << m_model->item(row)->text();
    return out;
}
QStringList MultiSelectComboBox::selectedOptions() const
{
    QStringList out;
    for (int row = m_showSelectAll ? 1 : 0; row < count(); ++row)
        if (m_model->item(row)->checkState() == Qt::Checked) out << m_model->item(row)->text();
    return out;
}
void MultiSelectComboBox::setSelectedOptions(const QStringList& selected)
{
    const auto before = selectedOptions();
    for (int row = m_showSelectAll ? 1 : 0; row < count(); ++row) {
        auto* item = m_model->item(row);
        item->setCheckState(selected.contains(item->text()) ? Qt::Checked : Qt::Unchecked);
    }
    refresh(before);
}
void MultiSelectComboBox::setJoinSelectedText(bool join, const QString& delimiter)
{
    m_joinText = join;
    m_delim = delimiter.isEmpty() ? QStringLiteral(", ") : delimiter;
    updateDisplayText();
}
void MultiSelectComboBox::setShowSelectAll(bool show)
{
    if (m_showSelectAll == show) return;
    m_showSelectAll = show;
    if (show) {
        auto* all = new QStandardItem(tr("全选"));
        all->setCheckable(true);
        all->setEditable(false);
        m_model->insertRow(0, all);
    } else m_model->removeRow(0);
    filterOptions(m_search->text());
}
void MultiSelectComboBox::updateSelectAllState()
{
    int checked = 0, unchecked = 0, visible = 0;
    for (int row = m_showSelectAll ? 1 : 0; row < count(); ++row) {
        if (!m_view->isRowHidden(row)) ++visible;
        auto* item = m_model->item(row);
        if (!item->isEnabled()) continue;
        if (item->checkState() == Qt::Checked) ++checked;
        else ++unchecked;
    }
    const int remaining = m_maxSelection ? qMax(0, m_maxSelection-selectedOptions().size()) : unchecked;
    if (m_showSelectAll && count()) {
        auto* all = m_model->item(0);
        all->setCheckState(checked ? (unchecked ? Qt::PartiallyChecked : Qt::Checked) : Qt::Unchecked);
        all->setEnabled(checked+unchecked>0 && unchecked<=remaining);
    }
    const bool global = m_showSelectAll && m_search->text().isEmpty();
    m_clear->setVisible(global);
    m_clear->setEnabled(checked>0);
    QString message;
    if (options().isEmpty()) message = tr("暂无选项");
    else if (!visible) message = tr("无匹配，请清除搜索");
    else if (m_maxSelection) message = tr("剩余可选 %1 项").arg(remaining);
    m_status->setText(message);
    m_status->setVisible(!message.isEmpty());
}
void MultiSelectComboBox::refresh(const QStringList& before)
{
    updateSelectAllState();
    updateDisplayText();
    const auto after = selectedOptions();
    if (before != after) emit selectionChanged(after);
}
void MultiSelectComboBox::activateItem(int row)
{
    const auto index = m_model->index(row,0);
    if (!canNavigate(index)) return;
    const auto before = selectedOptions();
    auto* item = m_model->item(row);
    if (m_showSelectAll && row==0) {
        setAllChecked(item->checkState()!=Qt::Checked);
    } else if (item->checkState()==Qt::Checked) item->setCheckState(Qt::Unchecked);
    else {
        if (m_maxSelection && before.size()>=m_maxSelection) {
            emit selectionLimitReached(m_maxSelection);
            return;
        }
        item->setCheckState(Qt::Checked);
    }
    refresh(before);
}
void MultiSelectComboBox::setAllChecked(bool checked)
{
    for (int row = m_showSelectAll ? 1 : 0; row < count(); ++row)
        if (m_model->item(row)->isEnabled()) m_model->item(row)->setCheckState(checked ? Qt::Checked : Qt::Unchecked);
}
void MultiSelectComboBox::updateDisplayText()
{
    const auto selected = selectedOptions();
    const QString full = selected.join(m_delim);
    const QString summary = selected.isEmpty() ? tr("未选择") : !m_joinText ? tr("已选择 %1 项").arg(selected.size())
        : selected.size()==1 ? selected.first() : tr("%1 +%2").arg(selected.first()).arg(selected.size()-1);
    setText(summary);
    setShortcut(QKeySequence());
    setAccessibleName(selected.isEmpty()?summary:full);
    setToolTip(selected.isEmpty() ? summary : full);
    setAccessibleDescription(toolTip());
    update();
}
void MultiSelectComboBox::applyIconsAndDisabled()
{
    for (int row = m_showSelectAll ? 1 : 0; row < count(); ++row) {
        auto* item = m_model->item(row);
        item->setIcon(m_showOptionIcons ? m_optionIcons.value(item->text()) : QIcon());
        item->setEnabled(!m_disabledOptions.contains(item->text()));
    }
    filterOptions(m_search->text());
}
bool MultiSelectComboBox::canNavigate(const QModelIndex& index) const
{
    return index.isValid() && !m_view->isRowHidden(index.row()) && (index.flags() & Qt::ItemIsEnabled);
}
void MultiSelectComboBox::filterOptions(const QString& text)
{
    for (int row=0; row<count(); ++row) {
        const bool visible = m_showSelectAll && row==0 ? text.isEmpty() : m_model->item(row)->text().contains(text, Qt::CaseInsensitive);
        m_view->setRowHidden(row, !visible);
    }
    updateSelectAllState();
    if (canNavigate(m_view->currentIndex()) && !(m_showSelectAll && m_view->currentIndex().row()==0)) return;
    QModelIndex next;
    for (int row=m_showSelectAll?1:0; row<count(); ++row) {
        const auto index=m_model->index(row,0);
        if (canNavigate(index)) { next=index; break; }
    }
    m_view->setCurrentIndex(next);
}
void MultiSelectComboBox::setSearchEnabled(bool enabled)
{
    m_searchEnabled=enabled;
    m_search->setVisible(enabled);
    if (!enabled) {
        m_search->clear();
        if (m_popup->isVisible()) m_view->setFocus();
    }
}
void MultiSelectComboBox::setDisabledOptions(const QStringList& options) { m_disabledOptions=options; applyIconsAndDisabled(); }
void MultiSelectComboBox::setOptionIcons(const QHash<QString,QIcon>& icons) { m_optionIcons=icons; applyIconsAndDisabled(); }
void MultiSelectComboBox::setShowOptionIcons(bool show) { m_showOptionIcons=show; applyIconsAndDisabled(); }
void MultiSelectComboBox::setMaxSelection(int max) { m_maxSelection=qMax(0,max); updateSelectAllState(); }

QSize MultiSelectComboBox::minimumSizeHint() const
{
    QStyleOptionComboBox option;
    option.initFrom(this);
    return style()->sizeFromContents(QStyle::CT_ComboBox, &option, QSize(60,fontMetrics().height()), this);
}
QSize MultiSelectComboBox::sizeHint() const { return minimumSizeHint().expandedTo(QSize(180,0)); }
void MultiSelectComboBox::paintEvent(QPaintEvent*)
{
    QStyleOptionComboBox option;
    option.initFrom(this);
    option.editable=false;
    option.subControls=QStyle::SC_All;
    if (isDown() || m_popup->isVisible()) option.state |= QStyle::State_Sunken;
    const auto content=style()->subControlRect(QStyle::CC_ComboBox,&option,QStyle::SC_ComboBoxEditField,this);
    option.currentText=fontMetrics().elidedText(text(),Qt::ElideMiddle,content.width());
    QStylePainter painter(this);
    painter.drawComplexControl(QStyle::CC_ComboBox,option);
    painter.drawControl(QStyle::CE_ComboBoxLabel,option);
}
void MultiSelectComboBox::showPopup()
{
    if (m_popup->isVisible() || !isEnabled()) return;
    setDown(false);
    m_search->clear();
    m_search->setVisible(m_searchEnabled);
    filterOptions(QString());
    const auto* screen=WindowPlacement::screenFor(this);
    const QRect area=screen?screen->availableGeometry():QRect(mapToGlobal(QPoint()),QSize(480,360));
    const QSize size(qMin(area.width(),qMax(width(),240)),qMin(area.height(),320));
    const QPoint below=mapToGlobal(QPoint(0,height()));
    int y=below.y();
    if (y+size.height()>area.bottom()+1) y=mapToGlobal(QPoint()).y()-size.height();
    m_popup->resize(size);
    m_popup->move(qBound(area.left(),below.x(),area.right()-size.width()+1),qBound(area.top(),y,area.bottom()-size.height()+1));
    m_popup->show();
    (m_searchEnabled?static_cast<QWidget*>(m_search):static_cast<QWidget*>(m_view))->setFocus(Qt::PopupFocusReason);
    update();
}
void MultiSelectComboBox::closePopup(bool restoreFocus)
{
    m_popup->hide();
    if (restoreFocus && isVisible()) setFocus(Qt::PopupFocusReason);
}
void MultiSelectComboBox::hidePopup() { closePopup(true); }
void MultiSelectComboBox::keyPressEvent(QKeyEvent* event)
{
    if (event->key()==Qt::Key_Space || (event->key()==Qt::Key_Down && event->modifiers()&Qt::AltModifier)) {
        if (!event->isAutoRepeat()) showPopup();
        event->accept(); return;
    }
    if (m_searchEnabled && !event->text().isEmpty() && event->text().at(0).isPrint()
        && !(event->modifiers()&(Qt::ControlModifier|Qt::AltModifier|Qt::MetaModifier))) {
        showPopup(); m_search->insert(event->text()); event->accept(); return;
    }
    QAbstractButton::keyPressEvent(event);
}
void MultiSelectComboBox::changeEvent(QEvent* event)
{
    QAbstractButton::changeEvent(event);
    if (event->type()==QEvent::EnabledChange && !isEnabled()) closePopup(false);
    if (event->type()==QEvent::LanguageChange) {
        m_search->setPlaceholderText(tr("搜索…"));
        m_search->setAccessibleName(tr("搜索选项"));
        m_view->setAccessibleName(tr("可选项目"));
        m_clear->setText(tr("取消可选项勾选"));
        if (m_showSelectAll && count()) m_model->item(0)->setText(tr("全选"));
        updateSelectAllState(); updateDisplayText();
    }
}
bool MultiSelectComboBox::eventFilter(QObject* object, QEvent* event)
{
    if (object==m_popup && event->type()==QEvent::Hide) {
        m_pressedIndex=QPersistentModelIndex();
        m_search->clear(); setDown(false); update();
    }
    if (object==m_popup && event->type()==QEvent::MouseButtonPress) {
        auto* mouse=static_cast<QMouseEvent*>(event);
        if (!m_popup->rect().contains(mouse->pos())) {
            if (rect().contains(mapFromGlobal(mouse->globalPos()))) m_popup->setAttribute(Qt::WA_NoMouseReplay);
            closePopup(false); return true;
        }
    }
    if (event->type()==QEvent::KeyPress) {
        auto* key=static_cast<QKeyEvent*>(event);
        if (key->key()==Qt::Key_Escape || key->key()==Qt::Key_Return || key->key()==Qt::Key_Enter) {
            if (object!=m_clear || key->key()==Qt::Key_Escape) { closePopup(true); return true; }
        }
        if (key->key()==Qt::Key_Tab || key->key()==Qt::Key_Backtab) {
            const bool forward=key->key()==Qt::Key_Tab && !(key->modifiers()&Qt::ShiftModifier);
            if (forward && object==m_search) m_view->setFocus(Qt::TabFocusReason);
            else if (forward && object==m_view && m_clear->isVisible() && m_clear->isEnabled()) m_clear->setFocus(Qt::TabFocusReason);
            else if (!forward && object==m_clear) m_view->setFocus(Qt::BacktabFocusReason);
            else if (!forward && object==m_view && m_search->isVisible()) m_search->setFocus(Qt::BacktabFocusReason);
            else { closePopup(true); focusNextPrevChild(forward); }
            return true;
        }
        if (object==m_search && (key->key()==Qt::Key_Down || key->key()==Qt::Key_Up)) {
            m_view->setFocus(); return true;
        }
        if ((object==m_view || object==m_view->viewport()) && key->key()==Qt::Key_Space) {
            if (!key->isAutoRepeat()) activateItem(m_view->currentIndex().row());
            return true;
        }
    }
    if (object==m_view->viewport() && (event->type()==QEvent::MouseButtonPress || event->type()==QEvent::MouseButtonRelease || event->type()==QEvent::MouseButtonDblClick)) {
        auto* mouse=static_cast<QMouseEvent*>(event);
        if (mouse->button()==Qt::LeftButton) {
            const auto index=m_view->indexAt(mouse->pos());
            if (event->type()==QEvent::MouseButtonRelease) {
                const bool activate=index==m_pressedIndex && canNavigate(index);
                m_pressedIndex=QPersistentModelIndex();
                if (activate) activateItem(index.row());
            } else if (canNavigate(index)) {
                m_pressedIndex=index; m_view->setCurrentIndex(index); m_view->setFocus();
            }
            return true;
        }
    }
    return QAbstractButton::eventFilter(object,event);
}
} // namespace basewidgets
