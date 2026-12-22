#include "TestSuites.h"
#include <QApplication>
#include <basewidgets/Core/StyleManagerAdapter.h>
int main(int argc,char* argv[]) {
    basewidgets::StyleManagerAdapter::EnableHighDpi();
    QApplication app(argc,argv);
    return bwtests::runSuites(app.arguments().mid(1));
}
