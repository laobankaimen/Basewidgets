# 界面设计、主题与缩放

[返回项目首页](../README.md)

| 章节 | 快速定位 |
|---|---|
| [设计规范](#设计规范) | [范围与职责](#范围与职责) · [一、公开接口与组合能力](#一公开接口与组合能力) · [二、主题与视觉层级](#二主题与视觉层级) · [三、尺寸、图标与布局](#三尺寸图标与布局) · [四、交互状态矩阵](#四交互状态矩阵) · [五、文本、错误与对话框结果](#五文本错误与对话框结果) · [六、数据视图与图形组件](#六数据视图与图形组件) · [七、窗口、兼容与交付](#七窗口兼容与交付) · [八、组件验收与检查落点](#八组件验收与检查落点) |
| [主题与资源](#主题与资源) | [主题入口](#主题入口) · [应用界面缩放](#应用界面缩放) · [尺寸绑定](#设计尺寸绑定) · [控件密度与字体](#控件密度与字体) · [明暗配色与文字层级](#明暗配色与文字层级) · [资源目录](#资源目录) · [新增配色模式：只改配置](#新增配色模式只改配置) · [图标与高 DPI](#图标与高-dpi) |

## 设计规范

BaseWidgets 对外提供可复用 Qt Widgets 控件和组件。规范的验收对象是公开头文件、组件行为、绘制、布局和安装包；`widgets_demo` 只展示用法并承载自检，不是待设计的业务软件。

### 范围与职责

| 范围 | 约定 |
|---|---|
| 平台 | Windows 10/11、Ubuntu/KylinOS/UOS；Linux 优先 X11，Wayland 非必需 |
| 工具链 | Qt ≥ 5.11 且 < 6、C++14；源码兼容版本与预编译库依赖分别声明 |
| 操作 | 鼠标与键盘优先，中文界面；保留 tr()、混排和现有 RTL 支持，触摸及完整英文翻译非必需 |
| 库职责 | 控件、主题、布局、窗口、模型接入、绘图、反馈、数据校验与有界显示缓存 |
| 调用方职责 | 数据来源与内容、业务流程、认证、采样/计算调度、存储与持久化 |
| Demo 职责 | 合成数据、接线示例和回归；页面布局、数据规模与假账号不构成库的全局限制 |

不要求调用方先提供真实采样率、数据库或业务数据，才能设计和验证基础控件。现有领域图表/计算扩展保留其单位与数学契约，基础窗口、输入、表格和容器不依赖该领域。10 通道、6 图表、6 小时等数字只适合做合成测试场景，不作为全库业务上限。

### 一、公开接口与组合能力

1. 对外能力必须在 `interface/basewidgets/` 声明，并由安装包实际导出；用安装后的头文件编译、链接验证，不能只靠 demo 运行判断可用。
2. 头文件可独立包含。明确父对象/所有权、借用指针有效期、GUI 线程约定、默认值、合法范围、失败返回和信号时机。
3. 发布前可以调整 API 与 ABI，调整时同步公开头、实现、示例、测试、文档及安装消费验证；明确变更后的返回值、所有权和信号时机。
4. setter 区分数据设置与外观设置。改变图标、颜色、全选入口显隐等展示参数，不得清空选项、选择或业务元数据；需要重绘/重新布局时立即通知 Qt。
5. 程序赋值与用户操作可以有不同规则，但须明确。例如多选框程序赋值可恢复禁用项选择，用户不能操作禁用项；选择上限是否影响程序赋值不得靠调用方猜测。
6. 接收者可能在操作信号中销毁发送者。发信号后继续访问控件前核对实际生命周期；延迟回调使用上下文对象或弱引用。内部定时器、动画和模型有明确所有者。

### 二、主题与视觉层级

统一使用 NativeStyle、ThemeTokens 和 QPalette；不为单个页面拼接 QSS，不在业务回调散落颜色常量。自绘控件在主题变化后更新，但不重置数据、选择、输入或滚动位置。

| 用途 | 默认取色/行为 |
|---|---|
| 页面 / 浮层 / 面板 | `bg0()` / `bg1()` / `bg2()`，用层级而非大量高亮区分区域 |
| 输入 / hover / pressed | `bgCtrl()` / `bgHover()` / `bgPressed()` |
| 正文 / 辅助 / 占位 / 禁用 | `textPrimary()` / `textSecondary()` / `textPlaceholder()` / `textDisabled()` |
| 选中内容 | `Highlight` 与 `HighlightedText` 成对使用 |
| 主动作 / 危险动作 | `primaryButton()` / `dangerButton()` 与 `BrightText` 配对；不能把亮指示色直接铺作按钮 |
| 告警与状态 | 语义色加文字、符号或线型，不只依靠颜色 |

常用可读文字组合按 4.5:1 检查，禁用内容单独处理；这是项目配色基线，不是整个产品的可访问性认证。显式颜色覆盖的持续时间必须写入接口；例如 ToggleSwitch 的颜色是临时覆盖，主题变化或 `updateColors()` 恢复主题默认。

### 三、尺寸、图标与布局

下表列出应用缩放 100% 时的基准尺寸，实际显示遵循[应用界面缩放](#应用界面缩放)。普通控件默认使用 `StyleMetrics::Density::Normal`，紧凑与宽松模式见[控件密度与字体](#控件密度与字体)。所有尺寸使用 Qt 逻辑像素，不手动重复乘 DPR。优先字体度量、sizeHint、minimumSizeHint、sizePolicy 和布局，不用固定窗口尺寸掩盖内容溢出。

| 元素 | 当前默认基准 | 使用约束 |
|---|---|---|
| 按钮、编辑框、下拉框、数值框 | NativeStyle 最小高度为字体高度 + 12 | 平台基础样式需要更高时保留更高值 |
| 菜单文字项 | 字体高度 + 8，文字宽度 + 20 | 长文字可省略但保留可读名称 |
| 复选/单选指示 | 16px；标签间隔 6px | 指示器图形与整个可点击控件区域分开 |
| 标题功能图标 / Logo | 20px 图标槽；头像圆形占 90% | SVG 保留比例，在实际绘制目标渲染 |
| 标题纯图标按钮 | 默认 36px 宽 | 点击区域大于图形；不是触摸规格 |
| ToggleSwitch | 默认 44×24，固定尺寸策略 | 调用方显式分配更大区域时图形居中，较小时缩入边界；整个控件区域可点击 |
| 组件内部留白 | 复用现有布局和样式度量 | 由组件自身管理；不把 demo 卡片宽度、列数写成库限制 |

窄布局通过换行、伸缩、折叠次要操作或滚动适配，不缩小正文。长中文、英文单词、富文本形状的普通字符串、大字体及 RTL 不应遮住确认/关闭入口。复合控件应在独立窗口、表单、布局和弹窗中都能工作。

### 四、交互状态矩阵

| 类型 | 鼠标/按下 | 键盘/焦点 | 禁用/只读 | 状态保留 |
|---|---|---|---|---|
| PushButton / ToolButton | hover、pressed 与默认态可区分 | Space、助记键及默认按钮规则沿用 Qt；焦点与选中分开 | 不执行操作、不出现可操作 hover | 鼠标离开恢复；可勾选状态不丢失 |
| CheckBox / RadioButton / ToggleSwitch | 命中与绘制几何一致 | Space 切换，保留 Qt 排他/三态规则 | 用户不能改变值 | 代码赋值与视觉同步 |
| LineEdit / SpinBox 等 | 沿用 Qt 编辑规则 | Tab 顺序、标签 buddy、输入法、验证器可用 | 只读与禁用有区别 | 错误不抹掉待修正输入 |
| MultiSelectComboBox | 点击切换但保留弹层 | 列表 Space 切换；Enter/Escape 关闭 | 禁用项跳过；解除禁用可恢复 | 关闭保留已选择项并恢复摘要；关闭搜索也清理过滤 |
| TabWidget / SegmentedControl / 容器 | 默认采用安静样式，无整体 hover 底色 | 选中和键盘焦点仍可辨认 | 禁用导航不可激活 | 保留组件已有的显式 hover 开关 |
| 弹窗 / 菜单 | 外点、重复点击与入口按钮状态一致 | Escape 按各类弹窗契约关闭 | 不因焦点丢失残留按下态 | 清理搜索、鼠标捕获和临时状态，避免点击重放重开 |

除非接口明确为“草稿+确认”，不要擅自让 Escape 撤销已经立即生效的多选操作。对受控值、程序赋值和用户实际变更，信号是否发出、发几次、是否触发校验要明确记录。

在有默认按钮的对话框内，已处理回车的输入框和辅助操作应消费该次按键。一次操作只能产生一个意图。次级文字按钮应保留键盘焦点提示，避免因自动接管默认按钮而呈现持续高亮。确认清空等批量操作须说明作用范围和数量，默认聚焦取消，待确认的数据变化时撤销本次确认。消息中心用底部确认区替换操作栏，按内容定高，保留消息列表和当前阅读位置。撤销时焦点回到原入口。

折叠内容位于滚动区时，应在下一次绘制前按视口宽度计算所需高度。检查快速连续展开、收起时每一帧的标题和相邻行位置，允许滚动范围收缩时的必要位置修正。

### 五、文本、错误与对话框结果

已有内容刷新失败时保留数据和用户操作位置，用 [MessageBanner](widgets.md#行内消息) 提供恢复入口。首次加载、空数据、无匹配和失败可使用 [ResultState](widgets.md#结果状态)。[ValidationSummary](widgets.md#多字段错误摘要) 汇总多字段错误，仅在用户选择错误后移动焦点。单字段即时反馈保留原输入区位置。

- 调用方传入的普通字符串默认按纯文本展示；只有显式承诺富文本的接口才解释 HTML。
- 输入标签支持换行和 buddy，并给编辑器可访问名称。纯图标入口有名称和 tooltip；全文不会因视觉省略而丢失。
- 错误说明关联实际输入字段，焦点与辅助描述一致。有效重试清除可见错误及辅助描述，禁用色不用于承载仍需阅读的错误说明。
- 取消、确认空值、确认原值是不同操作。输入对话框通过 `bool* accepted` 重载表达接受状态；旧重载继续保留原返回约定。
- DialogUtils 提供便捷交互，FramelessDialog 供调用方接入自定义校验。确认/取消按钮文字和顺序沿用组件/平台约定，初始布局与位置在可见前确定。
- 文件和颜色选择器只提供选择结果；认证组件只发请求。具体处理成功与否由调用方决定。

### 六、数据视图与图形组件

模型的源索引、代理索引与持久索引不混用；选择、勾选、排序与固定位置分别表达。分页保留当前页和边界禁用状态，完整输入页码后提交，不逐字符跳页。

图形组件声明输入单位、有效范围、排序、缺样、容量及失败行为；领域组件可验证数学不变量，但不自行选定真实采样率、数据内容或存储策略。无效值、过期与零值分别展示，显示抽样不改变原始测量值。图表保存有界展示缓存，耗时 DSP/I/O 不进入 paintEvent。

主题更新不清空图形数据，不覆盖明确指定的业务颜色。滚动区域中完全不可见的图表可合并排队重绘，重新可见时须补齐最新画面。不得丢弃原始帧、改变缺样语义或延迟同步导出。坐标、命中、选区与实际绘图范围一致。组件的详细容量仍以公开头文件与[图表使用说明](charts.md#图表通用交互)为准。

### 七、窗口、兼容与交付

Windows 原生坐标和 Qt 逻辑坐标分别处理，最大化与弹窗以目标显示器工作区为准。真实分辨率变化、混合 DPI、多屏热插拔、系统拖动及输入法/读屏软件需要目标桌面验收；offscreen 截图不能替代。

源代码最低 Qt 5.11，不表示 Qt 5.15 编译的共享库可以加载到 Qt 5.11。安装包传播实际构建 Qt 要求和 `cxx_std_14`；消费工程已预加载不兼容 Qt 时明确拒绝。公共工厂函数不仅要在源码编译，还应从安装后的公开头文件链接和调用。

库可以不构建/安装 demo。[独立库测试](integration.md#独立库测试)覆盖库行为，[示例自检](integration.md#可选自检)额外覆盖页面接线。源码包、头文件、资源、许可证和文档保持可追溯；不强制引入额外业务后端或公开发行流程。

### 八、组件验收与检查落点

新增或修改组件至少核对：默认构造 → 配置 → 显示 → 用户输入 → 程序更新 → 主题/尺寸变化 → 隐藏/重复打开 → 销毁。按受影响行为选择测试，不要求每次重跑无关检查。

| 检查面 | 本项目入口 |
|---|---|
| 默认动作与焦点恢复 | `textActionKeyboardAndPointer`、`notificationConfirmationOwnsEnterInsideDialog`、`notificationInlineClearPreservesSelectionAndGuardsModel` |
| 忙碌、禁用、清错与销毁 | `validationSummaryFollowsLiveFields`、`resultStateSignalsAndAnimation`、`resultClearRestoresCheckedAndPinnedRows` |
| 语言与布局 | `installedEnglishCatalog`、`aboutExpansionNeverPaintsCompressedRows`。检查 16/24 px 字体、长英文、RTL、主题、0/1/2/1000 计数及运行时切换，保留自定义文案、选区和焦点 |
| 选择和弹层契约 | `multiSelectKeepsDataWhenSelectAllVisibilityChanges`、`multiSelectMouseKeyboardAndLimit`、`multiSelectSearchModeRestoresAfterClose` |
| 输入结果、文本与键盘 | `libraryInputDialogsReportAcceptedAndPreserveCancellation`、`libraryInputDialogBuddyMovesFocus`、`libraryLoginFieldErrorsClearOnRetry` |
| 对外链接和生命周期 | `publicColorPickerFactoryUpdatesBorrowedOutputAndRespectsOwnership`、`toggleSwitchOwnsAnimationAndCentersInAllocatedSpace`；另以安装树构建消费端 |
| 主题、禁用、焦点和比例 | `automaticScaleAndPreferences`、`dashboardZoomAndStretch` 及 NativeStyle/标题栏/控件测试；dark/light/sg-blue，窄/宽布局及 1/1.25/1.5/2 倍渲染 |
| 高分屏与窗口尺寸 | [高分屏布局回归](integration.md#高分屏布局回归)覆盖 2K 和 4K 下页面切换、长文本列、仪表高度以及手动放大后的可用区域 |
| 兼容与平台 | 实际 Qt 5.11 和常用 Qt5 构建；Windows/Linux 目标桌面人工验收 |

## 主题与资源

### 主题入口

在 QApplication 创建之后、业务控件创建之前初始化：

```cpp
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/ThemeTokens.h>

basewidgets::StyleManagerAdapter::initialize();
auto* manager = basewidgets::StyleManagerAdapter::instance();
if (manager->setCurrentTheme("light")) manager->updateTheme();

// widget 为应用提供的自绘控件。
basewidgets::ThemeTokens::instance()->bind(widget, [widget] { widget->update(); });
```

`ThemeTokens::bind(context, callback)` 立即执行一次无参回调，在色板更新时再次执行。连接随 `context` 销毁而断开。适合重新取色、加载图标或请求重绘。重复调用会增加订阅，通常只在初始化时绑定一次。

默认使用库内嵌 `:/styles`，与工作目录无关；不会自动加载可执行文件旁的 RCC。管理器由 QApplication 持有，主题是应用级的。使用 `updateTheme/themeChanged`；旧 `updateStylesheet/stylesheetChanged` 仅作兼容，`styleSheet()` 不提供 QSS。不要通过 setStyleSheet 注入局部样式。

内置 `dark`、`light`、`ocean`、`sg-blue` 四套配色：炭灰、浅灰、深海蓝灰与数据管理蓝。默认项由 `assets/styles/themes/themes.json` 的 `default_theme` 决定，demo 可用 `--theme sg-blue` 选择。配色不控制布局；居中标题使用[标题栏接口](desktop.md#窗口与标题栏)。

### 应用界面缩放

工作区和组件目录示例默认开启**自动适配**。将窗口拖到另一台显示器时，界面跟随目标屏幕。工作区可从菜单栏打开「界面缩放」，组件目录可从标题栏打开。自动项显示当前额外缩放比例。

- 选择 90%、100%、110%、125%、150%、175% 或 200% 后，当前屏幕上的窗口共用这个手动比例。示例会记住选择，下次启动时恢复。选择 100% 会锁定原始逻辑尺寸。
- 选择「自动适配」或「恢复当前屏幕默认设置」会清除当前屏幕的手动记录，其他屏幕不受影响。
- `--verify`、`--smoke-test` 和 `--check-layout` 不读写示例的缩放偏好。

#### 自动比例

创建 QApplication 前调用 `StyleManagerAdapter::EnableHighDpi()`。Qt 已将系统缩放计入 `QScreen::size()`。框架用逻辑屏幕的长边除以 2560、短边除以 1440，取较小值并限制在 1.0 到 2.0 之间。竖屏使用相同规则，单纯增加宽度不会放大正文。窗口大小不参与计算。

| 屏幕像素 | 系统缩放 | Qt 逻辑尺寸示例 | 自动额外比例 |
|---|---:|---|---:|
| 1920 × 1080 | 100% | 1920 × 1080 | 100% |
| 2560 × 1440 | 100% | 2560 × 1440 | 100% |
| 3840 × 2160 | 100% | 3840 × 2160 | 150% |
| 3840 × 2160 | 125% | 3072 × 1728 | 120% |
| 3840 × 2160 | 150% | 2560 × 1440 | 100% |
| 3840 × 2160 | 200% | 1920 × 1080 | 100% |

例如 4K 屏幕的系统缩放已是 150% 时，自动模式保留系统提供的尺寸。如果正文仍偏小，可在这台屏幕上选择 125%。实际比例以 Qt 返回的逻辑尺寸为准。

#### 应用接入

在 GUI 线程设置好组织名、应用名和基准字体，再初始化主题。库默认只在内存中保存覆盖值。需要跨启动记忆时，应用可提供独立的 QSettings 对象。

```cpp
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Core/UiLayout.h>
#include <QSettings>

// 在创建主窗口前加载各屏的偏好，初始窗口尺寸也会使用该比例。
auto* scale = basewidgets::UiScaleManager::instance();
scale->setSettings(new QSettings(&app));
// 创建页面后，绑定需要固定设计宽度的侧栏。
basewidgets::UiLayout::bindFixedWidth(sidebar, 152);
```

- `scaleFactor(widget)` 和 `isAutoScaleEnabled(widget)` 查询所在屏幕。省略控件时使用操作系统主屏。`UiScaleManager::screenFor(widget)` 优先使用窗口句柄所在屏。尚无句柄时，已显式定位的窗口按位置找屏，其余窗口跟随父窗口或回退到主屏。显示和跨屏后在事件循环中刷新。
- `setScaleFactor(1.25, widget)` 设置手动比例，接受 0.9 到 2.0 的有限值，非法值返回 false 并保持原状。`setAutoScaleEnabled(false, widget)` 锁定当前比例。`resetScale(widget)` 和 `setAutoScaleEnabled(true, widget)` 恢复自动。
- 管理器由 QApplication 持有，借用设置对象。`setSettings()` 会替换内存偏好并加载 `UiScale/screens/<屏幕键>`，传入 nullptr 切回空的内存偏好。设置对象销毁后保留内存值。屏幕键规则见[多屏工作区](desktop.md#多屏工作区)。
- `scaleFactorChanged(qreal)` 仅在系统主屏比例变化后发出。`metricsChanged()` 通知界面重新查询所在屏幕，也可能在比例相同时发出。`bind(context, callback)` 立即执行无参回调并订阅后者，context 销毁时断开。回调应使用原始设计值，避免累计误差。
- `UiMetrics::dp(widget, value)` 换算间距，`size(widget, w, h)` 换算尺寸，`sp(widget, pixels)` 换算像素字号，最小为 1。无需再乘 DPR。`margins(widget, QMargins)` 一次换算四边。继承字体和 NativeStyle 度量自动更新。自绘坐标和显式字号可在 `bind` 回调中按设计值更新。

#### 设计尺寸绑定

优先让布局按字体和内容确定自然高度。图表最小高度、图标固定尺寸和自定义留白等显式约束使用 `UiLayout`，在 GUI 线程设置一次。它只管理主动绑定的尺寸，不会改写 QSS 或接管外部控件的样式。

```cpp
#include <basewidgets/Core/UiLayout.h>
using basewidgets::UiLayout;

// layout 是页面布局，plot 和 gauge 是页面内的图表及仪表。
UiLayout::bindMargins(layout, 16, 12, 16, 16);
UiLayout::bindSpacing(layout, 10);
UiLayout::bindMinimumSize(plot, 240, 290);
UiLayout::bindHeightRange(gauge, 280, 340);
```

| 用途 | 接口 |
|---|---|
| 最小宽、高或两者 | `bindMinimumWidth`、`bindMinimumHeight`、`bindMinimumSize` |
| 最小到最大范围 | `bindWidthRange`、`bindHeightRange` |
| 固定宽、高或两者 | `bindFixedWidth`、`bindFixedHeight`、`bindFixedSize` |
| 布局留白 | `bindSpacing` 和 `bindMargins`，边距可传统一值或左、上、右、下四个值 |

所有参数均为 100% 设计值。应用缩放为 150% 时，290 变为 435，回到 100% 时重新得到 290。布局按其所在窗口换算，建议先把子布局加入页面。重复绑定同一方向会替换旧规则，改为仅绑定最小值时恢复原先的最大值。负数和倒置区间会被忽略。`UiLayout::unbind(target)` 停止该对象的尺寸绑定并保留当前值，目标销毁时自动清理。要改回手动设置，可先解除绑定再调用对应 setter。

换列和折叠按[容器实际宽度](widgets.md#响应式网格与断点)判断。已换算过的尺寸、字体度量和屏幕工作区坐标均直接使用，不再乘缩放比例或 DPR。

### 控件密度与字体

默认初始化沿用 `Normal`。如需紧凑或宽松布局，在创建 QApplication 后、初始化主题和创建控件前选择一次密度。QApplication 接管样式对象，之后切换配色会保留密度。

```cpp
#include <QApplication>
#include <basewidgets/Core/NativeStyle.h>
#include <basewidgets/Core/StyleManagerAdapter.h>

using namespace basewidgets;
QApplication::setStyle(new NativeStyle(StyleMetrics::Density::Compact));
StyleManagerAdapter::initialize();
```

| Density | 默认布局间距 | 输入、按钮最小高度 | 表格默认行高 |
|---|---|---|---|
| Compact | 6 | 字体高度 + 8 | 字体高度 + 4 |
| Normal | 8 | 字体高度 + 12 | 字体高度 + 8 |
| Comfortable | 10 | 字体高度 + 16 | 字体高度 + 12 |

以上为逻辑像素基准，Qt 基础样式和控件自身的最小尺寸仍可要求更大的空间。显式布局间距、指定行高与组件专用尺寸仍由调用方或组件控制。`NativeStyle::metrics()` 返回当前度量，可使用 `gap()`、`inset()`、`controlHeight(fontMetrics)`。

`StyleMetrics::font(base, role)` 保留字体族及像素或点数单位。`TextRole` 包括展示标题 Display、页面标题 Heading、分组标题 SectionTitle、正文 Body 和辅助说明 Caption。分组标题和横向表头使用 SectionTitle。`StyleMetrics::rowHeight(widget, fontMetrics, minimum, padding)` 取缩放后的设计下限与实际字体高度加缩放后总留白中的较大值。字体度量应取自目标控件。

### 明暗配色与文字层级

自绘表面从 `bg0/bg1/bg2/bgCtrl` 取色；正文、辅助、占位和禁用文字分别使用 `textPrimary/textSecondary/textPlaceholder/textDisabled`。选区用 `QPalette::Highlight` 和 `HighlightedText` 配对，实心按钮用 `BrightText` 与按钮底色配对。

成功、警告和危险色保留独立业务语义。主按钮色与用于曲线/链接的强调色可以不同；不要直接把亮强调色铺成大面积按钮。NativeStyle 会校正实心按钮的文字对比度，再派生 hover/pressed 状态。详细交互见[基础控件](widgets.md#控件与布局)。

### 资源目录

下列路径均相对 `assets/styles/themes/`。

| 路径 | 内容 |
|---|---|
| `themes.json` | 默认主题、样式元信息及 SVG 替色规则 |
| `themes/*.xml` | 配色，文件名即主题 ID |
| `resources/` | 构建期主题/状态 SVG 模板 |
| `common/icons/commands/` | 文件、导出、录音、监控、测向、主题和布局命令图标 |
| `common/icons/titlebar/` | 铃铛、设置、搜索、更多和用户图标 |
| `common/login/` | 登录弹框的明暗背景 |
| `logo/logo.svg` | 应用和主题共用的声学波形标识 |

库不再内嵌字体；应用通过 `QFontDatabase` 或自身资源提供字体。修改源文件后重建 BaseWidgets，生成物只放构建目录：`generated/themes_resource.cpp` 与 `generated/assets/themes.rcc`。构建与交叉编译见[安装指南](integration.md#自动资源构建)。

修改默认颜色时，同时更新 `src/Core/ThemeTokens.cpp` 的回退值与示例配色检查。原始素材出处见[第三方声明](THIRD_PARTY_NOTICES.md)。

### 新增配色模式：只改配置

1. 复制一份完整 `assets/styles`，保留 JSON、SVG 及许可证；在 `assets/styles/themes/themes/` 下复制 XML 为 `<id>.xml` 并修改颜色。
2. `<resources dark="1">` 使用暗色回退；`dark="0"` 或省略使用亮色回退。明暗类型不由文件名决定。
3. 文件名即主题 ID，不用维护 C++ 主题枚举。需要改变启动默认值时修改 `assets/styles/themes/themes.json` 的 `default_theme`。
4. 内嵌方式重建库；外部目录方式重新加载主题或重启，运行中新加文件需重新调用 `setCurrentStyle()` 枚举。当前不监听文件变化。

```cpp
// 在创建控件前任选一种初始化入口。
basewidgets::StyleManagerAdapter::initialize("/path/to/styles", "themes", "ocean");
// 或加载构建出的外部资源包：
// basewidgets::StyleManagerAdapter::initialize("/path/to/themes.rcc", "themes", "light");
```

```bash
./build/bin/widgets_demo --styles-dir /path/to/styles --theme ocean
```

XML 推荐使用不透明 `#RRGGBB`。语法错误、无效颜色、重复键或文件缺失会使 `setCurrentTheme()` 返回 false，保留原主题；错误说明从 `errorString()` 读取。未知但合法的颜色键允许业务读取。

#### 可配置角色与回退

| XML 键 | 用途 | 缺项回退 |
|---|---|---|
| `pageBackgroundColor` / `overlayBackgroundColor` | 页面 / 输入及弹出层 | 对应明暗主题默认值 |
| `titleBarBackgroundColor` | 主窗口、子屏及弹窗标题栏底色 | 当前 `pageBackgroundColor` 对应的页面色 |
| `titleBarGradientEndColor` / `titleBarAccentColor` | 标题水平渐变终点 / 科技装饰线 | 标题栏底色 / 当前强调色 |
| `baseFillColor` / `darkerFillColor` | 交替表面 / 普通控件底色 | 对应明暗主题默认值 |
| `darkFillColor` | 悬停底色 | 对应明暗主题默认值 |
| `darkerBorderColor` / `lightBorderColor` | 控件边框 / 分组及分隔边线 | 对应明暗主题默认值 |
| `primaryTextColor` / `regularTextColor` | 正文 / 辅助文字 | 对应明暗主题默认值 |
| `placeholderTextColor` / `disabledTextColor` | 占位 / 禁用文字 | 对应明暗主题默认值 |
| `primaryColor` | 强调色、链接 | 对应明暗主题默认值 |
| `danger` / `warning` / `success` | 业务状态色 | XML 优先，再读取 JSON variables，最后内置值 |
| `selectionColor` | 选区、选中行与指示器填充 | 当前 `primaryColor` |
| `selectionTextColor` | 选中内容的前景色 | 按选中底色选择深/浅文字 |
| `primaryButtonColor` / `dangerButtonColor` | 实心主按钮 / 危险按钮底色 | 当前 `primaryColor` / `danger` |
| `buttonTextColor` | 实心按钮文字及箭头 | `#F1F4F8` |
| `pressedFillColor` | 普通控件按下底色 | 对应明暗主题默认值 |
| `switchKnobColor` | 开关圆点 | 当前 `buttonTextColor` |
| `plotCursorColor` | 波形 A/B 和测向游标 | 当前 `warning` |
| `seriesColor1` 至 `seriesColor6` | 曲线/容量分段默认色，可从 `seriesColor7` 连续追加，遇缺失或无效值停止，按实际长度循环 | 前三色继承主色/警告/成功，后三色采用明暗默认值 |

NativeStyle 实际颜色来自 ThemeTokens 对 XML 键的映射，旧 JSON `palette` 段仅作兼容。显式设置 `selectionTextColor` 时需保证选区可读；主题配置不控制布局、字体大小或圆角。

默认图表序列色跟随主题；业务传入有效 QColor 的曲线/波束/容量段保留颜色。`StyledPlot::setSeriesColor(graph, paletteIndex)` 可恢复主题跟随，数据、线型和视口不因换色重置。热力图色图、测量门限、姿态仪天地色和颜色选择器色盘表示数据，不随应用主题重映射。

### 图标与高 DPI

标题设置、铃铛、搜索和用户图标位于 `common/icons/titlebar/`，使用 24×24 SVG 网格；占位色 `#03b8e5` 在主题加载时替换。业务头像由调用方传原始 QPixmap，无照片时绘制姓名首字形。

- 标题动作和头像槽为 20px，头像圆形占 90%；工具栏命令图标为 18px，应用 Logo 为 20px。点击区域与图形大小分别控制。
- 使用逻辑像素，QIcon 在最终目标绘制，不先乘 DPR 栅格化再重复缩放；非正方形图片保留比例。
- 禁用图标弱化，焦点/命中与实际布局一致。头像素材应有足够分辨率。
- 资源源码随库构建嵌入；第三方素材的许可证应保留。删除资源前检查动态路径和外部 API 引用。
- 标题栏图标为 BaseWidgets 原创 SVG，不依赖图标字体或位图。常用描边宽度为 1.6–1.7，铃铛和设置使用 1.6，设置图标内部不再叠加缩放。纯图标按钮在 100% 下宽 36px。
