#include "TableFilterProxy_p.h"
#include "CsvText_p.h"
/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */
#include <basewidgets/Views/AdvancedTable.h>
#include "TableRowChecks_p.h"
#include "TableColumnMenu_p.h"

#include <QScrollBar>
#include <QScopedValueRollback>
#include <QEvent>
#include <QStyle>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Inputs/ComboBox.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/ToolButton.h>
#include <basewidgets/Views/Pagination.h>
#include <basewidgets/Views/TableView.h>
#include <basewidgets/Dialogs/DialogUtils.h>

#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSortFilterProxyModel>
#include <QRegularExpression>
#include <QMenu>
#include <QAction>
#include <QSaveFile>
#include <QTextStream>
#include <QClipboard>
#include <QApplication>
#include <QTimer>
#include <QSignalBlocker>
#include <QSet>
#include <algorithm>
#include <functional>
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
#include <QRegExp>
#endif
#if QT_VERSION >= QT_VERSION_CHECK(6, 0, 0)
#include <QStringConverter>
#endif

namespace basewidgets {

AdvancedTable::AdvancedTable(QWidget* parent)
    : StyledWidget(parent)
{
    initUi();
    bindSignals();
}

AdvancedTable::AdvancedTable(acss::QtAdvancedStylesheet* manager, QWidget* parent)
    : StyledWidget(manager, parent)
{
    initUi();
    bindSignals();
}

AdvancedTable::~AdvancedTable()
{
    // Views and proxies are children: disconnect our callbacks before QObject tears them down.
    for (const auto& connection : m_sourceConnections) disconnect(connection);
    disconnect(m_paged, nullptr, this, nullptr);
}

void AdvancedTable::setSourceModel(QAbstractItemModel* source)
{
    if (source == m_source) return;
    // Reject our own model chain (including indirect cycles).
    for (auto* model=source; model;) {
        if (model==m_sortFilter || model==m_paged) return;
        auto* proxy=qobject_cast<QAbstractProxyModel*>(model);
        model=proxy ? proxy->sourceModel() : nullptr;
    }
    for (const auto& connection : m_sourceConnections) disconnect(connection);
    invalidateColumnActions(true);
    const bool hadPins=!m_topPins.isEmpty() || !m_bottomPins.isEmpty();
    m_sourceConnections.clear(); m_topPins.clear(); m_bottomPins.clear();
    clearCheckedRows();
    m_paged->setPinnedIndexes({},{});
    m_source = source;
    m_sortFilter->setSourceModel(source);
    if (source) {
        auto invalidate=[this] { invalidateColumnActions(true); };
        auto refreshRows=[this] {
            const int count=m_topPins.size()+m_bottomPins.size();
            const auto top=pinnedSourceRows(PinPosition::Top), bottom=pinnedSourceRows(PinPosition::Bottom);
            if (count!=top.size()+bottom.size()) commitPins(top,bottom);
            refreshCheckedRows();
        };
        auto resetRows=[this] {
            const bool changed=!m_topPins.isEmpty() || !m_bottomPins.isEmpty();
            m_topPins.clear(); m_bottomPins.clear();
            invalidateColumnActions(true);
            refreshCheckedRows();
            scheduleColumnRefresh();
            if (changed) emit pinnedRowsChanged();
        };
        auto beforeColumns=[this,invalidate](const QModelIndex& parent) {
            if (parent.isValid()) return;
            m_previousFilterColumn=m_sortFilter->filterKeyColumn();
            invalidate();
        };
        auto refreshColumns=[this,refreshRows](const std::function<int(int)>& map) {
            const int draft=qMax(-1,m_columnCombo->currentIndex()-1);
            const int column=map(m_previousFilterColumn);
            const bool removed=(column<0 && m_previousFilterColumn>=0) || (draft>=0 && map(draft)<0);
            rebuildColumnUi();
            {
                const QSignalBlocker block(m_columnCombo);
                m_columnCombo->setCurrentIndex(removed ? 0 : map(draft)+1);
            }
            if (removed) setFilterText({});
            else m_sortFilter->setFilterKeyColumn(column);
            refreshRows();
            m_paged->setPinnedIndexes(pinnedSourceRows(PinPosition::Top),pinnedSourceRows(PinPosition::Bottom));
            updatePageInfo();
        };
        m_sourceConnections << connect(source,&QAbstractItemModel::rowsInserted,this,refreshRows)
            << connect(source,&QAbstractItemModel::rowsRemoved,this,refreshRows)
            << connect(source,&QAbstractItemModel::layoutChanged,this,refreshRows)
            << connect(source,&QAbstractItemModel::rowsMoved,this,refreshRows)
            << connect(source,&QAbstractItemModel::columnsAboutToBeInserted,this,beforeColumns)
            << connect(source,&QAbstractItemModel::columnsAboutToBeRemoved,this,[this,beforeColumns](const QModelIndex& parent,int first,int last) {
                beforeColumns(parent);
                if (parent.isValid()) return;
                // 删除作为记录锚点的列前，先把持久索引移到仍然存在的列。
                const int keep=first>0 ? 0 : last+1;
                if (keep>=m_source->columnCount()) return;
                for (auto* rows:{&m_topPins,&m_bottomPins,&m_checkedRows})
                    for (auto& row:*rows) if (row.isValid()) row=row.sibling(row.row(),keep);
            })
            << connect(source,&QAbstractItemModel::columnsAboutToBeMoved,this,beforeColumns)
            << connect(source,&QAbstractItemModel::modelAboutToBeReset,this,invalidate)
            << connect(source,&QAbstractItemModel::columnsInserted,this,[refreshColumns](const QModelIndex& parent,int first,int last) {
                if (!parent.isValid()) refreshColumns([=](int c) { return c<first ? c : c+last-first+1; });
            })
            << connect(source,&QAbstractItemModel::columnsRemoved,this,[refreshColumns](const QModelIndex& parent,int first,int last) {
                if (!parent.isValid()) refreshColumns([=](int c) { return c<first ? c : c<=last ? -1 : c-(last-first+1); });
            })
            << connect(source,&QAbstractItemModel::columnsMoved,this,[refreshColumns](const QModelIndex& parent,int first,int last,const QModelIndex& to,int dest) {
                if (parent.isValid() || to.isValid()) return;
                refreshColumns([=](int c) {
                    const int count=last-first+1;
                    if (c>=first && c<=last) return dest+(c-first)-(dest>last ? count : 0);
                    if (c>=dest && c<first) return c+count;
                    if (c>last && c<dest) return c-count;
                    return c;
                });
            })
            << connect(source,&QAbstractItemModel::headerDataChanged,this,[this](Qt::Orientation orientation) {
                if (orientation==Qt::Horizontal) scheduleColumnRefresh();
            })
            << connect(source,&QAbstractItemModel::modelReset,this,resetRows)
            << connect(source,&QObject::destroyed,this,resetRows);
    }
    rebuildColumnUi(); updatePageInfo(); refreshCheckedRows(); if (hadPins) emit pinnedRowsChanged();
}

void AdvancedTable::scheduleColumnRefresh()
{
    if (m_columnRefreshPending) return;
    m_columnRefreshPending=true;
    QTimer::singleShot(0,this,[this] { m_columnRefreshPending=false; rebuildColumnUi(); updatePageInfo(); });
}

QAbstractItemModel* AdvancedTable::sourceModel() const
{
    return m_source;
}

void AdvancedTable::invalidateColumnActions(bool structureChanged)
{
    // Logical column numbers cease to identify the original fields after a schema change.
    if (m_columnsMenu->contextMenu) m_columnsMenu->contextMenu->close();
    m_columnsMenu->contextMenu=nullptr;
    m_columnsMenu->close();
    if (structureChanged) {
        setStretchColumn(-1);
        // Release only menu-owned hiding while the old logical indexes are still valid.
        const auto hidden=m_columnsMenu->userHiddenColumns;
        for (int c:hidden) setColumnVisibleFromMenu(c,true);
        m_columnsMenu->userHiddenColumns.clear();
    }
    const auto actions=m_columnsMenu->actions();
    for (auto* action:actions) {
        action->disconnect(this);
        action->setEnabled(false);
        m_columnsMenu->removeAction(action);
        action->deleteLater();
    }
}

bool AdvancedTable::setStretchColumn(int column)
{
    return static_cast<RowCheckTableView*>(m_tableView)->setStretchColumn(column);
}

int AdvancedTable::stretchColumn() const
{
    return static_cast<RowCheckTableView*>(m_tableView)->stretchColumn();
}

bool RowCheckTableView::setStretchColumn(int column)
{
    auto* h=horizontalHeader();
    if (column < -1 || column >= h->count()) return false;
    if (column==m_stretchColumn) return true;
    if (m_stretchColumn>=0 && m_stretchColumn<h->count())
        h->setSectionResizeMode(m_stretchColumn,m_previousMode);
    m_stretchColumn=column;
    h->setStretchLastSection(column<0);
    if (column<0) {
        m_widths.clear();
        return true;
    }
    m_previousMode=h->sectionResizeMode(column);
    h->setSectionResizeMode(column,QHeaderView::Stretch);
    fitColumns();
    return true;
}

void RowCheckTableView::fitColumns(bool measure)
{
    auto* h=horizontalHeader();
    if (m_fitting || m_stretchColumn<0 || m_stretchColumn>=h->count()) return;
    QScopedValueRollback<bool> guard(m_fitting,true);
    m_widths.resize(h->count());
    // 仅在启用、字体或列信息变化时重新测量。缩放窗口不重新遍历模型。
    const int precision=h->resizeContentsPrecision();
    if (measure) h->setResizeContentsPrecision(32);
    QVector<int> flexible;
    int spare=viewport()->width();
    for (int c=0;c<h->count();++c) {
        if (h->isSectionHidden(c)) continue;
        auto& width=m_widths[c];
        const int current=h->sectionSize(c);
        if (c!=m_stretchColumn && (h->sectionResizeMode(c)!=QHeaderView::Interactive
            || (width.applied && width.applied!=current))) {
            // 保留应用设置的固定宽度和用户拖动过的列。
            spare-=current;
            continue;
        }
        if (measure || !width.measured)
            width.measured=qMax(h->sectionSizeHint(c),sizeHintForColumn(c));
        spare-=width.measured;
        if (c==m_stretchColumn) width.applied=0;
        else flexible.append(c);
    }
    if (measure) h->setResizeContentsPrecision(precision);
    // 先留出内容宽度，拉伸列分两份余量，其他自动列各分一份。
    const int shares=flexible.size()+(h->isSectionHidden(m_stretchColumn) ? 0 : 2);
    const int extra=qMax(0,spare)/qMax(1,shares);
    for (int c : flexible) {
        auto& width=m_widths[c];
        width.applied=qBound(h->minimumSectionSize(),width.measured+extra,h->maximumSectionSize());
        if (h->sectionSize(c)!=width.applied) h->resizeSection(c,width.applied);
    }
}

bool AdvancedTable::setColumnVisibleFromMenu(int column,bool visible)
{
    auto* header=m_tableView->horizontalHeader();
    if (!m_source || column<0 || column>=header->count()) return false;
    if (visible && !m_columnsMenu->userHiddenColumns.contains(column)) return false;
    if (!visible && (header->isSectionHidden(column) || header->count()-header->hiddenSectionCount()<=1)) return false;
    if (visible) m_columnsMenu->userHiddenColumns.remove(column);
    else m_columnsMenu->userHiddenColumns.insert(column);
    m_tableView->setColumnHidden(column,!visible);
    static_cast<RowCheckTableView*>(m_tableView)->fitColumns();
    return true;
}

void AdvancedTable::updateColumnActions()
{
    auto* header=m_tableView->horizontalHeader();
    const bool canHide=header->count()-header->hiddenSectionCount()>1;
    for (auto* action:m_columnsMenu->actions()) {
        const int c=action->data().toInt();
        if (c<0) { action->setEnabled(!m_columnsMenu->userHiddenColumns.isEmpty()); continue; }
        const bool hidden=header->isSectionHidden(c);
        if (!hidden) m_columnsMenu->userHiddenColumns.remove(c);
        action->setChecked(!hidden);
        action->setEnabled(hidden ? m_columnsMenu->userHiddenColumns.contains(c) : canHide);
    }
    if (m_columnsMenu->contextMenu) {
        auto* hide=m_columnsMenu->contextMenu->findChild<QAction*>("hideColumn");
        if (hide) hide->setEnabled(canHide && hide->data().toInt()>=0 && !header->isSectionHidden(hide->data().toInt()));
    }
}

void AdvancedTable::rebuildColumnUi()
{
    invalidateColumnActions(false);
    const int oldColumn=qMax(-1,m_columnCombo->currentIndex()-1);
    const int appliedColumn=m_sortFilter->filterKeyColumn();
    const auto headers=currentHeaderLabels();
    for (int c=0;c<headers.size();++c) {
        auto* action=m_columnsMenu->addAction(headers[c]);
        action->setData(c); action->setCheckable(true);
        connect(action,&QAction::triggered,this,[this,c](bool checked) {
            setColumnVisibleFromMenu(c,checked);
            updateColumnActions();
        });
    }
    if (!headers.isEmpty()) {
        auto* restore=m_columnsMenu->addAction(tr("恢复显示已隐藏的列"));
        restore->setObjectName("restoreColumns"); restore->setData(-1);
        connect(restore,&QAction::triggered,this,[this] {
            const auto columns=m_columnsMenu->userHiddenColumns;
            for (int c:columns) setColumnVisibleFromMenu(c,true);
            updateColumnActions();
        });
    }
    updateColumnActions();
    const QSignalBlocker block(m_columnCombo);
    m_columnCombo->clear(); m_columnCombo->addItem(tr("全部列")); m_columnCombo->addItems(headers);
    const int column=oldColumn>=headers.size() ? -1 : oldColumn;
    m_columnCombo->setCurrentIndex(column+1);
    if (appliedColumn>=headers.size())m_sortFilter->setFilterKeyColumn(-1);
    static_cast<RowCheckTableView*>(m_tableView)->fitColumns();
}

void AdvancedTable::updatePageInfo()
{
    const bool paginated=m_paged->paginationEnabled();
    updateFilterStatus();
    // 只有多页时才显示“x/y 页”；空结果或单页保留简洁的总条数摘要。
    const bool multiPage = paginated && m_paged->pageCount() > 1;
    const QString summary = m_pagination->config().detailed && !m_paged->pinnedRowCount()
        ? tr("共 %1 条记录").arg(m_paged->totalRows())
        : multiPage
        ? tr("%1 条 · 固定 %2 · %3/%4 页")
              .arg(m_paged->totalRows()).arg(m_paged->pinnedRowCount())
              .arg(m_paged->currentPage()+1).arg(m_paged->pageCount())
        : tr("共 %1 条 · 固定 %2 条").arg(m_paged->totalRows()).arg(m_paged->pinnedRowCount());
    const QString tooltip = tr("当前显示 %1 条，含 %2 条固定记录；每页普通记录数 %3。")
        .arg(m_paged->rowCount()).arg(m_paged->pinnedRowCount()).arg(m_paged->pageSize());
    const QSignalBlocker block(m_pagination);
    m_pagination->setPageCount(paginated ? m_paged->pageCount() : 0);
    m_pagination->setCurrentPage(m_paged->currentPage());
    m_pagination->setPageSize(m_paged->pageSize());
    m_pagination->setSummaryText(summary);
    // 窄表格只保留总条数，完整信息仍在摘要 tooltip 中。
    m_pagination->setCompactSummaryText(tr("%1 条").arg(m_paged->totalRows()));
    m_pagination->setSummaryToolTip(tooltip);
}

void AdvancedTable::updateFilterStatus()
{
    QString status;
    if (m_filterPending) status=tr("筛选等待应用，按回车立即应用。表格仍显示上次筛选结果。");
    else if (!m_filterError.isEmpty()) status=tr("筛选无效：%1。表格仍显示上次筛选结果。").arg(m_filterError);
    else if (!m_source || m_source->rowCount()==0) status=tr("暂无数据");
    else if (m_sortFilter->rowCount()==0) status=tr("无匹配记录");
    m_filterLabel->setText(m_filterPending ? tr("待应用") : tr("过滤："));
    m_filterLabel->setToolTip(m_filterPending ? status : QString());
    m_filterStatus->setText(m_filterPending ? QString() : status);
    m_filterStatus->setVisible(!m_filterPending && !status.isEmpty());
    m_filterEdit->setAccessibleDescription(status);
    m_filterEdit->setToolTip(status);
    m_exportBtn->setEnabled(!m_filterPending && m_filterError.isEmpty() && m_source && m_source->columnCount()>0);
}

void AdvancedTable::changeEvent(QEvent* event)
{
    StyledWidget::changeEvent(event);
    if (m_tableView && stretchColumn()>=0 && (event->type()==QEvent::FontChange || event->type()==QEvent::StyleChange))
        QTimer::singleShot(0,this,[this] { static_cast<RowCheckTableView*>(m_tableView)->fitColumns(); });
    if (event->type()!=QEvent::LanguageChange || !m_filterStatus) return;
    m_filterLabel->setText(tr("过滤："));
    m_filterEdit->setPlaceholderText(tr("输入关键字，支持任意列匹配"));
    m_filterEdit->setAccessibleName(tr("过滤"));
    m_columnLabel->setText(tr("列："));
    m_columnCombo->setAccessibleName(tr("过滤列"));
    m_columnsBtn->setText(tr("列可见性"));
    m_exportBtn->setText(tr("导出CSV"));
    // Column visibility states follow the source and view when labels change.
    rebuildColumnUi();
    updatePageInfo();
}

void AdvancedTable::applyFilter()
{
    m_filterTimer->stop();
    m_filterPending=true;
    auto options=m_filterRe.patternOptions();
    options.setFlag(QRegularExpression::CaseInsensitiveOption,m_filterCs==Qt::CaseInsensitive);
    const QString text=m_filterEdit->text();
    const QRegularExpression candidate(m_filterMode==FilterMode::RegularExpression?text:QRegularExpression::escape(text),options);
    if (!candidate.isValid()) {
        m_filterPending=false; m_filterError=candidate.errorString(); updateFilterStatus(); emit filterRejected(candidate.errorString()); return;
    }
    m_filterRe=candidate; m_filterError.clear();
    m_sortFilter->setFilterKeyColumn(qMax(-1,m_columnCombo->currentIndex()-1));
    static_cast<TableFilterProxy*>(m_sortFilter)->setExpression(candidate);
    m_filterPending=m_filterTimer->isActive();
    updateFilterStatus();
    emit filterChanged(text,m_sortFilter->filterKeyColumn());
}

QStringList AdvancedTable::currentHeaderLabels() const
{
    QStringList headers;
    if (!m_source) return headers;
    for (int c = 0; c < m_source->columnCount(); ++c) {
        QString h = m_source->headerData(c, Qt::Horizontal, Qt::DisplayRole).toString();
        if (h.isEmpty()) h = tr("列%1").arg(c + 1);
        headers << h;
    }
    return headers;
}

void AdvancedTable::setPageSize(int size)
{
    if (size<=0) return;
    if (m_paged) m_paged->setPageSize(size);
    if (m_pagination) m_pagination->setPageSize(size);
}

int AdvancedTable::pageSize() const
{
    return m_paged ? m_paged->pageSize() : 0;
}

void AdvancedTable::setPageSizeOptions(const QStringList& sizes)
{
    QList<int> valid;
    for (const auto& text : sizes) {
        bool ok=false; const int size=text.toInt(&ok);
        if (ok && size>0 && !valid.contains(size)) valid.append(size);
    }
    if (!m_pagination || valid.isEmpty()) return;
    m_pagination->setPageSizeOptions(valid);
    if (m_paged) m_pagination->setPageSize(m_paged->pageSize());
}

void AdvancedTable::setFilterText(const QString& text)
{
    if (m_filterTimer) m_filterTimer->stop();
    if (m_filterEdit) { const QSignalBlocker block(m_filterEdit); m_filterEdit->setText(text); }
    applyFilter();
}

void AdvancedTable::setFilterColumn(int column)
{
    if (column < -1 || (column >= 0 && (!m_source || column >= m_source->columnCount()))) return;
    // 筛选表达式和筛选列一同应用；非法输入不会改变生效范围。
    int comboIndex = column + 1; // -1 => 0
    if (comboIndex >= 0 && comboIndex < m_columnCombo->count()) {
        if (m_columnCombo->currentIndex()!=comboIndex)m_columnCombo->setCurrentIndex(comboIndex);
        else if (m_filterPending || !m_filterError.isEmpty())applyFilter();
    }
}

bool AdvancedTable::exportCsvToFile(const QString& filePath, bool includeHeader) const
{
    CsvExportOptions opt;
    opt.filePath = filePath;
    opt.includeHeader = includeHeader;
    opt.delimiter = m_exportDelimiter;
    return exportCsv(opt);
}

void AdvancedTable::applyStylesheet()
{
    // AdvancedTable 自身不强制覆盖样式；保持与 StyledWidget 一致
}

QHeaderView* AdvancedTable::header() const
{
    return m_tableView ? m_tableView->horizontalHeader() : nullptr;
}

void AdvancedTable::setFilterCaseSensitivity(Qt::CaseSensitivity cs)
{
    m_filterCs = cs;
    applyFilter();
}

Qt::CaseSensitivity AdvancedTable::filterCaseSensitivity() const
{
    return m_filterCs;
}

#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
void AdvancedTable::setFilterRegExp(const QRegExp& exp)
{
    // Keep Qt 5's QRegExp dialect (including wildcard/fixed-string modes) at this legacy entry point.
    if(!exp.isValid()) { m_filterTimer->stop(); m_filterPending=false; m_filterError=exp.errorString(); updateFilterStatus(); emit filterRejected(m_filterError); return; }
    m_filterMode=exp.patternSyntax()==QRegExp::FixedString?FilterMode::Literal:FilterMode::RegularExpression;
    m_filterCs=exp.caseSensitivity(); m_filterTimer->stop();
    { const QSignalBlocker block(m_filterEdit); m_filterEdit->setText(exp.pattern()); }
    m_filterPending=true; m_filterError.clear();
    m_sortFilter->setFilterKeyColumn(qMax(-1,m_columnCombo->currentIndex()-1));
    static_cast<TableFilterProxy*>(m_sortFilter)->useLegacyFilter();
    m_sortFilter->setFilterRegExp(exp);
    QString pattern=exp.pattern();
    if(exp.patternSyntax()==QRegExp::FixedString)pattern=QRegularExpression::escape(pattern);
    else if(exp.patternSyntax()==QRegExp::Wildcard || exp.patternSyntax()==QRegExp::WildcardUnix)
    {
        // Qt 5.11 has no wildcardToRegularExpression. This representation is only
        // for the public getter; filtering above retains QRegExp's exact dialect.
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
        pattern=QRegularExpression::wildcardToRegularExpression(pattern);
#else
        QString converted;
        for(QChar c:pattern)converted+=c=='*'?QString(".*"):c=='?'?QString("."):QRegularExpression::escape(QString(c));
        pattern=QString("\\A(?:%1)\\z").arg(converted);
#endif
    }
    m_filterRe=QRegularExpression(pattern,m_filterCs==Qt::CaseInsensitive?QRegularExpression::CaseInsensitiveOption:QRegularExpression::NoPatternOption);
    m_filterPending=m_filterTimer->isActive();
    updateFilterStatus();
    emit filterChanged(exp.pattern(),m_sortFilter->filterKeyColumn());
}
#endif

void AdvancedTable::setFilterMode(FilterMode mode)
{
    if (m_filterMode == mode) return;
    m_filterMode = mode;
    applyFilter();
}

AdvancedTable::FilterMode AdvancedTable::filterMode() const
{
    return m_filterMode;
}

void AdvancedTable::setFilterRegularExpression(const QRegularExpression& re)
{
    if (!re.isValid()) { m_filterTimer->stop(); m_filterPending=false; m_filterError=re.errorString(); updateFilterStatus(); emit filterRejected(m_filterError); return; }
    m_filterMode = FilterMode::RegularExpression; m_filterRe = re;
    m_filterCs=re.patternOptions().testFlag(QRegularExpression::CaseInsensitiveOption)?Qt::CaseInsensitive:Qt::CaseSensitive;
    m_filterTimer->stop();
    { const QSignalBlocker block(m_filterEdit); m_filterEdit->setText(re.pattern()); }
    m_filterPending=true; m_filterError.clear();
    m_sortFilter->setFilterKeyColumn(qMax(-1,m_columnCombo->currentIndex()-1));
    static_cast<TableFilterProxy*>(m_sortFilter)->setExpression(re);
    m_filterPending=m_filterTimer->isActive();
    updateFilterStatus();
    emit filterChanged(re.pattern(),m_sortFilter->filterKeyColumn());
}

QRegularExpression AdvancedTable::filterRegularExpression() const
{
    return m_filterRe;
}

void AdvancedTable::setPaginationConfig(const PaginationConfig& cfg)
{
    Pagination::Config config;
    config.windowSize = qBound(3, cfg.windowSize, 31);
    config.sideCount = qBound(1, cfg.sideCount, 10);
    config.detailed=cfg.detailed;
    m_pagination->setConfig(config);
    updatePageInfo();
}

AdvancedTable::PaginationConfig AdvancedTable::paginationConfig() const
{
    const Pagination::Config config = m_pagination->config();
    return PaginationConfig{config.windowSize, config.sideCount, config.detailed};
}

bool AdvancedTable::exportCsv(const CsvExportOptions& options, QString* error) const
{
    if (m_filterPending || !m_filterError.isEmpty()) {
        if (error) *error=tr("请先应用有效筛选");
        return false;
    }
    if (options.filePath.isEmpty()) {
        if (error) *error = tr("文件路径为空");
        return false;
    }

    if (!m_source || m_sortFilter->sourceModel()!=m_source || m_paged->sourceModel()!=m_sortFilter) {
        if (error) *error = tr("模型未初始化");
        return false;
    }

    QList<int> cols = options.columns;
    const int colCount = m_sortFilter->columnCount();
    if (cols.isEmpty()) {
        cols.reserve(colCount);
        for (int c = 0; c < colCount; ++c) cols.append(c);
    } else {
        cols.erase(std::remove_if(cols.begin(), cols.end(), [colCount](int c){ return c < 0 || c >= colCount; }), cols.end());
    }

    if (cols.isEmpty()) {
        if (error) *error=tr("没有可导出的列");
        return false;
    }

    QSaveFile f(options.filePath);
    if (!f.open(QIODevice::WriteOnly | QIODevice::Text)) {
        if (error) *error = tr("文件不可写");
        return false;
    }

    if (options.includeUtf8Bom) {
        f.write("\xEF\xBB\xBF", 3);
    }

    QTextStream ts(&f);
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    ts.setCodec("UTF-8");
#else
    ts.setEncoding(QStringConverter::Utf8);
#endif

    const QString delimiter = options.delimiter.isEmpty() ? m_exportDelimiter : options.delimiter;

    if (options.includeHeader) {
        const QStringList headers = currentHeaderLabels();
        for (int i = 0; i < cols.size(); ++i) {
            const int c = cols[i];
            const QString h = (c >= 0 && c < headers.size()) ? headers[c] : QString();
            ts << escapeCsvField(h, delimiter);
            if (i + 1 < cols.size()) ts << delimiter;
        }
        ts << "\n";
    }

    auto finish = [&]() {
        ts.flush();
        if (ts.status()!=QTextStream::Ok || !f.commit()) {
            if (error) *error=f.errorString(); return false;
        }
        return true;
    };
    auto writeRow = [&](int r, const std::function<QVariant(int,int)>& cell){
        for (int i = 0; i < cols.size(); ++i) {
            const int c = cols[i];
            const QString v = cell(r, c).toString();
            ts << escapeCsvField(v, delimiter);
            if (i + 1 < cols.size()) ts << delimiter;
        }
        ts << "\n";
    };

    if (options.scope == ExportScope::Selection) {
        const auto rows = m_tableView && m_tableView->selectionModel()
                              ? m_tableView->selectionModel()->selectedIndexes()
                              : QModelIndexList();
        QList<int> rowNums;
        rowNums.reserve(rows.size());
        for (const auto& idx : rows) rowNums.append(idx.row());
        std::sort(rowNums.begin(), rowNums.end());
        rowNums.erase(std::unique(rowNums.begin(), rowNums.end()), rowNums.end());

        for (int r : rowNums) {
            writeRow(r, [&](int rr, int cc){
                return m_paged->data(m_paged->index(rr, cc), Qt::DisplayRole);
            });
        }
        return finish();
    }

    if (options.scope == ExportScope::CurrentPage) {
        const int rows = m_paged->rowCount();
        for (int r = 0; r < rows; ++r) {
            writeRow(r, [&](int rr, int cc){
                return m_paged->data(m_paged->index(rr, cc), Qt::DisplayRole);
            });
        }
        return finish();
    }

    const int rows = m_sortFilter->rowCount();
    for (int r = 0; r < rows; ++r) {
        writeRow(r, [&](int rr, int cc){
            return m_sortFilter->data(m_sortFilter->index(rr, cc), Qt::DisplayRole);
        });
    }
    return finish();
}

void AdvancedTable::setRowCheckBoxesVisible(bool visible)
{
    m_rowChecksVisible=visible;
    static_cast<RowCheckTableView*>(m_tableView)->setChecksVisible(visible);
}
QModelIndexList AdvancedTable::checkedSourceRows() const
{
    QModelIndexList result;
    for(const auto& index:m_checkedRows)if(index.isValid() && index.model()==m_source)
        result.append(index.sibling(index.row(),0));
    std::sort(result.begin(),result.end(),[](const QModelIndex& a,const QModelIndex& b) { return a.row()<b.row(); });
    return result;
}
bool AdvancedTable::isRowChecked(const QModelIndex& source) const
{
    if(!source.isValid() || source.model()!=m_source || source.parent().isValid())return false;
    // Compare record identity, not its current page/row position. QVector avoids hashing
    // persistent indexes whose row/hash changes after source insertions or sorting.
    for(const auto& index:m_checkedRows)if(index.isValid() && index.row()==source.row())return true;
    return false;
}
bool AdvancedTable::isRowCheckable(const QModelIndex& source) const
{
    if(!source.isValid() || source.model()!=m_source || source.parent().isValid())return false;
    const auto flags=source.sibling(source.row(),0).flags();
    return flags.testFlag(Qt::ItemIsEnabled) && flags.testFlag(Qt::ItemIsSelectable);
}
bool AdvancedTable::setRowChecked(const QModelIndex& source,bool checked)
{
    if(!source.isValid() || source.model()!=m_source || source.parent().isValid() || (checked && !isRowCheckable(source)))return false;
    if(isRowChecked(source)==checked)return true;
    if(checked)m_checkedRows.append(source.sibling(source.row(),0));
    else m_checkedRows.erase(std::remove_if(m_checkedRows.begin(),m_checkedRows.end(),[&](const QPersistentModelIndex& index) {
        return index.isValid() && index.row()==source.row();
    }),m_checkedRows.end());
    refreshCheckedRows(); emit checkedRowsChanged(); return true;
}
Qt::CheckState AdvancedTable::currentPageCheckState() const
{
    QSet<int> checked;
    for(const auto& index:m_checkedRows)if(index.isValid())checked.insert(index.row());
    int count=0,total=0;
    for(int row=0;row<m_paged->rowCount();++row) {
        const auto source=mapToSource(m_paged->index(row,0));
        if(!isRowCheckable(source))continue;
        ++total; if(checked.contains(source.row()))++count;
    }
    return count==0?Qt::Unchecked:count==total?Qt::Checked:Qt::PartiallyChecked;
}
void AdvancedTable::setCurrentPageChecked(bool checked)
{
    QSet<int> existing,targets;
    for(const auto& index:m_checkedRows)if(index.isValid())existing.insert(index.row());
    bool changed=false;
    for(int row=0;row<m_paged->rowCount();++row) {
        const auto source=mapToSource(m_paged->index(row,0));
        if(!isRowCheckable(source))continue;
        if(checked && !existing.contains(source.row())) {
            m_checkedRows.append(source); existing.insert(source.row()); changed=true;
        } else if(!checked && existing.contains(source.row())) { targets.insert(source.row()); changed=true; }
    }
    if(!checked)m_checkedRows.erase(std::remove_if(m_checkedRows.begin(),m_checkedRows.end(),[&](const QPersistentModelIndex& index) {
        return index.isValid() && targets.contains(index.row());
    }),m_checkedRows.end());
    refreshCheckedRows(); if(changed)emit checkedRowsChanged();
}
void AdvancedTable::clearCheckedRows()
{
    const bool changed=!m_checkedRows.isEmpty(); m_checkedRows.clear(); refreshCheckedRows();
    if(changed)emit checkedRowsChanged();
}
void AdvancedTable::refreshCheckedRows()
{
    const int before=m_checkedRows.size();
    m_checkedRows.erase(std::remove_if(m_checkedRows.begin(),m_checkedRows.end(),[this](const QPersistentModelIndex& index) {
        return !index.isValid() || index.model()!=m_source;
    }),m_checkedRows.end());
    auto* view=static_cast<RowCheckTableView*>(m_tableView);
    bool any=false;
    for(int row=0;row<m_paged->rowCount();++row)if(isRowCheckable(mapToSource(m_paged->index(row,0)))) { any=true; break; }
    { const QSignalBlocker block(view->allCheck);
      view->allCheck->setCheckState(currentPageCheckState()); view->allCheck->setEnabled(any); }
    view->refreshChecks();
    if(before!=m_checkedRows.size())emit checkedRowsChanged();
}

void AdvancedTable::setSelectionMode(QAbstractItemView::SelectionMode mode)
{
    if (m_tableView) m_tableView->setSelectionMode(mode);
}

void AdvancedTable::setSelectionBehavior(QAbstractItemView::SelectionBehavior behavior)
{
    if (m_tableView) m_tableView->setSelectionBehavior(behavior);
}

void AdvancedTable::setEditTriggers(QAbstractItemView::EditTriggers triggers)
{
    if (m_tableView) m_tableView->setEditTriggers(triggers);
}


void AdvancedTable::setExportDelimiter(const QString& delim)
{
    m_exportDelimiter = delim.isEmpty() ? "," : delim;
}

QString AdvancedTable::exportDelimiter() const
{
    return m_exportDelimiter;
}

void AdvancedTable::setTopBarVisible(bool visible)
{
    if (m_topBar) m_topBar->setVisible(visible);
}

void AdvancedTable::setExportButtonVisible(bool visible)
{
    if (m_exportBtn) m_exportBtn->setVisible(visible);
}

void AdvancedTable::setColumnVisibilityMenuVisible(bool visible)
{
    if (m_columnsBtn) m_columnsBtn->setVisible(visible);
}

void AdvancedTable::setFilterControlVisible(bool visible)
{
    if (m_filterLabel) m_filterLabel->setVisible(visible);
    if (m_filterEdit) m_filterEdit->setVisible(visible);
}

void AdvancedTable::setColumnSelectorVisible(bool visible)
{
    if (m_columnLabel) m_columnLabel->setVisible(visible);
    if (m_columnCombo) m_columnCombo->setVisible(visible);
}

void AdvancedTable::setPageSizeSelectorVisible(bool visible)
{
    if (m_pagination) m_pagination->setPageSizeVisible(visible);
}

void AdvancedTable::setJumpControlVisible(bool visible)
{
    if (m_pagination) m_pagination->setJumpVisible(visible);
}

void AdvancedTable::setPaginationBarVisible(bool visible)
{
    if (m_bottomBar) m_bottomBar->setVisible(visible);
}


void AdvancedTable::setPresentationMode(PresentationMode mode)
{
    m_mode=mode;
    const bool paginated=mode==PresentationMode::Paged;
    m_paged->setPaginationEnabled(paginated);
    m_topBar->setVisible(mode!=PresentationMode::Basic);
    m_bottomBar->setVisible(mode!=PresentationMode::Basic);
    m_pagination->setFirstLastVisible(paginated);
    setPageSizeSelectorVisible(paginated); setJumpControlVisible(paginated);
    updatePageInfo();
}
void AdvancedTable::setSortingEnabled(bool enabled)
{
    m_tableView->setSortingEnabled(enabled);
    if(!enabled)m_sortFilter->sort(-1); // Restore source order; fixed rows retain their explicit positions.
}
void AdvancedTable::setSortRole(int role) { m_sortFilter->setSortRole(role); }
QModelIndex AdvancedTable::mapToSource(const QModelIndex& index) const
{
    return index.isValid() && index.model()==m_paged ? m_sortFilter->mapToSource(m_paged->mapToSource(index)) : QModelIndex();
}
QModelIndex AdvancedTable::mapFromSource(const QModelIndex& index) const
{
    return index.isValid() && index.model()==m_source ? m_paged->mapFromSource(m_sortFilter->mapFromSource(index)) : QModelIndex();
}
QModelIndexList AdvancedTable::selectedSourceIndexes() const
{
    QModelIndexList result;
    if (m_tableView->selectionModel()) for (const auto& index:m_tableView->selectionModel()->selectedIndexes()) {
        const auto source=mapToSource(index); if (source.isValid()) result.append(source);
    }
    return result;
}
QModelIndexList AdvancedTable::selectedSourceRows() const
{
    QModelIndexList result; QSet<int> seen;
    auto indexes=m_tableView->selectionModel()->selectedIndexes();
    std::sort(indexes.begin(),indexes.end(),[](const QModelIndex& a,const QModelIndex& b) { return a.row()<b.row(); });
    for (const auto& index:indexes) if (!seen.contains(index.row())) {
        seen.insert(index.row()); const auto source=mapToSource(index.sibling(index.row(),0));
        if (source.isValid()) result.append(source);
    }
    return result;
}
QModelIndexList AdvancedTable::pinnedSourceRows(PinPosition position) const
{
    QModelIndexList result;
    for (const auto& pin:position==PinPosition::Top?m_topPins:m_bottomPins) if (pin.isValid()) result.append(pin.sibling(pin.row(),0));
    return result;
}
bool AdvancedTable::commitPins(const QModelIndexList& top,const QModelIndexList& bottom)
{
    if (top.size()==m_topPins.size() && bottom.size()==m_bottomPins.size()
        && top==pinnedSourceRows(PinPosition::Top) && bottom==pinnedSourceRows(PinPosition::Bottom)) return true;
    if (!m_paged->setPinnedIndexes(top,bottom)) return false;
    m_topPins.clear(); m_bottomPins.clear();
    for (const auto& index:top) m_topPins.append(index);
    for (const auto& index:bottom) m_bottomPins.append(index);
    emit pinnedRowsChanged(); return true;
}
bool AdvancedTable::setPinnedRows(const QList<int>& topRows,const QList<int>& bottomRows)
{
    QModelIndexList top,bottom;
    auto convert=[this](const QList<int>& rows,QModelIndexList& out) {
        for (int row:rows) {
            if (!m_source || row<0 || row>=m_source->rowCount() || m_source->columnCount()==0) return false;
            out.append(m_source->index(row,0));
        }
        return true;
    };
    return convert(topRows,top) && convert(bottomRows,bottom) && commitPins(top,bottom);
}
bool AdvancedTable::pinRows(const QModelIndexList& rows,PinPosition position)
{
    auto top=pinnedSourceRows(PinPosition::Top), bottom=pinnedSourceRows(PinPosition::Bottom);
    QSet<int> seen;
    for (const auto& row:rows) {
        if (!row.isValid() || row.model()!=m_source || row.parent().isValid()) return false;
        const auto pin=row.sibling(row.row(),0); if (seen.contains(pin.row())) continue;
        seen.insert(pin.row()); top.removeAll(pin); bottom.removeAll(pin);
        (position==PinPosition::Top?top:bottom).append(pin);
    }
    return commitPins(top,bottom);
}
void AdvancedTable::unpinRows(const QModelIndexList& rows)
{
    auto top=pinnedSourceRows(PinPosition::Top), bottom=pinnedSourceRows(PinPosition::Bottom);
    for (const auto& row:rows) { const auto pin=row.sibling(row.row(),0); top.removeAll(pin); bottom.removeAll(pin); }
    commitPins(top,bottom);
}
void AdvancedTable::clearPinnedRows() { commitPins({},{}); }
void AdvancedTable::showContextMenu(const QPoint& pos)
{
    const auto clicked=m_tableView->indexAt(pos);
    const auto mode=m_tableView->selectionMode();
    if (mode!=QAbstractItemView::NoSelection && clicked.isValid() && !m_tableView->selectionModel()->isSelected(clicked))
        m_tableView->selectionModel()->setCurrentIndex(clicked,QItemSelectionModel::ClearAndSelect |
            (m_tableView->selectionBehavior()==QAbstractItemView::SelectRows?QItemSelectionModel::Rows:QItemSelectionModel::NoUpdate));
    const QPersistentModelIndex source=mapToSource(clicked);
    const QPoint global=m_tableView->viewport()->mapToGlobal(pos);
    // 业务槽可能同步销毁表格或正在准备的菜单。
    const QPointer<AdvancedTable> self(this);
    emit contextMenuRequested(source,global);
    if (!self) return;
    if (m_columnsMenu->contextMenu) m_columnsMenu->contextMenu->close();
    const QPointer<QMenu> menu = new QMenu(m_tableView);
    m_columnsMenu->contextMenu=menu;
    menu->setAttribute(Qt::WA_DeleteOnClose);
    const auto rows=selectedSourceRows();
    QVector<QPersistentModelIndex> persistent;
    for (const auto& row:rows) persistent.append(row);
    auto liveRows=[persistent] { QModelIndexList result; for (const auto& row:persistent) if (row.isValid()) result.append(row); return result; };
    if (m_defaultContextMenu) {
        auto* copy=menu->addAction(tr("复制选中行为 CSV")); copy->setObjectName("copyRows"); copy->setEnabled(!rows.isEmpty());
        connect(copy,&QAction::triggered,this,[this,liveRows] {
            QString text; QTextStream stream(&text);
            for (const auto& row:liveRows()) {
                if (row.model()!=m_source) continue;
                for (int c=0;c<m_source->columnCount();++c) {
                    if(c) stream<<m_exportDelimiter;
                    stream<<escapeCsvField(row.sibling(row.row(),c).data().toString(),m_exportDelimiter);
                }
                stream<<"\n";
            }
            QApplication::clipboard()->setText(text);
        });
        auto* cell=menu->addAction(tr("复制单元格")); cell->setEnabled(source.isValid());
        connect(cell,&QAction::triggered,this,[source] { if(source.isValid()) QApplication::clipboard()->setText(source.data().toString()); });
        auto* all=menu->addAction(tr("选择当前页"));
        all->setObjectName("selectPage");
        all->setEnabled(mode!=QAbstractItemView::SingleSelection && mode!=QAbstractItemView::NoSelection && m_paged->rowCount()>0);
        connect(all,&QAction::triggered,m_tableView,&QTableView::selectAll);
        menu->addSeparator();
        for (const auto order:{Qt::AscendingOrder,Qt::DescendingOrder}) {
            auto* action=menu->addAction(order==Qt::AscendingOrder?tr("按此列升序"):tr("按此列降序"));
            action->setEnabled(source.isValid() && m_tableView->isSortingEnabled());
            connect(action,&QAction::triggered,this,[this,source,order] { if(source.isValid()&&source.model()==m_source) m_tableView->sortByColumn(source.column(),order); });
        }
        auto* pinMenu=menu->addMenu(tr("固定记录"));
        for (const auto position:{PinPosition::Top,PinPosition::Bottom}) {
            auto* action=pinMenu->addAction(position==PinPosition::Top?tr("固定到顶部"):tr("固定到底部")); action->setEnabled(!rows.isEmpty());
            connect(action,&QAction::triggered,this,[this,liveRows,position] { pinRows(liveRows(),position); });
        }
        auto* unpin=pinMenu->addAction(tr("取消选中记录的固定")); unpin->setEnabled(!rows.isEmpty());
        connect(unpin,&QAction::triggered,this,[this,liveRows] { unpinRows(liveRows()); });
        auto* clear=pinMenu->addAction(tr("取消全部固定"));
        clear->setEnabled(!m_topPins.isEmpty()||!m_bottomPins.isEmpty());
        connect(clear,&QAction::triggered,this,&AdvancedTable::clearPinnedRows);
        menu->addSeparator();
        auto* fit=menu->addAction(tr("列宽适应内容")); connect(fit,&QAction::triggered,m_tableView,&QTableView::resizeColumnsToContents);
        auto* hide=menu->addAction(tr("隐藏此列"));
        hide->setObjectName("hideColumn"); hide->setData(source.column());
        connect(hide,&QAction::triggered,this,[this,source,menu] {
            if (m_columnsMenu->contextMenu!=menu || !source.isValid() || source.model()!=m_source) return;
            setColumnVisibleFromMenu(source.column(),false);
            updateColumnActions();
        });
        auto* columns=menu->addMenu(tr("显示列")); columns->setObjectName("contextColumns");
        columns->addActions(m_columnsMenu->actions());
        connect(columns,&QMenu::aboutToShow,this,&AdvancedTable::updateColumnActions);
        updateColumnActions();
        auto* filter=menu->addAction(tr("清空筛选")); filter->setEnabled(!m_filterEdit->text().isEmpty());
        connect(filter,&QAction::triggered,this,[this] { setFilterText(QString()); });
    }
    emit prepareContextMenu(menu,rows);
    if (!self || !menu) return;
    if (m_columnsMenu->contextMenu!=menu || menu->isEmpty()) { menu->deleteLater(); return; }
    menu->popup(global);
}

} // namespace basewidgets
