# BaseWidgets 文档

[项目首页](../README.md)

本项目以对外控件和组件为核心，demo 仅示例与自检。文档只维护当前设计与使用方法。函数签名以 `interface/basewidgets/` 为准；组件示例位于 `examples/widgets_demo/`。

## 按任务查找

| 任务 | 用法与示例 |
|---|---|
| 登录与表单 | [登录弹框](components/common-widgets.md#登录弹框-logindialog) · [字段错误摘要](components/common-widgets.md#多字段错误摘要) · [文字按钮](components/basic-widgets.md#文字操作按钮) |
| 消息与反馈 | [消息清空与详情](components/notifications-and-about.md#消息面板与业务动作) · [结果状态](components/common-widgets.md#结果状态) · [操作提示](components/common-widgets.md#行内消息) |
| 筛选与导出 | [高级表格](components/advanced-table.md) · [显示列与恢复](components/advanced-table.md#显示列与恢复) · [保存路径](components/basic-widgets.md#标准对话框入口) |
| 实时绘图 | [导航与跟随](components/chart-interaction.md#导航复位与流式跟随) · [图片导出](components/chart-interaction.md#导出图像) · [测向模拟](components/direction-and-demon.md#示例线程与验证) |
| 桌面集成 | [主题与密度](guides/themes-and-resources.md) · [多屏](components/multi-screen.md) · [运行演示](guides/demo.md#桌面交互自检) |

## 设计与接入

| 文档 | 内容 |
|---|---|
| [组件库 UI 设计规范](design.md) | 支持范围、接口契约、状态矩阵、视觉尺寸及验收入口 |
| [快速入门](guides/getting-started.md) | 环境、最小应用、线程与所有权 |
| [构建、安装与接入](guides/installation.md) | 构建选项、Qt 兼容、find_package、Linux 桌面入口和打包 |
| [主题与资源](guides/themes-and-resources.md) | 配色角色、切换/外部覆盖、SVG 与 DPI |
| [Demo 导览](guides/demo.md) | 页面入口、命令、模拟数据和多屏示例 |

## 控件用法

| 文档 | 内容 |
|---|---|
| [基础控件](components/basic-widgets.md) | 按钮、输入、日期、视图、布局和对话框 |
| [常用交互与反馈](components/common-widgets.md) | 搜索、复制、筛选、消息反馈、登录弹框和状态栏 |
| [消息中心与关于页](components/notifications-and-about.md) | 共享读状态、铃铛/弹窗与产品信息配置 |
| [标题栏](components/title-bar.md) | 窗口角色、图标/标题、搜索、用户与动作扩展 |
| [多屏工作区](components/multi-screen.md) | 主控/子屏、共享模型、位置保存与恢复 |
| [高级表格](components/advanced-table.md) | 排序、分页、固定记录、勾选、菜单与 CSV |
| [图表交互](components/chart-interaction.md) | 导航、框选、复位、联动、菜单与显示抽样 |
| [水声分析](components/acoustic-analysis.md) | 单位、波形、Power/PSD、时频与录音时间线 |
| [测向与解调](components/direction-and-demon.md) | 多波束、方位历程、LOFAR/DEMON |
| [数据管理仪表](components/monitoring.md) | 容量、速率、任务、核验质量与采集状态 |
| [通用仪表](components/gauges.md) | 数值、航向与姿态 |

## 许可证

库以 [GPL-3.0](../LICENSE) 分发；第三方组件和素材见[第三方声明](../THIRD_PARTY_NOTICES.md)。
