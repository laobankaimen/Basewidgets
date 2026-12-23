/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */
#ifndef BASEWIDGETS_TREETABLE_H
#define BASEWIDGETS_TREETABLE_H

#include <QTreeView>
#include <QStandardItemModel>
#include <QStandardItem>
#include <QPointer>
#include <QItemSelectionModel>
#include <QPersistentModelIndex>
#include <basewidgets/Styles/QtAdvancedStylesheet.h>
#include <basewidgets/QtAdvancedUIExport.h>

namespace basewidgets {

class TreeSummaryProxy;

class ACSS_UI_EXPORT TreeTable : public QTreeView
{
    Q_OBJECT
public:
    enum Aggregation { NoneR, Sum, Avg, Count };

    explicit TreeTable(QWidget* parent = nullptr);
    ~TreeTable() override;
    // 借用源模型；model() 返回视图代理，业务索引须通过代理映射。
    void setModel(QAbstractItemModel* model) override;
    QAbstractItemModel* sourceModel() const { return m_sourceModel; }

    void setStyleManager(acss::QtAdvancedStylesheet* manager);
    acss::QtAdvancedStylesheet* styleManager() const { return m_manager; }

    // 虚拟化（性能优化）：统一行高、禁用动画
    void setVirtualizationEnabled(bool enabled);
    bool virtualizationEnabled() const { return m_virtualization; }

    // 列汇总策略：为不同列设置聚合类型
    void setColumnAggregation(int column, Aggregation agg);
    Aggregation columnAggregation(int column) const;
    void clearColumnAggregations();

    // 分组汇总行：在每个父节点末尾新增独立“汇总”子行
    void setGroupSummaryEnabled(bool enabled);
    bool groupSummaryEnabled() const { return m_groupSummary; }
    void updateSummaries();

protected:
    void applyStylesheet();

private:
    void attachToManager();
    void saveTreeState();
    void restoreTreeState();

private slots:
    void onStylesheetChanged();

private:
    acss::QtAdvancedStylesheet* m_manager = nullptr;
    QPointer<QAbstractItemModel> m_sourceModel;
    TreeSummaryProxy* m_summaryProxy = nullptr;
    QList<QPersistentModelIndex> m_expandedBeforeReset;
    QList<QPersistentModelIndex> m_selectedBeforeReset;
    QPersistentModelIndex m_currentBeforeReset;
    bool m_virtualization = true;
    bool m_groupSummary = true;
    QHash<int, Aggregation> m_columnAggs;
};

} // namespace basewidgets

#endif // BASEWIDGETS_TREETABLE_H

