// 完整接入示例：高 DPI 设置→QApplication→初始化主题→组合主窗口。
// --smoke-test 遍历所有页面并退出；普通启动展示交互，--verify 开启可选回归验证。
#include <QApplication>
#include <basewidgets/Core/UiScaleManager.h>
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
#include <QSignalBlocker>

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
#include <basewidgets/Views/DashboardNavigation.h>
#include <basewidgets/Containers/DashboardStatusBar.h>
#include <basewidgets/Containers/DashboardUsage.h>
#include <QProgressBar>
#include <QRubberBand>
#include <QToolButton>
#include <QTimer>
#include <basewidgets/Charts/QCustomplot.h>
#include <basewidgets/Charts/StyledPlot.h>
#include <QMenu>
#include <QtMath>
#include "pages/InputsPage.h"
#include "pages/CommonWidgetsPage.h"
#include "pages/CommonViewsPage.h"
#include "pages/DashboardPage.h"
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

#include "DemoSmokeChecks.h"
#include "DemoCatalog.h"
namespace widgets_demo {
int runDemoSmokeChecks(DemoMainWindow& host, const DemoOptions& options) {
    qInfo()<<"Demo smoke environment"<<"Qt"<<QT_VERSION_STR<<"mode"<<int(options.mode)<<"font"<<qApp->font()<<"DPR"<<host.devicePixelRatioF();
    auto* window=&host;
    auto* mainTabWidget=window->findChild<TabWidget*>("WorkspaceTabs");
    if(!mainTabWidget)return 1;
            const QString captureDir = qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
            if (!captureDir.isEmpty()) QDir().mkpath(captureDir);
            bool ok = qApp->styleSheet().isEmpty();
            auto require=[&ok,window,mainTabWidget,&options](bool passed,const char* label) { if(!passed)qWarning()<<"Demo smoke failed"<<int(options.mode)<<StyleManagerAdapter::instance()->currentTheme()<<mainTabWidget->currentIndex()<<window->size()<<label; ok=passed&&ok; };
            auto* sidebar=window->findChild<DashboardNavigation*>("DemoSidebarNavigation");
            auto currentSub=[mainTabWidget]() -> int {
                auto* composite=qobject_cast<CompositePage*>(mainTabWidget->currentWidget());
                return composite?composite->currentIndex():-1;
            };
            auto* status=qobject_cast<DashboardStatusBar*>(window->statusBar());
            auto* usage=status?status->findChild<DashboardUsage*>():nullptr;
            auto* meter=usage?usage->findChild<QProgressBar*>():nullptr;
            require(meter && meter->isVisible() && meter->value()==50,"main status bar shows demo usage");
            auto* heading=window->titleBar();
            require(heading && heading->prominentTitle() && heading->titleAlignment()==CustomTitleBar::TitleAlignment::Center
                    && heading->decoration()==CustomTitleBar::Decoration::Technical,"main window uses dashboard title");
            require(mainTabWidget->count()==DemoPage::Count,"all consolidated demo pages are registered");
            require(sidebar && sidebar->count()==DemoPage::Count+(options.dashboard?5:1),"sidebar navigation matches top-level pages");
            require(sidebar && sidebar->getCurrentButton()==mainTabWidget->currentIndex(),"sidebar follows page stack");
            require(mainTabWidget->tabBar()->isHidden(),"top-level tab bar is replaced by sidebar");
            require(mainTabWidget->tabText(DemoPage::Common)=="常用组件","views live in the common components tab");
            require(mainTabWidget->tabText(DemoPage::Dashboard)=="总览","dashboard is the overview entry");
            for (int designWidth : {1100,640}) {
                const QSize target=UiMetrics::size(window,designWidth,760);
                const int width=target.width();
                window->resize(target);
                QApplication::processEvents();
                // 收窄时侧栏先按最小宽度收起，随后窗口才能继续缩到目标宽度。
                if(window->width()!=width) {
                    // 侧栏收起需要一次布局事件；重试期间不视为失败。
                    qInfo()<<"Demo smoke: resize after sidebar collapse"<<width<<"current"<<window->width();
                    for(int pass=0;pass<3;++pass) { QApplication::processEvents(); window->resize(target); QApplication::processEvents(); }
                }
                if(window->width()!=width)
                    qWarning()<<"Demo smoke: requested width"<<width<<"got"<<window->width()
                             <<"minimum"<<window->minimumWidth()<<window->minimumSizeHint();
                ok = window->width()==width && ok;
                require(sidebar && sidebar->isVisible()==(designWidth>=900),"sidebar follows responsive breakpoint");
                for (const QString theme : StyleManagerAdapter::instance()->themes()) {
                    auto* manager = StyleManagerAdapter::instance();
                    ok = manager->setCurrentTheme(theme) && manager->updateTheme() && ok;
                    for (int i=0;i<mainTabWidget->count();++i) {
                        mainTabWidget->setCurrentIndex(i);
                        auto* composite=qobject_cast<CompositePage*>(mainTabWidget->widget(i));
                        const int subCount=composite?composite->tabWidget()->count():1;
                        for(int s=0;s<subCount;++s) {
                            if(composite)composite->setCurrentIndex(s);
                            QApplication::processEvents();
                            if(i==DemoPage::Common && s==DemoPage::AdvancedTableSub && theme=="light") {
                                auto* table=window->findChild<AdvancedTable*>("RecordingAdvancedTable"); auto* view=table->view(); int rows=0;
                                for(int r=0;r<view->model()->rowCount();++r) {const QRect rect=view->visualRect(view->model()->index(r,0)); if(rect.top()>=0 && rect.bottom()<view->viewport()->height())++rows;}
                                qInfo()<<"Table layout"<<width<<window->size()<<"viewport"<<view->viewport()->size()<<"complete rows"<<rows;
                            }
                            const QPixmap image = window->grab();
                            ok = !image.isNull() && ok;
                            if (!captureDir.isEmpty())
                                ok = image.save(QDir(captureDir).filePath(QString("demo-%1-%2-%3-%4.png").arg(width).arg(theme).arg(i).arg(s))) && ok;
                            // 输入页下半部含表单字段与范围控件，额外抓一张滚动到底的截图。
                            if (!captureDir.isEmpty() && designWidth==1100 && theme==QStringLiteral("dark")
                                && i==DemoPage::Basic && s==DemoPage::InputsSub) {
                                for (auto* scroll : mainTabWidget->widget(i)->findChildren<QScrollArea*>()) {
                                    if (!scroll->isVisible()) continue; // 只抓当前二级页签的滚动区。
                                    scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
                                    QApplication::processEvents();
                                    ok = window->grab().save(QDir(captureDir).filePath("demo-inputs-bottom.png")) && ok;
                                    scroll->verticalScrollBar()->setValue(0);
                                    break;
                                }
                            }
                        }
                    }
                }
            }
            // 宽屏首页用于核对四张指标卡与双列图表布局；不影响普通启动偏好。
            if(StyleManagerAdapter::instance()->themes().contains("sg-blue")) {
                auto* manager=StyleManagerAdapter::instance(); const QString previous=manager->currentTheme();
                auto* bar=window->titleBar(); const auto alignment=bar->titleAlignment(); const auto decoration=bar->decoration();
                manager->setCurrentTheme("sg-blue"); manager->updateTheme();
                bar->setTitleAlignment(CustomTitleBar::TitleAlignment::Center); bar->setDecoration(CustomTitleBar::Decoration::Technical);
                mainTabWidget->setCurrentIndex(DemoPage::Dashboard); window->resize(1920,1080); QApplication::processEvents();
                if(!captureDir.isEmpty()) {
                    for(const QString& theme:QStringList{"light","dark","sg-blue"}) {
                        if(!manager->themes().contains(theme)) continue;
                        manager->setCurrentTheme(theme);
                        manager->updateTheme();
                        QApplication::processEvents();
                        const auto file=QString("dashboard-%1-wide.png").arg(theme);
                        ok=window->grab().save(QDir(captureDir).filePath(file))&&ok;
                    }
                }
                for(int index:{DemoPage::Storage,DemoPage::Users}) {
                    mainTabWidget->setCurrentIndex(index);
                    QApplication::processEvents();
                    if(!captureDir.isEmpty()) ok=window->grab().save(QDir(captureDir).filePath(QString("management-%1.png").arg(index)))&&ok;
                }
                bar->setTitleAlignment(alignment); bar->setDecoration(decoration); window->resize(640,760);
                manager->setCurrentTheme(previous); manager->updateTheme();
            }
            // Real command-bar actions navigate to business pages; a page outside this
            // group clears every check state. No file chooser or settings write in smoke.
            if(auto* toolbar=window->findChild<QToolBar*>("DemoToolBar")) {
                for(const auto& command:QList<QPair<QString,int>>{{"录音",DemoPage::Records},{"监控",DemoPage::Monitoring},{"测向",DemoPage::Direction}}) {
                    QAction* found=nullptr;
                    for(auto* action:toolbar->actions())if(action->text()==command.first) { found=action; break; }
                    require(found!=nullptr,"command action exists");
                    if(found) {
                        found->trigger();
                        require(mainTabWidget->currentIndex()==command.second,"command opens expected page");
                        require(found->isChecked(),"command remains selected");
                        if(command.first=="录音") require(currentSub()==DemoPage::AdvancedTableSub,"record command opens advanced table");
                        if(command.first=="监控") require(currentSub()==DemoPage::DataManagementSub,"monitor command opens data management");
                        if(command.first=="测向") require(currentSub()==DemoPage::DirectionSub,"direction command opens direction analysis");
                    }
                }
                mainTabWidget->setCurrentIndex(DemoPage::Inputs);
                for(auto* action:toolbar->actions())if(action->isCheckable())require(!action->isChecked(),"unrelated page clears command selection");
                if(auto* theme=window->findChild<QAction*>("WorkspaceThemeAction")) {
                    auto* manager=StyleManagerAdapter::instance(); const QString before=manager->currentTheme();
                    require(theme->menu()!=nullptr,"theme command provides menu");
                    if(theme->menu()) {
                        require(theme->menu()->actions().size()==manager->themes().size(),"all configured themes are listed");
                        for(auto* choice:theme->menu()->actions()) {
                            choice->trigger(); require(manager->currentTheme()==choice->data().toString(),"theme menu selects configured theme");
                            require(choice->isChecked(),"active theme is checked");
                        }
                        manager->setCurrentTheme(before); manager->updateTheme();
                    }
                } else ok=false;
            } else ok=false;
            require(!mainTabWidget->hoverEffectEnabled() && !mainTabWidget->contentHoverEffectEnabled(),"page and tab hover default off");
            // 第二轮新增控件：表单字段、浮层提示与独立分页都应在真实页面中可用。
            require(window->findChild<FormField*>("DemoEmailField")!=nullptr,"form field demo is registered");
            require(window->findChild<SearchableComboBox*>("DemoStationCombo")!=nullptr,"searchable combo demo is registered");
            require(window->findChild<RangeSlider*>("DemoRangeSlider")!=nullptr,"range slider demo is registered");
            require(window->findChild<Pagination*>("AdvancedTablePagination")!=nullptr,"advanced table uses standalone pagination");
            if(auto* toastButton=window->findChild<PushButton*>("CommonDemoToastSuccess")) {
                toastButton->click(); QApplication::processEvents();
                auto* toast=window->findChild<Toast*>();
                require(toast&&toast->isVisible(),"toast shows over the workspace window");
                if(toast)toast->dismiss();
            } else ok=false;

            // Verify the title-bar business integration: submit a query and open the task page.
            auto* title=window->titleBar();
            if(title && options.mode==DemoMode::Workspace) {
                title->setSearchText("station_1");
                QMetaObject::invokeMethod(title->searchEdit(),"returnPressed",Qt::DirectConnection);
                auto* table=window->findChild<AdvancedTable*>("RecordingAdvancedTable");
                ok=table && table->pager()->totalRows()==50 && mainTabWidget->currentIndex()==DemoPage::Records && ok;
                require(currentSub()==DemoPage::AdvancedTableSub,"search opens advanced table");
                title->setSearchText(""); QMetaObject::invokeMethod(title->searchEdit(),"returnPressed",Qt::DirectConnection);
                auto* model=window->findChild<NotificationModel*>("CommonDemoNotifications");
                auto* popup=window->findChild<NotificationPopup*>("DemoTitleNotificationPopup");
                require(model&&popup&&title->notificationButton()->model()==model,"title bell shares demo notification model");
                if(model&&popup) {
                    const int before=model->unreadCount();
                    model->addMessage({"smoke-notification","Smoke task","Synthetic notification",{},FeedbackTone::Info,false,"查看任务"});
                    require(title->notificationButton()->unreadCount()==before+1,"title badge updates");
                    title->notificationButton()->click(); QApplication::processEvents(); require(popup->isVisible(),"title bell opens message panel");
                    popup->panel()->openMessage("smoke-notification"); require(model->unreadCount()==before,"viewing message updates shared unread count");
                    if(auto* action=popup->findChild<PushButton*>("NotificationAction"))action->click();
                    require(mainTabWidget->currentIndex()==DemoPage::Monitoring&&!popup->isVisible(),"message action navigates to monitoring");
                    require(currentSub()==DemoPage::DataManagementSub,"message action opens data management");
                    model->removeMessage("smoke-notification");
                }
                bool foundLeft=false;
                for(auto* action:title->findChildren<QAction*>())if(action->text()==(options.dashboard?"算法启动":"分析工作台")) { action->trigger(); foundLeft=true; break; }
                require(foundLeft&&mainTabWidget->currentIndex()==DemoPage::Acoustic,"left title action opens analysis page");
                require(currentSub()==DemoPage::AcousticSub,"analysis action opens acoustic tab");
                bool foundTask=false;
                for(auto* action:title->findChildren<QAction*>())if(action->text()=="任务中心") { action->trigger(); foundTask=true; break; }
                ok=foundTask && mainTabWidget->currentIndex()==DemoPage::Monitoring && ok;
                require(currentSub()==DemoPage::DataManagementSub,"task action opens data management");
            } else if(!title)ok=false;

            // Exercise the role-based workspace on one offscreen surface as an explicit preview.
            auto* workspace=window->findChild<MultiScreenWorkspace*>("DemoMultiScreenWorkspace");
            if(workspace) {
                const QString id="smoke-secondary";
                auto* auxiliary=workspace->openSecondary(id,WindowPlacement::screenFor(window),"子屏 · 测向 / 数据监控");
                ok=auxiliary && auxiliary->role()==ScreenWindow::Role::Secondary && auxiliary->parentWidget()==nullptr && ok;
                if(auxiliary) {
                    QApplication::processEvents();
                    ok=auxiliary->titleBar()->profile()==CustomTitleBar::Profile::SecondaryWindow && auxiliary->statusBar() && ok;
                    auto* shared=auxiliary->findChild<AdvancedTable*>();
                    auto* source=window->findChild<AdvancedTable*>("RecordingAdvancedTable");
                    ok=shared && source && shared->sourceModel()==source->sourceModel() && ok;
                    if(!captureDir.isEmpty())ok=auxiliary->grab().save(QDir(captureDir).filePath("secondary-workspace.png")) && ok;
                    ok=workspace->openSecondary(id,WindowPlacement::screenFor(window))==auxiliary && ok;
                    workspace->closeSecondary(id); ok=!auxiliary->isVisible() && ok;
                    workspace->openSecondary(id,WindowPlacement::screenFor(window)); ok=auxiliary->isVisible() && ok;
                    workspace->closeSecondary(id);
                }
            } else ok=false;
            for (QWidget* widget : QApplication::allWidgets()) ok = widget->styleSheet().isEmpty() && ok;
            if(options.mode==DemoMode::Catalog) {
                auto* toggle=window->findChild<QAction*>("WorkspaceSidebarToggle");
                QToolButton* directory=nullptr;
                for(auto* button:heading->findChildren<QToolButton*>("TitleBarCustomAction"))
                    if(button->defaultAction()==toggle) directory=button;
                require(directory && directory->isVisible(),"catalog has a visible directory action");
                if(directory && sidebar) {
                    directory->click();
                    require(sidebar->isVisible(),"title action reveals the narrow sidebar");
                    directory->click();
                    require(!sidebar->isVisible(),"title action hides the narrow sidebar");
                }
                require(findComponents(" logindialog ").size()==1,"catalog trims and folds case");
                require(findComponents("登录").size()==1,"catalog Chinese alias");
                require(findComponents("表格").size()>1,"catalog multiple matches");
                require(findComponents("no-such-component").isEmpty(),"catalog missing query");
                for(const auto& entry:demoCatalog()) {
                    require(navigateTo(*window,entry.target),qPrintable(entry.id));
                    if(entry.target.part!=WindowPart::None) QApplication::processEvents();
                }
                require(usage && usage->findChild<QRubberBand*>(),"catalog marks the live status meter");
                const int page=mainTabWidget->currentIndex();
                const auto matches=findComponents("DashboardNavigation");
                if(sidebar) sidebar->setCollapsed(true);
                require(matches.size()==1 && navigateTo(*window,matches.first().target)
                        && sidebar && !sidebar->isCollapsed() && sidebar->isVisible()
                        && mainTabWidget->currentIndex()==page,"catalog reveals live navigation without switching pages");
                const int previous=mainTabWidget->currentIndex();
                require(!navigateTo(*window,{DemoPage::Count,-1,"invalid"}) && previous==mainTabWidget->currentIndex(),"invalid navigation preserves page");
                auto* table=window->findChild<AdvancedTable*>("RecordingAdvancedTable");
                require(table && table->pager()->totalRows()==200,"catalog preserves source filter");
            }
    return ok?0:1;
}
}
