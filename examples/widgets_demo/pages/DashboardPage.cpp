#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/UiScaleManager.h>
#include "DashboardPage.h"
#include "../DemoPageIds.h"
#include <basewidgets/Containers/DashboardPanel.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Containers/ScrollArea.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Gauges/StorageDonutMeter.h>
#include <basewidgets/Charts/RateHistoryPlot.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/Label.h>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QAction>
#include <basewidgets/Gauges/DashboardMetrics.h>
#include <basewidgets/Containers/DashboardRows.h>
#include <basewidgets/Views/TableView.h>
#include <QStandardItemModel>
#include <QHeaderView>
using namespace basewidgets;
DashboardPage::DashboardPage(QWidget* parent) : StyledWidget(parent)
{
    setObjectName("DashboardOverview");
    // 顶层导航由 demo 外壳统一提供，页面只保留内容，不重复维护第二套导航。
    auto* root=new QVBoxLayout(this);
    auto* scroll=new ScrollArea(this); scroll->setObjectName("DashboardScroll"); scroll->setFrameShape(QFrame::NoFrame); root->addWidget(scroll,1);
    auto* content=new StyledWidget; auto* layout=new QVBoxLayout(content);
    const auto makeGrid=[](QWidget* host,int width,int columns,int spacing=14) {
        auto* grid = new ResponsiveGridLayout(host, {width, spacing}, columns);
        grid->setContentsMargins(0,0,0,0);
        return grid;
    };
    auto* cards=new QWidget; auto* metrics=makeGrid(cards,200,4,12);
    using Symbol=MetricCard::Symbol;
    auto addMetric=[metrics](QString title,QString value,QString unit,QString detail,Symbol symbol) {
        auto* card=new MetricCard;
        if(!metrics->count()) card->setObjectName("OverviewMetric");
        card->setMetric(title,value,unit,detail,symbol);
        metrics->addWidget(card);
    };
    addMetric("组态数据总容量","128,640","个","今日新增    1,286 个",Symbol::Documents);
    addMetric("数据总容量","400.00","TB","今日新增    2.46 TB",Symbol::Pie);
    addMetric("采集程序在线","18","/ 20","在线 18    离线 1    未启动 1",Symbol::Pulse);
    addMetric("整编中任务","5","项","数据回放 3    |    数据复盘 2",Symbol::Layers);
    layout->addWidget(cards);
    auto* middle=new QWidget; auto* middleGrid=makeGrid(middle,420,2);
    auto* history=new DashboardPanel("丢包率"); auto* plot=new RateHistoryPlot;
    plot->setObjectName("DashboardPacketLoss"); plot->setPlotTitle(QString()); plot->configure(25,86400,"丢包率 (%)",3601); plot->addSeries("丢包率");
    plot->legend->setVisible(false); plot->setAutoScaleY(false);
    plot->setSeriesColor(plot->graph(0),0); plot->graph(0)->setScatterStyle(QCPScatterStyle(QCPScatterStyle::ssCircle,5));
    auto timeTicker=QSharedPointer<QCPAxisTickerTime>::create(); timeTicker->setTimeFormat("%h:%m"); timeTicker->setTickCount(10); plot->xAxis->setTicker(timeTicker); plot->xAxis->setLabel({});
    // 丢包率输入为百分数，不是 0..1 比率；x 为从观察窗口起点算起的秒数。
    const QVector<double> losses{1,1.2,1.4,1.6,1.7,1.7,1.3,1.45,1.45,1.9,2.2,2.5,2.9,3.1,3.5,3.8,3.75,4.2,4,3.4,3.1,2.9,2.8,2.2,1.6};
    for(int i=0;i<losses.size();++i)plot->appendValues(i*3600.,{losses[i]});
    plot->setResetRanges(QCPRange(0,86400),QCPRange(0,5)); plot->resetView();
    plot->setAreaFill(0,true);
    auto* peak=new QCPItemText(plot);
    peak->position->setCoords(17*3600,4.2);
    peak->setPositionAlignment(Qt::AlignBottom|Qt::AlignHCenter);
    peak->setText("峰值  4.2%");
    peak->setPadding({10,4,10,4});
    auto updatePlot=[plot,peak] {
        auto* t=ThemeTokens::instance();
        plot->setBackground(t->bg1());
        peak->setBrush(t->bgCtrl());
        peak->setPen(t->border());
        peak->setColor(t->primary());
        plot->replot();
    };
    ThemeTokens::instance()->bind(plot, updatePlot);
    history->contentLayout()->addWidget(plot); middleGrid->addWidget(history);
    auto* storage=new DashboardPanel("存储资源概况"); auto* clusters=new QWidget; auto* clusterGrid=makeGrid(clusters,190,2,12);
    for(const auto& name:{QString("实时存储集群"),QString("离线存储集群")}) {
        auto* cluster=new QWidget; auto* column=new QVBoxLayout(cluster); column->setContentsMargins(0,0,0,0);
        auto* label=new Label(name); label->setAlignment(Qt::AlignCenter); label->setWordWrap(true); column->addWidget(label);
        auto* meter=new StorageDonutMeter; meter->setObjectName(name=="实时存储集群"?"DashboardRealtimeStorage":"DashboardOfflineStorage");
        // 参考稿使用 SI TB/PB，单位切换与真实 bytes 对应，200 TB / 2 PB = 10%。
        meter->setUnitSystem(StorageDonutMeter::UnitSystem::SI); meter->setCapacity(200000000000000ULL,2000000000000000ULL); column->addWidget(meter,1);
        auto* bandwidth=new Label(name=="实时存储集群"?"均值带宽 86.4 MB/s\n峰值带宽 128.6 MB/s":"均值带宽 42.6 MB/s\n峰值带宽 76.8 MB/s"); bandwidth->setAlignment(Qt::AlignCenter); bandwidth->setWordWrap(true); column->addWidget(bandwidth); clusterGrid->addWidget(cluster);
    }
    storage->contentLayout()->addWidget(clusters); middleGrid->addWidget(storage); layout->addWidget(middle,3);
    auto* bottom=new QWidget; auto* bottomGrid=makeGrid(bottom,310,3);
    auto* types=new DashboardPanel("数据类型分布");
    types->headerActions()->addWidget(new Label("400 TB"));
    types->setObjectName("DashboardShares");
    for(const auto& item:QList<QPair<QString,int>>{{"高频阵元域数据",160},{"低频阵元域数据",120},
                                               {"lofar谱",56},{"噪声谱",40},{"目标与融合信息",24}}) {
        auto* row=new ShareRow;
        row->setShare(item.first,QString::number(item.second)+" TB",item.second/4.);
        types->contentLayout()->addWidget(row,1);
    }
    bottomGrid->addWidget(types);
    auto* tasks=new DashboardPanel("回放与复盘概况");
    tasks->setObjectName("DashboardTasks");
    for(int i:{0,1}) {
        auto* row=new ActionSummary;
        const QString name=i?"数据复盘":"数据回放";
        row->setSummary(name,i?"● 运行中       2 项":"● 运行中       3 项",
                        i?"● 今日已完成  8 项":"● 今日已完成 12 项","进入"+name+"  ›",
                        StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(
                            i?":/styles/themes/common/icons/commands/records.svg":":/styles/themes/common/icons/commands/monitor.svg"));
        connect(row->button(),&QPushButton::clicked,this,[this,i] {
            emit pageRequested(i?DemoPage::Monitoring:DemoPage::Common);
        });
        tasks->contentLayout()->addWidget(row,1);
    }
    bottomGrid->addWidget(tasks);
    auto* activity=new DashboardPanel("最近操作");
    auto* entries=new TableView;
    entries->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Ignored);
    UiLayout::bindMinimumHeight(entries,146);
    auto* model=new QStandardItemModel(entries);
    model->setHorizontalHeaderLabels({"时间","操作用户","操作内容"});
    for(QString line:{"18:16 管理员 导出高频阵元域数据","18:05 张三 启动数据回放","17:52 李四 完成数据复盘",
                      "17:40 管理员 导入目标数据","17:32 王五 查询勤务记录"}) {
        QList<QStandardItem*> cells;
        for(const auto& field:line.split(' ')) cells<<new QStandardItem(field);
        model->appendRow(cells);
    }
    entries->setModel(model);
    entries->setEditTriggers(QAbstractItemView::NoEditTriggers);
    entries->verticalHeader()->hide();
    entries->verticalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    entries->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    entries->horizontalHeader()->setSectionResizeMode(2,QHeaderView::Stretch);
    entries->setAlternatingRowColors(true);
    entries->setShowGrid(false);
    activity->contentLayout()->addWidget(entries,1);
    auto* all=new PushButton("查看全部  ›");
    all->setAppearance(ButtonAppearance::Subtle);
    all->setObjectName("DashboardOpenRecords");
    activity->headerActions()->addWidget(all);
    bottomGrid->addWidget(activity);
    connect(all,&QPushButton::clicked,this,[this] { emit pageRequested(DemoPage::Records); });
    connect(plot,&StyledPlot::prepareContextMenu,this,[this](QMenu* menu,const QPointF&) {
        connect(menu->addAction("查看数据监控"),&QAction::triggered,this,[this] { emit pageRequested(DemoPage::Monitoring); });
    });
    layout->addWidget(bottom,2);
    for (auto* grid : {middleGrid,clusterGrid,bottomGrid}) grid->setStretchRows(true);
    UiLayout::bindMargins(root, 16);
    UiLayout::bindMargins(layout, 0, 0, 4, 0);
    UiLayout::bindSpacing(layout, 14);
    UiLayout::bindMinimumSize(plot, 240, 290);
    scroll->setWidget(content);
}
