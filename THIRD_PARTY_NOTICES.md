# 第三方组件与素材

BaseWidgets 以 GPL-3.0（见 [LICENSE](LICENSE)）分发。仓库包含以下第三方代码和素材，各自的许可证与版权归原权利人所有。

| 组件 | 位置 | 许可证 | 说明 |
|---|---|---|---|
| QCustomPlot 2.1.1 | `interface/basewidgets/Charts/QCustomplot.h`、`src/Charts/QCustomplot.cpp` | GPL-3.0（或商业授权） | 图表绘制基础库，见[上游项目](https://www.qcustomplot.com/)。仓库整体采用 GPL-3.0 以满足其分发条件；如需闭源分发，必须另行取得 QCustomPlot 商业授权或移除该组件。 |
| Qt Advanced Stylesheets | `interface/basewidgets/Styles/QtAdvancedStylesheet.h`、`src/Styles/QtAdvancedStylesheet.cpp` | LGPL-2.1 | 原始版权归 Uwe Kindler，见[上游项目](https://github.com/githubuser0xFFFF/Qt-Advanced-Stylesheet)。许可证全文见 `licenses/LGPL-2.1.txt`。本仓库已改为原生 QPainter 主题管理并保留兼容接口。 |
| qt-material 主题素材 | `assets/styles/themes/` | BSD-2-Clause | 版权归 GCPDS，许可证全文见 `assets/styles/themes/LICENSE`。 |
| Qt 5 | 构建与运行依赖 | LGPL-3.0 / GPL-3.0 / 商业授权 | 由库的使用方自行选择并遵守 Qt 的许可条款。 |

发布二进制包时应同时分发本文件、`LICENSE` 以及上表列出的许可证全文。
