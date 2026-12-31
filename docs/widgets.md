# 基础控件、对话框与交互反馈

[返回项目首页](../README.md)

| 章节 | 快速定位 |
|---|---|
| [控件与布局](#控件与布局) | [按钮](#按钮与选择状态) · [文字按钮](#文字操作按钮) · [日期](#日期范围与输入) · [表单字段](#表单字段-formfield) · [搜索下拉](#可搜索下拉-searchablecombobox) · [范围滑块](#双端范围滑块-rangeslider) · [多选](#多选下拉框) |
| 界面布局 | [输入与分组](#输入与分组留白) · [视图](#视图与布局) · [响应式网格与断点](#响应式网格与断点) · [大字体与混排](#大字体与混排文字) · [标准对话框](#标准对话框入口) · [自建弹窗](#自建弹窗) |
| [交互与反馈](#交互与反馈) | [状态徽标](#状态徽标-statusbadge) · [延迟搜索](#延迟搜索-searchedit) · [复制](#一键复制-copyfield) · [折叠分组](#折叠分组-collapsiblesection) · [分段切换](#分段切换) · [筛选标签](#筛选标签) |
| 消息与校验 | [行内消息](#行内消息) · [浮层提示](#浮层提示-toast) · [空状态](#空状态) · [结果状态](#结果状态) · [多字段错误摘要](#多字段错误摘要) · [消息中心](desktop.md#消息中心与关于页) |
| 登录与状态 | [嵌入式登录](#登录与状态栏) · [登录弹框](#登录弹框-logindialog) · [状态栏](#状态栏-statusbar) |

## 控件与布局

公开接口位于 `interface/basewidgets/Inputs`、`Containers`、`Views`、`Dialogs`。基础包装保留 Qt 控件的信号、编辑、键盘和模型/委托接口；绘制交给应用级 NativeStyle。

### 按钮与选择状态

```cpp
#include <basewidgets/Inputs/PushButton.h>
using namespace basewidgets;

auto* save = new PushButton("保存", parent);
save->setAppearance(ButtonAppearance::Primary);
auto* cancel = new PushButton("取消", parent); // 默认 Neutral，无常驻描边
auto* help = new PushButton("说明", parent);
help->setAppearance(ButtonAppearance::Subtle);
auto* toggle = new PushButton("固定面板", parent);
toggle->setCheckable(true);
```

每个操作区通常选择一个主要动作。Primary 为实色强调，Subtle 用于轻操作，Outline 显式常驻描边，Danger 表示危险操作；Danger 本身不执行确认或删除。checked 与视觉优先级分别表达，键盘焦点保留。主要/危险按钮和弹窗确定按钮在悬停时改变底色并显示轻边框，按下进一步加深，移出恢复；禁用时不产生悬停反馈。

下图依次为默认、悬停、按下；上行为主要按钮，下行为弹窗确定。

![按钮状态](images/button-states.png)

CheckBox 支持三态；RadioButton 保留 Qt 排他逻辑。ToggleSwitch 使用 toggled 驱动由控件持有的动画，键盘和程序设置均生效。默认固定尺寸策略，分配更大区域时居中、较小区域时缩入边界；整个控件区域可点击。颜色 setter 立即请求重绘，覆盖在下一次主题切换/`updateColors()` 时恢复。BusyIndicator 隐藏时停止内部动画计时，显式颜色不会被主题切换覆盖。

ToolButton 保留 InstantPopup、DelayedPopup 和 MenuButtonPopup；文字按钮预留菜单箭头，分离按钮共用绘制/命中几何。标题栏的紧凑纯图标菜单入口有专门绘制，见[标题栏](desktop.md#窗口与标题栏)。

### 文字操作按钮

```cpp
#include <basewidgets/Inputs/TextActionButton.h>

auto* details = new basewidgets::TextActionButton("查看详情(&D)", parent);
QObject::connect(details, &QPushButton::clicked, parent, [] { /* 打开详情 */ });
```

也可先传 `parent` 构造再 `setText()`。沿用 `PushButton` 的 `clicked(bool)`，默认不可勾选、不会接管对话框默认操作。鼠标、助记键、Space 和 Enter 都可激活。按住 Enter 不重复触发。长文字单行省略，未自定义提示时悬停显示全文。字面 `&` 写成 `&&`。跳转、复制和打开外链由调用方处理。

### 日期范围与输入

DateRangePicker 默认“今天”，可选择时间和时区。`setRange` 无效输入保持原值，反序规范为 start≤end，批量更新只发一次 rangeChanged。开启时间后，`setRange()` 保留两个绝对时刻，夏令时回拨时重复的当地时间也保留各自的 UTC 偏移。手动切换时区保留显示的当地时间。若手动输入或时区切换产生不存在、无法区分的当地时间或无序范围，控件恢复上次有效范围并提示，不发 `rangeChanged`。日期、时间、预设和时区按视觉顺序访问；翻译切换保留当前范围和预设。`includeTime=false` 返回午夜时间，不代表自动覆盖一整天的结束边界。

LineEdit、TextEdit、PlainTextEdit、ComboBox、SpinBox 等沿用 Qt 输入/编辑行为；不要再为局部控件注入 QSS。

### 表单字段 FormField

把标签、必填标记、帮助文本和字段级错误组合成一个可复用单元。控件只展示状态，不执行校验；业务在校验失败时调用 `setError()`，通过时调用 `clearError()`。

```cpp
#include <basewidgets/Inputs/FormField.h>

auto* token = new basewidgets::LineEdit(parent);
auto* field = new basewidgets::FormField("访问令牌", token, parent);
field->setRequired(true);
field->setHelpText("至少 12 位字符，仅保存在本机配置。");
// 校验由调用方完成：
if (token->text().size() < 12) field->setError("访问令牌至少需要 12 个字符。");
else field->clearError();
```

- 错误文本优先于帮助文本显示，使用危险色；`clearError()` 后恢复原帮助文本。重复设置相同错误不重复发 `errorChanged`。
- 容器接管字段控件：`setField()` 会隐藏并 `deleteLater()` 旧字段；传入 `nullptr` 表示暂无字段。不要在外部再次删除字段。
- 标签、帮助和错误采用纯文本，优先按单词换行，过长的路径和标识符可在词内折行。帮助与错误可选择复制，复制内容保留原文。标签自动成为输入控件的 buddy，按助记符规则生成字段名称（`&&` 表示字面 `&`）；清空标签时清除自动生成的 `accessibleName`，保留调用方设置的名称。错误同时写入 `accessibleDescription`，清除后恢复原描述。
- `setLabelVisible(false)` 只隐藏标签行，不影响字段和错误；`setRequired()` 只显示标记，不阻止提交。
- 已禁用时标签、必填标记和提示使用禁用色。主题切换后自动更新颜色。

### 可搜索下拉 SearchableComboBox

单选场景的类型过滤下拉，继承 `ComboBox`/`QComboBox`，模型、`currentIndex`、`currentData` 和弹出列表接口保持不变。候选过滤只影响弹层，不修改模型。

```cpp
#include <basewidgets/Inputs/SearchableComboBox.h>

auto* station = new basewidgets::SearchableComboBox(parent);
station->addItems({"测站 1", "测站 2", "测站 3"});
station->setPlaceholderText("输入关键字筛选");
station->setFilterMode(basewidgets::SearchableComboBox::FilterMode::Contains); // 默认
connect(station, &basewidgets::SearchableComboBox::inputRejected,
        parent, [](const QString& text) { /* 提示“没有匹配项”或记录原始输入。 */ });
```

- 默认“包含”过滤、不区分大小写；`setFilterMode(StartsWith)` 和 `setCaseSensitive(true)` 可调整。只影响候选弹层，不改变项目顺序或数据。
- 点击候选或 Enter 确认高亮候选时按模型索引提交，重名项的 `currentData` 不混淆；没有高亮候选时，Enter 先保留精确匹配的当前项，再按唯一精确匹配、唯一前缀匹配顺序提交；歧义需明确选择候选。用户提交跳过禁用或不可选项，默认不向模型插入新文字；Esc 恢复最后一次提交的选项。
- 只有真正离开控件时才处理失焦：点击下拉箭头、候选弹层或切回编辑框不会把正在输入的文字提前恢复。焦点进入弹层时沿用用户随后点选的结果。
- Tab、Shift+Tab 或点击其他输入框离开时，按与回车相同的规则检查手动输入。严格模式（默认）下，禁用项、不可选项、未消歧的重名或无匹配输入会恢复原选项并发 `inputRejected`，不改变 `currentData`；`setRestoreOnInvalidInput(false)` 保留输入，此时 `inputMatchesSelection()` 为 `false`，由业务自行处理。
- `setEditable(false→true)` 会重建编辑框；组件会重新挂接事件过滤和候选模型，不需要重新创建控件。
- 组件始终以可编辑形式使用；`setClearButtonVisible()` 控制编辑框清除按钮，`setPlaceholderText()` 在 Qt 5.11 上同样可用。
- 弹出候选使用 `ListView`，随主题更新；模型由调用方持有，`setModel()` / `setModelColumn()` 同步候选绑定，进入焦点或打开列表时也会重新检查绑定。

### 双端范围滑块 RangeSlider

一个控件同时给出区间下限和上限，适合时间窗、频段和阈值区间。数值为整数、含边界，不访问业务数据。

```cpp
#include <basewidgets/Inputs/RangeSlider.h>

auto* window = new basewidgets::RangeSlider(Qt::Horizontal, parent);
window->setRange(0, 240);
window->setValues(30, 180);   // 反序输入自动规范为 lower<=upper
window->setSingleStep(5);
window->setPageStep(30);      // 默认 10
connect(window, &basewidgets::RangeSlider::rangeChanged, parent,
        [](int lower, int upper) { /* 更新读数，不在这里发起重查询。 */ });
connect(window, &basewidgets::RangeSlider::sliderReleased, parent,
        [window] { /* 拖动结束后提交一次查询。 */ });
```

- 鼠标拖动最近的一端；点击轨道时最近端跳到点击位置。两端重合时按拖动方向展开区间；两端不会交叉，超出范围的值夹取到边界。
- Tab 从下限进入，再访问上限，随后移出控件；Shift+Tab 顺序相反，空格切换活动端。方向键移动活动端，Home/End 到两端，PageUp/PageDown 按页面步进；焦点环标记活动端，`sliderReleased` 在拖动结束或调整数值的按键松开时发送。
- 滚轮只在控件有焦点时改变区间，未获得焦点时交给外层滚动区域，避免页面滚动时误改数值。
- 隐藏、失去鼠标抓取、停用窗口或禁用会结束鼠标拖动，保留已更新的区间；中断时不发 `sliderReleased`。
- 运行时范围变化会夹取现有值；`setMaximum(v)` 低于最小值时把最小值拉到 `v`，`setMinimum(v)` 高于最大值时把最大值拉到 `v`；`setRange(min,max)` 反序时按 `min` 拉齐。方向、RTL、禁用和键盘焦点均由控件绘制，跟随主题。
- 上下限各自变化时发 `lowerValueChanged`/`upperValueChanged`；`rangeChanged` 每次变化只发一次。

### 输入与分组留白

NativeStyle 为有边框且未设置文字边距的单行输入框增加水平留白。已设置非零 `textMargins` 的输入框沿用自身边距。下拉框和数值框会为编辑区留白同步增加推荐宽度。带标题的非扁平 GroupBox 将标题放在边框内，勾选区和标题点击区域随布局方向移动。

### 多选下拉框

`MultiSelectComboBox` 是可聚焦的摘要按钮，独立弹层持有搜索编辑器和勾选列表。选项使用唯一文本标识，`setOptions` 合并重复文本、替换选项并清除选择；`setShowSelectAll` 只增删批量入口，保留已有选项数据。内部 model/view/lineEdit 是控件持有的借用对象，不能替换；`lineEdit()` 现在专用于搜索。`text()` 返回摘要，tooltip 和无障碍描述保留所选全文，`selectedOptions()` 返回实际值。

点击整个入口、Space 或 Alt+↓ 展开；开启搜索时输入字符直接查询。点击选项或列表 Space 即时切换，Enter、Escape、外点关闭并清除查询，保留即时选择。Tab 离开弹层；收起时方向键和滚轮不改变选项。`setSelectedOptions` 恢复匹配项（含禁用项），实际变化时发一次 `selectionChanged`。选项替换导致选择变化时也发信号。

`setMaxSelection(0)` 表示不限，已恢复的禁用项计入上限，降低上限不会丢失已选值。只有能一次勾齐全部可选项时才允许全选，取消可选项勾选独立可用；查询时隐藏批量入口。逐项新增超过名额时发一次 `selectionLimitReached`。`setJoinSelectedText(false)` 显示数量，默认显示首项及其余数量。

### 视图与布局

- TableView/ListView/TreeView 保留 Qt model/view 接口；需要表格筛选、分页和勾选时使用 [AdvancedTable](data.md#高级表格)。树形聚合使用 TreeTable。
- `Containers/FilterBar.h` 将标签、输入框和操作组按可用宽度排成最多四列。用 `addField(title, editor)` 依次加入输入控件，再通过 `actions()->addWidget(button)` 放入查询、重置等按钮。布局接管子控件，返回的布局指针由筛选栏持有。查询条件、日期校验和重置值由调用方决定。
- `Inputs/DashboardActionButton.h` 中的 `DashboardActionButton` 提供与大标题左侧命令相同的切角按钮。用 `setText` 或 `setDefaultAction` 指定文字和操作，带图标或菜单时使用标准工具按钮布局。
- `Inputs/DashboardNavButton.h` 中的 `DashboardNavButton` 可单独摆放，和分组侧栏共用绘制逻辑。默认 `Kind::Entry` 为普通选项，`Kind::Child` 为缩进选项，两者点击后切换选中状态，多个互斥项可放入同一个 `QButtonGroup`。使用 `setText`、`setIcon` 和 `setChecked` 设置内容及高亮。分组标题 `Kind::Group` 点击后只改变展开状态，调用方可以独立设置标题高亮。`setExpanded` 仅在值改变时发出 `expandedChanged(bool)`，不自动创建子项。
- 同一头文件的 `DashboardSidebarHandle` 提供双箭头收放按钮，默认展开，`isChecked()` 为真表示收起。用 `toggled(bool)` 控制外部面板显隐，把手需放在被隐藏的面板之外。
- `Views/DashboardNavigation.h` 提供分组侧栏。按显示顺序用 `addEntry(title, id, icon)` 添加首页，用 `addSection(title, icon)` 开始一个折叠组，随后添加组内条目。使用唯一非负 ID，组标题也占列表行。单击或 Enter、Space 展开和收起分组，条目通过 `buttonActivated` 报告选择。`selectEntry(id)` 同步高亮及展开状态，不触发业务信号。调用 `setSidebarWidth(193)` 开启侧边收放按钮，宽度按设计像素缩放，低于 48 的输入无效。按钮可用鼠标或空格键操作。`setCollapsed(true)` 仅收起侧栏，不清除当前页和分组状态，`isCollapsed()` 可读回。
- `Views/TableCellFactory.h` 用于小型分页视图。在设置模型后为每个目标列调用一次 `TableCellFactory::install(view, column, create)`。工厂接收视图的 `QPersistentModelIndex`，返回新控件交由视图管理。该列使用专属委托隐藏原文字和图标。模型重置、排序、行增删和列数据变化在下一轮事件循环重建控件。回调在 GUI 线程执行，保持模型和列结构固定，避免在创建控件时修改模型。操作前用 `AdvancedTable::mapToSource` 逐级映射代理索引，跨页不要缓存行号。示例见 `examples/widgets_demo/pages/ManagementPages.cpp`。
- NavigationList 的 `buttonActivated(id, title, row)` 在单击或 Enter/Space 激活可用项时发送一次。方向键移动当前项以及 `setCurrentButton` 只定位，程序调整不发送激活信号。业务 ID 与行号分别使用，重复显式 ID/空标题被忽略。
- ElidedLabel 在绘制时省略长文本，text() 保留全文；tooltip 由调用方配置。
- TabWidget 的标签和页面内容框默认都不画鼠标 hover 强调。`setHoverEffectEnabled(true)` 只启用标签；`setContentHoverEffectEnabled(true)` 单独启用页面外框。选中和键盘焦点保持，内容里的输入框仍有正常反馈。
- GroupBox、Frame 等容器边框默认静态；需要鼠标强调时显式设置 `bwFrameHoverEnabled=true`，不把容器视为输入控件。

### 响应式网格与断点

`ResponsiveGridLayout` 依据容器可用宽度和可见子项的最小宽度自动换列，支持隐藏项、从右向左布局和 `heightForWidth()`。需要跟随[应用缩放](design.md#应用界面缩放)时，用设计尺寸构造网格。

```cpp
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/ResponsiveBreakpoint.h>
using namespace basewidgets;

// content 是尚未安装布局的内容容器，最多三列。
auto* grid = new ResponsiveGridLayout(content, {300, 8}, 3);
UiLayout::bindMargins(grid, 12);
grid->setStretchRows(true);
grid->addWidget(firstPanel);
grid->addWidget(secondPanel);

// 观察外层容器的内容区。首次主动应用状态，后续只在切换时收到通知。
auto* breakpoint = new ResponsiveBreakpoint(page, 900, 16);
auto adapt = [details](bool compact) { details->setVisible(!compact); };
adapt(breakpoint->isCompact());
QObject::connect(breakpoint, &ResponsiveBreakpoint::compactChanged, details, adapt);
```

- `{300, 8}` 表示设计列宽和间距。扣除外边距后，若子项没有更大的最小宽度，两列在 100% 时需要 608，150% 时需要 912 个逻辑像素。单列允许缩至子项实际最小宽度。仍放不下时可外包 `ScrollArea`。
- `setColumnWeights({56, 44})` 为双列面板指定宽度比例。权重必须全为正数且数量与最大列数一致，传空列表恢复等宽。未排满列或分配后达不到最小列宽时使用等宽布局。
- `setDesignMetrics(width, spacing)` 可更新设计值。原有整数构造方式 `ResponsiveGridLayout(content, 300, 3)` 继续使用逻辑像素，300 同时是最小列宽。`setMinimumColumnWidth(300)` 切回逻辑列宽，已有的间距绑定保持独立。若还要固定间距，先 `UiLayout::unbind(grid)` 再 `setSpacing()`，注意该操作同时解除边距绑定。
- `setStretchRows(true)` 将额外高度均分给可见行，默认关闭。`stretchRows()` 查询当前状态。`heightForWidth()` 保留自然排布高度，外层可通过 `addWidget(panel, 3)`、`addWidget(other, 2)` 分配空间。嵌套网格分别选择哪些行可以拉伸。
- `ResponsiveBreakpoint` 由容器持有。上例在内容区小于设计宽度 900 时进入紧凑状态，达到 916 时退出，两者之间保留原状态以减少反复切换。第三个参数默认 0。容器显示、调整大小、改变内容边距或应用缩放时重新判断。折叠什么内容、怎样保留用户选择由页面决定。

### 大字体与混排文字

登录对话框沿用 `QDialog` 的父级字体比例。调用方在显示前或运行中调用 `setFont()` 时，标题、输入框、选项和按钮会按同一比例重新计算；窗口按当前屏幕工作区限宽限高，空间紧张时收起品牌区、纵向排列选项并滚动表单，焦点变化时自动滚至对应控件。超宽按钮或选项名称可通过 tooltip 和辅助名称读取全文，文本和输入值不丢失。普通字符串始终按纯文本处理，`setLoginTitle()`、`setSubmitText()` 等 setter 不解释 HTML。

分页控件会按最大页码和每页选项的字体度量扩展编辑框与按钮。窗口变窄或字体变大时按实际可用空间减少页码、将入口分行；零页或一页隐藏翻页和跳转。`currentPage` 继续从 0 开始，显示给用户的页码从 1 开始。

消息对话框按正文所需高度布局，短提示的图标与正文在内容区垂直居中，长提示超过可用高度时滚动阅读；输入对话框的提示区同样按文字高度调整。

### 标准对话框入口

文件、颜色、字体和消息对话框的公共入口位于 `Dialogs/DialogUtils.h`。模态交互期间宿主可能销毁。此时按取消处理，文件和文本返回空，数值和颜色沿用原取消值，字体返回默认构造的 `QFont`，接受标志为假。调用方若要在返回后更新宿主，请先用 `QPointer` 检查其是否仍存在。

```cpp
#include <basewidgets/Dialogs/DialogUtils.h>

const QString file = basewidgets::DialogUtils::openFile(
    parent, "选择录音", QString(), "Wave (*.wav);;All files (*)");
if (!file.isEmpty()) {
    // 用文件路径加载业务数据。
}

// 先确定最终扩展名，再确认是否覆盖。只返回路径，写入由调用方负责。
const QString png = basewidgets::DialogUtils::saveFileWithSuffix(
    parent, "导出图像", QString(), "PNG (*.png)", "png");

const QColor color = basewidgets::DialogUtils::pickColor(parent);
// 取消会返回有效初始色或最近选择色；此接口不单独返回 accepted 状态。
// 用返回值更新颜色预览；需要区分取消时使用自建 FramelessDialog。

bool accepted = false;
const QFont font = basewidgets::DialogUtils::pickFont(parent, QFont(), &accepted);
```

`saveFileWithSuffix()` 的末项为不含点的非空字母或数字串。已有 `.PNG` 保留原样，`plot` 和 `plot.jpg` 分别变为 `plot.png` 和 `plot.jpg.png`。取消覆盖后仍可改名。取消选择、后缀无效或宿主被销毁时返回空串。原 `saveFile()` 继续沿用用户填写的扩展名。

取消约定：文件/目录/文本返回空值，多文件返回空列表；pickColor 返回有效初始色或最近选择色；pickFont 使用 bool* 区分，确认返回嵌入式字体选择器当前预览字体。原 inputInt/inputDouble 重载取消时返回输入默认值，原签名继续有效。需要区分“取消”“确认空值”“确认原值”时使用新增末尾 `bool* accepted` 的重载：

```cpp
bool accepted = false;
const QString value = basewidgets::DialogUtils::inputText(
    parent, "编辑名称", "名称(&N)", QString(), &accepted);
if (accepted) { /* 空字符串也是有效提交，应用自行校验。 */ }
const int count = basewidgets::DialogUtils::inputInt(
    parent, "数量", "数量(&C)", 10, 0, 100, 1, &accepted);
```

Escape、取消按钮、标题关闭均返回 `accepted=false`；标签按纯文本显示、自动换行，支持 buddy 和输入框辅助名称。输入框初始聚焦并选中初值，长输入提示和消息正文在独立区域滚动，即使连续字符串也能断行；确认和取消在固定操作区。需要业务校验后才关闭时，使用下方 FramelessDialog。

可嵌入颜色选择器使用公开 `Dialogs/ColorPicker.h` 的 `makeColorPickerBody(parent, initial, currentOut)`，返回 QWidget，父对象管理生命周期。`currentOut` 可为空；非空时先写入初始颜色，再随编辑实时更新，存储必须活到控件销毁以后。颜色可能以 RGB/HSV 形式返回，比较显示色时使用 `rgba()`/`toRgb()`；这是实时预览，不提供确认/取消，回滚由调用方负责。

HEX 输入接受 `#` 开头的有效十六进制颜色。无效草稿会显示提示，不能确认或添加到最近颜色。屏幕取色一次只允许一个会话，Esc、右键、隐藏或销毁控件都会停止取色并恢复光标。

最近颜色与颜色历史保留在进程内静态状态，不自动持久化到下一次启动。需要跨启动保存时由应用负责。

色板和色相条可用 Tab 切换焦点，获得焦点时不显示外框。圆环和滑块分别指示当前取色位置和色相。

色板只响应鼠标左键，也可以用方向键逐步调整饱和度和明度，Shift 加快步进，Home/End 调到饱和度边界，PageUp/PageDown 调到明度边界。色板四角覆盖完整取值范围。RGB 输入及色块布局随可用宽度换行，色块和通道有辅助名称。

地址栏的 Return 和小键盘 Enter 只导航，目录无效时就地提示。列表和网格共用选区，取消最后一项会清除由选区回填的名称。手动输入的文件名独立生效。过滤器限制列表内容，手动输入会校验路径，不强制匹配扩展名。固定格式导出可用 `saveFileWithSuffix()`。保存已存在的文件时要求确认覆盖，选择文件夹时可直接确认当前目录。同目录刷新时按路径恢复仍可选的条目、当前项与滚动位置，保存时保留手动输入的文件名；刷新期间切换目录、过滤或选择会使旧恢复请求失效。窗口按屏幕空间调整尺寸，窄屏隐藏侧栏和次要列，优先保留文件列表。路径选择只返回结果，不执行文件解析或保存。

![文件选择窗口](images/file-picker.png)

### 自建弹窗

FramelessDialog 提供内容区、简洁标题和可选按钮页脚。标准确认/取消默认纯文字；按钮排列和焦点保留 Qt 行为。表面采用浮层底色、外边框和页脚分隔线。

拖动标题文字或标题栏空白处只移动当前对话框，不会带动父窗口。模态通过 `FramelessDialog::Modality` 显式选择：

```cpp
// 非阻塞：只阻止父窗口，或完全不阻止主窗口。
dialog->showWithModality(basewidgets::FramelessDialog::Modality::WindowModal);
dialog->showWithModality(basewidgets::FramelessDialog::Modality::NonModal);
// 阻塞调用栈、应用模态；适合必须处理完才能继续的确认。
dialog->exec();
```

`setDialogModality()` 与 `showWithModality()` 对应 Qt 的 `setWindowModality()` + `show()`，不阻塞事件循环；`exec()` 始终是阻塞的应用模态。非模态对话框允许用户继续操作主窗口，但拖动对话框本身仍只移动对话框。模态对话框关闭前，父窗口（WindowModal）或整个应用（ApplicationModal）不接受输入。

`setResizeable(true)` 同时启用四边/四角缩放：边缘 5 逻辑像素内鼠标显示缩放光标，拖过边缘调整大小；Windows 通过 `WM_NCHITTEST` 交给系统处理，X11 在系统缩放不可用时自行调整几何，Wayland 交给合成器。对话框最小尺寸仍为构造时的默认值，业务可用 `setMinimumSize()` 覆盖。

```cpp
#include <basewidgets/Core/FramelessDialog.h>
#include <basewidgets/Inputs/Label.h>

auto* dialog = new basewidgets::FramelessDialog(parent);
dialog->setAttribute(Qt::WA_DeleteOnClose);
dialog->setTitle("录音详情");
dialog->setContentWidget(new basewidgets::Label("这里放业务详情"));
QObject::connect(dialog, &basewidgets::FramelessDialog::okButtonClicked,
                 dialog, &QDialog::accept);
QObject::connect(dialog, &basewidgets::FramelessDialog::cancelButtonClicked,
                 dialog, &QDialog::reject);
dialog->showWithModality(basewidgets::FramelessDialog::Modality::WindowModal);
```

OK/Cancel 信号允许应用先校验再 accept/reject；内容替换由容器负责隐藏并延迟删除旧内容。标题对齐/图标见[标题栏](desktop.md#窗口与标题栏)，父屏定位见[多屏工作区](desktop.md#普通窗口的位置保存与恢复)。

[示例页面索引](integration.md#页面入口)列出了输入、文本编辑、常用组件及对话框的源码位置。

`LineEdit::setStyleManager()` 保留旧兼容入口，借用管理器指针。调用方负责管理器生命周期，销毁前可设为 `nullptr`。保护函数 `applyStylesheet()` 和旧槽 `onStylesheetChanged()` 保留符号与元对象入口，不写控件 QSS。推荐全应用使用 `StyleManagerAdapter`。

## 交互与反馈

本节示例位于 `examples/widgets_demo/pages/CommonWidgetsPage.cpp`。沿用 Qt Widgets 的事件和布局体系，使用 QPainter/NativeStyle 与 ThemeTokens，不注入 QSS；支持 dark、light、ocean、sg-blue 和外部主题。

| 控件 | 适用场景 | 业务接入 |
|---|---|---|
| `Inputs/StatusBadge.h` | 在线/核验/告警等只读状态 | `setText()`、`setTone()` |
| `Inputs/SearchEdit.h` | 录音/目录/任务的延迟搜索 | `searchRequested(QString)` |
| `Inputs/CopyField.h` | 路径、编号、地址的选择与复制 | `setText()`、`copied(QString)` |
| `Containers/CollapsibleSection.h` | 高级参数和详情收纳 | `contentLayout()`、`expandedChanged(bool)` |
| `Inputs/SegmentedControl.h` | 列表/网格切换、全部/待核验/已归档 | `currentChanged(int)` |
| `Inputs/FilterChip.h` | 站点、格式、时间范围等筛选条件 | `toggled(bool)`、`removeRequested()` |
| `Containers/MessageBanner.h` | 页面内导入结果、离线提醒、校验告警 | `actionRequested()`、`dismissed()` |
| `Containers/Toast.h` | 保存成功、导出失败等短暂浮层提示 | `Toast::show()`、`dismissed()` |
| `Containers/EmptyState.h` | 暂无数据、无搜索结果、未连接 | `actionRequested()`、`secondaryActionRequested()` |
| `Containers/ValidationSummary.h` | 长表单内按字段顺序定位错误 | `setFields()`、`fieldActivated()` |
| `Containers/ResultState.h` | 加载中、暂无数据、无匹配、失败 | `setState()`、`retryRequested()`、`clearFilterRequested()` |
| `Containers/LoginWidget.h` | 可嵌入页面的登录表单、校验与等待反馈 | `authenticationRequested()`、`setBusy()`、`setError()` |
| `Dialogs/LoginDialog.h` | 可复用登录弹框（离线内网） | `loginRequested()`、`passwordChangeRequested()`、`setBusy()`、`setError()` |
| `Containers/StatusBar.h` | 状态灯、版本和本机时间 | `addIndicator()`、`setVersionText()`、`setClockVisible()` |

所有 API 均在 GUI 线程调用，父对象管理所有权。提示、动作与移除操作不会直接访问数据源。

### 常用组件页布局

“常用组件”按任务分组，包括：登录弹框、复制、状态徽标、参数收纳、浮层提示、视图与筛选、消息反馈、空状态；另有消息中心与可配置关于窗口示例。搜索、导航、列表、基础表格和树形汇总移到同级“数据视图”页签，两个页面各自只保留一个页面级滚动区。宽窗口三列，宽度不足时自动减少为两列或单列。视图内仍可滚动浏览更多记录，保留模型所有权、导航业务 ID 和分组求和示例。

减少页边距、标题留白与控件间距，不缩小正文；所有分组默认不增加鼠标悬停效果。

### 状态徽标 StatusBadge

只读胶囊标签，不抢焦点，不作为可选按钮。语义圆点与浅底色跟随主题，文字始终用于表达状态；没有整块 hover 高亮。长文字省略显示，`text()`、tooltip、无障碍名称保留全文。

```cpp
#include <basewidgets/Inputs/StatusBadge.h>

auto* state = new basewidgets::StatusBadge("设备在线", parent);
state->setTone(basewidgets::FeedbackTone::Success);
state->setDotVisible(true); // 默认 true；可关闭圆点，仅保留文字
```

默认 `Neutral`；也可选择 Info/Success/Warning/Danger。状态由业务更新，不包含动画或设备轮询。

### 延迟搜索 SearchEdit

切换语言时刷新默认占位文字、搜索图标提示和默认辅助名称。保留调用方定制的占位文字与名称、选区和正在等待的搜索请求。

继承 LineEdit，可继续使用 completer、validator、选择和输入法。自带主题 SVG 搜索图标和清除按钮。`textChanged`（包括程序 `setText/clear`）在停止输入 300 ms 后合并发出一次请求；Enter 或点击搜索图标立即提交，取消待发的重复请求。搜索框消费 Enter，避免同时触发父对话框的默认按钮。

```cpp
#include <basewidgets/Inputs/SearchEdit.h>

auto* search = new basewidgets::SearchEdit(parent);
search->setPlaceholderText("搜索录音名称");
search->setDebounceInterval(300); // 允许 0..60000 ms；0 表示下一事件循环合并
connect(search, &basewidgets::SearchEdit::searchRequested, receiver,
        [](const QString& query) { /* 更新代理模型或提交异步查询。 */ });
```

空字符串可用于清空筛选，不隐式 trim。输入法预编辑期间暂停待发请求，替换选区不会先发送空查询。组词提交后只对最终文本计时，有 validator 时只提交可接受值。Escape 清空可编辑内容，沿用延迟提交规则。禁用会取消待发请求，重新启用不会自动补发；`cancelPendingSearch()` 只取消控件尚未发出的请求，已经发起的异步查询由业务取消/处理乱序结果。`requestSearch()` 可显式提交一次。

### 一键复制 CopyField

只读字段支持选区和 Ctrl+C。点击复制按钮或在按钮上按 Space、Return、Enter 会复制全部原文一次，保留外层对话框的默认操作。输入框水平滚动查看长文本，复制不会截取显示区域。空值或整个控件禁用时不复制。提示中的 HTML 形状文字按原文展示。

复制后短暂显示勾号。若剪贴板变更回调把字段从 A 更新为 B，`copied` 仍报告实际复制的 A，B 不显示成功标记。切换语言时按钮提示和可访问名称随当前状态更新。

```cpp
#include <basewidgets/Inputs/CopyField.h>

auto* id = new basewidgets::CopyField("REC-2026-1028-001", parent);
connect(id, &basewidgets::CopyField::copied, receiver,
        [](const QString& originalText) { /* 可在状态栏显示已复制提示。 */ });
id->setText("REC-2026-1028-002");
```

`copy()` 写入系统 Clipboard 并发出 `copied`，不表示其他进程已读取。`textChanged` 表示字段值改变；`textEdit()` 返回借用的只读 LineEdit，供设置无障碍名称/选择等，不应删除或改成可编辑。此控件会将内容交给系统剪贴板，业务应自行决定哪些字段允许复制。

### 折叠分组 CollapsibleSection

标题按钮支持点击、Space 和 Enter。默认展开；折叠仅隐藏内容，输入值与 QObject 生命周期保持不变，焦点在内容内部时会移回标题。没有高度动画或持续定时器。

```cpp
#include <basewidgets/Containers/CollapsibleSection.h>
#include <basewidgets/Inputs/SpinBox.h>
#include <QVBoxLayout>

auto* section = new basewidgets::CollapsibleSection("高级参数", parent);
auto* overlap = new basewidgets::SpinBox(section->contentWidget());
overlap->setRange(0, 90); overlap->setValue(50); overlap->setSuffix(" %");
section->contentLayout()->addWidget(overlap);
section->setExpanded(false);
```

`contentLayout()` 接受 addWidget/addLayout；内容控件归容器所有，不要替换或删除借用的布局。`setExpanded` 幂等，状态变化才发 `expandedChanged`。支持 RTL、长标题省略和完整提示。适用于表单中的参数收纳；折叠不自动停止内部业务任务。

### 分段切换

SegmentedControl 继承 QTabBar，保留禁用项、左右键、RTL、助记符、长文本省略和窄宽度滚动。适合水平顶部的少量短选项，不用于可关闭/拖动的文档标签；文档页面继续用 TabWidget。选中项采用独立底色，默认无鼠标悬停底色，键盘焦点保留。

```cpp
#include <basewidgets/Inputs/SegmentedControl.h>

auto* mode = new basewidgets::SegmentedControl(parent);
mode->setAccessibleName("录音视图");
mode->addTab("全部录音");
mode->addTab("待核验");
mode->setTabData(0, "all");
mode->setTabData(1, "pending");
QObject::connect(mode, &QTabBar::currentChanged, parent, [mode](int index) {
    if (index < 0) return;
    const QString businessId = mode->tabData(index).toString();
    // 按 businessId 更新查询，或连接 QStackedWidget::setCurrentIndex。
});
```

索引变化才发 currentChanged；调用 setCurrentIndex 也会发信号，状态回显时可使用 QSignalBlocker。删除全部选项后索引为 -1。

### 筛选标签

默认可选中、未选中、不可移除，文字过长时仅绘制省略，text() 保留完整文字。可设置 tooltip 显示全文。setCheckable(false) 可用作仅能点击/移除的条件标签。

```cpp
#include <basewidgets/Inputs/FilterChip.h>

auto* chip = new basewidgets::FilterChip("格式 · WAV", parent);
chip->setRemovable(true);
chip->setChecked(true);
chip->setToolTip(chip->text());
QObject::connect(chip, &QAbstractButton::toggled, parent, [](bool enabled) {
    // 同步业务筛选条件的启用状态。
});
QObject::connect(chip, &basewidgets::FilterChip::removeRequested, parent, [chip] {
    // 先同步业务模型；本例隐藏，以便后续恢复。
    chip->hide();
});
```

`FilterChip` 将 `R&D` 等筛选值原样显示，`&` 不注册助记键。显式 `setShortcut()` 设置的快捷键在更新文字后保留。Space/Enter 切换，Delete 请求移除。右侧 × 可独立 Tab 聚焦，Enter/Space 发出一次移除请求，辅助名称包含条件全文。removeRequested 只通知业务，不自动隐藏或删除，也不切换选中状态；接收者可以立即删除对象。启用/隐藏/移除后，业务可把焦点移到适当的相邻条件或筛选入口。

`setTone(FeedbackTone::Success)` 等语义色来自主题。正文保持可读颜色，选中线、勾与浅底色表达状态；不靠大面积实色区分条件。

### 行内消息

```cpp
#include <basewidgets/Containers/MessageBanner.h>

auto* message = new basewidgets::MessageBanner(parent);
message->setTone(basewidgets::FeedbackTone::Warning);
message->setTitle("部分记录需要核验");
message->setMessage("可以继续浏览已完成的数据，稍后处理剩余记录。");
message->setActionText("查看记录");
QObject::connect(message, &basewidgets::MessageBanner::actionRequested,
                 parent, [] { /* 打开业务记录页。 */ });
```

FeedbackTone 提供 Neutral/Info/Success/Warning/Danger。消息带语义图形、文字和细侧线，正文自动换行；动作单独成行避免窄窗口挤压，过长文字中间省略，提示和辅助名称保留全文。所有文字按纯文本显示，不解释业务返回的 HTML。

默认可关闭，关闭时 hide 并发 dismissed，可再次 show；重复关闭不会重复发信号。setDismissible(false) 隐藏关闭按钮并禁止 dismiss；setActionText("") 隐藏动作。没有自动消失计时器、模态事件循环或焦点抢占。

MessageBanner、EmptyState 和 Toast 的动作按钮可通过 Tab 聚焦。回车或空格只触发当前动作，宿主对话框的默认按钮保持不变。提示条和浮层的关闭提示与辅助名称随语言切换，调用方提供的正文和动作文案由调用方翻译。

### 浮层提示 Toast

用于保存成功、导出失败等不需要打断操作的一次性反馈。提示浮在宿主窗口底部居中，自动消失；多个提示向上堆叠，窗口缩放时重新定位。

```cpp
#include <basewidgets/Containers/Toast.h>

// 返回对象由宿主窗口持有，隐藏后自动 deleteLater；一般无需保存指针。
basewidgets::Toast::show(window(), "录音索引已保存。",
                         basewidgets::FeedbackTone::Success, 3200);
// durationMs <= 0 表示不自动关闭，需要用户点关闭或业务调用 dismiss()。
```

- 不激活窗口、不抢键盘焦点；提示本身为 `NoFocus`，动作和关闭按钮可通过 Tab 访问、空格触发，适合连续操作后的非阻塞反馈。
- 倒计时按“已显示时长”累计：鼠标位于任意一条提示上，或提示内部有键盘焦点时，整组提示暂停；离开后从剩余时间继续。这样在瞄准或点击关闭按钮时，上一条不会突然消失导致提示位移而误点。关闭或宿主窗口隐藏时停止计时，`dismissed()` 只发一次。
- 提示按 `showMessage()` 实际展示顺序堆叠（重用对象时刷新展示顺序），最新一条在最底部，间距 10 逻辑像素；宿主 resize 时统一重排。最多同时显示 6 条；数量或可用高度不足时先关闭旧提示，避免重叠。嵌套宿主分别管理自己的提示。
- 宽度不超过宿主可用宽度及 520 逻辑像素，长文本自动换行；超过宿主可用高度的正文截断显示，tooltip 和可访问名称保留全文。宿主连单条提示的按钮高度也无法容纳时关闭提示。
- 颜色、语义符号和边框跟随主题；浮层不做透明度/缩放动画，避免自绘页面掉帧。
- 可选单行动作：`setActionText("撤销")` 后点击发出 `actionTriggered()`，默认点击后关闭（`setDismissOnAction(false)` 可保留）；窄窗口中动作移到正文下方，过长文字中间省略，提示和辅助名称保留全文。控件不执行业务动作，撤销/跳转由调用方接线。
- 若在 `actionTriggered()` 的直接连接槽中复用同一对象调用 `showMessage()`，新消息按自己的时长显示。只调用 `setMessage()` 会更新原消息，仍沿用 `setDismissOnAction()` 的设置。
- 只显示纯文本，不解释 HTML；业务不要用它承载需要确认的告警，需确认时改用 MessageBanner 或对话框。

### 空状态

```cpp
#include <basewidgets/Containers/EmptyState.h>

auto* empty = new basewidgets::EmptyState(parent);
empty->setTitle("没有符合条件的录音");
empty->setDescription("清除筛选条件，或选择其他数据目录。");
empty->setActionText("清除筛选");
empty->setSecondaryActionText("选择目录");
QObject::connect(empty, &basewidgets::EmptyState::actionRequested,
                 parent, [] { /* 清除业务筛选并重新查询。 */ });
```

默认托盘图形由 QPainter 绘制，无额外图片依赖；setIcon(QIcon) 可传业务图标，空 QIcon 恢复默认图形。标题与说明可换行，两个动作分行排列，过长文字中间省略并保留完整提示与辅助名称；空字符串隐藏对应动作。控件不创建或导入数据，业务应在结果变为非空时切换回实际列表。

`EmptyState` 的默认标题随界面语言更新。显式调用 `setTitle()` 后，应用负责翻译标题。`setArtworkVisible(false)` 可隐藏插图，`isArtworkVisible()` 返回显示设置，恢复显示时保留原图标。

### 结果状态

```cpp
#include <basewidgets/Containers/ResultState.h>
#include <basewidgets/Inputs/SearchEdit.h>

using Result = basewidgets::ResultState;
auto* result = new Result(parent);
result->setState(Result::State::NoMatch);
result->setDescription("请缩短关键词后再试。");
QObject::connect(result, &Result::clearFilterRequested, search, [search] {
    search->clear();
    search->requestSearch();
});
QObject::connect(result, &Result::retryRequested, parent, [result] {
    result->setState(Result::State::Loading);
    // 由应用发起请求，取得数据后切回数据视图。
});
```

把结果区和数据视图放在同一 `QStackedWidget` 中，按查询结果选择当前页。首次请求用 `Loading`，隐藏后停止忙碌动画。数据源为空用 `Empty`（默认），过滤后无记录用 `NoMatch`，请求失败用 `Failed`。后两种状态分别提供清除筛选和重试。仅操作按钮发信号，组件不持有模型。`state()` 和 `description()` 返回当前值，切换到另一个状态会清除旧说明，因此先设状态再设说明。重复设置同一状态保留说明。

已有可用结果时，刷新期间保留数据视图。若刷新失败，在原视图上方用 [MessageBanner](#行内消息) 标注数据可能过期，让 `actionRequested()` 连接同一重试逻辑。业务负责忽略过期请求并恢复原选择。

### 多字段错误摘要

```cpp
#include <basewidgets/Containers/ValidationSummary.h>
#include <basewidgets/Inputs/FormField.h>
#include <QScrollArea>

auto* summary = new basewidgets::ValidationSummary(form);
summary->setFields({emailField, tokenField});
QObject::connect(summary, &basewidgets::ValidationSummary::fieldActivated,
                 scroll, [scroll](basewidgets::FormField* field) {
    scroll->ensureWidgetVisible(field);
});
```

`setFields(const QList<FormField*>&)` 按传入顺序去重、忽略空指针，字段仍归原父对象持有。`errorCount()` 包含禁用字段的错误，禁用条目不可激活。摘要随标签、错误和字段销毁更新，清空后收起。仅用户激活条目时发送 `fieldActivated(FormField*)`。跨页时先在直接连接的槽里切换页面，随后摘要聚焦当前可见且启用的编辑器。校验和修改输入由应用负责。单条登录错误沿用预留提示区。

### 消息铃铛与关于页

铃铛、消息模型/面板与关于页面的完整接入说明见[消息中心与关于页](desktop.md#消息中心与关于页)。常用组件页提供模拟消息、共享未读数、名称/版本编辑和关于弹窗预览。

### 登录与状态栏

`LoginWidget` 是可嵌入页面或对话框的 Qt Widgets 控件，最低 Qt 5.11；需要独立弹窗时使用下节的 `LoginDialog`。必填校验后发出 `authenticationRequested(account, password)`，同时进入 busy 状态；账号去除两端空白，密码原样传递。等待期间防止再次提交并恢复密码隐藏。空账号或密码的本地错误关联对应字段；有效提交及清空错误时同步清除可见错误和辅助描述。`setError` 保留将业务错误关联密码并聚焦该框的兼容行为。

账号框回车将焦点移至密码框，密码框回车只校验和提交本表单。嵌入 `QDialog` 时两者都不会同时触发外层默认按钮。错误预留一行，超长内容可悬停查看，输入框辅助描述保留原文。字号变化时占位随行高更新。

```cpp
#include <basewidgets/Containers/LoginWidget.h>

// 外层拥有控件及认证服务；不要打印、持久化或无意捕获密码。
auto* login = new basewidgets::LoginWidget(parent);
connect(login, &basewidgets::LoginWidget::authenticationRequested,
        authenticationService, &AuthenticationService::authenticate);
// 在业务结果槽中调用：
// login->setError(tr("账号或密码错误")); // 结束 busy 并保留输入供修正
// login->setBusy(false); login->clearPassword(); // 成功后清空密码并导航
```

#### 登录弹框 LoginDialog

`LoginDialog` 是无标题栏的 `QDialog`，只做必填校验，通过 `loginRequested(Credentials)` 交给应用认证。控件不访问网络。

- 左侧显示 Logo、产品名和插画，右侧显示登录标题、说明、输入框和操作。使用 `setLogo()`、`setProductName()`、`setLoginTitle()`、`setTagline()` 和 `setFooterText()` 替换内容，文字传空字符串可隐藏对应标签。默认 Logo 为 BaseWidgets 程序图标。
- “修改密码”是居中的文字按钮。点击、Tab 聚焦后按空格或回车均只发一次 `passwordChangeRequested()`，不校验账号、不提交登录、不关闭对话框。悬停显示下划线，键盘焦点有独立轮廓，登录始终是默认操作。忙碌时改密入口禁用，`setChangePasswordVisible(false)` 可隐藏它。
- `LanguageChange` 刷新内置文案和可访问名称。调用方通过上述文案接口指定的文字（含空串）、已有输入、验证码图片、记住选项及等待状态均保留。业务错误由调用方提供翻译。字号支持点和像素单位，连续英文标识可折行，过长的按钮文字在提示和辅助名称中保留全文。
- 账号、密码和可选的验证码按 Tab 顺序排列。账号框按 Enter 移至密码框；密码或验证码框按 Enter 触发一次校验，有效提交即使同步返回错误也不会重复请求。输入框内的图标不占用焦点，账号和密码保留关联标签及可访问名称。通过各 `set*Placeholder()`、`setRememberText()`、`setRevealText()`、`setCaptchaButtonText()`、`setSubmitText()`、`setBusyText()` 和 `setChangePasswordText()` 自定义提示与操作文字。
- 默认全幅 SVG 插画随主题切换深浅色。启用验证码或显示多行标题时，窗口在可用高度内增高。高度不足时可滚动，Tab 跟随输入焦点。`setBannerPixmap()` 可替换整幅背景，建议在左上角和右侧为品牌与表单留白。传入空图恢复默认插画，`setBannerVisible(false)` 切换到主题渐变背景。
- 按住鼠标左键拖动插画、展示文字或表单留白可移动弹窗。输入框内拖动仍用于选字。窗口边缘不提供缩放，双击不触发最大化。X11（xcb）下使用 `Qt::Window` 窗口类型，避免窗口管理器把模态弹窗固定到父窗口；`open()` 仍保留父窗口关联和窗口模态。

从旧版迁移时，依赖 `FramelessDialog::titleBar()` 或 `showWithModality()` 的代码需要改用 QDialog 的显示与模态接口并重新编译。可用 `show()`、`open()`、`exec()` 显示弹窗，使用 `setBusy()`、`setError()` 和 `loginSucceeded()` 反馈业务结果。

```cpp
#include <basewidgets/Dialogs/LoginDialog.h>

auto* dialog = new basewidgets::LoginDialog(parent);
dialog->setProductName("水声数据管理中心");
dialog->setLogo(QPixmap(":/brand/logo.png"));        // 本地资源，可为空
dialog->setBannerPixmap(QPixmap(":/brand/login.png")); // 可选，替换整幅登录背景
QObject::connect(dialog, &basewidgets::LoginDialog::captchaRefreshRequested,
                 auth, [dialog] { dialog->setCaptchaPixmap(makeLocalCaptcha()); });
dialog->setCaptchaVisible(true);                      // 先连接，再触发首次图片请求
QObject::connect(dialog, &basewidgets::LoginDialog::loginRequested,
                 auth, [](const basewidgets::LoginDialog::Credentials& c) {
    // 交给应用自己的离线认证服务；控件内不发请求。
    // service.login(c.account, c.password, c.captcha);
});
QObject::connect(dialog, &basewidgets::LoginDialog::passwordChangeRequested,
                 auth, [] { /* 打开应用自己的修改密码流程 */ });
// 认证结果：
// dialog->setError("账号或密码错误");                          // 失败：结束 busy、聚焦密码
// dialog->setError("验证码不正确", basewidgets::LoginDialog::Field::Captcha);
// dialog->loginSucceeded();                                     // 成功：清空密码并 accept()

dialog->setWindowModality(Qt::ApplicationModal);
dialog->show();
```

- 显隐由外部控制：`show()` / `open()` / `exec()` 打开，`hide()` 隐藏；`open()` 默认窗口模态且不阻塞调用栈。需要应用模态时使用 `setWindowModality(Qt::ApplicationModal)`。控件不会自行关闭。
- 账号只在提交时去除两端空白，密码和验证码原样传递；`Credentials::remember` 只是“记住账号”的标志，是否持久化由应用决定。控件不保存、不记录、不打印密码。
- 错误提示预留一行高度，出现、替换、清除及重试时不推动输入框或登录按钮。长文本单行省略，悬停提示、`error()` 和关联输入框的辅助描述保留完整内容。无错误时隐藏提示并保留占位。
- `setBusy(true)` 禁用输入并显示“正在登录…”，仍允许 Esc/关闭取消；非空 `setError()` 结束 busy 并把错误关联到指定字段，`setError("")` 只清除错误、保留 busy；成功时 `loginSucceeded()` 清除密码后 `accept()`。
- 首次 `setCaptchaVisible(true)` 请求验证码图片；重复设置及隐藏/重显保留图片和输入。点击验证码图片或调用 `refreshCaptcha()` 才清空输入并发 `captchaRefreshRequested()`，图片和校验值由应用生成。`setRememberVisible()` 同样保留勾选状态。
- 右上角 ×、Escape 和 `close()` 通过 `reject()` 取消登录。取消时清除密码和验证码输入、恢复密码遮罩、退出等待并清除错误，保留账号及记住选项。临时 `hide()` 保留编辑状态。异步认证由调用方负责取消或按请求标识忽略迟到的结果，避免影响下一次打开。
- `reset()` 清空账号、密码、验证码、错误与 busy，并把“记住账号”恢复为未勾选。

默认插画和 Logo 随库内嵌。离线应用可用 `setCaptchaPixmap()` 传入本地验证码图片。账号体系、认证地址、超时、重试和令牌由应用管理。

所有控件操作在 GUI 线程调用，耗时认证放到应用的异步服务中。控件不验证账号、不保存密码、不模拟成功；应用决定成功导航、超时和取消行为。不要把这个组件当作安全认证实现。

#### 状态栏 StatusBar

单独显示用量时可以创建 `Containers/DashboardUsage.h` 中的 `DashboardUsage`，调用 `setUsage("CPU", 35)`。输入超出 0～100 时返回 false 并保留原值。组件不采集数据。

数据管理工作区可使用 `Containers/DashboardStatusBar.h`。版本号和利用率在左侧，状态徽标和本机时钟在右侧。常规提示由 `showMessage` 临时覆盖左侧信息。利用率由调用方提供，取值 0～100，负数隐藏，大于 100 保留上一次显示。示例中的 50% 是模拟数据，“运行中”指示例程序自身。

```cpp
#include <basewidgets/Containers/DashboardStatusBar.h>

auto* bar = new basewidgets::DashboardStatusBar(parent);
bar->setVersionText(QObject::tr("版本号：V1.2"));
bar->setUtilization(QObject::tr("内存"), 50);
bar->addIndicator(QObject::tr("运行中"), basewidgets::FeedbackTone::Success);
bar->setClockVisible(true);
```

普通工作区继续使用下列布局。


```cpp
#include <basewidgets/Containers/StatusBar.h>
#include <basewidgets/Inputs/StatusBadge.h>

auto* status = new basewidgets::StatusBar(parent);
auto* connection = status->addIndicator(QObject::tr("未连接设备"));
status->setVersionText("v1.0.1");
status->setClockVisible(true);
// 业务连接成功时更新 connection->setText()/setTone()。
```

`StatusBar::addIndicator` 返回由状态栏拥有的 `StatusBadge`，业务负责更新文字和语义状态。版本号为空时隐藏，时钟关闭时停止计时器；时钟显示本机时间，不能表示数据新鲜度。数据采集业务应另设“最后接收时间/连接状态”，未知状态不要用绿色“在线”掩盖。

示例接入位于常用组件页：登录弹框使用本地验证码和 admin/123456 的模拟校验，不访问网络或真实认证服务。主状态栏使用“演示·未连接设备”，不把本机时间或示例数据当作设备在线状态。
