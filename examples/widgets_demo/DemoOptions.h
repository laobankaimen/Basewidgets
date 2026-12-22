#pragma once
#include <QStringList>
namespace widgets_demo {
enum class DemoMode { Catalog, Workspace };
struct DemoOptions {
    DemoMode mode = DemoMode::Workspace;
    QString theme, stylesDir;
    bool dashboard = false, centeredTitle = false, smokeTest = false;
};
bool parseDemoOptions(const QStringList& args, DemoOptions* out, QString* error);
}
