# 构建、接入与示例

[返回项目首页](../README.md)

| 章节 | 快速定位 |
|---|---|
| [快速入门](#快速入门) | [环境](#环境) · [构建与运行](#构建与运行) · [最小应用](#最小应用) · [线程与所有权](#线程与所有权) · [可选的翻译验收](#可选的翻译验收) |
| [安装与发布](#安装与发布) | [构建选项](#构建选项) · [自动资源构建](#自动资源构建) · [安装与外部工程引用](#安装与外部工程引用) · [Linux 桌面入口](#linux-桌面入口) · [打包](#打包) · [可选自检](#可选自检) · [独立库测试](#独立库测试) |
| [示例与自检](#示例与自检) | [组件目录与启动模式](#组件目录与启动模式) · [页面入口](#页面入口) · [启动方式](#启动方式) · [全局交互](#全局交互) · [多屏演示](#多屏演示) · [桌面交互自检](#桌面交互自检) · [测向整窗基准](#测向整窗基准) |

## 快速入门

### 环境

| 项目 | 当前工程要求 |
|---|---|
| CMake | 3.16+，以根 CMakeLists.txt 为准 |
| C++ | C++14 |
| Linux | Ubuntu/KylinOS/UOS，Qt 5.11～5.15，X11 优先；消费端需要 Core、Gui、Widgets、PrintSupport，构建时另需 Svg |
| Windows | Windows 10/11、Qt 5.11～5.15；原生窗口代码按对应编译器/Qt 组合验证 |
| Qt Test | 普通构建不需要；开启 `UI_BUILD_TESTS` 或 `UI_DEMO_CHECKS` 时使用 |

配置时通过 `-DCMAKE_PREFIX_PATH=/path/to/Qt` 指定 Qt 安装前缀。根工程固定查找 Qt5，不自动回退 Qt6，完整选项见[构建与发布](#安装与发布)。

### 构建与运行

在仓库根目录执行：

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build --target widgets_demo --parallel 4
./build/bin/widgets_demo
```

Windows Visual Studio 等多配置生成器：

```powershell
cmake -S . -B build -DCMAKE_PREFIX_PATH="C:/Qt/5.15.2/msvc2019_64"
cmake --build build --config Debug --target widgets_demo --parallel 4
.\build\bin\Debug\widgets_demo.exe
```

Qt 路径只是格式示例，替换为实际安装目录。Qt DLL/平台插件部署由应用负责；主题资源已嵌入 BaseWidgets，不依赖进程工作目录。

### 最小应用

下面是完整入口，可作为应用 `main.cpp`：

```cpp
#include <QApplication>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/FramelessWidgetWindow.h>
#include <basewidgets/Inputs/Label.h>

int main(int argc, char** argv)
{
    basewidgets::StyleManagerAdapter::EnableHighDpi(); // 在 QApplication 前
    QApplication app(argc, argv);
    basewidgets::StyleManagerAdapter::initialize();   // 在业务控件前

    basewidgets::FramelessWidgetWindow window;
    window.setTitle(QStringLiteral("数据处理"));
    window.setContentWidget(new basewidgets::Label(QStringLiteral("已初始化")));
    window.show();
    return app.exec();
}
```

应用通过 [CMake 导出目标](#安装与外部工程引用) 链接已安装的库。主控与子屏程序改用 ScreenWindow/MultiScreenWorkspace，见[多屏工作区](desktop.md#多屏工作区)。

### 线程与所有权

- QWidget、QCustomPlot 和主题入口都在 GUI 线程调用。DSP 可在工作线程运行，结果通过 queued connection 交回 GUI。
- Qt5 跨线程信号按实际值类型调用 `qRegisterMetaType<T>()`；`Q_DECLARE_METATYPE` 不代替运行时注册。
- Qt 父子对象管理控件生命周期。`setContentWidget` 接管内容，替换时隐藏并延迟删除旧内容。
- `AdvancedTable::setSourceModel` 不接管模型；应用/页面应明确持有模型，多屏可共享同一模型。
- 默认样式管理器由 QApplication 持有，不要 delete。构造函数的 manager 参数保留兼容，不提供同一应用内独立多主题承诺。
- 菜单扩展信号在 GUI 线程同步处理；不要缓存会随菜单关闭而删除的裸指针。

### 可选的翻译验收

开启独立测试和 `UI_TEST_TRANSLATIONS` 时，使用 Qt 5 的 `lupdate`、`lrelease`。Ubuntu 可安装 `qttools5-dev-tools`。不在默认路径时，通过 `BW_LUPDATE`、`BW_LRELEASE` 指定可执行文件路径。普通构建无需 Linguist。

```bash
cmake -S . -B build-i18n -DUI_BUILD_TESTS=ON -DUI_TEST_TRANSLATIONS=ON
cmake --build build-i18n --target basewidgets_tests --parallel 4
(cd build-i18n && ctest -R basewidgets.Typography --output-on-failure)
```

构建在临时副本上更新 `tests/Typography/desktop_en.ts`，以 `-I interface` 解析头文件和翻译上下文，再生成 `.qm`。测试会安装、卸载译表，检查消息数量及单复数、辅助名称、自定义标题、焦点和筛选输入。此文件是测试样本，交付应用应自行维护完整译表。翻译计数时保留 `%n` 并填写目标语言的全部复数形式。

## 安装与发布

### 构建选项

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DCMAKE_PREFIX_PATH=/path/to/Qt
cmake --build build --parallel 4
```

多配置生成器在 build/install 命令中加 `--config Release`。可执行文件位于 `bin/`（多配置为 `bin/<Config>/`），共享库位于 `lib/`。

| 选项 | 默认值 | 用途 |
|---|---|---|
| `UI_BUILD_EXAMPLES` | ON | 构建 widgets_demo |
| `UI_INSTALL_DEMO` | OFF | 安装 demo；Linux 同时安装桌面入口和图标 |
| `UI_BUILD_TESTS` | OFF | 构建独立库测试，需要 Qt Test |
| `UI_DEMO_CHECKS` | OFF | demo 加入 `--verify` 和 `--check-layout`，需要 Qt Test |
| `UI_ENABLE_CPACK` | ON | 生成 CPack 发布目标 |
| `BASEWIDGETS_HOST_RESOURCE_BUILDER` | 空 | 交叉编译时指定宿主资源生成器 |
| `BASEWIDGETS_INSTALL_TO_SYSTEM_PREFIX` | OFF | 允许配置默认系统安装前缀；默认改用构建目录安装树 |

更新共享库时请使用同一安装前缀下配套的头文件和库重新编译消费端。源码接口兼容不保证跨版本二进制布局兼容。

导出目标传播 `cxx_std_14`，消费端自动继承所需语言标准。安装包要求不低于构建库时的 Qt 版本，并拒绝不兼容的预加载 Qt Core target；源码支持 5.11 不表示用 5.15 编译的二进制可运行于 5.11。

BaseWidgets 构建为共享库。示例自检 `UI_DEMO_CHECKS` 要求 `UI_BUILD_EXAMPLES=ON`。仅验证库行为时可关闭示例并开启 `UI_BUILD_TESTS`。可选 `UI_ENABLE_PLUGIN_RELEASE` 依赖仓库外的插件发布工程，常规接入保持 OFF。

Qt 差异通过 `QT_VERSION_CHECK` 处理：5.12 正则/占位色、5.14 split 枚举/DPI 策略、5.15 系统拖动/缩放；源文件中的 Qt6 兼容分支不表示支持矩阵包含 Qt6。5.11 屏幕查询使用 `WindowPlacement::screenFor`。构建不同 Qt 版本时使用独立构建目录，避免缓存混用；不能因 Linux 构建成功而假定其他目标桌面行为一致。

### 自动资源构建

根工程自动执行：资源生成器 → JSON/XML/SVG → 内嵌 C++ 资源和 RCC → BaseWidgets。默认运行不需要复制 assets 或执行外部脚本。

生成物为 `build/generated/themes_resource.cpp` 和 `build/generated/assets/themes.rcc`。单独生成使用 `cmake --build build --target basewidgets_resources`。交叉编译必须提供宿主机可运行的 `BASEWIDGETS_HOST_RESOURCE_BUILDER`，在仓库根目录执行 `cmake --build build-host --target basewidgets_resource_builder`，将生成器的绝对路径传给目标构建的 `-DBASEWIDGETS_HOST_RESOURCE_BUILDER=...`。资源目录见[主题与资源](design.md#资源目录)。

### 安装与外部工程引用

```bash
cmake --build build --target package_dir --parallel 4
# 默认安装树：build/package/install；指定其他前缀：
cmake --install build --prefix /path/to/basewidgets-sdk
```

安装树含共享库、`interface/basewidgets/`、`lib/cmake/BaseWidgets/`、`assets/themes.rcc` 和 `share/doc/QtAdvancedUI/`（含 LICENSE、第三方声明与许可证全文）。lib/share 路径可由 GNUInstallDirs 配置。升级时使用干净前缀，增量 install 不会自动删除旧头文件和文档。

```cmake
cmake_minimum_required(VERSION 3.16)
project(MyApp LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 14)
find_package(BaseWidgets CONFIG REQUIRED)
add_executable(MyApp main.cpp)
target_link_libraries(MyApp PRIVATE BaseWidgets::BaseWidgets)
```

`examples/package_consumer` 通过 `find_package` 和导出目标使用安装后的头文件与共享库。可单独配置，验证应用不依赖源码树。

```bash
cmake -S examples/package_consumer -B build/package_consumer \
  -DCMAKE_PREFIX_PATH=/absolute/path/to/basewidgets-sdk
cmake --build build/package_consumer --parallel 4
```

使用导出包，不单独 `add_subdirectory(basewidgets/src)`；src 依赖根工程配置。Qt DLL、平台插件和应用其他依赖由部署方提供。组件安装可用 `--component Runtime/Development/Assets` 或 `package_runtime_dir/package_development_dir/package_assets_dir` 目标；外部开发安装 Runtime + Development 即可，主题已内嵌在库中。Assets 为可选的外部资源包：安装后 `BaseWidgets_ASSETS_DIR` 指向该目录，未安装时为空，不影响 `find_package`、链接或内嵌主题。

### Linux 桌面入口

配置 `UI_INSTALL_DEMO=ON` 后安装 `bin/widgets_demo`、`share/applications/org.basewidgets.demo.desktop` 和 `share/icons/hicolor/scalable/apps/org.basewidgets.demo.svg`。demo 的 desktop identity 为 `org.basewidgets.demo`，X11 WM_CLASS 为 `widgets_demo`。

使用自定义前缀时将 bin 加入 PATH，并让桌面搜索该前缀的 share，或安装到已有的用户/系统应用目录。业务应用应使用自己的应用 ID、图标和 desktop 文件，并同时设置 QApplication/窗口图标。

### 打包

```bash
cmake --build build --target package --parallel 4
```

默认输出到 `build/package/`，Windows 使用 ZIP，其他平台使用 TGZ/ZIP。通过 `BASEWIDGETS_PACKAGE_FILE_BASENAME`、`BASEWIDGETS_PACKAGE_FILE_VERSION`、`BASEWIDGETS_PACKAGE_PLATFORM_NAME`、`BASEWIDGETS_CPACK_GENERATORS` 定义包名、版本、平台与格式。

### 可选自检

```bash
cmake -S . -B build -DUI_DEMO_CHECKS=ON
cmake --build build --target widgets_demo --parallel 4
(cd build && ctest --output-on-failure)
QT_QPA_PLATFORM=offscreen ./build/bin/widgets_demo --smoke-test
```

`--verify` 检查控件行为，`--smoke-test` 遍历主题和页面；设置 `BW_NATIVE_CAPTURE_DIR=/path/to/captures` 可导出截图。CTest 还会安装 Runtime + Development，再补装 Assets，分别编译、链接并运行安装消费示例，检查公开 API 和内嵌主题（非交叉编译、非 legacy 发布模式）。Windows 多配置路径使用 `bin/<Config>/`，CTest 加 `-C <Config>`。offscreen 不证明系统拖动、任务栏、真实多屏和显示驱动行为已通过目标平台验收。

#### 高分屏布局回归

按上面的方式打开 `UI_DEMO_CHECKS` 并构建后，可单独运行布局测试。第一条命令执行全部八组，第二条在 Linux 上单独复查 4K、系统缩放 125% 的场景。

```bash
(cd build && ctest -L ui-layout --output-on-failure)
QT_QPA_PLATFORM=offscreen QT_FONT_DPI=96 QT_SCALE_FACTOR=1.25 ./build/bin/widgets_demo --check-layout 3840 2160
```

| 物理分辨率 | 模拟系统缩放 | 应用额外缩放（依次对应） |
|---|---|---|
| 2560 × 1440 | 100%、125%、150% | 100%、100%、100% |
| 3840 × 2160 | 100%、125%、150%、175%、200% | 150%、120%、100%、100%、100% |

每组独立启动进程，以 Qt 实测 DPR 换算逻辑尺寸，用 [自动比例](design.md#自动比例) 计算应用缩放并在测试进程中显式应用。工作区预留屏幕高度的 1/36 模拟任务栏。日志输出窗口、各页、仪表和总览滚动范围。在 CTest 中使用 `-V -L ui-layout` 可查看通过用例的日志。

每组先按缩放后的设计宽度 1100 和 840 往返调整窗口，检查目录宽度、自动折叠以及手动收起后的状态，再恢复到模拟工作区。`tests/support/LayoutChecks.h` 为库测试和页面测试提供滚动区横向溢出与最小尺寸断言，失败时输出目标和实际尺寸。它只用于测试，运行库无需 Qt Test。

检查覆盖 6 个目录入口和 11 个页面，包括鼠标与键盘导航、总览跳转、横向溢出、文本编辑区和数据视图高度、列宽和仪表最小尺寸。4K、系统 200% 场景还会在打开表格前后分别切换到应用 200%，核对窗口是否超出可用尺寸。纵向内容较长的页面允许滚动。

离屏测试不会改变系统分辨率。真实双屏仍需检查跨屏拖动、任务栏边界、字体清晰度及弹窗位置。已安装匹配 Qt 版本的 GammaRay 时，Linux 上可运行 `gammaray --no-listen ./build/bin/widgets_demo --workspace`，在 Widgets 中查看控件树和尺寸，在 Problems 中扫描连接、元对象和快捷键。扫描提示应结合实际信号触发次数和交互结果判断。GammaRay 仅用于本地诊断，构建和运行自检均无需安装。

### 独立库测试

`UI_BUILD_TESTS` 默认 OFF，开启时需要 Qt Test，可关闭 demo。旧 `UI_DEMO_CHECKS=ON` 和 `widgets_demo --verify` 保留，仍覆盖库行为及页面接线。独立测试目标不依赖示例页面，库目标不链接 Qt Test。`Core` 覆盖尺寸绑定、断点、首次窗口尺寸、主题订阅和弹出层定位。`Containers` 覆盖网格换列阈值、单列收窄和额外高度分配。

```bash
cmake -S . -B build-tests -DUI_BUILD_EXAMPLES=OFF -DUI_BUILD_TESTS=ON
cmake --build build-tests --parallel 4
(cd build-tests && ctest -N && ctest --output-on-failure)
./build-tests/bin/basewidgets_tests Views Containers
```

独立测试程序 无参数执行全部库套件，指定 Typography、Core、Inputs、Containers、Dialogs、Views、Charts、Gauges、Acoustics 可筛选，未知名称返回 2，行为失败返回 1。启用示例与任一测试开关时，CTest 增加目录与工作区冒烟。使用原生工具链和默认 CMake 发布流程时，还会验证安装包消费示例。

## 示例与自检

所有页面位于 `examples/widgets_demo/`。普通构建无需 Qt Test，测试命令见[可选自检](#可选自检)。

### 组件目录与启动模式

默认启动保留完整工作区，`--workspace` 显式选择该模式。`--catalog` 打开组件目录，初始进入输入页，标题栏提供目录、组件检索、[界面缩放](design.md#应用界面缩放)与主题切换。两种模式共享页面实例与组件 API。`--catalog` 与 `--workspace`、`--dashboard` 互斥，冲突返回 2。

```bash
./build/bin/widgets_demo --catalog --theme dark
./build/bin/widgets_demo --workspace --smoke-test
./build/bin/widgets_demo --catalog --smoke-test
```

目录模式按 Ctrl+K 搜索类名、中文名或别名，例如 LoginDialog、登录、多选、表格。Enter 提交，多个结果用上下键和 Enter 选择，Esc 取消。搜索 `DashboardTitleBar`、`DashboardNavigation`、`DashboardStatusBar` 等窗口控件会短暂标出其实际位置，保留当前页面。定位导航条目时自动展开侧栏。普通页面组件通过切换页面和滚动定位，不自动点击或提交。无匹配和空查询保持页面及数据。分页被模式隐藏时定位到模式选择器。工作区继续按录音名称筛选，station_1 对应 200 条合成记录中的 50 条。

高级表格的“更多”菜单提供取消固定、清空固定、清空勾选与说明。选中高亮和跨页勾选独立，CSV 仍默认导出筛选结果。窄屏保留全部操作，不压缩字体或行高。

启动、参数、组件注册表和冒烟测试分别位于 `main.cpp`、`DemoOptions.cpp`、`DemoCatalog.cpp` 和 `DemoSmokeChecks.cpp`。目录模式和自动测试不会恢复子屏或写入工作区窗口位置。

### 页面入口

| 顶层页面 / 二级页签 | 源文件 | 主要用法 |
|---|---|---|
| 总览 | `pages/DashboardPage.cpp` | [指标卡、容量环与监控面板](data.md#数据管理首页与面板) |
| 基础控件 | `pages/InputsPage.cpp`、`pages/TextPage.cpp` | [按钮、输入、日期、表单字段与布局](widgets.md#控件与布局)；文本编辑、容器和长标题 |
| 窗口与对话框 | `pages/DialogsPage.cpp` | [文件、颜色、字体和消息窗口](widgets.md#标准对话框入口) |
| 常用组件 | `pages/CommonWidgetsPage.cpp` | [复制、筛选、浮层提示、反馈、登录弹框和状态](widgets.md#交互与反馈)；[消息与关于](desktop.md#消息中心与关于页) |
| 常用组件 / 数据视图 | `pages/CommonViewsPage.cpp` | 搜索、导航、列表、基础表格与树形汇总 |
| 常用组件 / 高级表格 | `pages/PagedTablePage.cpp` | [排序、分页、固定记录、勾选与 CSV](data.md#高级表格) |
| 仪表与监控 | `pages/GaugesPage.cpp`、`pages/DataManagementPage.cpp` | [数值、航向、姿态与阈值](data.md#通用仪表)；[容量、速率、任务和核验质量](data.md#数据管理与采集监控) |
| 图表与领域 | `pages/AcousticPage.cpp`、`pages/DirectionAnalysisPage.cpp` | [水声分析](charts.md#波形与频谱)；[测向/解调](charts.md#测向与解调) |

普通工作区和组件目录中，展开左侧“管理示例”可进入存储状态、用户管理。数据管理首页的分组见[数据管理示例](data.md#数据管理首页与面板)。

`DemoWindow.cpp` 负责左侧目录、主题、全局命令和主/子屏接线，`DemoPageIds.h` 统一顶层页面与二级页签编号，`CompositePage` 组合现有页面。示例数据不代表设备测量；自动模拟默认关闭，页面隐藏时暂停计时器。水声数据为未校准归一化 ADC 信号，不把 dBFS/Hz 当作声压级。

### 启动方式

```bash
./build/bin/widgets_demo --theme sg-blue --dashboard
./build/bin/widgets_demo --theme sg-blue --centered-title
./build/bin/widgets_demo --styles-dir /path/to/styles --theme ocean
```

`--dashboard` 打开总览页，主窗口默认居中显示标题，保留 `--centered-title` 以兼容原有命令。`--styles-dir` 支持外部 styles 目录或 RCC，`--theme` 为不含扩展名的 XML 文件名；省略时使用内嵌默认主题。

### 全局交互

- “打开录音”选择文件并进入录音列表，不隐式解析文件；“导出 CSV”保存当前筛选结果。
- “录音 / 监控 / 测向”与左侧目录及二级页签同步；当内容宽度低于 900 个设计单位时暂时收起目录，可用工具栏“目录”重新展开。回到宽窗口时恢复用户此前在宽窗口的选择。
- 搜索 Enter 后切换到高级表格并筛选录音，任务中心打开监控页。设置可切换标题对齐、图标/搜索显隐和左侧动作。
- 标题铃铛与常用组件页共享未读模型；帮助菜单打开 AboutDialog。登录弹框示例支持本地验证码，用 admin/123456 模拟成功，不访问网络或真实认证服务。
- “修改密码”只演示信号与弹框内提示。验证码错误时清空该输入并换图，验证码正确但账号或密码错误时聚焦密码框并保留验证码。
- 状态栏显示版本号、模拟内存用量（50%）、程序运行状态和本机时间。打开文件、搜索和导出的临时提示结束后会恢复用量显示。
- 图表支持右键、Shift 框选、双击/Home 复位；表格勾选跨页保留，固定记录遵守筛选。业务处理由调用方接线。

### 多屏演示

“屏幕”菜单可选择主控屏、自动创建/恢复子屏，或在单屏打开预览。子屏有独立标题、内容和状态栏，录音源模型与主控共享；关闭只隐藏，重开复用状态。详见[多屏工作区](desktop.md#多屏工作区)。

### 桌面交互自检

用 `--catalog` 启动，按 Ctrl+K 搜索下表中的类名。工作区模式通过对应页面进入。

| 入口 | 操作和预期 |
|---|---|
| `ValidationSummary` / `TextActionButton` | 保持表单为空，点击“校验示例”。点击两条错误分别定位字段。“清除错误提示”收起摘要并保留输入。 |
| `ResultState` | 切到“加载失败”，点击重试后显示加载中。切到“无匹配”后清除筛选，回到空状态。数据视图页搜索不存在的任务，再清除筛选，原三条记录恢复。 |
| 常用组件 → 消息中心 | 点击清空，列表可见，底部显示总数和两个按钮。按 Esc 撤销。打开详情后点箭头返回。 |
| 帮助 → 关于 | 在滚动区顶部反复展开和收起许可。版本、构建和组织行保持原位，长声明可滚动阅读。 |
| 高级表格 | 交替使用工具栏和右键菜单隐藏列，最后一列不可隐藏。执行恢复后检查先前由用户隐藏的列。 |
| 图表与领域 → 测向解调 | 普通滚轮浏览页面，Ctrl 加滚轮缩放。右键导出 PNG，输入不带后缀的名称。再次选择相同名称，取消覆盖后原图应保留。 |

### 测向整窗基准

用 Release 构建并开启 `UI_DEMO_CHECKS=ON`。每次运行预热后依次测量暂停、顶部运行、底部运行、再次暂停，每段 30 秒。建议在相同桌面环境下重复三轮，对比中位数。双屏模式要求 Qt 检测到至少两块屏幕，只在主窗口运行模拟。该命令独立运行，不加入常规 CTest。

```bash
./build/bin/widgets_demo --benchmark-direction catalog
./build/bin/widgets_demo --benchmark-direction workspace
./build/bin/widgets_demo --benchmark-direction maximized
./build/bin/widgets_demo --benchmark-direction dual
```

输出含 Qt 版本、平台、屏幕数、窗口和页面尺寸、DPR、各图重绘次数。`cpu_pct` 以单核为 100%，`ticks` 是模拟周期数，`max_tick_ms` 是相邻模拟周期的最大间隔。`max_dispatch_ms` 是定时探针投递到事件队列后等待回调的最大时长，物理输入延迟仍需在目标设备测量。
