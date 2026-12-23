/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */
#include <basewidgets/Views/TreeTable.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <QStandardItemModel>
#include <QAbstractProxyModel>
#include <QItemSelectionModel>
#include <QPersistentModelIndex>
#include <functional>
#include <memory>

using namespace acss;

namespace basewidgets {

class TreeSummaryProxy final : public QAbstractProxyModel {
public:
    explicit TreeSummaryProxy(QObject* parent) : QAbstractProxyModel(parent) {}

    void setSourceModel(QAbstractItemModel* source) override
    {
        if (sourceModel() == source) return;
        beginResetModel();
        if (sourceModel()) disconnect(sourceModel(), nullptr, this, nullptr);
        clearParents();
        QAbstractProxyModel::setSourceModel(source);
        if (source) {
            auto before = [this] { beginResetModel(); };
            auto after = [this] { clearParents(); endResetModel(); };
            connect(source, &QAbstractItemModel::rowsAboutToBeInserted, this, before);
            connect(source, &QAbstractItemModel::rowsInserted, this, after);
            connect(source, &QAbstractItemModel::rowsAboutToBeRemoved, this, before);
            connect(source, &QAbstractItemModel::rowsRemoved, this, after);
            connect(source, &QAbstractItemModel::rowsAboutToBeMoved, this, before);
            connect(source, &QAbstractItemModel::rowsMoved, this, after);
            connect(source, &QAbstractItemModel::columnsAboutToBeInserted, this, before);
            connect(source, &QAbstractItemModel::columnsInserted, this, after);
            connect(source, &QAbstractItemModel::columnsAboutToBeRemoved, this, before);
            connect(source, &QAbstractItemModel::columnsRemoved, this, after);
            connect(source, &QAbstractItemModel::columnsAboutToBeMoved, this, before);
            connect(source, &QAbstractItemModel::columnsMoved, this, after);
            connect(source, &QAbstractItemModel::layoutAboutToBeChanged, this, before);
            connect(source, &QAbstractItemModel::layoutChanged, this, after);
            connect(source, &QAbstractItemModel::modelAboutToBeReset, this, before);
            connect(source, &QAbstractItemModel::modelReset, this, after);
            connect(source, &QAbstractItemModel::dataChanged, this,
                    [this](const QModelIndex& first, const QModelIndex& last, const QVector<int>& roles) {
                emit dataChanged(mapFromSource(first), mapFromSource(last), roles);
                for (auto parent = first.parent(); parent.isValid(); parent = parent.parent()) {
                    if (!hasSummary(parent)) continue;
                    const auto group = mapFromSource(parent);
                    const int row = rowCount(group) - 1;
                    emit dataChanged(index(row, 0, group), index(row, columnCount(group)-1, group));
                }
            });
            connect(source, &QAbstractItemModel::headerDataChanged, this, &QAbstractItemModel::headerDataChanged);
        }
        endResetModel();
    }

    void configure(const QHash<int, TreeTable::Aggregation>& aggregations, bool enabled)
    {
        if (m_aggregations == aggregations && m_enabled == enabled) return;
        beginResetModel();
        m_aggregations = aggregations;
        m_enabled = enabled;
        endResetModel();
    }

    QModelIndex mapToSource(const QModelIndex& proxy) const override
    {
        if (!sourceModel() || !proxy.isValid() || proxy.model()!=this || isSummary(proxy)) return {};
        return sourceModel()->index(proxy.row(), proxy.column(), sourceParent(proxy));
    }
    QModelIndex mapFromSource(const QModelIndex& source) const override
    {
        if (!source.isValid() || source.model()!=sourceModel()) return {};
        return createIndex(source.row(), source.column(), parentKey(source.parent()));
    }
    QModelIndex index(int row, int column, const QModelIndex& parent = {}) const override
    {
        if (!hasIndex(row, column, parent)) return {};
        return createIndex(row, column, parentKey(mapToSource(parent)));
    }
    QModelIndex parent(const QModelIndex& child) const override
    {
        return child.isValid() ? mapFromSource(sourceParent(child)) : QModelIndex();
    }
    int rowCount(const QModelIndex& parent = {}) const override
    {
        if (!sourceModel() || (parent.isValid() && (parent.column()!=0 || isSummary(parent)))) return 0;
        const auto source = mapToSource(parent);
        return sourceModel()->rowCount(source) + (hasSummary(source) ? 1 : 0);
    }
    int columnCount(const QModelIndex& parent = {}) const override
    {
        if (!sourceModel() || isSummary(parent)) return 0;
        return sourceModel()->columnCount(mapToSource(parent));
    }
    QVariant data(const QModelIndex& proxy, int role = Qt::DisplayRole) const override
    {
        if (!sourceModel() || !proxy.isValid()) return {};
        if (!isSummary(proxy)) return sourceModel()->data(mapToSource(proxy), role);
        if (role != Qt::DisplayRole && role != Qt::AccessibleTextRole) return {};
        const auto aggregation = m_aggregations.value(proxy.column(), TreeTable::NoneR);
        if (aggregation == TreeTable::NoneR)
            return proxy.column()==0 ? QObject::tr("汇总") : QVariant();
        int count = 0;
        const double sum = aggregate(sourceParent(proxy), proxy.column(), count);
        const double value = aggregation==TreeTable::Avg ? (count ? sum/count : 0.0)
                           : aggregation==TreeTable::Count ? count : sum;
        return QStringLiteral("%1: %2").arg(label(aggregation), QString::number(value, 'f', 2));
    }
    Qt::ItemFlags flags(const QModelIndex& proxy) const override
    {
        if (!sourceModel() || !proxy.isValid()) return Qt::NoItemFlags;
        return isSummary(proxy) ? Qt::NoItemFlags : sourceModel()->flags(mapToSource(proxy));
    }
    QVariant headerData(int section, Qt::Orientation orientation, int role=Qt::DisplayRole) const override
    {
        return sourceModel() ? sourceModel()->headerData(section, orientation, role) : QVariant();
    }
    bool setData(const QModelIndex& proxy, const QVariant& value, int role=Qt::EditRole) override
    {
        const auto source = mapToSource(proxy);
        return source.isValid() && sourceModel()->setData(source, value, role);
    }
    void sort(int column, Qt::SortOrder order) override
    {
        if (sourceModel()) sourceModel()->sort(column, order);
    }

private:
    // Each proxy index stores the stable source parent. Root rows have a null key.
    QModelIndex sourceParent(const QModelIndex& index) const
    {
        auto* key = static_cast<const QPersistentModelIndex*>(index.internalPointer());
        return key ? QModelIndex(*key) : QModelIndex();
    }
    void* parentKey(const QModelIndex& parent) const
    {
        if (!parent.isValid()) return nullptr;
        auto it = m_parents.constFind(parent);
        if (it != m_parents.cend()) return it.value().get();
        auto key = std::make_shared<QPersistentModelIndex>(parent);
        m_parents.insert(parent, key);
        return key.get();
    }
    void clearParents() { m_parents.clear(); }
    bool isSummary(const QModelIndex& index) const
    {
        return index.isValid() && sourceModel() && index.row() == sourceModel()->rowCount(sourceParent(index));
    }
    bool hasSummary(const QModelIndex& parent) const
    {
        return m_enabled && !m_aggregations.isEmpty() && parent.isValid() && sourceModel()->rowCount(parent)>0;
    }
    static QString label(TreeTable::Aggregation aggregation)
    {
        switch (aggregation) {
        case TreeTable::Sum: return QObject::tr("合计");
        case TreeTable::Avg: return QObject::tr("平均");
        case TreeTable::Count: return QObject::tr("数量");
        default: return {};
        }
    }
    double aggregate(const QModelIndex& parent, int column, int& count) const
    {
        double sum = 0;
        count = 0;
        for (int row=0; row<sourceModel()->rowCount(parent); ++row) {
            const auto valueIndex = sourceModel()->index(row, column, parent);
            bool ok = false;
            double value = valueIndex.data(Qt::DisplayRole).toString().toDouble(&ok);
            if (!ok) value = valueIndex.data(Qt::EditRole).toDouble(&ok);
            if (ok) { sum += value; ++count; }
            int nested = 0;
            sum += aggregate(sourceModel()->index(row, 0, parent), column, nested);
            count += nested;
        }
        return sum;
    }
    mutable QHash<QModelIndex, std::shared_ptr<QPersistentModelIndex>> m_parents;
    QHash<int, TreeTable::Aggregation> m_aggregations;
    bool m_enabled = true;
};

TreeTable::TreeTable(QWidget* parent)
    : QTreeView(parent)
{
    setAttribute(Qt::WA_StyledBackground, true);
    setAutoFillBackground(true);
    setVirtualizationEnabled(true);
    setRootIsDecorated(true);
    setItemsExpandable(true);
    setExpandsOnDoubleClick(true);
    m_summaryProxy=new TreeSummaryProxy(this);
    connect(m_summaryProxy,&QAbstractItemModel::modelAboutToBeReset,this,&TreeTable::saveTreeState);
    QTreeView::setModel(m_summaryProxy);
    connect(m_summaryProxy,&QAbstractItemModel::modelReset,this,&TreeTable::restoreTreeState);
    setStyleManager(StyleManagerAdapter::instance());
}

TreeTable::~TreeTable() = default;

void TreeTable::setModel(QAbstractItemModel* model)
{
    if (m_sourceModel==model) return;
    m_summaryProxy->setSourceModel(model);
    m_sourceModel=model;
    updateSummaries();
}

void TreeTable::setStyleManager(acss::QtAdvancedStylesheet* manager)
{
    if (m_manager == manager) return;
    m_manager = manager;
    attachToManager();
}

void TreeTable::attachToManager()
{
    if (!m_manager) return;
    // 组件级不再连接样式变更信号；应用级统一管理
}

void TreeTable::onStylesheetChanged()
{
    // 统一在应用级进行样式更新；此处不再单独处理
}

void TreeTable::applyStylesheet()
{
    // 清空组件级样式应用，改为应用级统一管理
}

void TreeTable::setVirtualizationEnabled(bool enabled)
{
    m_virtualization = enabled;
    setUniformRowHeights(enabled);
    setAnimated(!enabled);
}

void TreeTable::setColumnAggregation(int column, Aggregation agg)
{
    if (column < 0) return;
    if (agg == NoneR) {
        m_columnAggs.remove(column);
    } else {
        m_columnAggs.insert(column, agg);
    }
    updateSummaries();
}

TreeTable::Aggregation TreeTable::columnAggregation(int column) const
{
    return m_columnAggs.value(column, NoneR);
}

void TreeTable::clearColumnAggregations()
{
    m_columnAggs.clear();
    updateSummaries();
}

void TreeTable::updateSummaries()
{
    if (m_summaryProxy) m_summaryProxy->configure(m_columnAggs,m_groupSummary);
}

void TreeTable::saveTreeState()
{
    m_expandedBeforeReset.clear();
    m_selectedBeforeReset.clear();
    m_currentBeforeReset=QPersistentModelIndex();
    auto* sourceModel=m_summaryProxy->sourceModel();
    if (!sourceModel || !selectionModel()) return;
    std::function<void(const QModelIndex&)> collect=[&](const QModelIndex& parent) {
        for (int row=0;row<sourceModel->rowCount(parent);++row) {
            const auto source=sourceModel->index(row,0,parent);
            if (isExpanded(m_summaryProxy->mapFromSource(source))) {
                m_expandedBeforeReset.append(source);
                collect(source);
            }
        }
    };
    collect({});
    for (const auto& proxy:selectionModel()->selectedIndexes())
        m_selectedBeforeReset.append(m_summaryProxy->mapToSource(proxy));
    m_currentBeforeReset=m_summaryProxy->mapToSource(currentIndex());
}

void TreeTable::restoreTreeState()
{
    const auto* sourceModel=m_summaryProxy->sourceModel();
    for (const auto& source:m_expandedBeforeReset)
        if (source.isValid() && source.model()==sourceModel) expand(m_summaryProxy->mapFromSource(source));
    if (selectionModel()) {
        QItemSelection selection;
        for (const auto& source:m_selectedBeforeReset) {
            const auto proxy=m_summaryProxy->mapFromSource(source);
            if (proxy.isValid()) selection.select(proxy,proxy);
        }
        selectionModel()->select(selection,QItemSelectionModel::ClearAndSelect);
        const auto proxy=m_summaryProxy->mapFromSource(m_currentBeforeReset);
        if (proxy.isValid()) selectionModel()->setCurrentIndex(proxy,QItemSelectionModel::NoUpdate);
    }
    m_expandedBeforeReset.clear();
    m_selectedBeforeReset.clear();
    m_currentBeforeReset=QPersistentModelIndex();
}

void TreeTable::setGroupSummaryEnabled(bool enabled)
{
    m_groupSummary = enabled;
    updateSummaries();
}

} // namespace basewidgets

