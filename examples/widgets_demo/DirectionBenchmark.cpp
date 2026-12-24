#include "DemoCatalog.h"
#include "DemoWindow.h"
#include <basewidgets/Charts/StyledPlot.h>
#include <basewidgets/Core/MultiScreenWorkspace.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <QApplication>
#include <QCheckBox>
#include <QDebug>
#include <QElapsedTimer>
#include <QScreen>
#include <QScrollArea>
#include <QScrollBar>
#include <QTest>
#include <QTimer>
#include <ctime>
#ifdef Q_OS_WIN
#include <qt_windows.h>
#endif

namespace {
double cpuSeconds()
{
#ifdef Q_OS_WIN
    FILETIME creation, exit, kernel, user;
    if (!GetProcessTimes(GetCurrentProcess(), &creation, &exit, &kernel, &user)) return -1;
    auto seconds=[](FILETIME t) { return ((quint64(t.dwHighDateTime)<<32) | t.dwLowDateTime)*1e-7; };
    return seconds(kernel)+seconds(user);
#else
    return double(std::clock()) / CLOCKS_PER_SEC;
#endif
}
}

// Optional whole-window benchmark. Never runs as part of the smoke tests.
int runDirectionBenchmark(QApplication& app, const QString& mode)
{
    using namespace widgets_demo;
    using namespace basewidgets;
    if (!QStringList{"catalog","workspace","maximized","dual"}.contains(mode)) return 2;
    StyleManagerAdapter::initialize(QString(),"themes","light");
    DemoOptions options; options.smokeTest=true; // isolate saved placement and automatic secondaries
    if (mode=="catalog") options.mode=DemoMode::Catalog;
    QScopedPointer<DemoMainWindow> window(createDemoWindow(app,options));
    if (!navigateTo(*window,{DemoPage::Domain,DemoPage::DirectionSub,"DirectionDemoRun"})) return 1;
    if (mode=="maximized") {
        // Headless X11 has no window manager to apply the maximize request.
        window->setGeometry(app.primaryScreen()->availableGeometry());
        window->showMaximized();
    }
    if (mode=="dual") {
        auto* workspace=window->findChild<MultiScreenWorkspace*>();
        if (!workspace || app.screens().size()<2) { qWarning()<<"Two screens required"; return 2; }
        if (!workspace->openSecondary("benchmark",app.screens().at(1))) return 1;
    }
    QTest::qWait(750);
    auto* run=window->findChild<QCheckBox*>("DirectionDemoRun");
    if (!run || !run->isVisible()) return 1;
    auto* page=run->parentWidget();
    auto* timer=page->findChild<QTimer*>("DirectionDemoTimer");
    auto* scroll=page->findChild<QScrollArea*>();
    const auto plots=page->findChildren<StyledPlot*>();
    if (!scroll || !timer || plots.isEmpty()) return 1;
    qInfo()<<mode<<qVersion()<<app.platformName()<<app.screens().size()<<window->size()<<page->size()<<page->devicePixelRatioF();
    auto* bar=scroll->verticalScrollBar();
    for (int stage=0; stage<4; ++stage) {
        const bool active=stage==1 || stage==2;
        run->setChecked(active);
        bar->setValue(stage==2 ? bar->maximum() : 0);
        QTest::qWait(400);
        if (timer->isActive()!=active) return 1;
        QMap<QString,int> frames;
        QElapsedTimer clock;
        int ticks=0;
        qint64 last=0, gap=0, lag=0;
        QObject scope;
        for (auto* plot:plots) {
            const auto name=plot->objectName(); frames[name]=0;
            QObject::connect(plot,&QCustomPlot::afterReplot,&scope,[&,name]{ ++frames[name]; });
        }
        QObject::connect(timer,&QTimer::timeout,&scope,[&]{
            const auto now=clock.elapsed();
            if (ticks++) gap=qMax(gap,now-last);
            last=now;
        });
        QTimer probe; probe.setTimerType(Qt::PreciseTimer);
        QObject::connect(&probe,&QTimer::timeout,&scope,[&]{
            const auto queued=clock.elapsed();
            QTimer::singleShot(0,&scope,[&,queued]{ lag=qMax(lag,clock.elapsed()-queued); });
        });
        QEventLoop loop;
        QTimer::singleShot(30000,Qt::PreciseTimer,&loop,&QEventLoop::quit);
        probe.start(100); clock.start(); const double start=cpuSeconds();
        loop.exec();
        const double cpu=cpuSeconds()-start;
        qInfo()<<mode<<stage<<"elapsed_ms"<<clock.elapsed()<<"cpu_ms"<<cpu*1000<<"cpu_pct"<<cpu*100000/clock.elapsed()
               <<"ticks"<<ticks<<"max_tick_ms"<<gap<<"max_dispatch_ms"<<lag<<frames;
        if (active!=(ticks>0) || start<0) return 1;
    }
    return 0;
}
