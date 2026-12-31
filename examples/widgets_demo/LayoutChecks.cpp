// 用真实的 Qt 控件和事件测试布局。每个 DPR 独立启动进程，避免共享字体缓存和缩放偏好。
#include "DemoPageIds.h"
#include "../../tests/support/LayoutChecks.h"
#include "DemoWindow.h"
#include "pages/CompositePage.h"
#include <basewidgets/Containers/TabWidget.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Gauges/AcquisitionStatusPanel.h>
#include <basewidgets/Gauges/SignalQualityMeter.h>
#include <basewidgets/Views/AdvancedTable.h>
#include <basewidgets/Views/DashboardNavigation.h>
#include <basewidgets/Inputs/DashboardNavButton.h>
#include <basewidgets/Views/TableView.h>
#include <QAbstractButton>
#include <QApplication>
#include <QHeaderView>
#include <QMenu>
#include <QPlainTextEdit>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QTabBar>
#include <QtTest>

using namespace basewidgets;
using namespace widgets_demo;

class LayoutChecks : public QObject {
    Q_OBJECT
public:
    explicit LayoutChecks(QSize pixels) : nativeSize(pixels) {}

private:
    const QSize nativeSize;
    QSize available;
    qreal recommended=1.;
    QScopedPointer<DemoMainWindow> window;
    TabWidget* tabs=nullptr;
    DashboardNavigation* nav=nullptr;

    void click(QWidget* widget,QPoint position)
    {
        const auto point=widget->mapTo(window.data(),position);
        QVERIFY2(window->rect().contains(point),qPrintable(widget->objectName()));
        QTest::mouseClick(window->windowHandle(),Qt::LeftButton,Qt::NoModifier,point);
    }

    void checkPage(QWidget* page,int section,int index)
    {
        QVERIFY(page->isVisible());
        QCOMPARE(window->size(),available);
        for (auto* area : page->findChildren<QScrollArea*>()) {
            if (!area->isVisible()) continue;
            bwtests::checkReflow(area);
        }
        if (section==DemoPage::Dashboard) {
            auto* area=page->findChild<QScrollArea*>("DashboardScroll");
            QVERIFY(area);
            qInfo()<<"Dashboard vertical scroll range"<<area->verticalScrollBar()->maximum();
            if (available.height()>=UiMetrics::dp(page,1050) && available.width()>=UiMetrics::dp(page,1920))
                QCOMPARE(area->verticalScrollBar()->maximum(),0);
        } else if (section==DemoPage::Text && index==DemoPage::TextSub) {
            auto* editor=page->findChild<QPlainTextEdit*>();
            QVERIFY(editor);
            QVERIFY(editor->height()>=page->height()/2);
        } else if (section==DemoPage::Common && index==DemoPage::ViewsSub) {
            auto* tree=page->findChild<QWidget*>("CommonDemoTree");
            QVERIFY(tree);
            QVERIFY(tree->height()>=page->height()/3);
        } else if (section==DemoPage::Common && index==DemoPage::AdvancedTableSub) {
            auto* table=page->findChild<AdvancedTable*>("RecordingAdvancedTable");
            QVERIFY(table);
            auto* view=table->view();
            auto* header=table->header();
            QCOMPARE(table->stretchColumn(),1);
            QCOMPARE(view->horizontalScrollBar()->maximum(),0);
            for (int c=0;c<header->count();++c) {
                const auto title=view->model()->headerData(c,Qt::Horizontal).toString();
                QVERIFY2(header->sectionSize(c)>=header->fontMetrics().horizontalAdvance(title),qPrintable(title));
            }
            const auto file=view->model()->index(0,1);
            QVERIFY(file.isValid());
            QCOMPARE(file.data(Qt::ToolTipRole),file.data());
            QVERIFY(header->sectionSize(1)>=view->fontMetrics().horizontalAdvance(file.data().toString()));
            QVERIFY(header->sectionSize(1)<view->viewport()->width()/2);
        } else if (section==DemoPage::Domain && index==DemoPage::AcousticSub) {
            const QList<QWidget*> meters{page->findChild<SignalQualityMeter*>(),page->findChild<AcquisitionStatusPanel*>()};
            for (auto* meter : meters) {
                QVERIFY(meter && meter->isVisible());
                qInfo()<<meter->metaObject()->className()<<meter->size()<<"minimum"<<meter->minimumSizeHint();
                bwtests::checkMinimumSize(meter);
            }
        }
    }

    void zoomAndVisitTable()
    {
        auto* menu=window->findChild<QMenu*>("WorkspaceZoomMenu");
        QVERIFY(menu);
        for (auto* action : menu->actions())
            if (action->data().toInt()==200) action->trigger();
        QCOMPARE(UiScaleManager::instance()->scaleFactor(window.data()),2.);
        QTest::qWait(30);
        QCOMPARE(window->size(),available);
        tabs->setCurrentIndex(DemoPage::Common);
        auto* common=qobject_cast<CompositePage*>(tabs->currentWidget());
        QVERIFY(common);
        common->setCurrentIndex(DemoPage::AdvancedTableSub);
        QTest::qWait(30);
        QCOMPARE(window->size(),available);
        QVERIFY(UiScaleManager::instance()->setScaleFactor(recommended,window.data()));
        tabs->setCurrentIndex(DemoPage::Dashboard);
        QTest::qWait(30);
        QCOMPARE(window->size(),available);
    }

private slots:
    void initTestCase()
    {
        StyleManagerAdapter::initialize(QString(),"themes","sg-blue");
        QCOMPARE(StyleManagerAdapter::instance()->currentTheme(),QString("sg-blue"));
        const qreal dpr=qApp->primaryScreen()->devicePixelRatio();
        if (qApp->platformName()=="offscreen" && qEnvironmentVariableIsSet("QT_SCALE_FACTOR"))
            QCOMPARE(dpr,qEnvironmentVariable("QT_SCALE_FACTOR").toDouble());
        // 离屏插件使用自己的虚拟屏幕，显式传入目标逻辑尺寸，预留 1/36 屏高给任务栏。
        recommended=UiScaleManager::recommendedScale(nativeSize/dpr);
        available=QSize(nativeSize.width(),nativeSize.height()-qRound(nativeSize.height()/36.))/dpr;
        QVERIFY(UiScaleManager::instance()->setScaleFactor(recommended));
        DemoOptions options;
        options.smokeTest=true;
        window.reset(createDemoWindow(*qApp,options));
        QTest::qWait(50);
        window->resize(available);
        QTest::qWait(30);
        qInfo()<<"Pixels"<<nativeSize<<"DPR"<<dpr<<"app scale"<<recommended<<"workspace"<<window->size();
        QCOMPARE(window->size(),available);
        QCOMPARE(window->devicePixelRatioF(),dpr);
        tabs=window->findChild<TabWidget*>("WorkspaceTabs");
        nav=window->findChild<DashboardNavigation*>("DemoSidebarNavigation");
        QVERIFY(tabs && nav && nav->isVisible());
        QCOMPARE(tabs->count(),int(DemoPage::Count));
        QCOMPARE(nav->count(),tabs->count()+1);
    }
    void sidebarPreference()
    {
        auto* toggle = window->findChild<QAction*>("WorkspaceSidebarToggle");
        QVERIFY(toggle && toggle->isChecked());
        const auto wide = UiMetrics::size(window.data(), 1100, 760);
        const auto narrow = UiMetrics::size(window.data(), 840, 760);
        window->resize(wide);
        QTRY_VERIFY(nav->isVisible());
        auto* handle=nav->findChild<DashboardSidebarHandle*>();
        QVERIFY(handle && handle->isVisible());
        const int page=tabs->currentIndex();
        click(handle,handle->rect().center());
        QTRY_VERIFY(nav->isCollapsed());
        QCOMPARE(nav->width(),UiMetrics::dp(nav,24));
        click(handle,handle->rect().center());
        QTRY_VERIFY(!nav->isCollapsed());
        QCOMPARE(nav->width(),UiMetrics::dp(nav,193));
        QCOMPARE(nav->getCurrentButton(),page);
        window->resize(narrow);
        QTRY_VERIFY(!nav->isVisible());
        window->resize(wide);
        QTRY_VERIFY(nav->isVisible());
        toggle->trigger();
        QVERIFY(!nav->isVisible());
        window->resize(narrow);
        QTest::qWait(20);
        window->resize(available);
        QTRY_COMPARE(window->size(), available);
        QVERIFY(!toggle->isChecked() && !nav->isVisible());
        toggle->trigger();
        QTRY_VERIFY(nav->isVisible());
    }

    void workspace()
    {
        const bool stressZoom=nativeSize==QSize(3840,2160) && window->devicePixelRatioF()==2.;
        if (stressZoom) zoomAndVisitTable();
        auto clickRow=[this](int row) {
            nav->scrollToItem(nav->item(row));
            click(nav->viewport(),nav->visualItemRect(nav->item(row)).center());
        };
        int visited=0;
        for (int i=0;i<tabs->count();++i) {
            if(i==DemoPage::Storage) clickRow(i); // 展开管理示例
            clickRow(i>=DemoPage::Storage?i+1:i);
            QCOMPARE(tabs->currentIndex(),i);
            QCOMPARE(nav->getCurrentButton(),i);
            auto* composite=qobject_cast<CompositePage*>(tabs->currentWidget());
            auto* sub=composite ? composite->tabWidget() : nullptr;
            for (int j=0;j<(sub ? sub->count() : 1);++j) {
                if (sub) {
                    click(sub->tabBar(),sub->tabBar()->tabRect(j).center());
                    QCOMPARE(sub->currentIndex(),j);
                }
                QTest::qWait(20);
                auto* page=sub ? sub->currentWidget() : tabs->currentWidget();
                qInfo()<<tabs->tabText(i)<<(sub ? sub->tabText(j) : QString())<<page->size();
                checkPage(page,i,j);
                ++visited;
            }
        }
        QCOMPARE(visited,13);
        nav->setFocus();
        QTest::keyClick(nav,Qt::Key_Home);
        QTest::keyClick(nav,Qt::Key_Return);
        QCOMPARE(tabs->currentIndex(),int(DemoPage::Dashboard));
        auto* area=tabs->currentWidget()->findChild<QScrollArea*>("DashboardScroll");
        auto* open=tabs->currentWidget()->findChild<QAbstractButton*>("DashboardOpenRecords");
        QVERIFY(area && open);
        area->ensureWidgetVisible(open);
        click(open,open->rect().center());
        QCOMPARE(nav->getCurrentButton(),int(DemoPage::Common));
        auto* common=qobject_cast<CompositePage*>(tabs->currentWidget());
        QVERIFY(common);
        QCOMPARE(common->currentIndex(),int(DemoPage::AdvancedTableSub));
        if (stressZoom) zoomAndVisitTable();
    }
};

int runLayoutChecks(const QSize& pixels)
{
    if (pixels.isEmpty()) {
        qCritical()<<"Usage: widgets_demo --check-layout <pixel-width> <pixel-height>";
        return 2;
    }
    LayoutChecks checks(pixels);
    return QTest::qExec(&checks,QStringList{"widgets_demo"});
}

#include "LayoutChecks.moc"
