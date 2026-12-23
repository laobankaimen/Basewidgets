#pragma once
#include <basewidgets/Inputs/ComboBox.h>
#include <QPointer>

class QCompleter;
class QLineEdit;
class QSortFilterProxyModel;

namespace basewidgets {

/** 可搜索单选下拉：编辑框输入时过滤候选项，选中后仍是一个 QComboBox。
 * 继承 ComboBox/QComboBox 的模型、currentIndex、currentData 和弹出列表接口；
 * 默认按“包含”不区分大小写过滤，只影响候选弹层，不改变模型内容。
 * 默认严格模式：Enter 优先提交高亮候选，否则按精确/前缀匹配；禁用项不可提交。
 * 不符时恢复当前选项并发 inputRejected，重名候选按模型索引区分。
 * 所有 API 在 GUI 线程调用；候选过滤使用 QCompleter，弹出列表归 completer 持有。
 */
class SearchCompletion;
class ACSS_UI_EXPORT SearchableComboBox : public ComboBox {
    Q_OBJECT
public:
    enum class FilterMode {
        Contains,   ///< 输入出现在任意位置即匹配（默认）。
        StartsWith  ///< 仅匹配从开头开始的项目。
    };

    explicit SearchableComboBox(QWidget* parent = nullptr);
    ~SearchableComboBox() override;

    /** 组件始终以可编辑形式使用；关闭再打开编辑时会重建候选过滤。 */
    void setEditable(bool editable);
    /** 沿用 QComboBox 的模型接口，同时更新候选模型/显示列。 */
    void setModel(QAbstractItemModel* model);
    void setModelColumn(int column);

    void setFilterMode(FilterMode mode);
    FilterMode filterMode() const { return m_filterMode; }
    void setCaseSensitive(bool sensitive);
    bool isCaseSensitive() const { return m_caseSensitive; }

    /** true（默认）：输入不匹配任何项目时，Enter/失焦恢复当前选项。
     * false：保留用户输入，currentIndex 不变，由业务自行处理。 */
    void setRestoreOnInvalidInput(bool enabled);
    bool restoresOnInvalidInput() const { return m_restoreOnInvalid; }

    void setClearButtonVisible(bool visible);
    bool isClearButtonVisible() const;

    void setPlaceholderText(const QString& text);
    QString placeholderText() const;

    /** 选中的值是否与当前输入一致；非严格模式下可能为 false。 */
    bool inputMatchesSelection() const;

public slots:
    /** 打开候选列表前重新绑定模型，兼容外部直接 setModel() 的用法。 */
    void showPopup() override;

signals:
    /** 严格模式下输入被恢复时发送；text 是用户原本输入的文字。 */
    void inputRejected(const QString& text);

protected:
    void focusInEvent(QFocusEvent* event) override;
    bool eventFilter(QObject* watched, QEvent* event) override;

private:
    friend class SearchCompletion;
    void ensureCompleter();
    void syncCompleterModel();
    QModelIndex completionSourceIndex(const QModelIndex& index) const;
    bool isSelectable(const QModelIndex& index) const;
    void activateIndex(const QModelIndex& index);
    /** force=true 用于显式 Enter；失焦时若焦点仍在弹层/本控件内则交给后续选择。 */
    void commitTypedText(bool force);
    void restoreSelection();

private:
    QCompleter* m_completer = nullptr;
    QSortFilterProxyModel* m_selectableModel = nullptr;
    QPointer<QLineEdit> m_edit;
    QString m_placeholder;
    FilterMode m_filterMode = FilterMode::Contains;
    bool m_caseSensitive = false;
    bool m_restoreOnInvalid = true;
    bool m_editingConnected = false;
};

} // namespace basewidgets
