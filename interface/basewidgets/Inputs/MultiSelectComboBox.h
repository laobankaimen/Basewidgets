#ifndef BASEWIDGETS_MULTISELECTCOMBOBOX_H
#define BASEWIDGETS_MULTISELECTCOMBOBOX_H

#include <QAbstractButton>
#include <QHash>
#include <QPersistentModelIndex>
#include <QStringList>
#include <basewidgets/QtAdvancedUIExport.h>

class QFrame;
class QLabel;
class QListView;
class QLineEdit;
class QPushButton;
class QStandardItemModel;

namespace basewidgets {

/** 多选入口，选项以唯一文本标识；重复选项合并。
 * 内部模型、搜索框和列表由控件持有，借用指针仅在控件生命周期内有效。
 * 用户切换即时生效，关闭弹层保留选择并清除搜索。
 */
class ACSS_UI_EXPORT MultiSelectComboBox : public QAbstractButton {
    Q_OBJECT
public:
    explicit MultiSelectComboBox(QWidget* parent = nullptr);
    ~MultiSelectComboBox() override;

    void setOptions(const QStringList& options);
    QStringList options() const;
    QStringList selectedOptions() const;
    /** 恢复匹配项，包括禁用项；不受交互上限影响，实际变化才发信号。 */
    void setSelectedOptions(const QStringList& selected);
    void setJoinSelectedText(bool join, const QString& delim = ", ");
    bool joinSelectedText() const { return m_joinText; }
    QString delimiter() const { return m_delim; }
    void setShowSelectAll(bool show);
    bool showSelectAll() const { return m_showSelectAll; }
    void setSearchEnabled(bool enabled);
    bool searchEnabled() const { return m_searchEnabled; }
    void setDisabledOptions(const QStringList& options);
    void setOptionIcons(const QHash<QString, QIcon>& icons);
    void setShowOptionIcons(bool show);
    bool showOptionIcons() const { return m_showOptionIcons; }
    void setMaxSelection(int max);
    int maxSelection() const { return m_maxSelection; }
    QStandardItemModel* model() const { return m_model; }
    QListView* view() const { return m_view; }
    QLineEdit* lineEdit() const { return m_search; } ///< 独立查询编辑器。
    int count() const;
    QSize sizeHint() const override;
    QSize minimumSizeHint() const override;

public slots:
    void showPopup();
    void hidePopup();

signals:
    void selectionChanged(const QStringList& selected);
    void selectionLimitReached(int limit);

protected:
    void paintEvent(QPaintEvent*) override;
    void keyPressEvent(QKeyEvent*) override;
    void changeEvent(QEvent*) override;
    bool eventFilter(QObject*, QEvent*) override;

private:
    void updateDisplayText();
    void activateItem(int row);
    void updateSelectAllState();
    void setAllChecked(bool checked);
    void applyIconsAndDisabled();
    void filterOptions(const QString& text);
    bool canNavigate(const QModelIndex& index) const;
    void closePopup(bool restoreFocus);
    void refresh(const QStringList& before);

    QFrame* m_popup;
    QLineEdit* m_search;
    QListView* m_view;
    QStandardItemModel* m_model;
    QLabel* m_status;
    QPushButton* m_clear;
    bool m_joinText = true;
    QString m_delim = ", ";
    bool m_showSelectAll = true;
    bool m_searchEnabled = true;
    QStringList m_disabledOptions;
    QHash<QString, QIcon> m_optionIcons;
    bool m_showOptionIcons = true;
    int m_maxSelection = 0;
    QPersistentModelIndex m_pressedIndex;
};

} // namespace basewidgets
#endif
