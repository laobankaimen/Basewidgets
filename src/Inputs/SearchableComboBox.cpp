#include <basewidgets/Inputs/SearchableComboBox.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Views/ListView.h>
#include <QAbstractItemView>
#include <QApplication>
#include <QCompleter>
#include <QEvent>
#include <QKeyEvent>
#include <QLineEdit>

namespace basewidgets {

SearchableComboBox::SearchableComboBox(QWidget* parent) : ComboBox(parent)
{
    setObjectName("SearchableComboBox");
    setEditable(true);
    ensureCompleter();
}

SearchableComboBox::~SearchableComboBox() = default;

void SearchableComboBox::ensureCompleter()
{
    auto* edit = qobject_cast<QLineEdit*>(lineEdit());
    if (!edit) return;
    if (m_edit != edit) {
        // setEditable(false→true) 会重建编辑框：旧连接随对象销毁，重新挂接。
        m_edit = edit;
        m_editingConnected = false;
        m_edit->installEventFilter(this);
        m_edit->setClearButtonEnabled(true);
        if (!m_placeholder.isEmpty()) m_edit->setPlaceholderText(m_placeholder);
        if (m_completer) {
            m_completer->setWidget(m_edit);
            m_edit->setCompleter(m_completer);
        }
    }
    if (!m_completer) {
        m_completer = new QCompleter(this);
        m_completer->setWidget(m_edit);
        m_edit->setCompleter(m_completer);
        m_completer->setCompletionMode(QCompleter::PopupCompletion);
        m_completer->setCompletionColumn(0);
        auto* popup = new ListView; // QCompleter 接管弹层所有权。
        popup->setObjectName("SearchableComboBoxPopup");
        popup->setEditTriggers(QAbstractItemView::NoEditTriggers);
        popup->setUniformItemSizes(true);
        m_completer->setPopup(popup);
        // activated 的索引属于 completer 模型；本控件始终把同一模型交给 completer。
        connect(m_completer, QOverload<const QModelIndex&>::of(&QCompleter::activated), this,
                [this](const QModelIndex& index) {
                    if (index.isValid() && index.model() == model())
                        setCurrentIndex(index.row());
                });
    }
    syncCompleterModel();
    if (!m_editingConnected && m_edit) {
        connect(m_edit, &QLineEdit::editingFinished, this, [this] { commitTypedText(false); });
        m_editingConnected = true;
    }
}

void SearchableComboBox::setEditable(bool editable)
{
    // 覆盖 QComboBox 的重建路径：关闭时解绑候选弹层，重新打开时立即恢复过滤。
    ComboBox::setEditable(editable);
    if (!editable) {
        m_edit = nullptr;
        m_editingConnected = false;
        if (m_completer) m_completer->setWidget(nullptr);
        return;
    }
    ensureCompleter();
}

void SearchableComboBox::syncCompleterModel()
{
    if (!m_completer) return;
    if (m_completer->model() != model()) m_completer->setModel(model());
    m_completer->setCaseSensitivity(m_caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive);
    m_completer->setFilterMode(m_filterMode == FilterMode::Contains ? Qt::MatchContains : Qt::MatchStartsWith);
}

void SearchableComboBox::showPopup()
{
    ensureCompleter();
    syncCompleterModel();
    ComboBox::showPopup();
}

void SearchableComboBox::setFilterMode(FilterMode mode)
{
    m_filterMode = mode;
    syncCompleterModel();
}

void SearchableComboBox::setCaseSensitive(bool sensitive)
{
    m_caseSensitive = sensitive;
    syncCompleterModel();
}

void SearchableComboBox::setRestoreOnInvalidInput(bool enabled)
{
    m_restoreOnInvalid = enabled;
}

void SearchableComboBox::setClearButtonVisible(bool visible)
{
    if (auto* edit = qobject_cast<QLineEdit*>(lineEdit())) edit->setClearButtonEnabled(visible);
}

bool SearchableComboBox::isClearButtonVisible() const
{
    const auto* edit = qobject_cast<const QLineEdit*>(lineEdit());
    return edit && edit->isClearButtonEnabled();
}

void SearchableComboBox::setPlaceholderText(const QString& text)
{
    m_placeholder = text;
    if (auto* edit = qobject_cast<QLineEdit*>(lineEdit())) edit->setPlaceholderText(text);
}

QString SearchableComboBox::placeholderText() const
{
    if (const auto* edit = qobject_cast<const QLineEdit*>(lineEdit())) return edit->placeholderText();
    return m_placeholder;
}

bool SearchableComboBox::inputMatchesSelection() const
{
    if (currentIndex() < 0) return currentText().isEmpty();
    return QString::compare(currentText(), itemText(currentIndex()),
                            m_caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive) == 0;
}

void SearchableComboBox::commitTypedText(bool force)
{
    if (!m_edit || !m_completer) return;
    if (!force) {
        // 失焦可能只是切换到候选弹层、下拉箭头或编辑框自身：
        // 此时不要抢先恢复文字，等用户完成选择。
        QWidget* focus = QApplication::focusWidget();
        if (QApplication::activePopupWidget()) return;
        if (focus == this || (focus && isAncestorOf(focus))) return;
    }
    const QString typed = m_edit->text();
    const Qt::MatchFlags flags = Qt::MatchExactly | Qt::MatchFixedString
        | (m_caseSensitive ? Qt::MatchCaseSensitive : Qt::MatchFlags());
    int index = findText(typed, flags);
    if (index < 0 && m_completer->popup() && m_completer->popup()->isVisible()) {
        // Enter 接受高亮的候选；按文本重新定位，避免依赖 completer 的私有完成模型。
        const QString completion = m_completer->currentCompletion();
        if (!completion.isEmpty()) index = findText(completion, flags);
    }
    if (index < 0 && !typed.isEmpty()) {
        // 没有精确匹配时接受第一个前缀匹配，符合“输入即过滤”的预期。
        const Qt::MatchFlags prefixFlags = Qt::MatchStartsWith | Qt::MatchFixedString
            | (m_caseSensitive ? Qt::MatchCaseSensitive : Qt::MatchFlags());
        index = findText(typed, prefixFlags);
    }
    if (index >= 0) {
        setCurrentIndex(index);
    } else if (m_restoreOnInvalid) {
        const QString rejected = typed;
        restoreSelection();
        if (!rejected.isEmpty() && rejected != currentText()) emit inputRejected(rejected);
    }
    if (m_completer->popup()) m_completer->popup()->hide();
}

void SearchableComboBox::restoreSelection()
{
    // currentIndex 始终是最后一次提交的选项；编辑框输入不会改变它。
    if (currentIndex() >= 0 && currentIndex() < count()) setCurrentIndex(currentIndex());
    else clearEditText();
}

bool SearchableComboBox::eventFilter(QObject* watched, QEvent* event)
{
    if (watched == m_edit) {
        switch (event->type()) {
        case QEvent::FocusIn:
            ensureCompleter();
            break;
        case QEvent::KeyPress: {
            auto* key = static_cast<QKeyEvent*>(event);
            if (key->key() == Qt::Key_Escape) {
                if (m_completer && m_completer->popup()) m_completer->popup()->hide();
                restoreSelection();
                return true;
            }
            if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
                commitTypedText(true);
                return true;
            }
            break;
        }
        default:
            break;
        }
    }
    return ComboBox::eventFilter(watched, event);
}
} // namespace basewidgets
