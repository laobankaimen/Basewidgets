#include "DemoOptions.h"
#include <QCommandLineParser>
namespace widgets_demo {
bool parseDemoOptions(const QStringList& args, DemoOptions* out, QString* error)
{
    QCommandLineParser parser;
    parser.setApplicationDescription("BaseWidgets 组件示例");
    parser.addHelpOption();
    parser.addOption({"catalog", "浏览与检索组件"});
    parser.addOption({"workspace", "展示完整工作区"});
    parser.addOption({"styles-dir", "外部 styles 目录或主题 RCC", "path"});
    parser.addOption({"theme", "主题 XML 名称", "name"});
    parser.addOption({"dashboard", "总览、居中标题与科技装饰"});
    parser.addOption({"centered-title", "居中标题"});
    parser.addOption({"smoke-test", "遍历主题与页面后退出"});
    if (!parser.parse(args)) { if(error)*error=parser.errorText(); return false; }
    if (parser.isSet("help")) parser.showHelp();
    if (!out || (parser.isSet("catalog") && (parser.isSet("workspace") || parser.isSet("dashboard")))) {
        if(error)*error=QStringLiteral("--catalog 不能与 --workspace 或 --dashboard 一起使用");
        return false;
    }
    DemoOptions next;
    next.mode=parser.isSet("catalog")?DemoMode::Catalog:DemoMode::Workspace;
    next.theme=parser.value("theme"); next.stylesDir=parser.value("styles-dir");
    next.dashboard=parser.isSet("dashboard"); next.centeredTitle=parser.isSet("centered-title");
    next.smokeTest=parser.isSet("smoke-test");
    *out=next; if(error)error->clear(); return true;
}
}
