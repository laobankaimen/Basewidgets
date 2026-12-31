# 窗口、多屏与消息中心

[返回项目首页](../README.md)

| 章节 | 快速定位 |
|---|---|
| [窗口与标题栏](#窗口与标题栏) | [标题、图标与对齐分别配置](#标题图标与对齐分别配置) · [品牌标题居中与左侧按钮](#品牌标题居中与左侧按钮) · [可选科技装饰](#可选科技装饰) · [搜索、用户与设置](#搜索用户与设置) · [消息铃铛](#消息铃铛) · [自定义动作与窄窗口](#自定义动作与窄窗口) · [弹窗接入](#弹窗接入) · [弹出层定位](#弹出层定位) · [窗口与标题栏示例](#窗口与标题栏示例) · [图标与点击区域](#图标与点击区域) |
| [多屏工作区](#多屏工作区) | [创建两屏或三屏界面](#创建两屏或三屏界面) · [自动分配与断屏行为](#自动分配与断屏行为) · [普通窗口的位置保存与恢复](#普通窗口的位置保存与恢复) · [多屏工作区示例](#多屏工作区示例) |
| [消息中心与关于页](#消息中心与关于页) | [铃铛与共享模型](#铃铛与共享模型) · [消息面板与业务动作](#消息面板与业务动作) · [主窗口标题栏接入](#主窗口标题栏接入) · [配置关于页](#配置关于页) · [消息与关于页示例](#消息与关于页示例) |

## 窗口与标题栏

`CustomTitleBar` 是可独立组合的控件，主窗口通过 `FramelessWidgetWindow::titleBar()` 获取；弹窗通过 `FramelessDialog::titleBar()` 获取。返回借用指针，窗口持有其生命周期。

布局包含左右业务操作区、应用标识与标题、窗口控制：主窗口可放搜索、设置、用户和任务入口；对话框默认专注标题与关闭。窗口控制始终在右侧，普通操作使用轻量图标或文字，不常驻强调色；关闭悬停仍使用危险色。

| 项目 | MainWindow | SecondaryWindow | Dialog |
|---|---|---|---|
| 基础高度 | 48 逻辑像素 | 40 逻辑像素 | 40 逻辑像素 |
| 大字体 | 自动增加高度 | 自动增加高度 | 自动增加高度 |
| 默认标题 | 窗口标题，空时应用名 | 窗口标题，空时应用名 | 窗口标题，空时应用名 |
| 默认图标 | 窗口 → 应用 → 内嵌图标 | 不显示，可显式设置 | 不显示，可显式设置 |
| 窗口按钮 | 最小化、最大化、关闭 | 最小化、最大化、关闭 | 关闭 |
| 默认双击 | 最大化/还原 | 最大化/还原 | 不切换状态 |
| 搜索/设置/用户/业务动作 | 按需开启，默认关闭 | 隐藏扩展区，保留配置 | 隐藏扩展区，保留配置 |

窗口角色和生命周期见[多屏工作区](#多屏工作区)。

`setProfile` 切换配置时会重设窗口按钮和双击偏好；按需随后调用 `setButtonsVisible` 等。主窗口和弹窗初始化时已经选好对应 profile，不需要重复调用。`FramelessDialog::setResizeable(true)` 仍可显式开启最大化等能力。

标题栏不做网络请求、不执行登录、不持有业务权限逻辑，也不直接操作文件。它通过 Qt 信号和 QAction 交给应用处理业务。

### 标题、图标与对齐分别配置

```cpp
#include <basewidgets/Core/FramelessWidgetWindow.h>
#include <basewidgets/Core/CustomTitleBar.h>

window->setTitle("水声数据处理软件");     // 系统窗口标题，同时是标题栏默认标题
window->setWindowIcon(applicationIcon);    // 系统图标，同时是主标题栏默认图标

auto* bar = window->titleBar();
bar->setTitleAlignment(basewidgets::CustomTitleBar::TitleAlignment::Center);
bar->setTitle("项目 / 航次 2026-10");      // 仅覆盖标题栏，不改系统窗口标题
bar->setIcon(projectIcon);                 // 单独覆盖图标，换主题不覆盖用户设置
bar->setIconVisible(false);                // 临时隐藏，不清空图标配置
bar->setIconVisible(true);

bar->resetTitle(); // 恢复跟随窗口/应用标题
bar->resetIcon();  // 独立恢复图标默认规则
```

- 图标默认 `IconPlacement::Leading`，固定在左端；设置 `WithTitle` 后，图标与文字组成整体，隐藏其中一项会重新计算居中位置。
- `Left` 使用物理左侧对齐；`Center` 优先以**整个窗口**的中心为基准，给两侧留对称空间，不是对剩余区域简单居中。
- 窄窗口优先折叠操作与搜索，标题省略显示、tooltip 保留全文。极窄且无法留下至少 72 像素的对称标题区时，退让到剩余标题区域，确保不盖住关闭等控件。
- 对于 RTL 内容，文本使用 Qt 的双向文字处理；系统窗口按钮和业务区仍保持当前物理位置，不随文本方向换边。
- `setTitle("")` 是明确的空标题；`setIcon(QIcon())` 是明确无图标；恢复默认应使用 `resetTitle/resetIcon`，而不是传空值。
- `attachToWindow` 不转移窗口所有权。重绑定会断开旧窗口同步，保留显式覆盖设置。可独立创建标题栏并绑定其他 QWidget 顶层窗口。
- 主/弹窗都提供 `titleBar()`；不要通过替换主窗口的 menuWidget 或标题栏子控件破坏内部布局。

### 品牌标题居中与左侧按钮

颜色和布局独立配置。`sg-blue` 负责深蓝页面、蓝色标题栏与青蓝强调；`Center + WithTitle` 负责图标和标题整体居中。可以只换配色，也可以把此布局用于其他主题。

```cpp
#include <basewidgets/Core/CustomTitleBar.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <QAction>

// 在创建 QApplication 后、创建窗口前初始化；已运行时可用 setCurrentTheme/updateTheme 切换。
basewidgets::StyleManagerAdapter::initialize({}, "themes", "sg-blue");

using TitleBar = basewidgets::CustomTitleBar;
auto* bar = window->titleBar();
bar->setTitle("数据管理软件");
bar->setTitleAlignment(TitleBar::TitleAlignment::Center);
bar->setIconPlacement(TitleBar::IconPlacement::WithTitle);
// bar->setIcon(applicationIcon); // 可选，省略则沿用窗口/应用/内嵌图标

auto* start = new QAction("算法启动", window);
bar->addTitleAction(start, TitleBar::ActionPosition::Left);
connect(start, &QAction::triggered, window, [] {
    // 在应用层启动/停止算法；耗时计算交给工作线程。
});

auto* tasks = new QAction("任务中心", window);
bar->addTitleAction(tasks); // 原有单参数接口继续放在右侧
```

两侧操作数量不同时仍以窗口几何中心为基准。窄窗口会折叠操作、收缩标题；极窄时标题使用剩余安全区域，窗口控制保持可用。标题省略时，在标题区域悬停可查看全文。标题与图标仍能拖动窗口，左侧按钮接受点击和键盘，不触发拖动。

启动 demo 查看：`./build/bin/widgets_demo --theme dark --centered-title`。左侧“分析工作台”切换到水声分析页；右侧设置菜单可以切换标题位置、图标跟随方式及左侧入口显隐。

### 可选科技装饰

```cpp
bar->setProminentTitle(true); // 可选。主窗口使用大标题，默认关闭，独立于装饰开关。
bar->setDecoration(basewidgets::CustomTitleBar::Decoration::Technical);
// 恢复原有简洁外观：
bar->setDecoration(basewidgets::CustomTitleBar::Decoration::Plain);
```

开启 `setProminentTitle(true)` 后，宽屏主窗口采用切角左侧文字入口、方形窗口按钮和两行用户信息。通过 `setIcon()` 提供居中标识，`setUserInfo()` 提供姓名与头像。使用 `Decoration::Technical` 可启用对称线条与渐变底边。窄于 900 个设计单位时，居中的大标题与随行图标会在两侧操作之间尽量靠近窗口中心。对称空间不足时，先利用另一侧空位，再省略文字。

装饰由 QPainter 绘制标题下沿折线和短线，不改变内容布局或拖动命中。默认 `Plain`；仅 MainWindow profile 绘制，子屏和弹窗保持简洁。宽度小于 700 逻辑像素时自动简化为强调线。`sg-blue` 的水平渐变由 `titleBarBackgroundColor` / `titleBarGradientEndColor` 配置，折线颜色来自 `titleBarAccentColor`；其他主题缺项时使用原有纯色背景及主题强调色。

`sg-blue` 使用可选颜色项 `dashboardGlow`、`dashboardNotification`、`dashboardNav`、`dashboardSelected`、`dashboardStatus` 和 `dashboardRunning` 控制标题光效、消息角标、导航背景和状态栏。详细分页使用 `dashboardPage` 和 `dashboardCurrentPage`。未提供这些颜色的主题沿用基础控件配色。

独立标题栏可用 `Core/DashboardTitleBar.h`。它继承 `CustomTitleBar` 的窗口绑定、用户信息、通知和命令接口。已有标题栏的窗口直接调用 `basewidgets::DashboardTitleBar::applyTo(*window->titleBar())`，设置居中、图标随标题、科技装饰和大标题，保留现有命令、标题和图标。独立创建时将控件加入窗口顶部布局，窗口和命令由调用方管理。

```cpp
#include <basewidgets/Core/DashboardTitleBar.h>
#include <QAction>

auto* heading = new basewidgets::DashboardTitleBar(parent);
heading->attachToWindow(parent->window());
heading->setTitle(QObject::tr("数据管理软件"));
auto* start = new QAction(QObject::tr("算法启动"), heading);
heading->addTitleAction(start, basewidgets::CustomTitleBar::ActionPosition::Left);
```

`widgets_demo` 在 `DemoWindow.cpp` 中为主窗口调用 `DashboardTitleBar::applyTo`，将 `DashboardNavigation` 放在页面栈左侧，通过 `setStatusBar` 安装 `DashboardStatusBar`。工作区和组件目录共用该布局。工作区的设置菜单可切换标题位置和科技装饰。

`--dashboard` 默认选择 sg-blue 并打开数据管理首页，启动工作区时指定 `--theme sg-blue` 也使用该业务分组。运行中切换配色保留布局。

### 搜索、用户与设置

```cpp
#include <basewidgets/Inputs/ToolButton.h>
#include <QMenu>

bar->setSearchVisible(true);
bar->setSearchPlaceholderText("搜索录音 / 任务");
bar->setSearchShortcut(QKeySequence("Ctrl+K")); // 默认 Ctrl+K；空序列禁用快捷键
connect(bar, &basewidgets::CustomTitleBar::searchSubmitted, receiver,
        [](const QString& query) { /* 调用查询服务或筛选业务模型 */ });
connect(bar, &basewidgets::CustomTitleBar::searchTextChanged, receiver,
        [](const QString& text) { /* 可在业务层做 debounce / 补全 */ });

bar->setSettingsVisible(true);
connect(bar, &basewidgets::CustomTitleBar::settingsRequested, receiver,
        [] { /* 打开应用设置页 */ });
// 也可直接给入口绑定 QMenu；有菜单时直接打开菜单，不再发送 settingsRequested。
auto* settingsMenu = new QMenu(bar);
settingsMenu->addAction("显示设置");
bar->settingsButton()->setMenu(settingsMenu);

bar->setUserVisible(true);
bar->setUserInfo("演示用户", loadedAvatarPixmap, "数据分析 / 本地账户");
auto* accountMenu = new QMenu(bar);
accountMenu->addAction("个人信息");
bar->userButton()->setMenu(accountMenu);
```

搜索在宽窗口显示输入框，窄窗口变为图标，点击或快捷键打开输入浮层。两处文本通过 `setSearchText/searchText` 与同一对信号同步；正在编辑的输入框保留光标与撤销记录，内联与浮层切换时迁移当前选区和焦点。Enter 提交一次，浮层 Escape 关闭并聚焦当前可见入口。折入“更多”的通知、设置、用户和搜索入口实时同步原按钮启用状态，禁用期间不能触发。禁用搜索或切换为 SecondaryWindow/Dialog profile 后搜索快捷键也禁用。浮层按当前窗口屏幕工作区限制位置；Wayland 的最终全局位置仍由合成器决定。

`searchEdit()` 返回内嵌输入框，可设置 completer 等。搜索浮层与内嵌输入框同步文本和长度限制。禁用内嵌框时会关闭浮层，同时禁用搜索按钮、快捷键与菜单入口。自定义 completer/validator 仍只属于内嵌框。需要统一业务验证时在 `searchSubmitted` 中处理。

图标来源、尺寸和 DPR 规则统一见[主题与图标资源](design.md#图标与高-dpi)。

头像按圆形中心裁切，空头像显示姓名首个完整字形（支持 Unicode 组合字符），姓名也为空则显示用户轮廓。窄窗口仅显示头像，完整姓名和 detail 保留在 tooltip/无障碍名称。头像由调用者提供 QPixmap，不根据姓名或账户隐式请求网络。

设置、头像、更多操作的紧凑纯图标按钮不额外挤入下拉箭头，点击区域和键盘菜单行为仍由 QToolButton 管理；宽窗口用户名旁保留下拉箭头。

### 消息铃铛

主窗口可通过 `setNotificationsVisible(true)` 开启铃铛，`notificationButton()` 返回借用的 NotificationBell，可绑定共享 NotificationModel。点击发送 `notificationsRequested()`；窄窗口进入更多菜单，仍显示未读数量。面板及弹出位置由应用连接，详见[消息中心](#主窗口标题栏接入)。

### 自定义动作与窄窗口

```cpp
auto* tasks = new QAction(QIcon(), "任务中心", window); // QAction 所有权归应用
bar->addTitleAction(tasks);
connect(tasks, &QAction::triggered, receiver, [] { /* 打开任务面板 */ });

// 支持 QAction 的 enabled、visible、checkable 和 menu。
// 可以复用同一 QAction 到应用菜单和工具栏。
bar->removeTitleAction(tasks); // 只从标题栏移除，不删除 QAction
```

`addTitleAction(action, ActionPosition::Left/Right)` 指定物理位置，同侧按添加顺序展示；单参数接口默认右侧。重复添加已有动作可以调整位置，保持原添加次序。空间不足时自动放进“更多”菜单，复用原 QAction，不复制业务回调。动作被销毁时自动移除对应按钮；重复添加同一个动作不会产生多个入口。设置/用户在更窄窗口中也会进入“更多”，已有菜单作为子菜单保留。

标题栏最小宽度为 220 逻辑像素，优先确保窗口控制可达。主窗口内容的最小宽度仍由业务布局决定。不要对标题栏内部按钮另设固定尺寸；通过 QAction、菜单、公开 setter 配置即可。

### 弹窗接入

```cpp
#include <basewidgets/Core/FramelessDialog.h>

auto* dialog = new basewidgets::FramelessDialog(parent);
dialog->setTitle("录音详情");
dialog->titleBar()->setTitleAlignment(basewidgets::CustomTitleBar::TitleAlignment::Center);
// 默认没有图标；需要项目标识时单独设置。
dialog->titleBar()->setIcon(recordingIcon);
dialog->open();
```

Dialog profile 与主窗口使用同一拖动/窗口控制基础，不带复杂业务区。无需复制平台代码。拖动命中通过 `isDraggableAt` 统一判断：按钮、编辑框等交互控件不拖动，标题文字、图标和空白处都可拖动。Windows 原生 WM_NCHITTEST 和 X11 的手动拖动共用这条规则；Wayland 交给合成器，并保留关闭状态、拖动释放丢失等原有处理。手动调节窗口边缘时，失去鼠标捕获、窗口失活、隐藏或检测到左键已松开都会结束调整。可缩放弹窗只为自身窗口内的控件启用悬停跟踪。弹窗拖动只移动弹窗本身，不会带动父窗口；模态/非模态见[自建弹窗](widgets.md#自建弹窗)。

需要把窗口控制覆盖在自绘背景上时，可启用标题栏叠加模式。它会移除标题栏占用的布局高度，但保留平台拖动与窗口按钮；`CustomTitleBar::setBackgroundVisible(false)` 可隐藏标题栏自身的底色，按钮仍可用：

```cpp
dialog->setTitleBarOverlay(true);
dialog->titleBar()->setTitleVisible(false);
dialog->titleBar()->setIconVisible(false);
dialog->titleBar()->setButtonsVisible(false, false, true); // 仅保留关闭
dialog->titleBar()->setBackgroundVisible(false);
```

叠加模式可在 `setContentWidget()` 前后启用，内容区会铺满标题栏下方的窗口表面。

### 弹出层定位

消息铃铛、标题栏搜索、多选下拉框和示例目录搜索共用 `PopupPlacement`。自定义浮层在每次 `show()` 前指定一个可见锚点。锚点被滚动视口等祖先部分裁切时，定位器跟随可见部分。完全裁切后弹层关闭，通知铃铛解除按下状态。弹层本身负责显示、焦点和键盘交互。

```cpp
#include <basewidgets/Core/PopupPlacement.h>

// popup 为独立弹出窗口，anchor 为触发按钮。
basewidgets::PopupPlacement::Options options;
options.size = QSize(400, 520);
options.alignment = Qt::AlignRight;
options.gap = 6;
options.sideMinimum = QSize(300, 360);
basewidgets::PopupPlacement::attach(popup, anchor, options);
popup->show();
```

- `size`、`gap`、`sideMinimum` 均为 100% 设计值。尺寸某一维为 0 时使用该方向的 `sizeHint()`。`matchAnchorWidth = true` 使目标宽度至少与锚点相同，最终受窗口约束和屏幕工作区限制。
- 默认左对齐，也可选右对齐或水平居中。优先向下，空间不足时尝试上方。设置正的 `sideMinimum` 后，上下均达不到指定高度且侧边足够宽时改为侧向展开。最后将矩形限制到锚点中心所在屏幕的可用区域。浮层内容应允许压缩或滚动。
- 重复调用 `attach` 替换上一次的锚点。弹层隐藏即停止跟随，锚点隐藏、更换父对象或销毁时关闭弹层。跨屏时按锚点中心所在屏幕取位置和缩放比例，可用 `UiScaleManager::scaleFactorForScreen(screen)` 查询。应用缩放或屏幕工作区变化时重新计算位置。
- 仅需计算矩形时用 `PopupPlacement::geometry(anchorRect, availableRect, preferredSize, alignment, gap, sideMinimum)`。此接口全部使用 Qt 逻辑像素，矩形采用同一全局坐标系，允许副屏负坐标。无效的锚点矩形、可用区域或期望尺寸返回空矩形。

### 窗口与标题栏示例

`examples/widgets_demo/DemoWindow.cpp` 演示左侧业务按钮、图标随标题整体居中、标题对齐、独立标题、图标/搜索显隐、主题切换、账户菜单和任务中心；搜索提交后切换到录音表格并筛选。“对话框”页提供简洁居中标题示例。

### 图标与点击区域

应用缩放为 100% 时，标题动作使用 20×20 逻辑像素图标槽，铃铛/设置采用同一 SVG 网格和线宽，头像圆形占槽位的 90%。纯图标按钮宽 36px，图形大小与点击区域分别控制。图标和文字按同一垂直中心排列；菜单关闭后恢复按钮状态，鼠标焦点不作为选中状态。

![标题栏动作](images/title-actions.png)

## 多屏工作区

窗口的[界面缩放](design.md#应用界面缩放)跟随窗口所在的显示器。应用主控角色和操作系统主屏可以不同，设置缩放时应将目标窗口传给 `UiScaleManager`。同屏窗口共享偏好，不同屏幕可独立调整。

`MultiScreenWorkspace::screenKey()` 使用厂商、型号、序列号和屏幕名称生成屏幕键，不依赖枚举顺序。更换接口或驱动导致屏幕名称变化时可能需要重新设置。如果平台提供的所有标识都相同，两台显示器会共用偏好。

工作区使用两个公开类：

- `ScreenWindow`：继承 FramelessWidgetWindow，分为 Primary/Secondary 角色。
- `MultiScreenWorkspace`：管理一个主控窗口和多个真正的子屏顶层窗口。

| 区域/行为 | 主控窗口 | 子屏窗口 |
|---|---|---|
| 标题栏 | MainWindow profile，48 基础高度，可配全局搜索/设置/用户 | SecondaryWindow profile，40 基础高度，默认不带全局入口和应用 Logo |
| 窗口按钮 | 最小化/最大化/关闭 | 最小化/最大化/关闭；不是对话框 |
| 菜单、工具栏 | 应用配置全局导航与操作 | 默认没有，可独立添加业务操作 |
| 状态栏 | 全局会话/任务状态与“主控”标记 | 自己的业务状态、“子屏”标记、“返回主屏”入口 |
| 内容 | 主业务导航和控制 | 每个子屏可完全不同；支持共享业务模型 |
| 最小化 | 不带着子屏一起最小化 | 独立窗口状态 |
| 关闭 | 接受关闭后隐藏全部子屏 | 仅隐藏自己，重开复用已有内容/缩放状态 |

字体变大时标题高度随字体增加。子屏无 QWidget 父窗口，窗口管理器不会因 transient 父子关系而将它随主控一起最小化。子屏生命周期由 MultiScreenWorkspace 管理，控制器销毁时统一删除。不要把子屏指针的所有权转交给其他窗口。

### 创建两屏或三屏界面

```cpp
#include <basewidgets/Core/ScreenWindow.h>
#include <basewidgets/Core/MultiScreenWorkspace.h>
#include <basewidgets/Core/CustomTitleBar.h>
#include <QGuiApplication>

using namespace basewidgets;
auto* primary = new ScreenWindow(ScreenWindow::Role::Primary);
primary->setTitle("水声数据处理 · 主控");
primary->setContentWidget(createPrimaryPage(sharedSession));
primary->titleBar()->setSearchVisible(true);
primary->titleBar()->setSettingsVisible(true);
primary->titleBar()->setUserVisible(true);
primary->setContextText("采集会话 / 全局任务状态");

auto* workspace = new MultiScreenWorkspace(primary); // 默认由 primary 持有控制器
QObject::connect(workspace, &MultiScreenWorkspace::windowCreated, primary,
    [sharedSession](const QString& id, ScreenWindow* child) {
        if (id == "bearing") {
            child->setContentWidget(createBearingPage(sharedSession));
            child->setContextText("测站 A / 实时测向");
        } else if (id == "storage") {
            child->setContentWidget(createStoragePage(sharedSession));
            child->setContextText("存储池 / 数据入库");
        }
        // 不在此调用 showMaximized（会提前出现在错误屏幕）；只设置待显示状态。
        child->setWindowState(Qt::WindowMaximized);
    });

const auto screens = QGuiApplication::screens();
if (!screens.isEmpty()) {
    workspace->setPrimaryScreen(screens[0]); // 示例；生产程序可由用户选择主控屏
    primary->showMaximized();
    if (screens.size() > 1)
        workspace->openSecondary("bearing", screens[1], "测向分析 · 子屏");
    if (screens.size() > 2)
        workspace->openSecondary("storage", screens[2], "数据管理 · 子屏");
}
```

上例 `create*Page/sharedSession` 是应用提供的页面工厂和会话模型，不是库内函数。控制器不推测水声算法/数据库权限；应用将同一个模型或会话对象传入不同页面。视图的缩放、当前页、选区可以独立维护。

每个业务 ID 只有一个窗口，重复 openSecondary 会移动/显示已有实例，不重新创建内容。windowCreated 只在首次创建时发出，发生在 show 之前；窗口被用户关闭后再次打开，仍复用该实例。主动删除窗口则会从管理器移除，下次打开重新创建。

### 自动分配与断屏行为

```cpp
// 对每个非主屏自动创建一个子屏工作区。主屏可通过 setPrimaryScreen 自由切换。
// 自动 id 为 screen-<硬件/连接口键>，可在 windowCreated 中按业务分配内容。
workspace->setAutomaticSecondaryWindows(true);
workspace->showAllSecondaryScreens(); // 重新打开主动关闭的自动子窗口
workspace->closeSecondary("bearing");
workspace->activatePrimary(); // 只解除最小化，保留原来的最大化或普通状态。
```

- 主控角色不等于操作系统的 primaryScreen。用户选择任意在线屏幕作为应用主屏。
- 自动模式跳过主控所在屏幕、已有手动业务窗口占用的屏幕；已创建的自动窗口被占用时暂停显示。
- 断开的子屏隐藏并保留窗口/业务状态，避免两个或三个窗口都被 Qt 的通用回退逻辑挤到主屏。
- 同一屏幕键重新出现，恢复原本应显示的窗口；用户主动关闭的窗口不会因热插拔自动重开。
- 主控所在屏幕丢失时回退到系统当前可用主屏。自动子屏和正常手动子屏不会覆盖新的主控屏。
- 显式 openSecondary 到当前主控屏被视为预览，允许共屏；这让单屏开发环境也能检查不同窗口角色。
- 硬件键包含厂商、型号、序列号和屏幕名称，不依赖屏幕枚举顺序。换接连接口后屏幕名称可能改变；跨连接口绑定或跨应用重启的业务视图持久化由应用按稳定业务 ID 管理。
- availableGeometry 变化时重新收敛子屏的位置。窗口自身仍支持最小/最大尺寸和正常缩放。
- `secondaryAvailabilityChanged(id, available)` 可通知主控当前子屏是否可用。
- Wayland 可能拒绝客户端绝对定位，发出 `compositorPlacementRequested`；窗口角色/独立实例仍有效，最终物理位置需桌面合成器配合。Windows/X11 也应做实际设备验证。

多屏控制器不读写全局 QSettings。主窗口位置仍可用 WindowPlacement 保存/恢复；多屏控制器保存的是运行期角色和实例，不自动持久化业务页面。主控关闭进入停止状态，若应用支持关闭后重新创建会话，应创建新的工作区控制器。

### 普通窗口的位置保存与恢复

`FramelessWidgetWindow` 和派生的 `ScreenWindow` 默认按 1100 × 760 的设计尺寸启动。在 4K、系统 100%、应用自动 150% 时对应 1650 × 1140 个逻辑像素。`WindowPlacement::resizeToDesign` 根据目标屏可用区域和已知窗口边框限幅，保留窗口最小和最大约束。仅在调用时调整一次，后续缩放不会覆盖用户调整的窗口大小。需要记忆缩放时，在创建窗口前按[接入说明](design.md#应用接入)加载偏好。

普通独立窗口使用 WindowPlacement 恢复到可见区域；工作区管理的子屏由 MultiScreenWorkspace 在断屏时隐藏，两套策略不要同时启用。管理器已经自动关闭子屏的通用位置恢复保护。

`Core/WindowPlacement.h` 不假定屏幕数和主屏原点，使用各 `QScreen::availableGeometry()` 的逻辑坐标。选择实际可用屏，不把整个虚拟桌面包围盒（可能包含屏幕间空隙）视为有效区域。

```cpp
#include <basewidgets/Core/WindowPlacement.h>
#include <QSettings>
using basewidgets::WindowPlacement;
QSettings settings;

// 有记录时优先恢复，没有记录时使用应用指定的初始设计尺寸。
if (!WindowPlacement::restore(window, settings.value("analysisWindow/placement").toByteArray()))
    WindowPlacement::resizeToDesign(window, QSize(1200, 800));
window->show();
// 退出时：
settings.setValue("analysisWindow/placement", WindowPlacement::save(window));

// 主窗口/FramelessDialog 已自动安装保护；普通 QWidget 顶层窗口可主动安装：
WindowPlacement::watch(auxiliaryWindow);
// screen 必须来自当前 QGuiApplication::screens()；不要长期保存无保护裸指针。
auto result = WindowPlacement::moveToScreen(auxiliaryWindow, screen);
```

- 保存屏幕名称/厂商/型号/序列号、普通尺寸、逻辑位置、最大化/全屏状态；恢复不把窗口带回最小化。
- 屏幕身份唯一时优先恢复同一屏，并适配其位置变化；断开时选剩余有效屏，夹取尺寸与位置。
- 观察屏幕增减、分辨率/工作区变化；信号合并后恢复普通窗口。最大化/全屏交给 Qt/窗口管理器，不在日常拖动中强制吸回某一屏。
- 同时考虑原生边框和 QWidget 客户区；业务最小尺寸大于屏幕时保留最小尺寸并保证标题可达。复杂业务页面应使用可滚动/自适应布局。
- 对话框按父窗口所在屏幕居中，避免总在主屏显示。
- Windows 标题栏命中改为 `ScreenToClient → 局部 DPR 换算`，边缘命中宽度按当前窗口 DPR 换算；不再将整个桌面全局原点除以单个屏幕 DPR。
- Wayland 由合成器控制绝对位置：跨屏请求返回 `CompositorManaged`，不承诺强制移动成功。窗口尺寸仍会收敛；弹窗仍保留父子关系。
- `watch(window)->setRecoveryEnabled(false)` 可禁用自动保护；`ensureVisible` 手动恢复，`bestScreen` / `fitToScreens` 可对纯矩形拓扑做验证。

### 多屏工作区示例

`examples/widgets_demo/DemoWindow.cpp` 在工作区模式正常启动时为其他屏幕创建子屏工作区；主控和每个子屏可展示不同页面。子屏录音表格直接引用主控源模型，图表仍为各页面的模拟数据。

“屏幕”菜单提供主控屏选择、自动创建开关、重新显示子屏和单屏预览；子屏状态栏的“返回主屏”只激活主控，不关闭自己。

## 消息中心与关于页

这些组件使用 Qt Widgets、QPainter 与主题色，支持嵌入页面或独立弹出。所有接口在 GUI 线程调用；网络、持久化、消息路由和检查更新属于应用逻辑。

| 类型 | 公开头文件 | 用途 |
|---|---|---|
| NotificationModel | `Views/NotificationModel.h` | 有界消息列表与共享已读状态 |
| NotificationBell | `Inputs/NotificationBell.h` | 矢量铃铛、未读数字或红点 |
| NotificationPanel | `Containers/NotificationPanel.h` | 消息列表、未读筛选、详情、操作 |
| NotificationPopup | `Dialogs/NotificationPopup.h` | 根据锚点屏幕放置的弹出包装 |
| AboutWidget / AboutInfo | `Containers/AboutWidget.h` | 可嵌入的产品信息页与配置 |
| AboutDialog | `Dialogs/AboutDialog.h` | 简洁关于弹窗 |

### 铃铛与共享模型

```cpp
#include <basewidgets/Views/NotificationModel.h>
#include <basewidgets/Inputs/NotificationBell.h>
#include <basewidgets/Dialogs/NotificationPopup.h>

// window 为应用提供的 QWidget；一个模型可同时绑定主窗口、子屏和嵌入面板。
auto* messages = new basewidgets::NotificationModel(window);
messages->setMaximumCount(200);
auto* bell = new basewidgets::NotificationBell(window);
bell->setModel(messages); // 借用，不转移模型所有权

auto* popup = new basewidgets::NotificationPopup(window);
popup->setModel(messages);
connect(bell, &QToolButton::clicked, popup, [popup, bell] {
    if (popup->isVisible()) popup->hide();
    else popup->popup(bell);
});

basewidgets::NotificationMessage item;
item.id = "import-001"; // 稳定 ID，由业务生成
item.title = "录音导入完成";
item.body = "12 个录音文件已导入，等待核验。";
item.timestamp = QDateTime::currentDateTime(); // 也可传实际服务器时间；空值不显示时间
item.tone = basewidgets::FeedbackTone::Success;
item.actionText = "查看录音";
messages->addMessage(item);
```

- 新 ID 插入列表最前；相同 ID 原位替换，包括 `read` 状态，不自动重新排序。业务若只更新正文，应先取得 `message(id)` 再修改，保留既有 read 状态。
- 默认最多 200 条，可设 1..10000；超过容量淘汰末尾旧消息。缩小容量也立即裁掉末尾，未读数同步更新。需要更长审计历史时由业务存储保存。
- `markRead(id, bool)`、`markAllRead()`、`removeMessage(id)`、`clear()` 更新所有绑定视图；相同已读状态不重复发送数量信号。
- 列表遵循 QAbstractItemModel 规则，不要在模型变更信号回调内重入修改/删除同一模型。外部消息线程可通过 queued signal/GUI 上下文回调提交快照。
- 铃铛默认数字角标，大于 99 显示 `99+`；`setDotOnly(true)` 改为红点，tooltip 和无障碍名称保留完整数量。未读 0 隐藏角标。
- `setUnreadCount(n)` 可用于独立铃铛；有模型绑定时，下次模型数量变化会覆盖手动值。`setModel(nullptr)` 解绑并清零，模型销毁也会清零。

### 消息面板与业务动作

NotificationPanel 使用 Model/View 委托绘制摘要。未读消息用实心点和加粗标题，已读消息用空心点和普通标题。读状态同时提供文字及辅助技术描述，严重程度单独显示。

- **列表**　打开面板保留已读状态。点击消息或按 Enter 进入详情时标记该条已读。列表提供“仅未读”“全部已读”和独立的“清空消息”按钮。模型为空时禁用清空。
- **详情**　标题和正文可滚动阅读。切换消息 ID 时从顶部开始并清除选区，即使正文相同也会重置。同一消息刷新保留阅读位置。顶部箭头始终可见，提示和无障碍名称为“返回消息列表”。点击箭头或按 Esc 返回原消息。若“仅未读”筛选已移除原消息，焦点落在相邻项，列表为空时回到筛选框。
- **清空确认**　点击“清空消息”后，底部计数和清空按钮换成紧凑确认区。确认区按提示和按钮的实际高度排列，列表仍可见，暂时禁用阅读、筛选与全部已读操作。提示显示模型总数，即使勾选“仅未读”也会清空全部消息。初始焦点在“取消”，按 Esc 或取消可保留原列表并将焦点交还清空按钮。只有显式激活“确认清空”才会删除消息，完成后焦点回到筛选框。
- **确认失效**　隐藏面板、替换或销毁模型、增删消息或修改现有记录，都会撤销待确认操作。新消息不会被上一次确认误删。业务代码直接调用 `NotificationModel::clear()` 仍立即生效。

面板收到 `QEvent::LanguageChange` 后会刷新内置操作文字、按钮无障碍名称和空状态，同时保留调用方通过 `setTitle()` 设置的标题、模型内容和当前确认状态。面板标题及详情动作文字过长时单行省略，可悬停查看完整内容。消息标题、正文和辅助时间按纯文本显示，详情标题支持在长英文标识符内部换行。放大字体或切换语言时，工具栏和确认按钮自动调整排列。

```cpp
#include <basewidgets/Containers/NotificationPanel.h>

// 可直接加入业务布局，或者使用 popup->panel()。
auto* panel = new basewidgets::NotificationPanel(parent);
panel->setModel(messages);
panel->setTitle("任务与系统消息");
panel->setUnreadOnly(true);
connect(panel, &basewidgets::NotificationPanel::actionRequested,
        receiver, [](const QString& id) { /* 根据消息 ID 跳转页面/执行授权业务。 */ });
```

`messageActivated(id)` 表示已进入详情；`actionRequested(id)` 仅在详情动作按钮被点击时发出，不隐式执行任务、打开 URL 或删除消息。空 `actionText` 隐藏动作按钮。更新中的消息会刷新当前详情，删除当前消息后返回列表。面板不接管外部模型；模型销毁后恢复自己的空模型。

NotificationPopup 使用 Qt::Popup，点击外部可直接关闭。Esc 先退出详情或撤销底部确认，在列表页关闭并将焦点交还锚点。关闭后可复用。`popup(anchor)` 根据锚点中心所在屏幕的 `availableGeometry` 放置，根据上下剩余空间调整位置和高度，空间紧张时允许覆盖锚点以保留阅读空间，详情可滚动并保持返回入口可达。空/隐藏锚点不弹出。列表的模型数量、字体与屏幕尺寸仍由应用合理配置。

弹层展开时跟随铃铛及其到顶层窗口之间的父控件移动。隐藏或重新挂载锚点时收起弹层。改用另一枚铃铛时释放旧按钮并解除旧定位监听。

![消息中心底部的清空确认区](images/notifications.png)

### 主窗口标题栏接入

```cpp
#include <basewidgets/Core/CustomTitleBar.h>
#include <basewidgets/Inputs/NotificationBell.h>

auto* title = window->titleBar();
title->setNotificationsVisible(true); // 默认关闭，子屏/弹窗 profile 隐藏扩展项
// 标题栏拥有按钮，业务模型归应用持有。
title->notificationButton()->setModel(messages);
connect(title, &basewidgets::CustomTitleBar::notificationsRequested,
        popup, [title, popup] {
    QWidget* anchor = title->notificationButton()->isVisible()
        ? static_cast<QWidget*>(title->notificationButton()) : title;
    if (popup->isVisible()) popup->hide();
    else popup->popup(anchor);
});
```

窄窗口把消息入口放入“更多”菜单，标签保留未读数量，并发送同一 `notificationsRequested` 信号。标题仍按既有左右/居中规则布局，铃铛区域不参与拖动。详情见[标题栏](#窗口与标题栏)。

### 配置关于页

展开或收起“许可与第三方声明”时，`AboutWidget` 会在绘制前按视口宽度重新计算内容高度，保留滚动条所需宽度。滚动条位于顶部时，上方字段和展开入口应保持原位。收起时若原滚动位置超出新范围，滚动条会回到有效位置。链接和复制使用[文字操作按钮](widgets.md#文字操作按钮)。

关于页预留固定的垂直滚动条空间，展开或收起许可区时保持正文宽度；内容无需滚动时该区域为空白。

AboutWidget 可直接加入设置页；AboutDialog 是相同内容的弹窗包装，默认只有关闭操作。底部“关闭”按钮、标题栏 ×、Esc 和代码 `close()/reject()` 均可关闭；点击窗口外不会自动关闭。底部按钮产生 Accepted，其余产生 Rejected，均发送 finished；设置 `WA_DeleteOnClose` 时关闭后销毁。没有隐式网络、更新检查或浏览器跳转。

```cpp
#include <basewidgets/Dialogs/AboutDialog.h>

basewidgets::AboutInfo info;
info.productName = "水声数据管理中心";
info.version = "2.1.0";
info.tagline = "采集 · 分析 · 存储管理";
info.build = "release-2026.10";
info.organization = "应用所属组织";
info.description = "在这里填写产品说明。";
info.copyright = "在这里填写实际版权信息。";
info.license = "在这里填写实际许可与第三方声明。";
info.details = {{"部署环境", "内网"}};
info.links = {{"guide", "使用指南", QUrl("app:guide")}};
// info.logo = applicationIcon; // 空值沿用 QApplication::windowIcon()

auto* about = new basewidgets::AboutDialog(window);
about->setAttribute(Qt::WA_DeleteOnClose);
if (about->setInfo(info)) about->open();
connect(about->aboutWidget(), &basewidgets::AboutWidget::linkActivated,
        receiver, [](const QString& id, const QUrl& url) { /* 由应用选择打开方式。 */ });
```

产品名/版本/Logo 为空时沿用应用默认，其余空字段隐藏；全部文字作为纯文本，可选择复制。长内容使用纵向滚动，许可区可展开。“复制版本信息”只复制产品、版本和元信息，不复制许可全文或链接，可用 `setCopyButtonVisible(false)` 隐藏；该设置只更新复制按钮，保留许可展开状态、现有内容和尽可能接近的滚动位置。链接 ID 必须非空且唯一、文字非空、URL 有效且非空，否则整个配置失败并保留旧页面。

#### JSON 配置

`AboutWidget::setConfiguration` 和 `AboutDialog::setConfiguration` 接受同一完整快照。应用负责读取文件、解析 QJsonDocument，然后传 `document.object()`；组件不监视文件或定时重载。

```json
{
  "productName": "水声数据管理中心",
  "version": "2.1.0",
  "tagline": "采集 · 分析 · 存储管理",
  "organization": "应用所属组织",
  "build": "release-2026.10",
  "description": "在这里填写产品说明。",
  "copyright": "在这里填写版权信息。",
  "license": "在这里填写许可说明。",
  "copyButtonVisible": true,
  "details": [{"label": "部署环境", "value": "内网"}],
  "links": [{"id": "guide", "text": "使用指南", "url": "app:guide"}]
}
```

可选 `logo` 是本地或 qrc 路径，空值沿用应用图标；不是远程图片 URL。相对路径相对于进程工作目录，应用也可先转为绝对路径。字符串字段类型错误、Logo 不存在或链接无效时保持旧配置。缺项恢复默认而不是增量合并；`copyButtonVisible` 缺省 true。C++ 的 `setInfo` 保持现有复制按钮偏好，JSON 则一并配置它。

### 消息与关于页示例

主标题栏和“常用组件 → 消息铃铛与面板”共享同一示例模型；模拟消息、查看详情、全部已读都会同步角标。标题栏详情的动作可跳到录音或监控页。“帮助 → 关于组件示例”使用通用 AboutDialog；“常用组件 → 可配置关于页面”可以修改名称/版本后预览。

通知列表、详情、tooltip 和辅助文本共享严重程度与本地化时间。无效 `timestamp` 只显示严重程度，不生成当前时间。时间由调用方提供，组件只用当前 `QLocale` 格式化为本地显示。读状态、正文和消息 ID 的语义不变。
