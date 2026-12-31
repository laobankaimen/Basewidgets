#include "CsvText_p.h"
/*
 * Author: zhoutao@zkhx.com
 * Date: 2025-12-25
 */
#include <basewidgets/Views/AdvancedTable.h>
#include "TableRowChecks_p.h"
#include "TableColumnMenu_p.h"

#include <QScrollBar>
#include <QStyle>
#include <basewidgets/Inputs/Label.h>
#include "../Inputs/SubmitLineEdit_p.h"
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

#include "TableFilterProxy_p.h"
namespace basewidgets {
void AdvancedTable::initUi()
{
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(8, 8, 8, 8);
    outer->setSpacing(style()->pixelMetric(QStyle::PM_LayoutVerticalSpacing, nullptr, this));

    // 顶部筛选、列选择、列可见性与导出
    auto* topRow = new QHBoxLayout();
    m_filterLabel = new Label(tr("过滤："), this);
    m_filterEdit = new SubmitLineEdit(this);
    m_filterEdit->setObjectName("AdvancedTableFilter");
    m_filterEdit->setPlaceholderText(tr("输入关键字，支持任意列匹配"));
    m_columnLabel = new Label(tr("列："), this);
    m_columnCombo = new ComboBox(this);
    m_columnsBtn = new ToolButton(this);
    m_columnsBtn->setText(tr("列可见性"));
    m_columnsMenu = new TableColumnMenu(m_columnsBtn);
    m_columnsMenu->setObjectName("AdvancedTableColumns");
    connect(m_columnsMenu,&QMenu::aboutToShow,this,&AdvancedTable::updateColumnActions);
    m_columnsBtn->setMenu(m_columnsMenu);
    m_columnsBtn->setPopupMode(QToolButton::InstantPopup);
    topRow->addWidget(m_filterLabel);
    topRow->addWidget(m_filterEdit, 1);
    topRow->addWidget(m_columnLabel);
    topRow->addWidget(m_columnCombo);
    topRow->addWidget(m_columnsBtn);
    m_filterLabel->setBuddy(m_filterEdit);
    m_columnLabel->setBuddy(m_columnCombo);
    m_filterEdit->setAccessibleName(tr("过滤"));
    m_columnCombo->setAccessibleName(tr("过滤列"));

    // 模型链
    m_sortFilter = new TableFilterProxy(this);
    m_sortFilter->setFilterCaseSensitivity(m_filterCs);
    m_sortFilter->setFilterKeyColumn(-1);
    m_sortFilter->setDynamicSortFilter(true);

    m_paged = new PagedProxyModel(this);
    m_paged->setSourceModel(m_sortFilter);
    m_paged->setPageSize(20);

    // 表格视图
    auto* checkView = new RowCheckTableView(this);
    m_tableView = checkView;
    checkView->rowChecks->isChecked=[this](int row) { return isRowChecked(mapToSource(m_paged->index(row,0))); };
    checkView->rowChecks->isCheckable=[this](int row) { return isRowCheckable(mapToSource(m_paged->index(row,0))); };
    checkView->rowChecks->toggle=[this](int row) {
        const auto source=mapToSource(m_paged->index(row,0)); setRowChecked(source,!isRowChecked(source));
    };
    connect(checkView->allCheck,&QCheckBox::clicked,this,[this] {
        // Derive the operation from model state, not QCheckBox's three-state click cycle.
        setCurrentPageChecked(currentPageCheckState()!=Qt::Checked);
    });
    m_tableView->setModel(m_paged);
    m_tableView->setSortingEnabled(true);
    m_tableView->sortByColumn(0, Qt::AscendingOrder);
    m_tableView->setSelectionBehavior(QAbstractItemView::SelectItems);
    m_tableView->setSelectionMode(QAbstractItemView::SingleSelection);
    m_tableView->setEditTriggers(QAbstractItemView::DoubleClicked | QAbstractItemView::EditKeyPressed);
    m_tableView->horizontalHeader()->setStretchLastSection(true);
    m_tableView->horizontalHeader()->setSectionsMovable(true);
    m_tableView->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);

    // 底部分页：页码、每页条数与跳页由独立 Pagination 提供。
    m_pagination = new Pagination(this);
    m_pagination->setObjectName("AdvancedTablePagination");
    m_pagination->setPageSizeOptions({10, 20, 50, 100});
    m_pagination->setPageSize(20);
    m_exportBtn = new PushButton(tr("导出CSV"), this);
    m_exportBtn->setObjectName("ExportCsvBtn");
    m_exportBtn->setAppearance(ButtonAppearance::Outline);
    m_exportBtn->setMinimumWidth(88);
    auto* bottomRow = new QHBoxLayout();
    bottomRow->setContentsMargins(0, 0, 0, 0);
    bottomRow->setSpacing(outer->spacing());
    bottomRow->addWidget(m_pagination, 1);
    // 与分页最后一行对齐：宽屏单行时仍在同一视觉基线，窄屏两行时靠底部。
    bottomRow->addWidget(m_exportBtn, 0, Qt::AlignBottom);

    m_topBar = new QWidget(this);
    m_topBar->setLayout(topRow);
    outer->addWidget(m_topBar);
    m_filterStatus=new Label(this);
    m_filterStatus->setObjectName("AdvancedTableFilterStatus");
    m_filterStatus->setTextFormat(Qt::PlainText);
    m_filterStatus->setWordWrap(true);
    m_filterStatus->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Preferred);
    m_filterStatus->hide();
    outer->addWidget(m_filterStatus);
    outer->addWidget(m_tableView,1);
    m_bottomBar = new QWidget(this);
    m_bottomBar->setProperty("pagination", true);
    m_bottomBar->setLayout(bottomRow);
    m_bottomBar->setSizePolicy(QSizePolicy::Preferred, QSizePolicy::Fixed);
    outer->addWidget(m_bottomBar);
}

void AdvancedTable::exportFilteredCsv()
{
    if (!m_source || m_source->columnCount()==0 || m_filterPending || !m_filterError.isEmpty()) {
        emit exportFailed({},tr("请先加载数据并应用有效筛选"));
        return;
    }
    const QPointer<AdvancedTable> self(this);
    const QPointer<QAbstractItemModel> source=m_source;
    const bool hadRows=m_sortFilter->rowCount()>0;
    const auto headers=currentHeaderLabels();
    const int column=m_sortFilter->filterKeyColumn();
    const int role=m_sortFilter->filterRole();
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
    const auto expression=m_sortFilter->filterRegularExpression();
#else
    const auto expression=m_filterRe;
#endif
    const auto legacy=m_sortFilter->filterRegExp();
    // 同列数的替换、重置或移动也可能使原字段失效。监听仅覆盖选取路径的嵌套事件循环。
    bool changed=false;
    QObject scope;
    auto invalidate=[&changed] { changed=true; };
    connect(m_sortFilter,&QAbstractItemModel::modelReset,&scope,invalidate);
    connect(source,&QAbstractItemModel::modelReset,&scope,invalidate);
    connect(source,&QAbstractItemModel::columnsInserted,&scope,invalidate);
    connect(source,&QAbstractItemModel::columnsRemoved,&scope,invalidate);
    connect(source,&QAbstractItemModel::columnsMoved,&scope,invalidate);
    const QString path=DialogUtils::saveFileWithSuffix(this,tr("导出筛选结果"),{},"CSV (*.csv)","csv");
    if (!self || path.isEmpty()) return;
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
    changed=changed || expression!=m_sortFilter->filterRegularExpression();
#else
    changed=changed || expression!=m_filterRe;
#endif
    if (changed || !source || source!=m_source || headers!=currentHeaderLabels()
        || (hadRows && !m_sortFilter->rowCount())
        || column!=m_sortFilter->filterKeyColumn() || role!=m_sortFilter->filterRole() || legacy!=m_sortFilter->filterRegExp()
        || m_filterPending || !m_filterError.isEmpty()) {
        emit exportFailed(path,tr("数据或筛选已变化，请重新导出"));
        return;
    }
    updateFilterStatus();
    CsvExportOptions options;
    options.filePath=path;
    options.delimiter=m_exportDelimiter;
    QString error;
    if (exportCsv(options,&error)) emit exportCompleted(path,m_sortFilter->rowCount());
    else emit exportFailed(path,error);
}

void AdvancedTable::bindSignals()
{
    // 过滤输入防抖
    m_filterTimer = new QTimer(this);
    m_filterTimer->setSingleShot(true);
    m_filterTimer->setInterval(250);
    QObject::connect(m_filterEdit, &LineEdit::textChanged, [this](const QString&){
        m_filterPending=true;
        m_filterError.clear();
        updateFilterStatus();
        m_filterTimer->start();
    });
    connect(m_filterEdit,&QLineEdit::returnPressed,this,&AdvancedTable::applyFilter);
    QObject::connect(m_filterTimer, &QTimer::timeout, [this](){
        applyFilter();
    });

    QObject::connect(m_columnCombo, static_cast<void(ComboBox::*)(int)>(&ComboBox::currentIndexChanged), [this](int idx){
        if (m_filterPending || !m_filterError.isEmpty()) applyFilter();
        else {
            m_filterPending=true;
            m_sortFilter->setFilterKeyColumn(idx-1);
            m_filterPending=m_filterTimer->isActive();
            updateFilterStatus();
            emit filterChanged(m_filterEdit->text(),idx-1);
        }
    });
    // 分页控件只发页码/页大小变化，模型仍由本控件持有。
    QObject::connect(m_pagination, &Pagination::currentPageChanged, this, [this](int page) {
        if (m_paged) m_paged->setCurrentPage(page);
    });
    QObject::connect(m_pagination, &Pagination::pageSizeChanged, this, [this](int size) {
        if (m_paged) m_paged->setPageSize(size);
    });
    connect(m_paged, &PagedProxyModel::pageChanged, this, [this] {
        updatePageInfo(); emit pageChanged(m_paged->currentPage(), m_paged->pageCount());
    });
    // 保留可见记录的选择，避免排序把选中状态转移到另一个业务记录。
    connect(m_paged, &QAbstractItemModel::modelAboutToBeReset, this, [this] {
        m_savedSelection.clear();
        for (const auto& index : selectedSourceIndexes()) m_savedSelection.append(index);
        m_savedCurrent = mapToSource(m_tableView->currentIndex());
    });
    connect(m_paged, &QAbstractItemModel::modelReset, this, [this] {
        QItemSelection selection;
        for (const auto& source : m_savedSelection) {
            const auto index = mapFromSource(source);
            if (index.isValid()) selection.select(index,index);
        }
        m_tableView->selectionModel()->select(selection,QItemSelectionModel::ClearAndSelect);
        m_tableView->selectionModel()->setCurrentIndex(mapFromSource(m_savedCurrent),QItemSelectionModel::NoUpdate);
        m_savedSelection.clear(); m_savedCurrent = QPersistentModelIndex();
    });
    m_tableView->setContextMenuPolicy(Qt::CustomContextMenu);
    connect(m_tableView, &TableView::customContextMenuRequested, this, &AdvancedTable::showContextMenu);
    connect(m_tableView, &TableView::activated, this, [this](const QModelIndex& index) {
        emit sourceActivated(mapToSource(index));
    });

    connect(this,&AdvancedTable::exportFailed,this,[this](const QString&,const QString& error) {
        if (m_filterError.isEmpty() && !m_filterPending) {
            m_filterStatus->setText(error);
            m_filterStatus->show();
        }
    });
    // 导出CSV（当前过滤结果）
    connect(m_exportBtn,&PushButton::clicked,this,&AdvancedTable::exportFilteredCsv);

    connect(m_paged,&QAbstractItemModel::modelReset,this,&AdvancedTable::refreshCheckedRows);
    connect(m_sortFilter,&QAbstractItemModel::rowsInserted,this,&AdvancedTable::updateFilterStatus);
    connect(m_sortFilter,&QAbstractItemModel::rowsRemoved,this,&AdvancedTable::updateFilterStatus);
    connect(m_sortFilter,&QAbstractItemModel::modelReset,this,&AdvancedTable::updateFilterStatus);
    connect(m_paged,&QAbstractItemModel::dataChanged,this,[this] { refreshCheckedRows(); });
    refreshCheckedRows();
    updatePageInfo();
}

}
