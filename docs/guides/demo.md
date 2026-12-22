# widgets_demo 导览

[文档首页](../README.md) · [构建运行](getting-started.md)

所有页面位于 `examples/widgets_demo/`。普通构建无需 Qt Test，可选自检命令见[安装指南](installation.md#可选自检)。

## 页面入口

| 顶层页面 / 二级页签 | 源文件 | 主要用法 |
|---|---|---|
| 总览 | `pages/DashboardPage.cpp` | [指标卡、容量环与监控面板](../components/monitoring.md#数据管理首页与面板) |
| 基础控件 | `pages/InputsPage.cpp`、`pages/TextPage.cpp` | [按钮、输入、日期、表单字段与布局](../components/basic-widgets.md)；文本编辑、容器和长标题 |
| 窗口与对话框 | `pages/DialogsPage.cpp` | [文件、颜色、字体和消息窗口](../components/basic-widgets.md#标准对话框入口) |
| 常用组件 | `pages/CommonWidgetsPage.cpp` | [复制、筛选、浮层提示、反馈、登录弹框和状态](../components/common-widgets.md)；[消息与关于](../components/notifications-and-about.md) |
| 常用组件 / 数据视图 | `pages/CommonViewsPage.cpp` | 搜索、导航、列表、基础表格与树形汇总 |
| 常用组件 / 高级表格 | `pages/PagedTablePage.cpp` | [排序、分页、固定记录、勾选与 CSV](../components/advanced-table.md) |
| 仪表与监控 | `pages/GaugesPage.cpp`、`pages/DataManagementPage.cpp` | [数值、航向、姿态与阈值](../components/gauges.md)；[容量、速率、任务和核验质量](../components/monitoring.md) |
| 图表与领域 | `pages/AcousticPage.cpp`、`pages/DirectionAnalysisPage.cpp` | [水声分析](../components/acoustic-analysis.md)；[测向/解调](../components/direction-and-demon.md) |

`main.cpp` 负责左侧目录、主题、全局命令和主/子屏接线，`DemoPageIds.h` 统一顶层页面与二级页签编号，`CompositePage` 组合现有页面。示例数据不代表设备测量；自动模拟默认关闭，页面隐藏时暂停计时器。水声数据为未校准归一化 ADC 信号，不把 dBFS/Hz 当作声压级。

## 启动方式

```bash
./build/bin/widgets_demo --theme sg-blue --dashboard
./build/bin/widgets_demo --theme sg-blue --centered-title
./build/bin/widgets_demo --styles-dir /path/to/styles --theme ocean
```

`--dashboard` 打开总览页，`--centered-title` 使用居中品牌标题。`--styles-dir` 支持外部 styles 目录或 RCC，`--theme` 为不含扩展名的 XML 文件名；省略时使用内嵌默认主题。

## 全局交互

- “打开录音”选择文件并进入录音列表，不隐式解析文件；“导出 CSV”保存当前筛选结果。
- “录音 / 监控 / 测向”与左侧目录及二级页签同步；窄窗口自动收起目录，可用工具栏“目录”重新展开。
- 搜索 Enter 后切换到高级表格并筛选录音，任务中心打开监控页。设置可切换标题对齐、图标/搜索显隐和左侧动作。
- 标题铃铛与常用组件页共享未读模型；帮助菜单打开 AboutDialog。登录弹框示例支持本地验证码，用 admin/123456 模拟成功，不访问网络或真实认证服务。
- 状态栏显示“演示·未连接设备”、版本和本机时间；本机时钟不表示数据更新时间。
- 图表支持右键、Shift 框选、双击/Home 复位；表格勾选跨页保留，固定记录遵守筛选。业务处理由调用方接线。

## 多屏与安装消费

“屏幕”菜单可选择主控屏、自动创建/恢复子屏，或在单屏打开预览。子屏有独立标题、内容和状态栏，录音源模型与主控共享；关闭只隐藏，重开复用状态。详见[多屏工作区](../components/multi-screen.md)。

`widgets_demo` 联编源码树，`examples/package_consumer` 演示安装包的 `find_package` 接入。Linux desktop 入口的可选安装见[安装指南](installation.md#linux-桌面入口)。

## 组件目录与启动模式

默认启动保留完整工作区，`--workspace` 显式选择该模式。`--catalog` 打开组件目录，初始进入输入页，标题栏提供目录、组件检索与主题切换。两种模式共享页面实例与组件 API。`--catalog` 与 `--workspace`、`--dashboard` 互斥，冲突返回 2。

```bash
./build/bin/widgets_demo --catalog --theme dark
./build/bin/widgets_demo --workspace --smoke-test
./build/bin/widgets_demo --catalog --smoke-test
```

目录模式按 Ctrl+K 搜索类名、中文名或别名，例如 LoginDialog、登录、多选、表格。Enter 提交，多个结果用上下键和 Enter 选择，Esc 取消。定位只切换页面和滚动，不自动点击或提交。无匹配和空查询保持页面及数据。分页被模式隐藏时定位到模式选择器。工作区继续按录音名称筛选，station_1 对应 200 条合成记录中的 50 条。

高级表格的“更多”菜单提供取消固定、清空固定、清空勾选与说明。选中高亮和跨页勾选独立，CSV 仍默认导出筛选结果。窄屏保留全部操作，不压缩字体或行高。

启动、参数、窗口接线、组件注册表与冒烟分别位于 `main.cpp`、`DemoOptions.cpp`、`DemoWindow.cpp`、`DemoCatalog.cpp`、`DemoSmokeChecks.cpp`。目录模式和自动测试不会恢复子屏或写入工作区窗口位置。
