#include <basewidgets/Core/UiScaleManager.h>
#include <QSettings>
#include <QApplication>
#include <QTimer>
#include <QDebug>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include "DemoOptions.h"
#include "DemoWindow.h"
#include "DemoSmokeChecks.h"
int main(int argc, char* argv[])
{
    using namespace basewidgets;
    using namespace widgets_demo;
    StyleManagerAdapter::EnableHighDpi();
    QApplication app(argc,argv);
    QCoreApplication::setOrganizationName("BaseWidgets");
    QCoreApplication::setApplicationName("widgets_demo");
    QCoreApplication::setApplicationVersion(BASEWIDGETS_DEMO_VERSION);
    QGuiApplication::setDesktopFileName("org.basewidgets.demo");
#ifdef UI_DEMO_CHECKS
    if (app.arguments().value(1)=="--dialog-host-test") {
        extern int runDialogHostTest();
        return runDialogHostTest();
    }
    if (app.arguments().value(1)=="--check-layout") {
        extern int runLayoutChecks(const QSize&);
        return runLayoutChecks(QSize(app.arguments().value(2).toInt(),app.arguments().value(3).toInt()));
    }
    if (app.arguments().value(1)=="--benchmark-direction") {
        extern int runDirectionBenchmark(QApplication&, const QString&);
        return runDirectionBenchmark(app,app.arguments().value(2));
    }
#endif
    if(app.arguments().contains("--verify")) {
#ifdef UI_DEMO_CHECKS
        extern int runDemoChecks();
        return runDemoChecks();
#else
        qCritical()<<"Configure with -DUI_DEMO_CHECKS=ON to enable --verify.";
        return 2;
#endif
    }
    DemoOptions options; QString error;
    if(!parseDemoOptions(app.arguments(),&options,&error)) { qCritical()<<error; return 2; }
    if(options.dashboard && options.theme.isEmpty()) options.theme="sg-blue";
    StyleManagerAdapter::initialize(options.stylesDir,"themes",options.theme);
    auto* manager=StyleManagerAdapter::instance();
    if(manager->themes().isEmpty() || manager->currentTheme().isEmpty()
        || (!options.theme.isEmpty() && manager->currentTheme()!=options.theme)) {
        qCritical()<<"Cannot load requested theme:"<<options.theme<<manager->errorString(); return 2;
    }
    if(options.mode==DemoMode::Workspace && manager->currentTheme()=="sg-blue") options.dashboard=true;
    if (!options.smokeTest) UiScaleManager::instance()->setSettings(new QSettings(&app));
    auto* window=createDemoWindow(app,options);
    if(options.smokeTest) QTimer::singleShot(150,&app,[&app,window,options] {
        app.exit(runDemoSmokeChecks(*window,options));
    });
    const int result=app.exec(); delete window; return result;
}
