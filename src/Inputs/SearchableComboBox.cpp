#include <basewidgets/Inputs/SearchableComboBox.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Views/ListView.h>
#include <QAbstractItemView>
#include <QAbstractProxyModel>
#include <QSortFilterProxyModel>
#include <QApplication>
#include <QCompleter>
#include <QEvent>
#include <QKeyEvent>
#include <QLineEdit>

namespace basewidgets {

namespace {
class SelectableOptions final : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    int column=0;
    void setOptionColumn(int value) { column=value; invalidateFilter(); }
protected:
    bool filterAcceptsRow(int row,const QModelIndex& parent) const override
    {
        const auto flags=sourceModel()->index(row,column,parent).flags();
        return (flags&Qt::ItemIsEnabled) && (flags&Qt::ItemIsSelectable);
    }
};
}

class SearchCompletion final : public QCompleter {
public:
    explicit SearchCompletion(SearchableComboBox* owner) : QCompleter(owner), combo(owner) {}
protected:
    bool eventFilter(QObject* watched,QEvent* event) override
    {
        if (event->type()==QEvent::KeyPress) {
            auto* key=static_cast<QKeyEvent*>(event);
            if (key->key()==Qt::Key_Return || key->key()==Qt::Key_Enter) {
                combo->commitTypedText(true); return true;
            }
            if (key->key()==Qt::Key_Escape) {
                popup()->hide(); combo->restoreSelection(); return true;
            }
        }
        return QCompleter::eventFilter(watched,event);
    }
private:
    SearchableComboBox* combo;
};

SearchableComboBox::SearchableComboBox(QWidget* parent) : ComboBox(parent)
{
    setObjectName("SearchableComboBox");
    setEditable(true);
    setInsertPolicy(QComboBox::NoInsert);
    // 补全框可能已经接收了编辑器的 FocusOut，等实际焦点转移后再校验一次。
    connect(qApp,&QApplication::focusChanged,this,[this](QWidget* from,QWidget* to) {
        if ((from==this || from==m_edit) && to && to!=this && !isAncestorOf(to))
            commitTypedText(false);
    });
    ensureCompleter();
}

SearchableComboBox::~SearchableComboBox() = default;

void SearchableComboBox::ensureCompleter()
{
    auto* edit = qobject_cast<QLineEdit*>(lineEdit());
    if (!edit) return;
    if (m_edit != edit) {
        // setEditable(false→true) 会重建编辑框：旧连接随对象销毁，重新挂接。
        // QComboBox 的默认 editingFinished 会先按文本选中首个匹配项，跳过 flags 与重名校验。
        disconnect(edit,&QLineEdit::editingFinished,this,nullptr);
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
        m_completer = new SearchCompletion(this);
        m_selectableModel = new SelectableOptions(this);
        // Qt 5.15 在安装弹层后首次设置模型会重复连接 activated 到弹层的 hide。
        m_completer->setModel(m_selectableModel);
        m_completer->setWidget(m_edit);
        m_edit->setCompleter(m_completer);
        m_completer->setCompletionMode(QCompleter::PopupCompletion);
        m_completer->setCompletionColumn(0);
        auto* popup = new ListView; // QCompleter 接管弹层所有权。
        popup->setObjectName("SearchableComboBoxPopup");
        popup->setEditTriggers(QAbstractItemView::NoEditTriggers);
        popup->setUniformItemSizes(true);
        m_completer->setPopup(popup);
        popup->installEventFilter(this);
        // 候选索引属于补全代理，必须映射到 combo 的模型，不能按文字查找重名项。
        connect(m_completer, QOverload<const QModelIndex&>::of(&QCompleter::activated), this,
                [this](const QModelIndex& index) {
                    const auto source = completionSourceIndex(index);
                    if (!isSelectable(source)) {
                        restoreSelection();
                        return;
                    }
                    activateIndex(source);
                });
    }
    m_edit->installEventFilter(this); // Intercept commit before the completer and combo default paths.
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
    if (m_selectableModel->sourceModel()!=model()) m_selectableModel->setSourceModel(model());
    static_cast<SelectableOptions*>(m_selectableModel)->setOptionColumn(modelColumn());
    if (m_completer->model()!=m_selectableModel) m_completer->setModel(m_selectableModel);
    m_completer->setCompletionColumn(modelColumn());
    m_completer->setCaseSensitivity(m_caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive);
    m_completer->setFilterMode(m_filterMode == FilterMode::Contains ? Qt::MatchContains : Qt::MatchStartsWith);
}

void SearchableComboBox::setModel(QAbstractItemModel* source)
{
    ComboBox::setModel(source);
    ensureCompleter();
}

void SearchableComboBox::setModelColumn(int column)
{
    ComboBox::setModelColumn(column);
    syncCompleterModel();
}

void SearchableComboBox::focusInEvent(QFocusEvent* event)
{
    ensureCompleter();
    ComboBox::focusInEvent(event);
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

QModelIndex SearchableComboBox::completionSourceIndex(const QModelIndex& completion) const
{
    QModelIndex index = completion;
    while (index.isValid() && index.model() != model()) {
        const auto* proxy = qobject_cast<const QAbstractProxyModel*>(index.model());
        if (!proxy) return {};
        index = proxy->mapToSource(index);
    }
    return index;
}

bool SearchableComboBox::isSelectable(const QModelIndex& index) const
{
    return index.isValid() && index.model() == model() && index.parent() == rootModelIndex()
        && (index.flags() & Qt::ItemIsEnabled) && (index.flags() & Qt::ItemIsSelectable);
}

void SearchableComboBox::activateIndex(const QModelIndex& index)
{
    if (!isSelectable(index)) return;
    const int row = index.row();
    const QString text = itemText(row);
    const QPointer<SearchableComboBox> guard(this);
    if (m_completer->popup()) m_completer->popup()->hide();
    setCurrentIndex(row);
    if (!guard) return;
    if (currentText()!=text) setEditText(text);
    if (!guard) return;
    emit activated(row);
    if (guard) emit activated(text);
#if QT_VERSION >= QT_VERSION_CHECK(5, 14, 0)
    if (guard) emit textActivated(text);
#endif
}

void SearchableComboBox::commitTypedText(bool force)
{
    if (!m_edit || !m_completer) return;
    if (!force) {
        // 失焦可能只是切换到候选弹层、下拉箭头或编辑框自身：
        // 此时不要抢先恢复文字，等用户完成选择。
        QWidget* focus = QApplication::focusWidget();
        if (focus && m_completer->popup() && (focus==m_completer->popup() || m_completer->popup()->isAncestorOf(focus))) return;
        if (!focus && QApplication::activePopupWidget()) return;
        if (focus == this || (focus && isAncestorOf(focus))) return;
    }
    const QString typed = m_edit->text();
    const auto sensitivity = m_caseSensitive ? Qt::CaseSensitive : Qt::CaseInsensitive;
    QModelIndex selected;
    if (force && m_completer->popup() && m_completer->popup()->isVisible()) {
        selected = completionSourceIndex(m_completer->popup()->currentIndex());
        if (!isSelectable(selected)) selected = {};
    }
    // 未明确点选候选时保留同名的当前记录，再搜索其他可选项目。
    const auto current = model()->index(currentIndex(), modelColumn(), rootModelIndex());
    if (!selected.isValid() && isSelectable(current)
        && QString::compare(typed, itemText(currentIndex()), sensitivity) == 0) selected = current;
    for (int pass=0; pass<2 && !selected.isValid(); ++pass) {
        QModelIndex match;
        bool ambiguous=false, exactExists=false;
        for (int row=0; row<count(); ++row) {
            const auto candidate=model()->index(row,modelColumn(),rootModelIndex());
            const bool matches=pass==0 ? QString::compare(itemText(row),typed,sensitivity)==0
                : !typed.isEmpty() && itemText(row).startsWith(typed,sensitivity);
            if (!matches) continue;
            if (pass==0) exactExists=true;
            if (!isSelectable(candidate)) continue;
            if (match.isValid()) { ambiguous=true; break; }
            match=candidate;
        }
        if (ambiguous || (exactExists && !match.isValid())) break;
        selected=match;
    }
    if (m_completer->popup()) m_completer->popup()->hide();
    if (selected.isValid()) {
        if (!force && selected == current && typed == itemText(currentIndex())) return;
        activateIndex(selected);
    } else if (m_restoreOnInvalid) {
        const QPointer<SearchableComboBox> guard(this);
        restoreSelection();
        if (guard && typed != currentText()) emit inputRejected(typed);
    }
}

void SearchableComboBox::restoreSelection()
{
    // currentIndex 始终是最后一次提交的选项；编辑框输入不会改变它。
    if (currentIndex() >= 0 && currentIndex() < count()) setEditText(itemText(currentIndex()));
    else clearEditText();
}

bool SearchableComboBox::eventFilter(QObject* watched, QEvent* event)
{
    if (m_completer && watched == m_completer->popup() && event->type() == QEvent::KeyPress) {
        auto* key = static_cast<QKeyEvent*>(event);
        if (key->key() == Qt::Key_Tab || key->key()==Qt::Key_Backtab) {
            m_completer->popup()->hide();
            return focusNextPrevChild(key->key()==Qt::Key_Tab && !(key->modifiers() & Qt::ShiftModifier));
        }
        if (key->key() == Qt::Key_Return || key->key() == Qt::Key_Enter) {
            commitTypedText(true);
            return true;
        }
        if (key->key() == Qt::Key_Escape) {
            restoreSelection();
            m_completer->popup()->hide();
            return true;
        }
    }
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
            if (key->key()==Qt::Key_Tab || key->key()==Qt::Key_Backtab) {
                if (m_completer->popup()) m_completer->popup()->hide();
                return focusNextPrevChild(key->key()==Qt::Key_Tab && !(key->modifiers() & Qt::ShiftModifier));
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
