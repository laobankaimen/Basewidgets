# BaseWidgets

基于 Qt Widgets 的通用 C++ 界面框架与组件库，对外提供输入、布局、窗口、视图、对话框、图形和反馈组件。使用 NativeStyle、QPainter 和 QPalette 绘制，业务图表基于 QCustomPlot；主题和 SVG 随库构建并嵌入，运行时无需 QSS。

## 快速开始

要求 CMake 3.16+、C++14、Qt ≥ 5.11 且 < 6。目标为 Windows 10/11、Ubuntu/KylinOS/UOS，Linux 优先 X11；Wayland 非必需。消费端需要 Qt Core、Gui、Widgets、PrintSupport；构建库时另需 Svg 用于主题资源生成。

`widgets_demo` 仅演示组件和接线方式，并承载可选自检。真实采样率、数据内容、存储和业务流程由调用方决定，demo 参数不构成库的全局限制。

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target widgets_demo --parallel 4
./build/bin/widgets_demo
```

Windows 多配置生成器加 `--config Debug`，执行文件位于 `build/bin/Debug/`。独立应用使用安装包导出的 `BaseWidgets::BaseWidgets` 目标，详见[构建与接入](docs/integration.md#安装与外部工程引用)。

## 文档

接入高分屏适配时，先了解[自动缩放与尺寸绑定](docs/design.md#应用界面缩放)，再按页面需要配置[响应式网格与断点](docs/widgets.md#响应式网格与断点)、[初始窗口尺寸](docs/desktop.md#普通窗口的位置保存与恢复)和[弹出层定位](docs/desktop.md#弹出层定位)。可通过[高分屏布局回归](docs/integration.md#高分屏布局回归)检查 2K 和 4K 下的表现。

| 手册 | 常用入口 |
|---|---|
| [构建、接入与示例](docs/integration.md) | [最小应用](docs/integration.md#最小应用) · [安装与链接](docs/integration.md#安装与外部工程引用) · [组件目录](docs/integration.md#组件目录与启动模式) · [页面源码](docs/integration.md#页面入口) · [测试](docs/integration.md#独立库测试) |
| [界面设计、主题与缩放](docs/design.md) | [设计规范](docs/design.md#设计规范) · [主题切换](docs/design.md#主题入口) · [界面缩放](docs/design.md#应用界面缩放) · [控件密度与字体](docs/design.md#控件密度与字体) · [SVG 与高 DPI](docs/design.md#图标与高-dpi) |
| [基础控件、对话框与交互反馈](docs/widgets.md) | [输入与布局](docs/widgets.md#控件与布局) · [对话框](docs/widgets.md#标准对话框入口) · [登录](docs/widgets.md#登录弹框-logindialog) · [表单校验](docs/widgets.md#多字段错误摘要) · [结果状态](docs/widgets.md#结果状态) |
| [窗口、多屏与消息中心](docs/desktop.md) | [标题栏](docs/desktop.md#窗口与标题栏) · [多屏工作区](docs/desktop.md#多屏工作区) · [窗口位置](docs/desktop.md#普通窗口的位置保存与恢复) · [消息面板](docs/desktop.md#消息面板与业务动作) · [关于页](docs/desktop.md#配置关于页) |
| [表格、仪表与监控](docs/data.md) | [高级表格](docs/data.md#高级表格) · [列显隐](docs/data.md#显示列与恢复) · [分页](docs/data.md#独立分页-pagination) · [通用仪表](docs/data.md#通用仪表) · [采集监控](docs/data.md#数据管理与采集监控) |
| [图表交互与水声分析](docs/charts.md) | [导航与跟随](docs/charts.md#导航复位与流式跟随) · [图像导出](docs/charts.md#导出图像) · [波形与频谱](docs/charts.md#波形与频谱) · [时频图](docs/charts.md#时频图) · [测向与解调](docs/charts.md#测向与解调) |

运行 `widgets_demo --catalog`，按 Ctrl+K 搜索类名或中文名称，可以直接定位到对应示例。接口签名以 `interface/basewidgets/` 中的公开头文件为准。

## 项目结构

| 目录 | 内容 |
|---|---|
| `interface/basewidgets/` / `src/` | 公开接口 / 控件与计算实现 |
| `assets/styles/` | 主题、SVG 源文件及许可证 |
| `cmake/` | 资源构建、安装和包导出 |
| `examples/widgets_demo/` | 控件演示与可选自检 |
| `examples/package_consumer/` | 独立安装包接入示例 |
| `docs/` | 当前设计与使用说明 |

## 许可证

BaseWidgets 以 [GPL-3.0](LICENSE) 分发。内嵌的 QCustomPlot 2.1.1、Qt Advanced Stylesheets、主题素材等第三方组件及其许可证见[第三方声明](docs/THIRD_PARTY_NOTICES.md)。发布二进制包时需同时分发 `LICENSE`、`docs/THIRD_PARTY_NOTICES.md` 及第三方许可证全文。

## 界面预览

![sg-blue 工作区](docs/images/overview.png)
