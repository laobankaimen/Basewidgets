# widgets_demo

全部组件的演示入口，直接链接源码树中的 BaseWidgets。

- [快速入门](../../docs/guides/getting-started.md)：构建、运行和初始化。
- [Demo 导览](../../docs/guides/demo.md)：页面、启动参数和交互。
- [安装指南](../../docs/guides/installation.md)：可选自检、Linux 桌面入口和发布。

模拟数据仅用于演示；登录、采集和监控业务由应用接入。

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
