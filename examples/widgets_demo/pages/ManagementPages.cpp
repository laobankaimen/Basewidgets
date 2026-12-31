#include <basewidgets/Containers/FilterBar.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include "ManagementPages.h"
#include <basewidgets/Charts/RateHistoryPlot.h>
#include <basewidgets/Containers/DashboardPanel.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Containers/ScrollArea.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Gauges/DashboardMetrics.h>
#include <basewidgets/Inputs/DateTimePicker.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Inputs/ProgressBar.h>
#include <basewidgets/Inputs/SpinBox.h>
#include <basewidgets/Inputs/StatusBadge.h>
#include <basewidgets/Inputs/TextActionButton.h>
#include <basewidgets/Views/AdvancedTable.h>
#include <basewidgets/Views/TableCellFactory.h>
#include <basewidgets/Views/TableView.h>
#include <QBoxLayout>
#include <QHeaderView>
#include <QInputDialog>
#include <QMessageBox>
#include <QSortFilterProxyModel>
#include <QStandardItemModel>

using namespace basewidgets;
namespace {
DashboardPanel* cluster(bool realtime)
{
    auto* panel=new DashboardPanel(realtime?"实时存储集群状态":"整编存储集群状态");
    auto* body=panel->contentLayout();
    auto* cards=new QHBoxLayout;
    UiLayout::bindSpacing(cards,24);
    UiLayout::bindMargins(body,8,12,8,10);
    using Symbol=MetricCard::Symbol;
    auto* ring=new DistributionRing;
    if(realtime) ring->setObjectName("RealtimeDistribution");
    ring->setDistribution(2000,{{"高频阵元域数据",40},{"低频阵元域数据",25},{"lofar谱",15},
        {"噪声谱",10},{"目标与融合信息",7},{"组态数据",2},{"回放记录",12},{"原始录音",70},
        {"复盘记录",10},{"索引",5},{"其他",4.14}},"TB","已使用容量总计");
    const QString used=QString::number(ring->percent(),'f',0);
    auto* capacity=new MetricCard;
    capacity->setMetric("已用容量",used,"%","总容量  2.00 PB",Symbol::Pie);
    auto* peak=new MetricCard;
    auto* average=new MetricCard;
    for(auto* card:{capacity,peak,average}) {
        UiLayout::bindFixedHeight(card,110);
        cards->addWidget(card,1);
    }
    body->addLayout(cards);
    body->addWidget(ring,3);
    auto* warning=new StatusBadge("警告：数据量超过10%");
    warning->setTone(FeedbackTone::Danger);
    warning->setVisible(ring->percent()>10);
    auto* alert=new QHBoxLayout;
    UiLayout::bindMargins(alert,24,0,0,0);
    UiLayout::bindFixedWidth(warning,236);
    alert->addWidget(warning);
    alert->addStretch();
    body->addLayout(alert);
    auto* usage=new QHBoxLayout;
    UiLayout::bindMargins(usage,24,18,24,18);
    auto* bar=new ProgressBar;
    bar->setRange(0,100000);
    bar->setValue(qRound(ring->percent()*1000));
    bar->setTextVisible(false);
    UiLayout::bindFixedHeight(bar,20);
    bar->setAccessibleName("已用容量");
    usage->addWidget(bar,1);
    usage->addWidget(new Label("已用："+used+"%"));
    body->addLayout(usage);
    auto* controls=new QHBoxLayout;
    controls->addWidget(new Label("均值带宽趋势"),1);
    auto input=[controls](QString title,int value,int max) {
        auto* spin=new SpinBox;
        spin->setRange(1,max);
        spin->setValue(value);
        spin->setAccessibleName(title);
        controls->addWidget(new Label(title));
        controls->addWidget(spin,1);
        return spin;
    };
    auto* minutes=input("时间",10,60);
    minutes->setSuffix(" 分钟");
    auto* scale=input("量程 (MB/s)",100,1000);
    body->addLayout(controls);
    auto* plot=new RateHistoryPlot;
    plot->setPlotTitle({});
    plot->setAutoScaleY(false);
    plot->configure(61,600,"带宽 (MB/s)",61);
    plot->addSeries("均值带宽");
    plot->legend->setVisible(false);
    auto ticker=QSharedPointer<QCPAxisTickerTime>::create();
    ticker->setTimeFormat("%h:%m");
    plot->xAxis->setTicker(ticker);
    plot->xAxis->setLabel({});
    plot->yAxis->setLabel({});
    auto* unit=new QCPItemText(plot);
    unit->setText("带宽 (MB/s)");
    unit->position->setType(QCPItemPosition::ptAxisRectRatio);
    unit->position->setCoords(.01,.01);
    unit->setPositionAlignment(Qt::AlignTop|Qt::AlignLeft);
    auto* time=new QCPItemText(plot);
    time->setText("时间");
    time->position->setType(QCPItemPosition::ptAxisRectRatio);
    time->position->setCoords(.99,.99);
    time->setPositionAlignment(Qt::AlignRight|Qt::AlignBottom);
    ticker->setTickCount(10);
    const QVector<double> samples=realtime?QVector<double>{24,56,21,77,32,47,21,77,32,40,15}
                                          :QVector<double>{48,48,63,20,72,38,49,20,72,32,6};
    const int end=(18*60+53)*60;
    for(int i=0;i<=60;++i) plot->appendValues(end-(60-i)*60,{samples[(i+5)%11]});
    auto range=[=] {
        const int count=minutes->value();
        double sum=0,maximum=0;
        for(int i=61-count;i<=60;++i) {
            const double sample=samples[(i+5)%samples.size()];
            sum+=sample;
            maximum=qMax(maximum,sample);
        }
        const QString period=QString("最近%1分钟").arg(count);
        peak->setMetric("峰值带宽",QString::number(maximum,'f',1),"MB/s",period,Symbol::Pulse);
        average->setMetric("均值带宽",QString::number(sum/count,'f',1),"MB/s",period,Symbol::Pulse);
        plot->setVisibleSeconds(count*60);
        plot->setResetRanges({double(end-minutes->value()*60),double(end)},{0.,double(scale->value())});
        plot->setViewRanges(plot->resetXRange(),plot->resetYRange());
    };
    range();
    for(auto* input:{minutes,scale})
        QObject::connect(input,QOverload<int>::of(&QSpinBox::valueChanged),plot,range);
    plot->setAreaFill(0,true);
    ThemeTokens::instance()->bind(plot,[plot,unit,time] {
        unit->setColor(ThemeTokens::instance()->textSecondary());
        time->setColor(ThemeTokens::instance()->textSecondary());
        plot->setBackground(ThemeTokens::instance()->bg1());
        plot->replot();
    });
    UiLayout::bindMinimumHeight(plot,220);
    body->addWidget(plot,4);
    return panel;
}

class AccountFilter : public QSortFilterProxyModel {
public:
    using QSortFilterProxyModel::QSortFilterProxyModel;
    void apply(QDateTime start,QDateTime end,QString name)
    {
        from=start;
        to=end;
        query=name.trimmed();
        invalidateFilter();
    }
protected:
    bool filterAcceptsRow(int row,const QModelIndex&) const override
    {
        const auto date=sourceModel()->index(row,3).data(Qt::UserRole).toDateTime();
        return (!from.isValid() || (date>=from && date<=to))
            && sourceModel()->index(row,1).data().toString().contains(query,Qt::CaseInsensitive);
    }
private:
    QDateTime from,to;
    QString query;
};

QWidget* accountActions(QStandardItemModel* model,QPersistentModelIndex record)
{
    auto* host=new QWidget;
    auto* row=new QHBoxLayout(host);
    row->setContentsMargins(0,0,0,0);
    row->setSpacing(0);
    auto icon=[](QString name) {
        return StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/commands/"+name+".svg");
    };
    auto action=[row,icon](QString text,QString glyph) {
        auto* button=new TextActionButton(text);
        button->setIcon(icon(glyph));
        UiScaleManager::instance()->bind(button,[button] {
            auto font=button->font();
            font.setPixelSize(UiMetrics::sp(button,14));
            font.setWeight(QFont::Normal);
            button->setFont(font);
            button->setIconSize(UiMetrics::size(button,19,19));
        });
        row->addWidget(button);
        return button;
    };
    auto enabled=[record]{ return record.sibling(record.row(),2).data().toString()=="启用"; };
    auto* toggle=action(enabled()?"禁用":"启用",enabled()?"disable":"enable");
    QObject::connect(toggle,&QPushButton::clicked,host,[=] {
        if(!record.isValid()) return;
        model->setData(model->index(record.row(),2),enabled()?"禁用":"启用");
        toggle->setText(enabled()?"禁用":"启用");
        toggle->setIcon(icon(enabled()?"disable":"enable"));
    });
    QObject::connect(action("编辑","edit"),&QPushButton::clicked,host,[=] {
        bool ok=false;
        const auto name=QInputDialog::getText(host->window(),"编辑用户","用户账号",QLineEdit::Normal,
                                               record.data().toString(),&ok);
        if(record.isValid() && ok && !name.trimmed().isEmpty()) model->setData(record,name.trimmed());
    });
    QObject::connect(action("重置密码","lock"),&QPushButton::clicked,host,[=] {
        QMessageBox::information(host->window(),"重置密码","演示账户 "+record.data().toString()+" 未连接认证服务。");
    });
    auto* remove=action("删除","trash");
    ThemeTokens::instance()->bind(remove,[remove] {
        auto palette=remove->palette();
        palette.setColor(QPalette::ButtonText,ThemeTokens::instance()->danger());
        remove->setPalette(palette);
    });
    QObject::connect(remove,&QPushButton::clicked,host,[=] {
        if(QMessageBox::question(host->window(),"删除用户","删除本次演示中的该条记录？")==QMessageBox::Yes
            && record.isValid()) model->removeRow(record.row());
    });
    return host;
}
}

QWidget* createStoragePage()
{
    auto* scroll=new ScrollArea;
    scroll->setFrameShape(QFrame::NoFrame);
    auto* host=new QWidget;
    auto* grid=new ResponsiveGridLayout(host,{630,16},2);
    UiLayout::bindMargins(grid,16);
    grid->setStretchRows(true);
    grid->addWidget(cluster(true));
    grid->addWidget(cluster(false));
    scroll->setWidget(host);
    return scroll;
}

QWidget* createUsersPage()
{
    auto* page=new StyledWidget;
    auto* layout=new QVBoxLayout(page);
    UiLayout::bindMargins(layout,16);
    UiLayout::bindSpacing(layout,16);
    auto* filters=new FilterBar;
    filters->setObjectName("AccountFilters");
    const QDateTime latest(QDate(2026,9,1),QTime(10,34));
    auto* from=new DateTimePicker;
    auto* to=new DateTimePicker;
    for(auto* picker:{from,to}) {
        picker->setCalendarPopup(true);
        picker->setDisplayFormat("yyyy-MM-dd HH:mm");
    }
    filters->addField("开始时间",from);
    filters->addField("结束时间",to);
    auto* name=new LineEdit;
    name->setObjectName("AccountQuery");
    filters->addField("操作人",name);
    auto* search=new PushButton("查询");
    search->setAppearance(ButtonAppearance::Primary);
    auto* reset=new PushButton("重置");
    auto* save=new PushButton("导出");
    search->setIcon(StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/titlebar/search.svg"));
    reset->setIcon(StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/commands/reset.svg"));
    save->setIcon(StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/commands/export.svg"));
    for(auto* b:{search,reset,save}) filters->actions()->addWidget(b);
    UiLayout::bindWidthRange(filters,0,1100);
    UiScaleManager::instance()->bind(filters,[filters] {
        QFont f=filters->font();
        f.setPixelSize(UiMetrics::sp(filters,14));
        filters->setFont(f);
    });
    for(auto* b:{search,reset,save}) UiLayout::bindWidthRange(b,64,90);
    layout->addWidget(filters);
    auto* divider=new QFrame;
    divider->setFrameShape(QFrame::HLine);
    divider->setFrameShadow(QFrame::Plain);
    UiLayout::bindFixedHeight(divider,1);
    ThemeTokens::instance()->bind(divider,[divider] {
        auto palette=divider->palette();
        palette.setColor(QPalette::WindowText,ThemeTokens::instance()->border());
        divider->setPalette(palette);
    });
    layout->addWidget(divider);
    auto* panel=new DashboardPanel;
    layout->addWidget(panel,1);
    auto* table=new AdvancedTable;
    table->setObjectName("AccountTable");
    UiLayout::bindMargins(panel->layout(),2,4,2,10);
    panel->contentLayout()->addWidget(table);
    auto* source=new QStandardItemModel(219,6,page);
    source->setHorizontalHeaderLabels({"序号","用户账号","账户状态","创建时间","角色列表","操作"});
    for(int i=0;i<219;++i) {
        const auto date=latest.addSecs(-60*i);
        source->setData(source->index(i,0),i+1);
        source->setData(source->index(i,1),i?QString("Admin %1").arg(i):QString("Super Admin"));
        source->setData(source->index(i,2),i%2?"禁用":"启用");
        source->setData(source->index(i,3),date.toString("yyyy-MM-dd HH:mm"));
        source->setData(source->index(i,3),date,Qt::UserRole);
        source->setData(source->index(i,4),i?"管理员":"超级管理员");
    }
    auto* filter=new AccountFilter(page);
    filter->setSourceModel(source);
    table->setSourceModel(filter);
    table->setRowCheckBoxesVisible(false);
    table->setTopBarVisible(false);
    table->setExportButtonVisible(false);
    table->setPageSizeOptions({"16","32","64"});
    table->setPageSize(16);
    UiScaleManager::instance()->bind(table,[table] {
        auto font=table->font();
        font.setWeight(QFont::Normal);
        font.setPixelSize(UiMetrics::sp(table,16));
        table->setFont(font);
    });
    table->setPaginationConfig({6,2,true});
    table->setEditTriggers(QAbstractItemView::NoEditTriggers);
    auto* view=table->view();
    view->setAlternatingRowColors(true);
    view->setWordWrap(false);
    view->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft|Qt::AlignVCenter);
    view->verticalHeader()->hide();
    view->setShowGrid(false);
    view->setRowSeparatorsVisible(true);
    ThemeTokens::instance()->bind(view,[view] {
        auto* tokens=ThemeTokens::instance();
        auto palette=tokens->palette();
        palette.setColor(QPalette::Base,tokens->bg2());
        palette.setColor(QPalette::AlternateBase,tokens->bgCtrl());
        view->setPalette(palette);
    });
    UiLayout::bindFixedHeight(view->horizontalHeader(),40);
    auto* header=view->horizontalHeader();
    header->setStretchLastSection(false);
    for(int col:{1,2,3,4}) header->setSectionResizeMode(col,QHeaderView::Stretch);
    UiScaleManager::instance()->bind(view,[view] {
        auto font=view->font();
        font.setPixelSize(UiMetrics::sp(view,14));
        view->setFont(font);
        view->horizontalHeader()->setMinimumSectionSize(UiMetrics::dp(view,60));
        view->verticalHeader()->setDefaultSectionSize(UiMetrics::dp(view,46));
        view->setColumnWidth(0,UiMetrics::dp(view,64));
        view->setColumnWidth(5,UiMetrics::dp(view,320));
    });
    TableCellFactory::install(view,2,[](const QPersistentModelIndex& index) {
        auto* host=new QWidget;
        auto* row=new QHBoxLayout(host);
        row->setContentsMargins(0,0,0,0);
        auto* badge=new StatusBadge(index.data().toString());
        if(badge->text()=="启用") badge->setTone(FeedbackTone::Success);
        UiLayout::bindFixedSize(badge,80,29);
        row->addWidget(badge,0,Qt::AlignLeft|Qt::AlignVCenter);
        return host;
    });
    TableCellFactory::install(view,5,[=](const QPersistentModelIndex& index) {
        const auto mapped=table->mapToSource(index);
        return accountActions(source,filter->mapToSource(mapped.sibling(mapped.row(),1)));
    });
    auto apply=[=] {
        if(from->dateTime()>to->dateTime()) {
            QMessageBox::warning(page,"查询","结束时间不能早于开始时间");
            return;
        }
        filter->apply(from->dateTime(),to->dateTime(),name->text());
        table->pager()->setCurrentPage(0);
    };
    QObject::connect(search,&QPushButton::clicked,page,apply);
    QObject::connect(name,&QLineEdit::returnPressed,page,apply);
    QObject::connect(reset,&QPushButton::clicked,page,[=] {
        from->setDateTime(latest.addDays(-1));
        to->setDateTime(latest);
        name->clear();
        apply();
    });
    QObject::connect(save,&QPushButton::clicked,table,&AdvancedTable::exportFilteredCsv);
    reset->click();
    return page;
}
