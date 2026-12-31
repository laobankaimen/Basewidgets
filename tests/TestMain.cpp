#include "TestSuites.h"
#include <QApplication>
#include <basewidgets/Core/StyleManagerAdapter.h>
int main(int argc,char* argv[]) {
    basewidgets::StyleManagerAdapter::EnableHighDpi();
    QApplication app(argc,argv);
    if (app.arguments().value(1)=="--dialog-host-test") {
        extern int runDialogHostTest();
        return runDialogHostTest();
    }
    return bwtests::runSuites(app.arguments().mid(1));
}
