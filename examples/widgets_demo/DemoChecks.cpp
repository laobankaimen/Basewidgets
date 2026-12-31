#include "pages/ManagementPages.h"
#include <basewidgets/Views/DashboardNavigation.h>
#include <basewidgets/Core/UiScaleManager.h>
#include "DemoOptions.h"
#include "DemoCatalog.h"
#include "DemoWindow.h"
#include <QListWidget>
#include "../../tests/support/TestSupport.h"
#include "../../tests/support/LayoutChecks.h"
#include "pages/GaugesPage.h"
#include "pages/AcousticPage.h"
#include "pages/DirectionAnalysisPage.h"
#include "pages/DataManagementPage.h"
#include "pages/DashboardPage.h"
#include "pages/CommonWidgetsPage.h"
#include "pages/InputsPage.h"
#include <basewidgets/Containers/ValidationSummary.h>
#include <basewidgets/Containers/ResultState.h>
#include <basewidgets/Inputs/TextActionButton.h>
#include "pages/CommonViewsPage.h"
#include "pages/CompositePage.h"
#include "DemoAbout.h"
#include "DemoPageIds.h"
#include "../../tests/TestSuites.h"
using namespace widgets_demo;

class DemoTests : public QObject {
    Q_OBJECT
    QTemporaryDir output;
private slots:
    void workspaceExportsFilteredRowsToConfirmedPath()
    {
        DemoOptions options; options.smokeTest=true;
        QScopedPointer<DemoMainWindow> window(createDemoWindow(*qApp,options));
        auto* action=window->findChild<QAction*>("WorkspaceExportAction");
        auto* table=window->findChild<AdvancedTable*>("RecordingAdvancedTable"); QVERIFY(action && table);
        QVERIFY(table->findChild<QPushButton*>("ExportCsvBtn")->isHidden());
        table->setFilterText("station_1_"); const int rows=table->pager()->totalRows(); QVERIFY(rows>20);
        QSignalSpy done(table,&AdvancedTable::exportCompleted),failed(table,&AdvancedTable::exportFailed);
        QTemporaryDir dir; QVERIFY(dir.isValid()); QFile file(dir.filePath("result.csv"));
        QVERIFY(file.open(QIODevice::WriteOnly)); file.write("original"); file.close();
        for (int i=0;i<3;++i) {
            bool confirmed=false;
            QTimer::singleShot(30,window.data(),[&] {
                auto* dialog=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!dialog) return;
                if (i==0) { dialog->reject(); return; }
                dialog->findChild<QLineEdit*>("FilePickerName")->setText(dir.filePath("result"));
                QTimer::singleShot(20,dialog,[&] {
                    auto* confirm=qobject_cast<QDialog*>(QApplication::activeModalWidget()); if (!confirm) return;
                    auto* msg=confirm->findChild<QScrollArea*>("DialogMessageScroll");
                    confirmed=msg && msg->accessibleName().contains(file.fileName());
                    if (i==1) table->setSourceModel(nullptr);
                    confirm->accept();
                });
                dialog->findChild<QDialogButtonBox*>()->button(QDialogButtonBox::Ok)->click();
            });
            auto* source=table->sourceModel(); action->trigger(); QCOMPARE(confirmed,i!=0);
            QCOMPARE(done.count(),i==2 ? 1 : 0); QCOMPARE(failed.count(),i==0 ? 0 : 1);
            QVERIFY(file.open(QIODevice::ReadOnly)); const auto bytes=file.readAll(); file.close();
            if (i<2) QCOMPARE(bytes,QByteArray("original"));
            else { QCOMPARE(bytes.count('\n'),rows+1); QCOMPARE(done.first().first().toString(),file.fileName()); QCOMPARE(done.first().last().toInt(),rows); }
            if (i==1) table->setSourceModel(source);
        }
    }
    void managementNavigationAndActions()
    {
        DashboardNavigation nav;
        nav.addEntry("首页",0);
        nav.addSection("权限管理");
        nav.addEntry("用户管理",7);
        QVERIFY(nav.item(2)->isHidden());
        nav.setCurrentRow(1);
        QTest::keyClick(&nav,Qt::Key_Return);
        QVERIFY(!nav.item(2)->isHidden());
        nav.selectEntry(7);
        QCOMPARE(nav.getCurrentButton(),7);
        nav.selectEntry(0);
        QVERIFY(nav.item(2)->isHidden());
        QScopedPointer<QWidget> page(createUsersPage());
        auto* table=page->findChild<AdvancedTable*>("AccountTable");
        QVERIFY(table);
        auto* pager=table->pager();
        QCOMPARE(pager->totalRows(),219);
        QCOMPARE(pager->pageSize(),16);
        pager->setCurrentPage(1);
        auto* view=table->view();
        QTRY_VERIFY(view->indexWidget(view->model()->index(0,5)));
        auto* cell=view->indexWidget(view->model()->index(0,5));
        const auto buttons=cell->findChildren<TextActionButton*>();
        QCOMPARE(buttons.size(),4);
        const auto status=view->model()->index(0,2);
        QCOMPARE(status.data().toString(),QString("启用"));
        buttons.first()->click();
        QTRY_COMPARE(view->model()->index(0,2).data().toString(),QString("禁用"));
        auto* query=page->findChild<QLineEdit*>("AccountQuery");
        QVERIFY(query);
        query->setText("Super Admin");
        QMetaObject::invokeMethod(query,"returnPressed");
        QTRY_COMPARE(pager->totalRows(),1);
        QCOMPARE(pager->currentPage(),0);
        QCOMPARE(view->model()->index(0,2).data().toString(),QString("启用"));
    }
    void dashboardZoomAndStretch()
    {
        DemoOptions options; options.smokeTest=true;
        QScopedPointer<DemoMainWindow> window(createDemoWindow(*qApp,options));
        auto* zoom=window->findChild<QMenu*>("WorkspaceZoomMenu"); QVERIFY(zoom);
        // offscreen 平台会将无边框主窗口限制在虚拟屏幕内，直接给页面分配逻辑空间。
        DashboardPage page;
        auto* scroll=page.findChild<QScrollArea*>("DashboardScroll"); QVERIFY(scroll);
        auto* tasks=scroll->findChild<DashboardPanel*>("DashboardTasks"); QVERIFY(tasks);
        auto* plot=scroll->findChild<RateHistoryPlot*>("DashboardPacketLoss"); QVERIFY(plot);
        page.resize(2340,1300);
        page.show();
        struct RestoreScale { ~RestoreScale() { UiScaleManager::instance()->resetScale(); } } restore;
        const auto initial=plot->xAxis->tickLabelFont();
        QFont custom=initial; custom.setPixelSize(23);
        plot->yAxis->setLabelFont(custom);
        auto* automatic=zoom->findChild<QAction*>("AutomaticZoom"); QVERIFY(automatic);
        auto* reset=zoom->findChild<QAction*>("ResetZoom"); QVERIFY(reset);
        automatic->trigger();
        QVERIFY(automatic->isChecked());
        int tested=0;
        int baseFontHeight=0;
        for (auto* action : zoom->actions()) {
            if (!action->data().isValid()) continue;
            ++tested;
            action->trigger();
            QVERIFY(action->isChecked());
            QVERIFY(!automatic->isChecked());
            QTest::qWait(30);
            const int percent=action->text().chopped(1).toInt();
            QCOMPARE(UiScaleManager::instance()->scaleFactor(window.data()),percent/100.);
            QCOMPARE(plot->storedPointCount(),25);
            QCOMPARE(plot->xAxis->tickLabelFont(),plot->font());
            QCOMPARE(plot->yAxis->labelFont(),custom);
            if (percent==100) baseFontHeight=plot->fontMetrics().height();
            if (percent>=125) QVERIFY(baseFontHeight>0 && plot->fontMetrics().height()>baseFontHeight);
            bwtests::checkReflow(scroll);
            const int bottom=tasks->mapTo(scroll->widget(),QPoint(0,tasks->height())).y();
            if (percent<=125) {
                QCOMPARE(scroll->verticalScrollBar()->maximum(),0);
                QCOMPARE(bottom,scroll->viewport()->height());
            }
        }
        QCOMPARE(tested,7);
        reset->trigger();
        QVERIFY(automatic->isChecked());
        QVERIFY(UiScaleManager::instance()->isAutoScaleEnabled(window.data()));
        QCOMPARE(plot->xAxis->tickLabelFont(),initial);
        for (const QSize size : {QSize(1920,1080),QSize(2560,1440),QSize(3840,2160)}) {
            QVERIFY(UiScaleManager::instance()->setScaleFactor(UiScaleManager::recommendedScale(size)));
            page.resize(size);
            QTRY_COMPARE(scroll->verticalScrollBar()->maximum(),0);
            QTRY_COMPARE(tasks->mapTo(scroll->widget(),QPoint(0,tasks->height())).y(),scroll->viewport()->height());
        }
    }
    void catalogNavigationAndKeyboardSearch()
    {
        DemoOptions options; options.mode=DemoMode::Catalog; options.smokeTest=true;
        QScopedPointer<DemoMainWindow> window(createDemoWindow(*qApp,options));
        auto* tabs=window->findChild<TabWidget*>("WorkspaceTabs"); QVERIFY(tabs);
        for(int width:{640,1100}) {
            window->resize(width,760); QTest::qWait(20); window->resize(width,760);
            window->activateWindow(); window->setFocus(); QTest::qWait(20);
            QTest::keyClick(window.data(),Qt::Key_K,Qt::ControlModifier); QTest::qWait(10);
            window->titleBar()->setSearchText("表格");
            QLineEdit* editor=nullptr;
            for(auto* edit:window->titleBar()->findChildren<QLineEdit*>())if(edit->isVisible() && edit->hasFocus())editor=edit;
            QVERIFY(editor); QTest::keyClick(editor,Qt::Key_Return);
            auto* results=window->findChild<QDialog*>("DemoCatalogResults"); QVERIFY(results);
            QTRY_VERIFY(results->isVisible());
            auto* list=results->findChild<QListWidget*>(); QVERIFY(list); QVERIFY(list->count()>1);
            QTest::keyClick(list,Qt::Key_Down); QTest::keyClick(list,Qt::Key_Return);
            QTRY_VERIFY(!results->isVisible());
            for(const auto& entry:demoCatalog())QVERIFY(navigateTo(*window,entry.target));
        }
        const int previous=tabs->currentIndex();
        QVERIFY(!navigateTo(*window,{DemoPage::Count,-1,"missing"})); QCOMPARE(tabs->currentIndex(),previous);
        auto* common=qobject_cast<CompositePage*>(tabs->widget(DemoPage::Common)); QVERIFY(common);
        auto* page=common->tabWidget()->widget(DemoPage::CommonWidgetsSub);
        auto* duplicate=new QWidget(page); duplicate->setObjectName("CommonDemoLoginOpen");
        QVERIFY(!navigateTo(*window,{DemoPage::Common,DemoPage::CommonWidgetsSub,"CommonDemoLoginOpen"}));
        QCOMPARE(tabs->currentIndex(),previous); delete duplicate;
        auto* table=window->findChild<AdvancedTable*>("RecordingAdvancedTable"); QVERIFY(table);
        table->setPresentationMode(AdvancedTable::PresentationMode::Basic);
        QVERIFY(navigateTo(*window,{DemoPage::Common,DemoPage::AdvancedTableSub,"AdvancedTablePagination"}));
        QTest::qWait(10); QVERIFY(window->findChild<QWidget*>("DemoTableMode")->hasFocus());
        QCOMPARE(table->pager()->totalRows(),200);
    }
    void demoOptionsAndCatalogContracts()
    {
        DemoOptions options; options.theme="preserve"; QString error;
        QVERIFY(!parseDemoOptions({"demo","--workspace","--catalog"},&options,&error));
        QCOMPARE(options.theme,QString("preserve")); QVERIFY(!error.isEmpty());
        QVERIFY(!parseDemoOptions({"demo","--catalog","--dashboard"},&options,&error));
        QVERIFY(!parseDemoOptions({"demo","--unknown"},&options,&error));
        QVERIFY(parseDemoOptions({"demo","--theme","dark","--catalog","--smoke-test"},&options,&error));
        QVERIFY(options.mode==DemoMode::Catalog); QVERIFY(options.smokeTest); QCOMPARE(options.theme,QString("dark"));
        QVERIFY(findComponents(" ").isEmpty()); QVERIFY(findComponents("missing component").isEmpty());
        QCOMPARE(findComponents(" LOGINdialog ").first().id,QString("LoginDialog"));
        QCOMPARE(findComponents("登录").first().id,QString("LoginDialog"));
        QVERIFY(findComponents("表格").size()>1);
        QSet<QString> ids; for(const auto& entry:demoCatalog()){QVERIFY(!ids.contains(entry.id));ids.insert(entry.id);}
    }

    void initTestCase()
    {
        // Access tokens before lazy manager initialization: must not recurse.
        QVERIFY(ThemeTokens::instance()->primary().isValid());
        // Validate the actual consumer path: the library supplies its own themes.
        StyleManagerAdapter::initialize(QString(), "themes", "light");
        QCOMPARE(StyleManagerAdapter::instance()->currentTheme(), QString("light"));
        QVERIFY(qobject_cast<NativeStyle*>(qApp->style()));
        QVERIFY(qApp->styleSheet().isEmpty());
        StyleManagerAdapter::instance()->setOutputDirPath(output.path());
    }
    void loginDemoSecondaryActionAndCaptchaRetry()
    {
        CommonWidgetsPage page;
        page.resize(1100, 760);
        page.show();
        auto* enable = page.findChild<QCheckBox*>("CommonDemoLoginCaptcha");
        auto* open = page.findChild<QPushButton*>("CommonDemoLoginOpen");
        QVERIFY(enable && open);
        enable->setChecked(true);
        open->click();
        auto* dialog = page.findChild<LoginDialog*>("CommonDemoLoginDialog");
        QVERIFY(dialog && dialog->isVisible());
        auto* change = dialog->findChild<QPushButton*>("LoginDialogChangePassword");
        auto* password = dialog->findChild<QLineEdit*>("LoginDialogPassword");
        auto* captcha = dialog->findChild<QLineEdit*>("LoginDialogCaptcha");
        QVERIFY(change && password && captcha);
        change->click();
        change->click();
        const auto hints = dialog->findChildren<Toast*>();
        QCOMPARE(hints.size(), 1);
        QVERIFY(hints.first()->isVisible());
        QVERIFY(!dialog->isBusy());
        QSignalSpy refreshed(dialog, &LoginDialog::captchaRefreshRequested);
        dialog->setAccount("demo");
        password->setText("test");
        captcha->setText("!");
        QTest::keyClick(captcha, Qt::Key_Return);
        QTRY_COMPARE(refreshed.count(), 1);
        QVERIFY(captcha->text().isEmpty());
        QCOMPARE(dialog->focusWidget(), captcha);
        QCOMPARE(captcha->accessibleDescription(), dialog->error());
        dialog->reject();
    }
    void formSummaryAndResultDemo()
    {
        InputsPage inputs; inputs.resize(1100,760); inputs.show();
        auto* summary=inputs.findChild<ValidationSummary*>();
        auto* validate=inputs.findChild<QPushButton*>("DemoFieldValidate");
        auto* clear=inputs.findChild<TextActionButton*>("DemoTextAction");
        QVERIFY(summary && validate && clear);
        validate->click(); QCOMPARE(summary->errorCount(),2);
        auto* token=inputs.findChild<FormField*>("DemoTokenField"); QVERIFY(token);
        auto* email=inputs.findChild<FormField*>("DemoEmailField"); QVERIFY(email);
        auto* scroll=inputs.findChild<QScrollArea*>(); QVERIFY(scroll);
        token->setError("路径 /"+QString(180,'M')); QTest::qWait(30);
        QCOMPARE(scroll->horizontalScrollBar()->maximum(),0);
        summary->findChildren<TextActionButton*>().last()->click(); QCOMPARE(scroll->horizontalScrollBar()->value(),0);
        QTest::keyClicks(token->field(),"abcdefghijkl"); QCOMPARE(summary->errorCount(),1); QVERIFY(email->hasError());
        QTest::keyClicks(email->field(),"demo@example.com"); QCOMPARE(summary->errorCount(),0);
        token->setError("Error");
        clear->click(); QVERIFY(summary->isHidden());
        CommonWidgetsPage page; page.resize(1100,760); page.show();
        auto* choice=page.findChild<QComboBox*>("DemoResultState");
        auto* result=page.findChild<ResultState*>(); QVERIFY(choice && result);
        auto* action=result->findChild<QPushButton*>("EmptyStateAction"); QVERIFY(action);
        choice->setCurrentIndex(3); QVERIFY(!result->description().isEmpty());
        action->click(); QCOMPARE(result->state(),ResultState::State::Loading);
        choice->setCurrentIndex(2); action->click(); QCOMPARE(result->state(),ResultState::State::Empty);
    }
    void commonWidgetsDemoIntegration()
    {
        CommonWidgetsPage page; page.resize(900,700); page.show();
        auto* segments=page.findChild<SegmentedControl*>("CommonDemoSegments");
        auto* banner=page.findChild<MessageBanner*>("CommonDemoBanner");
        auto* empty=page.findChild<EmptyState*>("CommonDemoEmptyState");
        auto* summary=page.findChild<QLabel*>("CommonDemoSummary");
        QVERIFY(segments&&banner&&empty&&summary); QTest::qWait(20);
        auto chips=page.findChildren<FilterChip*>(); QCOMPARE(chips.size(),3);
        segments->setCurrentIndex(2); QVERIFY(summary->text().contains("已归档"));
        empty->findChild<PushButton*>("EmptyStateAction")->click();
        for(auto* chip:chips)QVERIFY(!chip->isChecked()); QCOMPARE(banner->tone(),FeedbackTone::Success);
        QVERIFY(summary->text().contains("0 项"));
        empty->findChild<PushButton*>("EmptyStateSecondaryAction")->click(); QCOMPARE(banner->tone(),FeedbackTone::Warning);
        chips.first()->findChild<QAbstractButton*>("FilterChipRemove")->click(); QVERIFY(chips.first()->isHidden());
        // 数据视图位于独立二级页签，与“常用组件”各自只有一个滚动区。
        CommonViewsPage views; views.resize(900,700); views.show(); QTest::qWait(20);
        auto* nav=views.findChild<NavigationList*>("CommonDemoNavigation");
        auto* list=views.findChild<ListView*>("CommonDemoList");
        auto* table=views.findChild<TableView*>("CommonDemoTable");
        auto* tree=views.findChild<TreeTable*>("CommonDemoTree");
        QVERIFY(nav&&list&&table&&tree); QCOMPARE(nav->count(),6);
        nav->setCurrentButton(10); QVERIFY(views.findChild<QLabel*>("CommonDemoNavigationSelection")->text().contains("ID 10"));
        QCOMPARE(list->model()->rowCount(),3); QCOMPARE(table->model()->rowCount(),3);
        QCOMPARE(list->model()->parent(),static_cast<QObject*>(list)); QCOMPARE(table->model()->parent(),static_cast<QObject*>(table));
        QCOMPARE(tree->columnAggregation(2),TreeTable::Sum); QCOMPARE(tree->model()->rowCount(),2);
        auto* search=views.findChild<SearchEdit*>("CommonDemoSearch"); QVERIFY(search);
        search->setText("任务 B"); search->requestSearch(); QCOMPARE(list->model()->rowCount(),1);
        QCOMPARE(list->model()->index(0,0).data().toString(),QString("任务 B"));
        search->setText("not found"); search->requestSearch(); QCOMPARE(list->model()->rowCount(),0);
        auto* noMatch=views.findChild<ResultState*>(); QVERIFY(noMatch && noMatch->isVisible());
        auto* reset=noMatch->findChild<QPushButton*>("EmptyStateAction"); QVERIFY(reset); reset->click();
        QVERIFY(noMatch->isHidden()); QVERIFY(search->text().isEmpty()); QCOMPARE(list->model()->rowCount(),3);
        QCOMPARE(views.findChildren<QScrollArea*>().size(),1);
        auto* status=page.findChild<QComboBox*>("CommonDemoConnectionChoice"); auto* badge=page.findChild<StatusBadge*>("CommonDemoConnectionStatus"); QVERIFY(status&&badge);
        status->setCurrentIndex(1); QCOMPARE(badge->tone(),FeedbackTone::Warning); QCOMPARE(badge->text(),QString("连接中"));
        badge->setDotVisible(false); QVERIFY(!badge->isDotVisible()); badge->setDotVisible(true);
        const QString badgeText="很长的状态描述，用于检查省略与无障碍原文"; badge->setText(badgeText); QCOMPARE(badge->accessibleName(),badgeText); QCOMPARE(badge->toolTip(),badgeText);
        status->setCurrentIndex(0); QCOMPARE(badge->tone(),FeedbackTone::Success);
        auto* advanced=page.findChild<CollapsibleSection*>("CommonDemoAdvancedSection"); QVERIFY(advanced); advanced->setExpanded(false); advanced->setExpanded(true);
        int pageScrolls=0;
        for (auto* scroll:page.findChildren<QScrollArea*>())
            if (scroll->window()==page.window()) ++pageScrolls;
        QCOMPARE(pageScrolls,1); // 页面共享一个外层滚动区，消息浮层有自己的阅读区域。
        auto* manager=StyleManagerAdapter::instance(); const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        for(const QString& theme:manager->themes()) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(int width:{1100,640,400}) {
                page.resize(width,700); QTest::qWait(20); QVERIFY(!render(page).isNull());
                QCOMPARE(page.width(),width);
                auto* scroll=page.findChild<QScrollArea*>("CommonDemoScroll"); QVERIFY(scroll);
                bwtests::checkReflow(scroll);
                if(!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(page.grab().save(capture+QString("/common-%1-%2.png").arg(theme).arg(width))); }
            }
        }
        page.setLayoutDirection(Qt::RightToLeft); QFont large=page.font(); large.setPointSize(18); page.setFont(large);
        QTest::qWait(20); QVERIFY(!render(page).isNull()); QVERIFY(qApp->styleSheet().isEmpty());
    }
    void compositePageCombinesExistingPages()
    {
        CompositePage page;
        QCOMPARE(page.currentIndex(),-1);
        page.addPage(new QLabel("A"),"A");
        page.addPage(new QLabel("B"),"B");
        QCOMPARE(page.tabWidget()->count(),2);
        QCOMPARE(page.currentIndex(),0);
        QSignalSpy changed(&page,&CompositePage::currentPageChanged);
        page.setCurrentIndex(1);
        QCOMPARE(page.currentIndex(),1);
        QCOMPARE(changed.count(),1);
        page.setCurrentIndex(1);
        QCOMPARE(changed.count(),1); // 幂等切换不重复发信号。
    }
    void dashboardPanelAndPageIntegration()
    {
        DashboardPanel panel("<b>纯文本</b>"); auto* label=new QLabel("Content"); panel.contentLayout()->addWidget(label);
        QCOMPARE(panel.title(),QString("<b>纯文本</b>")); QCOMPARE(label->parentWidget(),static_cast<QWidget*>(&panel));
        panel.setTitle(QString()); QVERIFY(panel.title().isEmpty());
        DashboardPage page; QSignalSpy navigation(&page,&DashboardPage::pageRequested);
        page.resize(1400,850); page.show(); QApplication::processEvents();
        // 顶层目录由 demo 外壳统一提供，页面不再维护第二套导航。
        QVERIFY(!page.findChild<NavigationList*>("DashboardNavigation"));
        auto* records=page.findChild<QPushButton*>("DashboardOpenRecords"); QVERIFY(records); records->click(); QCOMPARE(navigation.takeFirst().first().toInt(),int(DemoPage::Records));
        auto* plot=page.findChild<RateHistoryPlot*>("DashboardPacketLoss"); QVERIFY(plot); QCOMPARE(plot->storedPointCount(),25);
        QCOMPARE(plot->resetXRange().upper,86400.); QCOMPARE(plot->resetYRange().upper,5.);
        plot->setViewRanges(QCPRange(3600,7200),QCPRange(1,2)); plot->resetView(); QCOMPARE(plot->xAxis->range().upper,86400.);
        QScopedPointer<QMenu> menu(plot->createContextMenu(QPoint(50,50)));
        bool found=false; for(auto* action:menu->actions())if(action->text()=="查看数据监控") { action->trigger(); found=true; }
        QVERIFY(found); QCOMPARE(navigation.takeFirst().first().toInt(),int(DemoPage::Monitoring));
        const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        auto* manager=StyleManagerAdapter::instance();
        for(const auto& theme:manager->themes()) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(int width:{1600,1100,640}) {
                page.resize(width,850); QApplication::processEvents(); QCOMPARE(page.width(),width);
                auto* scroll=page.findChild<QScrollArea*>("DashboardScroll"); QVERIFY(scroll);
                bwtests::checkReflow(scroll);
                for(auto* meter:page.findChildren<StorageDonutMeter*>()) {
                    QCOMPARE(meter->percent(),10.);
                    bwtests::checkMinimumSize(meter);
                }
                if(!directory.isEmpty()) { QDir().mkpath(directory); QVERIFY(render(page).save(QString("%1/Dashboard-%2-%3.png").arg(directory,theme).arg(width))); }
            }
        }
    }
    void gaugeDemoTimerStopsWhenHidden()
    {
        GaugesPage page;
        auto* timer=page.findChild<QTimer*>("GaugeDemoTimer"); QVERIFY(timer);
        auto* enabled=page.findChild<QCheckBox*>("GaugeDemoAnimate"); QVERIFY(enabled);
        QVERIFY(!timer->isActive()); enabled->setChecked(true); QVERIFY(!timer->isActive());
        page.show(); QTest::qWait(20); QVERIFY(timer->isActive());
        page.hide(); QVERIFY(!timer->isActive());
        page.show(); QTest::qWait(20); QVERIFY(timer->isActive());
        enabled->setChecked(false); QVERIFY(!timer->isActive());
    }
    void simulatedWaveformZoomDragStaysResponsive()
    {
        AcousticPage page;
        auto* wave=page.findChild<AcousticWaveformPlot*>("AcousticDemoWaveform"); QVERIFY(wave);
        auto* producer=page.findChild<QTimer*>("AcousticDemoTimer"); QVERIFY(producer);
        // Exercise the real demo producer while zooming out a dense two-channel
        // waveform. Flush each iteration so coalescing cannot hide a slow draw.
        wave->setParent(nullptr); QScopedPointer<AcousticWaveformPlot> owner(wave);
        wave->resize(900,360); wave->show(); wave->replot(QCustomPlot::rpImmediateRefresh);
        QVERIFY(wave->plottingHints().testFlag(QCP::phFastPolylines));
        QElapsedTimer total; total.start(); qint64 worst=0;
        for(int i=0;i<80;++i) {
            QElapsedTimer frame; frame.start();
            const QPointF center=wave->axisRect()->rect().center();
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
            QWheelEvent wheel(center,wave->mapToGlobal(center.toPoint()),QPoint(),QPoint(0,i<40?-120:120),Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,false);
#else
            QWheelEvent wheel(center,wave->mapToGlobal(center.toPoint()),QPoint(),QPoint(0,i<40?-120:120),0,Qt::Vertical,Qt::NoButton,Qt::NoModifier,Qt::NoScrollPhase,Qt::MouseEventNotSynthesized,false);
#endif
            QApplication::sendEvent(wave,&wheel); QVERIFY(QMetaObject::invokeMethod(producer,"timeout",Qt::DirectConnection));
            if(i%4==0) {
                QMouseEvent press(QEvent::MouseButtonPress,center,Qt::LeftButton,Qt::LeftButton,Qt::NoModifier); QApplication::sendEvent(wave,&press);
                const QPointF end=center+QPointF(30,0);
                QMouseEvent move(QEvent::MouseMove,end,Qt::NoButton,Qt::LeftButton,Qt::NoModifier); QApplication::sendEvent(wave,&move);
                QMouseEvent release(QEvent::MouseButtonRelease,end,Qt::LeftButton,Qt::NoButton,Qt::NoModifier); QApplication::sendEvent(wave,&release);
            }
            wave->replot(QCustomPlot::rpImmediateRefresh); QApplication::processEvents(); worst=qMax(worst,frame.elapsed());
            for(int c=0;c<wave->channelCount();++c) {
                auto* curve=qobject_cast<SampledGraph*>(wave->graph(c)); QVERIFY(curve);
                QVERIFY(curve->displaySamples().size()<=9*(wave->axisRect()->width()+2)); QVERIFY(wave->storedPointCount(c)<=32768);
            }
            QVERIFY2(total.elapsed()<10000,"dense waveform interaction exceeded 10 s budget");
        }
        QVERIFY(!wave->followsLatest()); wave->resetView(); QVERIFY(wave->followsLatest());
        qInfo()<<"Waveform 80 streamed zoom/drag frames:"<<total.elapsed()<<"ms; worst frame:"<<worst<<"ms";
    }
    void acousticDemoRenderingAndPause()
    {
        AcousticPage page; page.resize(1000,760); page.show(); QApplication::processEvents();
        auto* timer=page.findChild<QTimer*>("AcousticDemoTimer"); QVERIFY(timer); QVERIFY(!timer->isActive());
        auto* run=page.findChild<QCheckBox*>("AcousticDemoRun"); QVERIFY(run);
        auto* waveform=page.findChild<AcousticWaveformPlot*>(); QVERIFY(waveform); QCOMPARE(waveform->channelCount(),2);
        auto* spectrum=page.findChild<AcousticSpectrumPlot*>(); QVERIFY(spectrum); QVERIFY(spectrum->frame().isValid());
        auto* spectrogram=page.findChild<AcousticSpectrogramPlot*>(); QVERIFY(spectrogram);
        QVERIFY(spectrogram->storedFrameCount()>80); QVERIFY(spectrogram->storedFrameCount()<spectrogram->historyCapacity());
        run->setChecked(true); QVERIFY(timer->isActive()); page.hide(); QVERIFY(!timer->isActive()); page.show(); QVERIFY(timer->isActive());
        run->setChecked(false); QVERIFY(!timer->isActive());
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR");
        auto* manager=StyleManagerAdapter::instance();
        for(const QString theme:{QString("dark"),QString("light")}) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(auto* plot:page.findChildren<StyledPlot*>()) {
                plot->replot(QCustomPlot::rpImmediateRefresh);
                QCOMPARE(plot->xAxis->tickLabelColor(),ThemeTokens::instance()->textSecondary());
                if(!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(plot->toPixmap(900,320,1.0).save(capture+"/"+plot->objectName()+"-"+theme+".png")); }
            }
        }
        QVERIFY(manager->setCurrentTheme("dark")); QVERIFY(manager->updateTheme());
    }
    void demonKnownAMAndAntiAlias()
    {
        const int n=4096; const double rate=8192,pi=std::acos(-1.); QVector<double> samples(n);
        for(int i=0;i<n;++i) { const double time=i/rate; samples[i]=(1+.5*std::cos(2*pi*32*time)+.2*std::cos(2*pi*320*time))*std::cos(2*pi*2048*time); }
        DemonSettings settings; settings.carrierLowerHz=1500; settings.carrierUpperHz=2600; settings.maximumModulationHz=100; settings.decimation=16;
        DemonResult result; QString error; QVERIFY2(DemonAnalysis::analyze(samples,rate,settings,&result,&error),qPrintable(error)); QVERIFY(result.isValid());
        QCOMPARE(result.spectrum.sampleRate,512.); QCOMPARE(result.normalizedEnvelope.size(),256);
        QVERIFY(std::abs(result.meanEnvelope-1)<1e-10);
        DemonSpectrumPlot plot; QVERIFY(plot.setResult(result)); QCOMPARE(plot.peakFrequencyHz(),32.);
        DemonResult external=result; external.normalizedEnvelope.clear(); external.meanEnvelope=std::numeric_limits<double>::quiet_NaN();
        QVERIFY(external.isValid()); QVERIFY(plot.setResult(external)); QCOMPARE(plot.peakFrequencyHz(),32.);
        QVERIFY(std::abs(AcousticAnalysis::bandPowerDb(result.spectrum,0,256)-10*std::log10(.125))<1e-8);
        QVERIFY(result.spectrum.linearPower[96]<1e-15); // 320 Hz must not alias to 192 Hz after decimation
        QVERIFY(result.spectrum.levelLabel().contains("包络")); QVERIFY(!result.spectrum.levelLabel().contains("dBFS"));
        QVector<double> amplified=samples; for(auto& value:amplified)value*=3;
        DemonResult gainInvariant; QVERIFY(DemonAnalysis::analyze(amplified,rate,settings,&gainInvariant));
        QVERIFY(std::abs(gainInvariant.meanEnvelope/result.meanEnvelope-3)<1e-10);
        for(int i=0;i<result.spectrum.linearPower.size();++i)
            QVERIFY(std::abs(result.spectrum.linearPower[i]-gainInvariant.spectrum.linearPower[i])<1e-10);
        const auto original=result.spectrum.linearPower;
        auto invalid=settings; invalid.decimation=3; QVERIFY(!DemonAnalysis::analyze(samples,rate,invalid,&result)); QCOMPARE(result.spectrum.linearPower,original);
        invalid=settings; invalid.maximumModulationHz=300; QVERIFY(!DemonAnalysis::analyze(samples,rate,invalid,&result));
        QVERIFY(!DemonAnalysis::analyze(QVector<double>(n,0),rate,settings,&result));
        QVector<double> outside(n); for(int i=0;i<n;++i) outside[i]=std::sin(2*pi*100*i/rate);
        QVERIFY(!DemonAnalysis::analyze(outside,rate,settings,&result));
        DemonHistoryPlot history; QVERIFY(history.configure(result,4,.5)); QVERIFY(history.appendResult(0,result));
        DemonResult changed=result; changed.settings.carrierLowerHz=1600; QVERIFY(!history.appendResult(.5,changed));
        LofarPlot lofar; QVERIFY(!lofar.configure(result.spectrum,4,.5,0,100));
        AcousticSpectrumFrame raw; QVERIFY(AcousticAnalysis::spectrum(samples,rate,&raw)); QVERIFY(lofar.configure(raw,4,.5,0,400)); QVERIFY(lofar.appendFrame(0,raw));
    }
    void directionRangeErrorRestoresSelection()
    {
        DirectionAnalysisPage page;
        auto* history=page.findChild<BearingHistoryPlot*>();
        auto* lower=page.findChild<QDoubleSpinBox*>("DirectionLower");
        auto* upper=page.findChild<QDoubleSpinBox*>("DirectionUpper");
        auto* error=page.findChild<QLabel*>("DirectionRangeError");
        auto* output=page.findChild<QLabel*>("DirectionOutput");
        QVERIFY(history && lower && upper && error && output);
        history->selectionMade(1,2,3,4);
        const auto result=output->text();
        lower->setValue(upper->value());
        QVERIFY(!error->isHidden()); QVERIFY(output->isHidden());
        QCOMPARE(history->levelRange().lower,-55.);
        lower->setValue(-40.);
        QVERIFY(error->isHidden()); QVERIFY(!output->isHidden());
        QCOMPARE(output->text(),result); QCOMPARE(history->levelRange().lower,-40.);
        lower->setValue(10.); QVERIFY(!lower->accessibleDescription().isEmpty());
        QVERIFY(history->setLevelRange(-50,-10));
        QVERIFY(error->isHidden()); QVERIFY(lower->accessibleDescription().isEmpty());
    }
    void directionSimulationKeepsOffscreenHistory()
    {
        DirectionAnalysisPage page;
        page.resize(1100,760);
        auto* run=page.findChild<QCheckBox*>("DirectionDemoRun");
        auto* timer=page.findChild<QTimer*>("DirectionDemoTimer");
        auto* scroll=page.findChild<QScrollArea*>();
        auto* history=page.findChild<DemonHistoryPlot*>();
        auto* spectrum=page.findChild<DemonSpectrumPlot*>();
        auto* lofar=page.findChild<LofarPlot*>();
        QVERIFY(run && timer && scroll && history && spectrum && lofar);
        page.show(); QTest::qWait(100);
        QVERIFY(history->visibleRegion().isEmpty());
        QSignalSpy ticks(timer,&QTimer::timeout);
        QSignalSpy frames(history,&QCustomPlot::afterReplot);
        const int last=history->historyCapacity()-1;
        const double previous=history->timeAt(last);
        run->setChecked(true);
        QTRY_VERIFY(ticks.count()>=2);
        run->setChecked(false);
        QVERIFY(!timer->isActive());
        QTest::qWait(80);
        QCOMPARE(frames.count(),0);
        QVERIFY(history->timeAt(last)>=previous+.25);
        QCOMPARE(history->timeAt(last),lofar->timeAt(last));
        QCOMPARE(spectrum->peakFrequencyHz(),32.);
        // The synthetic 96 Hz sine is 0.1 FS, with a 3 Hz Hann noise bandwidth.
        QVERIFY(std::abs(lofar->levelAt(48,last)-10*std::log10(.01/6))<.1);
        scroll->verticalScrollBar()->setValue(scroll->verticalScrollBar()->maximum());
        QTRY_VERIFY(!frames.isEmpty());
        QCOMPARE(history->colorMap()->data()->cell(16,last),history->levelAt(16,last));
        QCOMPARE(history->wheelZoomModifiers(),Qt::KeyboardModifiers(Qt::ControlModifier));
        run->setChecked(true); QVERIFY(timer->isActive());
        page.showMinimized(); QTRY_VERIFY(!timer->isActive());
        page.showNormal(); QTRY_VERIFY(timer->isActive());
        run->setChecked(false); page.hide(); page.show(); QVERIFY(!timer->isActive());
    }
    void extendedBusinessDemoRender()
    {
        DirectionAnalysisPage direction; DataManagementPage management;
        direction.resize(1000,760); management.resize(1000,760);
        auto* demon=direction.findChild<DemonSpectrumPlot*>(); QVERIFY(demon); QCOMPARE(demon->peakFrequencyHz(),32.);
        auto* bearing=direction.findChild<BearingHistoryPlot*>(); QVERIFY(bearing); QVERIFY(bearing->storedFrameCount()>50);
        auto verifyPause=[](QWidget& page,const char* timerName,const char* runName) {
            auto* timer=page.findChild<QTimer*>(timerName); auto* run=page.findChild<QCheckBox*>(runName);
            QVERIFY(timer); QVERIFY(run); QVERIFY(!timer->isActive()); run->setChecked(true); QVERIFY(!timer->isActive());
            page.show(); QApplication::processEvents(); QVERIFY(timer->isActive()); page.hide(); QVERIFY(!timer->isActive()); run->setChecked(false);
        };
        verifyPause(direction,"DirectionDemoTimer","DirectionDemoRun"); verifyPause(management,"DataManagementTimer","DataManagementRun");
        const QString capture=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR"); auto* manager=StyleManagerAdapter::instance();
        for(const QString theme:{QString("dark"),QString("light")}) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            for(QWidget* page:{static_cast<QWidget*>(&direction),static_cast<QWidget*>(&management)}) {
                page->show(); QApplication::processEvents();
                for(auto* plot:page->findChildren<StyledPlot*>()) {
                    QScopedPointer<QMenu> menu(plot->createContextMenu(QPoint(100,100))); QVERIFY(menu->findChild<QAction*>("plot.reset"));
                    if(!capture.isEmpty()) { QDir().mkpath(capture); QVERIFY(plot->saveSnapshot(capture+"/"+plot->objectName()+"-"+theme+".png",900,320)); }
                }
                page->hide();
            }
            if(!capture.isEmpty()) {
                auto* capacity=management.findChild<StorageCapacityMeter*>(); auto* rate=management.findChild<TransferRateMeter*>();
                capacity->resize(420,240); rate->resize(420,240);
                QVERIFY(render(*capacity).save(capture+"/Capacity-"+theme+".png")); QVERIFY(render(*rate).save(capture+"/TransferRate-"+theme+".png"));
            }
        }
        QVERIFY(manager->setCurrentTheme("dark")); QVERIFY(manager->updateTheme());
    }
    void aboutConfigurationAndSignals()
    {
        AboutWidget about; QVERIFY(about.informationText().contains(QCoreApplication::applicationName()));
        AboutInfo info=demoAboutInfo(); info.productName="<b>Literal product</b>"; QVERIFY(about.setInfo(info));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        QCOMPARE(about.findChild<QLabel*>("AboutProductName")->text(),info.productName);
        for(auto* text:about.findChildren<QLabel*>())QCOMPARE(text->textFormat(),Qt::PlainText);
        QSignalSpy activated(&about,&AboutWidget::linkActivated); about.findChild<PushButton*>("AboutLink_guide")->click();
        QCOMPARE(activated.count(),1); QCOMPARE(activated.first().at(0).toString(),QString("guide")); QCOMPARE(activated.first().at(1).toUrl(),QUrl("app:guide"));
        auto bad=info; bad.links.append(bad.links.first()); QVERIFY(!about.setInfo(bad)); QCOMPARE(about.info().productName,info.productName);
        QJsonObject config{{"productName","可配置产品"},{"version","2.5"},{"copyButtonVisible",false},
            {"details",QJsonArray{QJsonObject{{"label","协议"},{"value","v2"}}}},
            {"links",QJsonArray{QJsonObject{{"id","help"},{"text","帮助"},{"url","app:help"}}}}};
        QVERIFY(about.setConfiguration(config)); QVERIFY(!about.isCopyButtonVisible()); QVERIFY(about.informationText().contains("协议: v2"));
        auto invalid=config; invalid["version"]=5; QVERIFY(!about.setConfiguration(invalid)); QCOMPARE(about.info().version,QString("2.5"));
        invalid=config; invalid["logo"]="/missing/about-logo.png"; QVERIFY(!about.setConfiguration(invalid));
        QTemporaryDir assets; QImage logo(48,24,QImage::Format_ARGB32); logo.fill(Qt::cyan); QVERIFY(logo.save(assets.filePath("logo.png")));
        auto custom=config; custom["logo"]=assets.filePath("logo.png"); QVERIFY(about.setConfiguration(custom)); QVERIFY(!about.info().logo.isNull());
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete); about.setCopyButtonVisible(true);
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete); QSignalSpy copied(&about,&AboutWidget::informationCopied);
        const QString before=QApplication::clipboard()->text(); about.findChild<PushButton*>("AboutCopyInformation")->click(); QCOMPARE(copied.count(),1);
        QCOMPARE(QApplication::clipboard()->text(),about.informationText()); QApplication::clipboard()->setText(before);
        AboutDialog dialog; QVERIFY(dialog.setConfiguration(config)); QVERIFY(dialog.windowTitle().contains("可配置产品"));
    }
    void aboutDialogClosePaths()
    {
        AboutDialog dialog; QVERIFY(dialog.setInfo(demoAboutInfo()));
        QSignalSpy finished(&dialog,&QDialog::finished);
        dialog.open(); QTest::qWait(20); QVERIFY(dialog.isVisible());
        dialog.findChild<PushButton*>("AboutClose")->click();
        QVERIFY(!dialog.isVisible()); QCOMPARE(finished.count(),1); QCOMPARE(dialog.result(),int(QDialog::Accepted));

        dialog.open(); QTest::qWait(20);
        auto* focus=dialog.findChild<PushButton*>("AboutCopyInformation"); QVERIFY(focus); focus->setFocus();
        QTest::keyClick(focus,Qt::Key_Escape); // Escape must propagate from a content widget.
        QVERIFY(!dialog.isVisible()); QCOMPARE(finished.count(),2); QCOMPARE(dialog.result(),int(QDialog::Rejected));

        dialog.open(); QTest::qWait(20);
        auto* close=dialog.titleBar()->findChild<ToolButton*>("TitleBarCloseButton"); QVERIFY(close); close->click();
        QVERIFY(!dialog.isVisible()); QCOMPARE(finished.count(),3); QCOMPARE(dialog.result(),int(QDialog::Rejected));

        dialog.open(); QTest::qWait(20); QVERIFY(dialog.close());
        QVERIFY(!dialog.isVisible()); QCOMPARE(finished.count(),4);
        dialog.open(); QTest::qWait(20); dialog.reject();
        QVERIFY(!dialog.isVisible()); QCOMPARE(finished.count(),5);

        auto* disposable=new AboutDialog; disposable->setAttribute(Qt::WA_DeleteOnClose); QPointer<AboutDialog> guard=disposable;
        disposable->open(); QTest::qWait(20); disposable->titleBar()->findChild<ToolButton*>("TitleBarCloseButton")->click();
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete); QVERIFY(guard.isNull());
    }
    void notificationPopupAndAboutRenderMatrix()
    {
        QWidget window; auto* layout=new QVBoxLayout(&window); auto* bell=new NotificationBell; layout->addWidget(bell); window.resize(220,90); window.show();
        NotificationModel model; model.addMessage({"one","存储容量提醒","实时存储使用率达到预警阈值。请检查归档任务状态。",QDateTime::fromString("2026-10-28T09:45:00+08:00",Qt::ISODate),FeedbackTone::Warning,false,"查看存储"});
        model.addMessage({"two","录音导入完成","12 个录音文件已导入，等待核验。",{},FeedbackTone::Success,false,"查看录音"}); bell->setModel(&model);
        NotificationPopup popup(&window); popup.setModel(&model); AboutDialog about(&window); QVERIFY(about.setInfo(demoAboutInfo()));
        QCoreApplication::sendPostedEvents(nullptr,QEvent::DeferredDelete);
        const QString directory=qEnvironmentVariable("BW_NATIVE_CAPTURE_DIR"); auto* manager=StyleManagerAdapter::instance();
        for(const auto& theme:manager->themes()) {
            QVERIFY(manager->setCurrentTheme(theme)); QVERIFY(manager->updateTheme());
            const QRect available=WindowPlacement::screenFor(&window)->availableGeometry(); window.move(available.bottomRight()-QPoint(240,100)); QApplication::processEvents();
            popup.popup(bell); QApplication::processEvents(); QVERIFY(popup.isVisible()); QVERIFY2(available.contains(popup.frameGeometry()),qPrintable(QString("available=%1,%2 %3x%4; popup=%5,%6 %7x%8; min=%9x%10").arg(available.x()).arg(available.y()).arg(available.width()).arg(available.height()).arg(popup.x()).arg(popup.y()).arg(popup.width()).arg(popup.height()).arg(popup.minimumWidth()).arg(popup.minimumHeight()))); QCOMPARE(model.unreadCount(),2);
            if(!directory.isEmpty()) { QDir().mkpath(directory); QVERIFY(popup.grab().save(directory+"/notifications-"+theme+".png")); }
            auto* clear=popup.findChild<PushButton*>("NotificationClear"); QVERIFY(clear);
            clear->click(); QApplication::processEvents();
            auto* prompt=popup.findChild<QWidget*>("NotificationClearPrompt");
            QVERIFY(prompt && prompt->isVisible() && prompt->height()<popup.height()/2);
            if(!directory.isEmpty()) QVERIFY(popup.grab().save(directory+"/notifications-clear-"+theme+".png"));
            QTest::keyClick(popup.panel(),Qt::Key_Escape);
            QTest::keyClick(&popup,Qt::Key_Escape); QVERIFY(!popup.isVisible());
            for(const QSize size:{QSize(540,580),QSize(400,480)}) {
                about.resize(size); about.show(); QApplication::processEvents();
                auto* scroll=about.aboutWidget()->findChild<QScrollArea*>("AboutScroll"); QVERIFY(scroll); bwtests::checkReflow(scroll);
                if(!directory.isEmpty())QVERIFY(about.grab().save(directory+QString("/about-%1-%2.png").arg(theme).arg(size.width())));
                about.hide();
            }
        }
    }

};
int runDemoChecks() { const int library=bwtests::runSuites({}); DemoTests checks; char name[]="widgets_demo --verify"; char* args[]={name,nullptr}; const int demo=QTest::qExec(&checks,1,args); return library || demo ? 1 : 0; }
#include "DemoChecks.moc"
