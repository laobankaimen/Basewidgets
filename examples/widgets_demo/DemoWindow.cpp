#include <basewidgets/Views/DashboardNavigation.h>
// 完整接入示例：高 DPI 设置→QApplication→初始化主题→组合主窗口。
// --smoke-test 遍历所有页面并退出；普通启动展示交互，--verify 开启可选回归验证。
#include <basewidgets/Core/UiScaleManager.h>
#include <QApplication>
#include <QCommandLineParser>
#include <QCloseEvent>
#include <QSettings>
#include <QScreen>
#include <QFont>
#include <QDir>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGridLayout>
#include <QScrollArea>
#include <QScrollBar>
#include <QFrame>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/ResponsiveBreakpoint.h>

#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Core/FramelessWidgetWindow.h>
#include <basewidgets/Core/WindowPlacement.h>
#include <basewidgets/Core/ScreenWindow.h>
#include <basewidgets/Core/MultiScreenWorkspace.h>
#include <basewidgets/Core/CustomTitleBar.h>
#include <basewidgets/Views/AdvancedTable.h>
#include <basewidgets/Views/Pagination.h>
#include <basewidgets/Inputs/FormField.h>
#include <basewidgets/Inputs/SearchableComboBox.h>
#include <basewidgets/Inputs/RangeSlider.h>
#include <basewidgets/Containers/Toast.h>
#include <QPainter>
#include <basewidgets/Core/StyledWidget.h>
#include <basewidgets/Containers/MenuBar.h>
#include <basewidgets/Containers/ToolBar.h>
#include <basewidgets/Containers/StatusBar.h>
#include <basewidgets/Containers/DashboardStatusBar.h>
#include <basewidgets/Containers/TabWidget.h>
#include <basewidgets/Containers/GroupBox.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Containers/Frame.h>
#include <basewidgets/Containers/ScrollArea.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/ToolButton.h>
#include <basewidgets/Inputs/ComboBox.h>
#include <basewidgets/Inputs/MultiSelectComboBox.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Inputs/SpinBox.h>
#include <basewidgets/Inputs/CheckBox.h>
#include <basewidgets/Inputs/RadioButton.h>
#include <basewidgets/Inputs/Slider.h>
#include <basewidgets/Inputs/ProgressBar.h>
#include <basewidgets/Inputs/BusyIndicator.h>
#include <basewidgets/Inputs/ToggleSwitch.h>
#include <basewidgets/Inputs/TextEdit.h>
#include <basewidgets/Inputs/PlainTextEdit.h>
#include <basewidgets/Inputs/DatePicker.h>
#include <basewidgets/Inputs/TimePicker.h>
#include <basewidgets/Inputs/DateTimePicker.h>
#include <basewidgets/Inputs/DateRangePicker.h>
#include <basewidgets/Views/ListView.h>
#include <basewidgets/Views/TreeView.h>
#include <basewidgets/Views/TableView.h>
#include <basewidgets/Views/TreeTable.h>
#include <basewidgets/Dialogs/DialogUtils.h>
#include <basewidgets/Views/TreeWidget.h>
#include <basewidgets/Views/NavigationList.h>
#include <QTimer>
#include <basewidgets/Charts/QCustomplot.h>
#include <basewidgets/Charts/StyledPlot.h>
#include <QMenu>
#include <QtMath>
#include "pages/InputsPage.h"
#include "pages/CommonWidgetsPage.h"
#include "pages/CommonViewsPage.h"
#include "pages/DashboardPage.h"
#include "pages/ManagementPages.h"
#include "pages/GaugesPage.h"
#include "pages/AcousticPage.h"
#include "pages/DirectionAnalysisPage.h"
#include "pages/DataManagementPage.h"
#include "pages/DialogsPage.h"
#include "pages/PagedTablePage.h"
#include "pages/TextPage.h"
#include "pages/CompositePage.h"
#include "DemoPageIds.h"
#include "DemoAbout.h"
#include <basewidgets/Inputs/NotificationBell.h>
#include <basewidgets/Views/NotificationModel.h>
#include <basewidgets/Containers/NotificationPanel.h>
#include <basewidgets/Containers/CollapsibleSection.h>
#include <basewidgets/Dialogs/NotificationPopup.h>
#include <basewidgets/Dialogs/AboutDialog.h>

// 示例数据模型
#include <QStandardItemModel>
#include <QHeaderView>
#include <QFileInfo>
#include <QTabBar>

using namespace basewidgets;
using namespace widgets_demo;

#include "DemoWindow.h"
#include "DemoCatalog.h"
namespace widgets_demo {
void DemoMainWindow::closeEvent(QCloseEvent* event) {
    if (!DialogUtils::askQuestion(this,"请确认","是否关闭软件？")) { event->ignore(); return; }
    ScreenWindow::closeEvent(event);
}
DemoMainWindow* createDemoWindow(QApplication& app, const DemoOptions& options)
{
    // 创建主窗口（使用基于 QWidget 的无边框主界面）
    auto* window = new DemoMainWindow();
    window->setObjectName("WidgetsDemoMainWindow");
    window->setTitle("basewidgets 组件全面展示");
    // 设置窗口图标（会自动同步到标题栏）
    // Window managers request concrete raster sizes; a paint-only icon engine may
    // advertise no availableSizes and produce an empty _NET_WM_ICON on X11.
    QIcon applicationIcon;
    const QIcon logo(":/styles/themes/logo/logo.svg");
    for(int size:{16,24,32,48,64,128,256})applicationIcon.addPixmap(logo.pixmap(size,size));
    QApplication::setWindowIcon(applicationIcon);
    window->setWindowIcon(applicationIcon);

    // 创建菜单栏
    auto* contentRoot = new StyledWidget();
    auto* rootLayout = new QVBoxLayout(contentRoot);
    rootLayout->setContentsMargins(0, 0, 0, 0);
    rootLayout->setSpacing(0);

    // 应用菜单保持紧凑，命令栏提供常用操作；所有入口复用 QAction。
    auto icon=[](const QString& name) { return StyleManagerAdapter::instance()->loadThemeAwareSvgIcon(":/styles/themes/common/icons/commands/"+name+".svg"); };
    auto* menuBar=new MenuBar(contentRoot);
    menuBar->setObjectName("WorkspaceMenuBar"); menuBar->setNativeMenuBar(false);
    QFont menuFont=menuBar->font(); menuFont.setWeight(QFont::Normal); menuBar->setFont(menuFont);
    auto* fileMenu=menuBar->addMenu("文件(&F)");
    auto* openAction=new QAction(icon("open"),"打开录音",window);
    openAction->setObjectName("WorkspaceOpenAction"); openAction->setShortcut(QKeySequence::Open);
    openAction->setToolTip("选择录音文件 · Ctrl+O"); fileMenu->addAction(openAction);
    auto* exportAction=new QAction(icon("export"),"导出筛选结果",window);
    exportAction->setObjectName("WorkspaceExportAction"); exportAction->setToolTip("导出当前筛选后的录音记录"); fileMenu->addAction(exportAction);
    fileMenu->addSeparator();
    fileMenu->addAction("退出(&X)",window,&QWidget::close);
    auto* zoomMenu=menuBar->addMenu(QObject::tr("界面缩放(&Z)"));
    zoomMenu->setObjectName("WorkspaceZoomMenu");
    auto* zoomGroup=new QActionGroup(zoomMenu);
    auto* scale=UiScaleManager::instance();
    auto* automaticZoom=zoomMenu->addAction(QObject::tr("自动适配"));
    automaticZoom->setObjectName("AutomaticZoom");
    automaticZoom->setCheckable(true);
    zoomGroup->addAction(automaticZoom);
    scale->bind(automaticZoom,[automaticZoom,scale,window] {
        const bool automatic=scale->isAutoScaleEnabled(window);
        automaticZoom->setChecked(automatic);
        automaticZoom->setText(automatic
            ? QObject::tr("自动适配（%1%）").arg(qRound(scale->scaleFactor(window)*100))
            : QObject::tr("自动适配"));
    });
    QObject::connect(automaticZoom,&QAction::triggered,window,[scale,window] { scale->resetScale(window); });
    zoomMenu->addSeparator();
    for (int percent : {90,100,110,125,150,175,200}) {
        auto* action=zoomMenu->addAction(QString::number(percent)+"%");
        zoomGroup->addAction(action);
        action->setCheckable(true);
        const qreal factor=percent/100.;
        action->setData(percent);
        scale->bind(action,[action,scale,factor,window] {
            action->setChecked(!scale->isAutoScaleEnabled(window) && qFuzzyCompare(scale->scaleFactor(window),factor));
        });
        QObject::connect(action,&QAction::triggered,window,[scale,factor,window] { scale->setScaleFactor(factor,window); });
    }
    zoomMenu->addSeparator();
    zoomMenu->addAction(QObject::tr("恢复当前屏幕默认设置"),window,[scale,window] {
        scale->resetScale(window);
    })->setObjectName("ResetZoom");
    auto* helpMenu=menuBar->addMenu("帮助(&H)");
    helpMenu->addAction("关于组件示例",window,[window] {
        auto* dialog=new AboutDialog(window); dialog->setObjectName("DemoAboutDialog"); dialog->setAttribute(Qt::WA_DeleteOnClose); dialog->setInfo(demoAboutInfo());
        QObject::connect(dialog->aboutWidget(),&AboutWidget::linkActivated,dialog,[dialog](const QString& id,const QUrl&) {
            if(id=="licenses")if(auto* section=dialog->findChild<CollapsibleSection*>("AboutLicense"))section->setExpanded(true);
            if(id=="guide")dialog->setTitle("使用指南 · 请查看项目 docs 目录");
        }); dialog->open();
    });
    window->setMenuBar(menuBar);

    auto* toolBar=new ToolBar(window);
    toolBar->setWindowTitle("工作区命令"); toolBar->setObjectName("DemoToolBar");
    toolBar->setMovable(false); toolBar->setFloatable(false);
    UiScaleManager::instance()->bind(toolBar,[toolBar] { toolBar->setIconSize(UiMetrics::size(toolBar,18,18)); });
    toolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    auto* workspaceLabel=new Label("工作区",toolBar);
    UiScaleManager::instance()->bind(workspaceLabel, [workspaceLabel] {
        workspaceLabel->setContentsMargins(UiMetrics::margins(workspaceLabel, {10,0,6,0}));
    });
    auto updateWorkspaceLabel=[workspaceLabel] {
        auto pal=workspaceLabel->palette(); pal.setColor(QPalette::WindowText,ThemeTokens::instance()->textSecondary()); workspaceLabel->setPalette(pal);
    };
    ThemeTokens::instance()->bind(workspaceLabel, updateWorkspaceLabel);
    toolBar->addWidget(workspaceLabel);
    toolBar->addAction(openAction); toolBar->addAction(exportAction); toolBar->addSeparator();
    auto* sidebarToggle=toolBar->addAction(icon("layout"),"目录");
    sidebarToggle->setObjectName("WorkspaceSidebarToggle");
    sidebarToggle->setCheckable(true); sidebarToggle->setChecked(true);
    sidebarToggle->setToolTip("显示或隐藏组件目录");
    toolBar->addSeparator();
    auto* actionGroup=new QActionGroup(toolBar);
    // The selected command follows the page, including pages outside this group.
    actionGroup->setExclusive(false);
    auto* recordsAction=toolBar->addAction(icon("records"),"录音"); recordsAction->setData(DemoPage::Records);
    recordsAction->setProperty("subPage", DemoPage::AdvancedTableSub);
    auto* monitorAction=toolBar->addAction(icon("monitor"),"监控"); monitorAction->setData(DemoPage::Monitoring);
    monitorAction->setProperty("subPage", DemoPage::DataManagementSub);
    auto* bearingAction=toolBar->addAction(icon("bearing"),"测向"); bearingAction->setData(DemoPage::Direction);
    bearingAction->setProperty("subPage", DemoPage::DirectionSub);
    for(auto* action:{recordsAction,monitorAction,bearingAction}) {
        action->setCheckable(true); actionGroup->addAction(action);
        action->setToolTip("打开"+action->text()+"工作区");
    }
    auto* spacer=new QWidget(toolBar); spacer->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred); toolBar->addWidget(spacer);
    auto* themeAction=new QAction(icon("theme"),"主题",window);
    themeAction->setObjectName("WorkspaceThemeAction"); themeAction->setToolTip("选择配色主题");
    auto* themeMenu=new QMenu(window); themeMenu->setObjectName("WorkspaceThemeMenu"); themeAction->setMenu(themeMenu);
    auto* moreMenu=new QMenu(toolBar);
    auto* saveLayout=moreMenu->addAction(icon("layout"),"保存窗口布局");
    moreMenu->addAction(themeAction);
    auto* moreAction=new QAction("更多",toolBar); moreAction->setObjectName("WorkspaceMoreAction"); moreAction->setMenu(moreMenu);
    toolBar->addAction(moreAction);
    if(auto* button=qobject_cast<QToolButton*>(toolBar->widgetForAction(moreAction))) {
        button->setPopupMode(QToolButton::InstantPopup); button->setToolButtonStyle(Qt::ToolButtonTextOnly);
    }
    toolBar->addAction(themeAction);
    if (auto* button=qobject_cast<QToolButton*>(toolBar->widgetForAction(themeAction)))
        button->setPopupMode(QToolButton::InstantPopup);
    window->setToolBar(toolBar);

    // 一个主控窗口 + 多个子屏业务窗口。主屏可任选，不要求等于系统 primaryScreen。
    auto* workspace=new MultiScreenWorkspace(window);
    workspace->setObjectName("DemoMultiScreenWorkspace");
    auto* screensMenu=menuBar->addMenu("屏幕(&S)"); screensMenu->setObjectName("ScreenPlacementMenu");
    QObject::connect(screensMenu,&QMenu::aboutToShow,window,[screensMenu,workspace] {
        screensMenu->clear();
        auto* primary=screensMenu->addMenu("选择主控屏幕");
        for(auto* screen:QGuiApplication::screens()) {
            const QPointer<QScreen> target(screen);
            auto* action=primary->addAction(screen->name()); action->setCheckable(true); action->setChecked(screen==workspace->primaryScreen());
            QObject::connect(action,&QAction::triggered,workspace,[workspace,target] { if(target)workspace->setPrimaryScreen(target); });
        }
        auto* automatic=screensMenu->addAction("在其余屏幕自动创建子屏工作区"); automatic->setCheckable(true); automatic->setChecked(workspace->automaticSecondaryWindows());
        QObject::connect(automatic,&QAction::toggled,workspace,&MultiScreenWorkspace::setAutomaticSecondaryWindows);
        auto* reopen=screensMenu->addAction("重新显示所有子屏");
        QObject::connect(reopen,&QAction::triggered,workspace,&MultiScreenWorkspace::showAllSecondaryScreens);
        // 单屏开发也能查看角色差异，显式预览允许与主控共用物理屏幕。
        auto* preview=screensMenu->addMenu("子屏工作区预览 / 指定屏幕"); preview->setObjectName("MonitorScreensMenu");
        for(auto* screen:QGuiApplication::screens()) {
            const QPointer<QScreen> target(screen); auto* action=preview->addAction(screen->name());
            QObject::connect(action,&QAction::triggered,workspace,[workspace,target] {
                if(target)workspace->openSecondary("preview-"+MultiScreenWorkspace::screenKey(target),target,"子屏业务工作区 · 预览");
            });
        }
    });

    // 创建状态栏
    auto* dashboardStatus=options.dashboard?new DashboardStatusBar(window):nullptr;
    StatusBar* statusBar=dashboardStatus?dashboardStatus:new StatusBar(window);
    if(dashboardStatus) {
        dashboardStatus->setVersionText("版本号：V"+QCoreApplication::applicationVersion()+"    │   ");
        dashboardStatus->setUtilization("内存",50);
        dashboardStatus->setToolTip("演示快照，内存为模拟值");
        dashboardStatus->addIndicator("运行中",FeedbackTone::Success);
    } else {
        statusBar->showMessage("basewidgets 组件展示 - 就绪");
        statusBar->addIndicator("演示 · 未连接设备",FeedbackTone::Neutral);
        statusBar->setVersionText("v"+QCoreApplication::applicationVersion());
    }
    statusBar->setClockVisible(true);

    // 状态栏置于底部
    // 先占位，稍后在设置中央内容后再添加

    // 创建中央控件：左侧目录导航 + 隐藏标签栏的页面栈。
    // 保留 TabWidget 作为稳定的页面容器，现有 setCurrentIndex/currentIndex 自检仍可用。
    auto* centralWidget = new StyledWidget(contentRoot);
    auto* centralLayout = new QVBoxLayout(centralWidget);
    centralLayout->setContentsMargins(0, 0, 0, 0);

    auto* mainTabWidget = new TabWidget(centralWidget);
    mainTabWidget->setTabsClosable(false);
    mainTabWidget->setObjectName("WorkspaceTabs");
    mainTabWidget->setDocumentMode(true);
    mainTabWidget->setHoverEffectEnabled(false);
    mainTabWidget->setContentHoverEffectEnabled(false);
    mainTabWidget->tabBar()->hide();

    auto* dashboard = new DashboardPage(mainTabWidget);
    mainTabWidget->addTab(dashboard, "总览");

    // 基础输入与文本编辑合并为一页，减少顶层入口。
    auto* basic = new CompositePage(mainTabWidget);
    basic->addPage(new InputsPage(basic), "输入控件");
    basic->addPage(new TextPage(basic), "文本布局");
    mainTabWidget->addTab(basic, "基础控件");

    mainTabWidget->addTab(new DialogsPage(mainTabWidget), "窗口与对话框");

    // 常用组件与高级表格共用数据视图入口。
    auto* common = new CompositePage(mainTabWidget);
    common->addPage(new CommonWidgetsPage(common), "常用组件");
    common->addPage(new CommonViewsPage(common), "数据视图");
    common->addPage(new PagedTablePage(common), "高级表格");
    mainTabWidget->addTab(common, "常用组件");

    // 通用仪表与数据监控共用监控入口。
    auto* monitoring = new CompositePage(mainTabWidget);
    monitoring->addPage(new GaugesPage(monitoring), "通用仪表");
    monitoring->addPage(new DataManagementPage(monitoring), "数据监控");
    mainTabWidget->addTab(monitoring, "仪表与监控");

    // 水声与测向共用领域图表入口。
    auto* domain = new CompositePage(mainTabWidget);
    domain->addPage(new AcousticPage(domain), "水声分析");
    domain->addPage(new DirectionAnalysisPage(domain), "测向解调");
    mainTabWidget->addTab(domain, "图表与领域");
    mainTabWidget->addTab(createStoragePage(), "存储状态");
    mainTabWidget->addTab(createUsersPage(), "用户管理");

    // 左侧导航与顶层页面一一对应；二级页签由 CompositePage 管理。
    auto* contentRow = new QHBoxLayout;
    contentRow->setContentsMargins(0, 0, 0, 0);
    contentRow->setSpacing(0);
    auto* sidebar = new QWidget(centralWidget);
    sidebar->setObjectName("DemoSidebar");
    sidebar->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    auto* sidebarLayout = new QVBoxLayout(sidebar);
    UiLayout::bindMargins(sidebarLayout, 6);
    UiLayout::bindSpacing(sidebarLayout, 6);
    auto* sidebarTitle = new Label("组件目录", sidebar);
    UiScaleManager::instance()->bind(sidebarTitle, [sidebarTitle] {
        sidebarTitle->setContentsMargins(UiMetrics::margins(sidebarTitle, {6,2,6,2}));
    });
    sidebarLayout->addWidget(sidebarTitle);
    auto* sections=options.dashboard?new DashboardNavigation(sidebar):nullptr;
    NavigationList* navigation=sections?sections:new NavigationList(sidebar);
    navigation->setObjectName("DemoSidebarNavigation");
    navigation->setFrameShape(QFrame::NoFrame);
    navigation->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    if(sections) {
        UiLayout::bindMargins(sidebarLayout,0,0,0,16);
        sections->setSidebarWidth(193);
    } else UiLayout::bindFixedWidth(navigation,152);
    navigation->setSizePolicy(QSizePolicy::Fixed, QSizePolicy::Expanding);
    if(sections) {
        sidebarTitle->hide();
        sections->addEntry("首页",DemoPage::Dashboard,icon("home"));
        sections->addSection("数据管理",icon("database"));
        sections->addEntry("数据记录",DemoPage::Common,icon("records"));
        sections->addSection("整编数据",icon("account"));
        sections->addEntry("领域分析",DemoPage::Domain,icon("bearing"));
        sections->addSection("权限管理",icon("account"));
        sections->addEntry("用户管理",DemoPage::Users,icon("file"));
        sections->addSection("状态监控",icon("display"));
        sections->addEntry("存储状态",DemoPage::Storage,icon("server"));
        sections->addEntry("采集模式",DemoPage::Monitoring,icon("monitor"));
        sections->addSection("组件目录",icon("audit"));
        sections->addEntry("基础控件",DemoPage::Basic,icon("layout"));
        sections->addEntry("对话框",DemoPage::Dialogs,icon("open"));
        sections->selectEntry(mainTabWidget->currentIndex());
    } else {
        UiScaleManager::instance()->bind(navigation,[navigation]{ navigation->doItemsLayout(); });
        for(int i=0;i<mainTabWidget->count();++i)
            navigation->addButton(mainTabWidget->tabText(i),i);
        navigation->setCurrentButton(mainTabWidget->currentIndex());
    }
    sidebarLayout->addWidget(navigation, 1);
    contentRow->addWidget(sidebar);
    contentRow->addWidget(mainTabWidget, 1);
    centralLayout->addLayout(contentRow);
    QObject::connect(sidebarToggle, &QAction::toggled, sidebar, [sidebar](bool visible) { sidebar->setVisible(visible); });
    // 收窄只暂时隐藏目录，回到宽窗口时保留用户之前的选择。
    auto* breakpoint = new ResponsiveBreakpoint(window, 900);
    auto adaptSidebar = [sidebarToggle, wideVisible = true](bool compact) mutable {
        if (compact) wideVisible = sidebarToggle->isChecked();
        sidebarToggle->setChecked(!compact && wideVisible);
    };
    adaptSidebar(breakpoint->isCompact());
    QObject::connect(breakpoint, &ResponsiveBreakpoint::compactChanged, sidebarToggle, adaptSidebar);

    auto selectPage = [mainTabWidget](int topIndex, int subIndex = -1) {
        mainTabWidget->setCurrentIndex(topIndex);
        if (subIndex >= 0) {
            if (auto* composite = qobject_cast<CompositePage*>(mainTabWidget->currentWidget()))
                composite->setCurrentIndex(subIndex);
        }
    };
    auto currentSubIndex = [mainTabWidget]() -> int {
        auto* composite = qobject_cast<CompositePage*>(mainTabWidget->currentWidget());
        return composite ? composite->currentIndex() : -1;
    };
    auto updateStatus = [statusBar, dashboardStatus, mainTabWidget, currentSubIndex] {
        if(dashboardStatus) return;
        QString text = mainTabWidget->tabText(mainTabWidget->currentIndex());
        if (auto* composite = qobject_cast<CompositePage*>(mainTabWidget->currentWidget()))
            text += " / " + composite->tabWidget()->tabText(composite->currentIndex());
        statusBar->showMessage("工作区 · " + text);
    };

    // 导航状态只表达当前页面与二级页签，不保留无实际作用的“列表/图标视图”开关。
    auto syncCommands = [actionGroup, currentSubIndex](int index) {
        const int sub = currentSubIndex();
        for (auto* action : actionGroup->actions()) {
            const QVariant subPage = action->property("subPage");
            action->setChecked(action->data().toInt() == index && (!subPage.isValid() || subPage.toInt() == sub));
        }
    };
    QObject::connect(actionGroup, &QActionGroup::triggered, mainTabWidget,
                     [mainTabWidget, selectPage, syncCommands](QAction* action) {
        const QVariant subPage = action->property("subPage");
        selectPage(action->data().toInt(), subPage.isValid() ? subPage.toInt() : -1);
        syncCommands(mainTabWidget->currentIndex()); // clicking the current page must not uncheck it
    });
    QObject::connect(navigation, &NavigationList::buttonActivated, mainTabWidget,
                     [selectPage,sections](int id, const QString&, int) {
        selectPage(id,sections && id==DemoPage::Common?DemoPage::AdvancedTableSub:0);
    });
    QObject::connect(mainTabWidget, &QTabWidget::currentChanged, mainTabWidget,
                     [navigation, sections, syncCommands, updateStatus, mainTabWidget](int index) {
        if(sections) sections->selectEntry(index);
        else navigation->setCurrentButton(index);
        syncCommands(index);
        updateStatus();
    });
    for (auto* composite : {basic, common, monitoring, domain}) {
        QObject::connect(composite, &CompositePage::currentPageChanged, mainTabWidget,
                         [syncCommands, updateStatus, mainTabWidget](int) {
            syncCommands(mainTabWidget->currentIndex());
            updateStatus();
        });
    }
    QObject::connect(dashboard, &DashboardPage::pageRequested, mainTabWidget,
                     [selectPage](int id) {
        const int sub = id == DemoPage::Records ? DemoPage::AdvancedTableSub
                      : id == DemoPage::Monitoring ? DemoPage::DataManagementSub
                      : -1;
        selectPage(id, sub);
    });
    if (options.dashboard) mainTabWidget->setCurrentWidget(dashboard);
    QObject::connect(openAction,&QAction::triggered,window,[window,statusBar,selectPage] {
        const QString path=DialogUtils::openFile(window,"选择录音文件",QString(),"录音 (*.wav *.flac *.raw);;所有文件 (*)");
        if(path.isEmpty())return;
        selectPage(DemoPage::Records, DemoPage::AdvancedTableSub);
        statusBar->showMessage("已选择 "+QFileInfo(path).fileName()+" · 示例接入点，未执行文件解析",8000);
    });
    auto* recordingsTable=common->findChild<AdvancedTable*>("RecordingAdvancedTable");
    if (options.mode==DemoMode::Workspace) recordingsTable->setExportButtonVisible(false);
    QObject::connect(exportAction,&QAction::triggered,recordingsTable,&AdvancedTable::exportFilteredCsv);
    QObject::connect(recordingsTable,&AdvancedTable::exportCompleted,statusBar,[statusBar](const QString& path,int rows) {
        statusBar->showMessage(QString("已导出 %1 条记录至 %2").arg(rows).arg(QFileInfo(path).fileName()),8000);
    });
    QObject::connect(recordingsTable,&AdvancedTable::exportFailed,statusBar,[statusBar](const QString&,const QString& error) {
        statusBar->showMessage("导出失败："+error,8000);
    });
    QObject::connect(saveLayout,&QAction::triggered,window,[window,statusBar] {
        QSettings settings; settings.setValue("mainWindow/placement",WindowPlacement::save(window)); statusBar->showMessage("当前窗口布局已保存",4000);
    });
    auto themeLabel=[](const QString& name) {
        return name=="dark" ? QString("深色主题") : name=="light" ? QString("浅色主题") : name;
    };
    auto refreshThemeAction=[themeAction,themeMenu,themeLabel] {
        const QString current=StyleManagerAdapter::instance()->currentTheme();
        themeAction->setText(themeLabel(current));
        themeAction->setToolTip("当前主题："+themeLabel(current));
        for (auto* action:themeMenu->actions()) action->setChecked(action->data().toString()==current);
    };
    // 遍历 XML 发现的主题，新增 ocean.xml 等配置后自动出现在菜单中。
    auto rebuildThemeMenu=[themeMenu,themeLabel,refreshThemeAction,statusBar] {
        themeMenu->clear();
        for (const QString& name:StyleManagerAdapter::instance()->themes()) {
            auto* action=themeMenu->addAction(themeLabel(name)); action->setData(name); action->setCheckable(true);
            QObject::connect(action,&QAction::triggered,themeMenu,[name,refreshThemeAction,statusBar] {
                auto* manager=StyleManagerAdapter::instance();
                if (!manager->setCurrentTheme(name) || !manager->updateTheme())
                    statusBar->showMessage("主题加载失败："+manager->errorString(),8000);
                refreshThemeAction();
            });
        }
        refreshThemeAction();
    };
    rebuildThemeMenu();
    QObject::connect(StyleManagerAdapter::instance(),&acss::QtAdvancedStylesheet::currentStyleChanged,
                     themeMenu,rebuildThemeMenu);
    QObject::connect(ThemeTokens::instance(),&ThemeTokens::tokensChanged,themeMenu,refreshThemeAction);

    // 主内容
    rootLayout->addWidget(centralWidget, 1);

    window->setContentWidget(contentRoot);
    window->setStatusBar(statusBar);

    // 子屏有自己的标题栏和状态栏，无主控的账户/全局搜索/菜单/工具栏。
    // 各屏可以同时打开不同分析页面；共享录音列表直接复用主屏源模型，不复制数据。
    QPointer<QAbstractItemModel> recordings=recordingsTable->sourceModel();
    QObject::connect(workspace,&MultiScreenWorkspace::windowCreated,window,[recordings,workspace](const QString& id,ScreenWindow* secondary) {
        auto* pages=new TabWidget;
        pages->addTab(new DirectionAnalysisPage(pages),"测向监视");
        pages->addTab(new DataManagementPage(pages),"数据监控");
        auto* table=new AdvancedTable(pages); table->setSourceModel(recordings); table->setPageSize(20);
        table->setEditTriggers(QAbstractItemView::NoEditTriggers);
        pages->addTab(table,"共享录音列表");
        pages->setCurrentIndex((workspace->secondaryIds().size()-1)%2);
        secondary->setContentWidget(pages);
        secondary->setContextText("模拟视图 · 共享录音源");
        secondary->titleBar()->setTitleAlignment(CustomTitleBar::TitleAlignment::Left);
        if(id.startsWith("screen-"))secondary->setWindowState(Qt::WindowMaximized);
        // 子屏之间独立切换页签/缩放；只有业务数据模型共享。
        QObject::connect(pages,&QTabWidget::currentChanged,secondary,[secondary,pages](int index) {
            secondary->setContextText(QString("%1 · 模拟视图").arg(pages->tabText(index)));
        });
    });
    QObject::connect(workspace,&MultiScreenWorkspace::compositorPlacementRequested,statusBar,[statusBar](const QString&,QScreen*) {
        statusBar->showMessage("已创建对应角色窗口；Wayland 下最终屏幕位置由合成器决定。",6000);
    });

    // 主标题栏独立配置，系统窗口标题/图标默认同步；这里演示覆盖展示标题。
    // 标题栏只发送搜索/操作信号，业务行为由应用实现。
    auto* titleBar=window->titleBar();
    titleBar->setTitle(options.dashboard?"数据管理软件":"水声数据管理中心");
    // 布局和颜色分别配置；--theme sg-blue --centered-title 可查看设计稿风格。
    // WithTitle 让图标与标题作为一个整体排列，左右按钮不会改变它的居中基准。
    titleBar->setIconPlacement(CustomTitleBar::IconPlacement::WithTitle);
    titleBar->setTitleAlignment((options.centeredTitle||options.dashboard)
        ?CustomTitleBar::TitleAlignment::Center:CustomTitleBar::TitleAlignment::Left);
    if(options.dashboard)titleBar->setDecoration(CustomTitleBar::Decoration::Technical);
    titleBar->setSearchVisible(true); titleBar->setSettingsVisible(true); titleBar->setUserVisible(true);
    titleBar->setSearchPlaceholderText("搜索录音 · Ctrl+K");
    // 标题栏只负责入口；消息模型可同时绑定多个窗口/面板，未读数保持同步。
    auto* messages=window->findChild<NotificationModel*>("CommonDemoNotifications");
    titleBar->setNotificationsVisible(true); titleBar->notificationButton()->setModel(messages);
    auto* notificationPopup=new NotificationPopup(window); notificationPopup->setObjectName("DemoTitleNotificationPopup"); notificationPopup->setModel(messages);
    QObject::connect(titleBar,&CustomTitleBar::notificationsRequested,notificationPopup,[titleBar,notificationPopup] {
        QWidget* anchor=titleBar->notificationButton()->isVisible()?static_cast<QWidget*>(titleBar->notificationButton()):titleBar;
        if(notificationPopup->isVisible())notificationPopup->hide(); else notificationPopup->popup(anchor);
    });
    QObject::connect(notificationPopup->panel(),&NotificationPanel::actionRequested,mainTabWidget,[selectPage,notificationPopup](const QString& id) {
        if (id.startsWith("import")) selectPage(DemoPage::Records, DemoPage::AdvancedTableSub);
        else selectPage(DemoPage::Monitoring, DemoPage::DataManagementSub);
        notificationPopup->hide();
    });
    // 无照片时采用姓名字形占位，不把低分辨率示意头像放大。
    titleBar->setUserInfo("演示用户",QPixmap(),"本地示例 · 数据分析");
    auto* accountMenu=new QMenu(titleBar);
    auto* accountLabel=accountMenu->addAction("演示用户 · 本地账户"); accountLabel->setEnabled(false);
    accountMenu->addSeparator();
    auto* profileAction=accountMenu->addAction("用户信息");
    QObject::connect(profileAction,&QAction::triggered,window,[window] {
        DialogUtils::messageInfo(window,"用户信息","演示用户\n角色：数据分析\n此处可接入应用的账户信息和权限服务。");
    });
    titleBar->userButton()->setMenu(accountMenu);
    auto* titleSettings=new QMenu(titleBar); titleBar->settingsButton()->setMenu(titleSettings);
    auto* alignment=titleSettings->addMenu("标题位置"); auto* alignmentGroup=new QActionGroup(titleBar);
    auto* left=alignment->addAction("左侧"); auto* center=alignment->addAction("居中");
    for(auto* action:{left,center}) { action->setCheckable(true); alignmentGroup->addAction(action); }
    ((options.centeredTitle||options.dashboard)?center:left)->setChecked(true);
    QObject::connect(left,&QAction::triggered,titleBar,[titleBar] { titleBar->setTitleAlignment(CustomTitleBar::TitleAlignment::Left); });
    QObject::connect(center,&QAction::triggered,titleBar,[titleBar] { titleBar->setTitleAlignment(CustomTitleBar::TitleAlignment::Center); });
    auto* followIcon=titleSettings->addAction("图标随标题对齐"); followIcon->setCheckable(true); followIcon->setChecked(true);
    QObject::connect(followIcon,&QAction::toggled,titleBar,[titleBar](bool enabled) {
        titleBar->setIconPlacement(enabled?CustomTitleBar::IconPlacement::WithTitle:CustomTitleBar::IconPlacement::Leading);
    });
    auto* technical=titleSettings->addAction("科技风标题装饰"); technical->setCheckable(true); technical->setChecked(options.dashboard);
    QObject::connect(technical,&QAction::toggled,titleBar,[titleBar](bool enabled) {
        titleBar->setDecoration(enabled?CustomTitleBar::Decoration::Technical:CustomTitleBar::Decoration::Plain);
    });
    auto* ownTitle=titleSettings->addAction("使用独立展示标题"); ownTitle->setCheckable(true); ownTitle->setChecked(true);
    QObject::connect(ownTitle,&QAction::toggled,titleBar,[titleBar,options](bool enabled) { if(enabled)titleBar->setTitle(options.dashboard?"数据管理软件":"水声数据管理中心"); else titleBar->resetTitle(); });
    auto* showIcon=titleSettings->addAction("显示应用图标"); showIcon->setCheckable(true); showIcon->setChecked(true);
    QObject::connect(showIcon,&QAction::toggled,titleBar,&CustomTitleBar::setIconVisible);
    auto* searchToggle=titleSettings->addAction("显示全局搜索"); searchToggle->setCheckable(true); searchToggle->setChecked(true);
    QObject::connect(searchToggle,&QAction::toggled,titleBar,&CustomTitleBar::setSearchVisible);
    titleSettings->addAction(themeAction);
    // 左侧为业务入口，QAction 仍由应用持有；点击仅演示页面导航，不启动真实采集。
    auto* analysisAction=new QAction("分析工作台",titleBar);
    titleBar->addTitleAction(analysisAction,CustomTitleBar::ActionPosition::Left);
    QObject::connect(analysisAction,&QAction::triggered,mainTabWidget,[selectPage] { selectPage(DemoPage::Acoustic, DemoPage::AcousticSub); });
    auto* showLeftActions=titleSettings->addAction("显示左侧业务入口"); showLeftActions->setCheckable(true); showLeftActions->setChecked(true);
    QObject::connect(showLeftActions,&QAction::toggled,analysisAction,&QAction::setVisible);
    // 可复用 QAction；窄窗口会自动出现在“更多操作”菜单，动作仍是同一个对象。
    auto* taskAction=new QAction("任务中心",titleBar); titleBar->addTitleAction(taskAction);
    QObject::connect(taskAction,&QAction::triggered,mainTabWidget,[selectPage] { selectPage(DemoPage::Monitoring, DemoPage::DataManagementSub); });
    if(options.mode==DemoMode::Workspace) QObject::connect(titleBar,&CustomTitleBar::searchSubmitted,window,[window,selectPage,statusBar](const QString& text) {
        auto* table=window->findChild<AdvancedTable*>("RecordingAdvancedTable");
        if(!table)return;
        table->setFilterText(text); selectPage(DemoPage::Records, DemoPage::AdvancedTableSub);
        statusBar->showMessage(text.isEmpty()?"已清空录音筛选":QString("录音搜索：%1 · %2 条结果").arg(text).arg(table->pager()->totalRows()),6000);
    });

    // 几何持久化属于应用；库不写入全局设置，多个窗口可选择不同 key。
    const bool smoke = options.smokeTest;
    QSettings settings;
    if (!smoke && options.mode==DemoMode::Workspace) {
        // 新格式保存稳定屏幕身份；旧 Qt 几何格式仅用于首次迁移。
        // 没有历史记录时沿用框架按目标屏缩放并限幅的初始尺寸。
        if (!WindowPlacement::restore(window,settings.value("mainWindow/placement").toByteArray()))
            window->restoreGeometry(settings.value("mainWindow/geometry").toByteArray());
        QObject::connect(&app, &QCoreApplication::aboutToQuit, window, [window] {
            QSettings settings; settings.setValue("mainWindow/placement",WindowPlacement::save(window));
        });
    }
    window->setProperty("catalogMode",options.mode==DemoMode::Catalog);
    if(options.mode==DemoMode::Catalog) {
        mainTabWidget->setCurrentIndex(DemoPage::Basic);
        window->setTitle("BaseWidgets 组件目录"); titleBar->setTitle("BaseWidgets 组件目录");
        menuBar->hide(); toolBar->hide(); statusBar->hide();
        openAction->setEnabled(false); exportAction->setEnabled(false);
        titleBar->setSettingsVisible(false); titleBar->setUserVisible(false);
        titleBar->setNotificationsVisible(false); analysisAction->setVisible(false); taskAction->setVisible(false);
        titleBar->setSearchPlaceholderText("搜索组件 · Ctrl+K");
        titleBar->addTitleAction(sidebarToggle,CustomTitleBar::ActionPosition::Left);
        titleBar->addTitleAction(zoomMenu->menuAction());
        titleBar->addTitleAction(themeAction);
        for(auto* button:titleBar->findChildren<QToolButton*>())
            if(button->defaultAction()==themeAction || button->defaultAction()==zoomMenu->menuAction())button->setPopupMode(QToolButton::InstantPopup);
        installCatalogSearch(*window);
    }
    if(options.dashboard) {
        titleBar->setProminentTitle(true);
        titleBar->setIcon(icon("orbit"));
        menuBar->hide();
        toolBar->hide();
        searchToggle->setChecked(false);
        taskAction->setVisible(false);
        analysisAction->setText("算法启动");
        titleSettings->addAction(sidebarToggle);
        titleSettings->addMenu(zoomMenu);
        titleSettings->addMenu(fileMenu);


    }
    window->show();
    if(!smoke && options.mode==DemoMode::Workspace) {
        workspace->setPrimaryScreen(WindowPlacement::screenFor(window));
        workspace->setAutomaticSecondaryWindows(true);
    }
    return window;
}
}
