// 数据视图示例：各模型以视图为 QObject 父对象，页面销毁时自动释放；
// 选择、排序和筛选沿用 Qt model/view API，控件不访问真实业务数据。
#include "CommonViewsPage.h"
#include "DemoMetrics.h"
#include <basewidgets/Containers/GroupBox.h>
#include <basewidgets/Containers/ResultState.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Containers/ScrollArea.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/SearchEdit.h>
#include <basewidgets/Views/ListView.h>
#include <basewidgets/Views/NavigationList.h>
#include <basewidgets/Views/TableView.h>
#include <basewidgets/Views/TreeTable.h>
#include <QFrame>
#include <QHBoxLayout>
#include <QHeaderView>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>
#include <QVBoxLayout>

using namespace basewidgets;

CommonViewsPage::CommonViewsPage(QWidget* parent) : StyledWidget(parent)
{
    auto* scroll = new ScrollArea(this);
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    scroll->setObjectName("CommonViewsScroll");
    auto* content = new StyledWidget;
    auto* layout = new QVBoxLayout(content);
    layout->setContentsMargins(10, 10, 10, 10);
    layout->setSpacing(8);
    auto* cards = new ResponsiveGridLayout(nullptr, 300, 2);
    cards->setStretchRows(true);
    UiScaleManager::instance()->bind(cards,[cards,content] {
        cards->setMinimumColumnWidth(UiMetrics::dp(content,300));
    });
    cards->setContentsMargins(0, 0, 0, 0);
    cards->setSpacing(8);
    layout->addLayout(cards);

    auto* navigation = new GroupBox("导航与列表", content);
    navigation->setObjectName("CommonNavigationCard");
    auto* navLayout = new QVBoxLayout(navigation);
    navLayout->setContentsMargins(8, 6, 8, 8);
    navLayout->setSpacing(6);
    auto* row = new QHBoxLayout;
    row->setSpacing(8);
    auto* nav = new NavigationList(navigation);
    nav->setObjectName("CommonDemoNavigation");
    nav->addButton("首页"); nav->addButton("设置"); nav->addButton("关于");
    nav->insertButton("个人中心", 1); nav->insertButton("消息", 2, 10); nav->addButton("帮助", 11);
    nav->setCurrentButton(0);
    nav->setMinimumWidth(100);
    nav->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    auto* list = new ListView(navigation);
    list->setObjectName("CommonDemoList");
    list->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    auto* listModel = new QStandardItemModel(list);
    for (const auto& text : {"任务 A", "任务 B", "任务 C"}) listModel->appendRow(new QStandardItem(text));
    list->setModel(listModel);
    row->addWidget(nav, 1);
    row->addWidget(list, 1);
    navLayout->addLayout(row, 1);
    auto* current = new Label("首页 · ID 0", navigation);
    current->setObjectName("CommonDemoNavigationSelection");
    current->setWordWrap(true);
    navLayout->addWidget(current);
    QObject::connect(nav, &QListWidget::currentItemChanged, current, [nav, current](QListWidgetItem* item, QListWidgetItem*) {
        current->setText(item ? QString("%1 · ID %2").arg(item->text()).arg(nav->getCurrentButton()) : QString("未选择导航"));
    });
    cards->addWidget(navigation);

    auto* searchCard = new GroupBox("搜索与列表筛选", content);
    searchCard->setObjectName("CommonSearchCard");
    auto* searchLayout = new QVBoxLayout(searchCard);
    searchLayout->setContentsMargins(8, 6, 8, 8);
    searchLayout->setSpacing(8);
    auto* search = new SearchEdit(searchCard);
    search->setObjectName("CommonDemoSearch");
    search->setPlaceholderText("筛选上方任务列表，如 A");
    search->setDebounceInterval(300);
    auto* result = new Label("输入后自动筛选；Enter 立即提交。", searchCard);
    result->setObjectName("CommonDemoSearchResult");
    result->setWordWrap(true);
    auto* searchHint = new Label("搜索只过滤展示，不修改模型数据；清空后恢复全部任务。", searchCard);
    searchHint->setWordWrap(true);
    searchLayout->addWidget(search);
    searchLayout->addWidget(result);
    searchLayout->addWidget(searchHint);
    auto* noMatch=new ResultState(searchCard);
    noMatch->setState(ResultState::State::NoMatch);
    noMatch->hide(); searchLayout->addWidget(noMatch);
    connect(noMatch,&ResultState::clearFilterRequested,search,[search] {
        search->clear(); search->requestSearch(); search->setFocus();
    });
    searchLayout->addStretch();
    QObject::connect(search, &SearchEdit::searchRequested, searchCard, [content, result, noMatch, searchHint](const QString& text) {
        auto* view = content->findChild<ListView*>(QStringLiteral("CommonDemoList"));
        if (!view) return;
        auto* proxy = qobject_cast<QSortFilterProxyModel*>(view->model());
        if (!proxy) {
            proxy = new QSortFilterProxyModel(view);
            proxy->setSourceModel(view->model());
            proxy->setFilterCaseSensitivity(Qt::CaseInsensitive);
            proxy->setFilterKeyColumn(0);
            view->setModel(proxy);
        }
        proxy->setFilterFixedString(text);
        noMatch->setVisible(proxy->rowCount()==0);
        searchHint->setVisible(proxy->rowCount()!=0);
        result->setText(text.isEmpty()
            ? QString("已显示全部 %1 项任务").arg(proxy->rowCount())
            : QString("匹配 %1 项任务").arg(proxy->rowCount()));
    });
    cards->addWidget(searchCard);

    auto* tableCard = new GroupBox("基础表格", content);
    tableCard->setObjectName("CommonTableCard");
    auto* tableLayout = new QVBoxLayout(tableCard);
    tableLayout->setContentsMargins(8, 6, 8, 8);
    auto* table = new TableView(tableCard);
    table->setObjectName("CommonDemoTable");
    table->setMinimumWidth(0);
    auto* tableModel = new QStandardItemModel(table);
    tableModel->setHorizontalHeaderLabels({"产品", "区域", "销量"});
    tableModel->appendRow({new QStandardItem("A"), new QStandardItem("华北"), new QStandardItem("120")});
    tableModel->appendRow({new QStandardItem("B"), new QStandardItem("华东"), new QStandardItem("98")});
    tableModel->appendRow({new QStandardItem("C"), new QStandardItem("华南"), new QStandardItem("150")});
    table->setModel(tableModel);
    table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    UiScaleManager::instance()->bind(table,[table] {
        table->verticalHeader()->setDefaultSectionSize(qMax(UiMetrics::dp(table,26),table->fontMetrics().height()+8));
    });
    tableLayout->addWidget(table,1);
    cards->addWidget(tableCard);

    auto* treeCard = new GroupBox("树形表格 · 分组汇总", content);
    treeCard->setObjectName("CommonTreeCard");
    auto* treeLayout = new QVBoxLayout(treeCard);
    treeLayout->setContentsMargins(8, 6, 8, 8);
    auto* tree = new TreeTable(treeCard);
    tree->setObjectName("CommonDemoTree");
    tree->setMinimumWidth(0);
    auto* treeModel = new QStandardItemModel(tree);
    treeModel->setHorizontalHeaderLabels({"类别", "项目", "数值"});
    auto* sales = new QStandardItem("销售");
    auto* research = new QStandardItem("研发");
    treeModel->appendRow({sales, new QStandardItem, new QStandardItem});
    treeModel->appendRow({research, new QStandardItem, new QStandardItem});
    const QStringList quarters{"Q1", "Q2", "Q3", "Q4"}, values{"120.5", "98.0", "150.3", "110.0"};
    for (int i = 0; i < quarters.size(); ++i)
        sales->appendRow({new QStandardItem(quarters[i]), new QStandardItem, new QStandardItem(values[i])});
    const QStringList projects{"平台", "算法", "客户端"}, costs{"80.0", "132.7", "64.2"};
    for (int i = 0; i < projects.size(); ++i)
        research->appendRow({new QStandardItem(projects[i]), new QStandardItem, new QStandardItem(costs[i])});
    tree->setModel(treeModel);
    tree->clearColumnAggregations();
    tree->setColumnAggregation(2, TreeTable::Sum);
    tree->expandAll();
    tree->header()->setSectionResizeMode(QHeaderView::Stretch);
    treeLayout->addWidget(tree,1);
    cards->addWidget(treeCard);

    // 宽屏把剩余高度分给数据视图，窄屏换行后保留可用的列表高度。
    for (auto* view : QList<QAbstractItemView*>{nav, list, table, tree}) {
        widgets_demo::bindMinimumHeight(view,140);
        view->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Expanding);
    }
    for (auto* card : {navigation, tableCard, treeCard}) widgets_demo::bindMinimumHeight(card,220);
    scroll->setWidget(content);
    auto* outer = new QVBoxLayout(this);
    outer->setContentsMargins(0, 0, 0, 0);
    outer->addWidget(scroll);
}
