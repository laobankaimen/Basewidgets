# 基础控件、布局与对话框

[文档首页](../README.md)

公开接口位于 `interface/basewidgets/Inputs`、`Containers`、`Views`、`Dialogs`。基础包装保留 Qt 控件的信号、编辑、键盘和模型/委托接口；绘制交给应用级 NativeStyle。

## 按钮与选择状态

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

![按钮状态](../images/button-states.png)

CheckBox 支持三态；RadioButton 保留 Qt 排他逻辑。ToggleSwitch 使用 toggled 驱动由控件持有的动画，键盘和程序设置均生效。默认固定尺寸策略，分配更大区域时居中、较小区域时缩入边界；整个控件区域可点击。颜色 setter 立即请求重绘，覆盖在下一次主题切换/`updateColors()` 时恢复。BusyIndicator 隐藏时停止内部动画计时，显式颜色不会被主题切换覆盖。

ToolButton 保留 InstantPopup、DelayedPopup 和 MenuButtonPopup；文字按钮预留菜单箭头，分离按钮共用绘制/命中几何。标题栏的紧凑纯图标菜单入口有专门绘制，见[标题栏](title-bar.md)。

## 文字操作按钮

```cpp
#include <basewidgets/Inputs/TextActionButton.h>

auto* details = new basewidgets::TextActionButton("查看详情(&D)", parent);
QObject::connect(details, &QPushButton::clicked, parent, [] { /* 打开详情 */ });
```

也可先传 `parent` 构造再 `setText()`。沿用 `PushButton` 的 `clicked(bool)`，默认不可勾选、不会接管对话框默认操作。鼠标、助记键、Space 和 Enter 都可激活。按住 Enter 不重复触发。长文字单行省略，未自定义提示时悬停显示全文。字面 `&` 写成 `&&`。跳转、复制和打开外链由调用方处理。

## 日期范围与输入

DateRangePicker 默认“今天”，可选择时间和时区。`setRange` 无效输入保持原值，反序规范为 start≤end，批量更新只发一次 rangeChanged。改变时区按显示的当地墙钟时间解释；当地时间不存在时恢复上一有效状态并显示行内说明，不发 rangeChanged。日期、时间、预设和时区按视觉顺序访问；翻译切换保留当前范围和预设。`includeTime=false` 返回午夜时间，不代表自动覆盖一整天的结束边界。

LineEdit、TextEdit、PlainTextEdit、ComboBox、SpinBox 等沿用 Qt 输入/编辑行为；不要再为局部控件注入 QSS。

## 表单字段 FormField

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
- 标签、帮助和错误采用纯文本，帮助与错误可选择复制。标签自动成为输入控件的 buddy，按助记符规则生成字段名称（`&&` 表示字面 `&`）；清空标签时清除自动生成的 `accessibleName`，保留调用方设置的名称。错误同时写入 `accessibleDescription`，清除后恢复原描述。
- `setLabelVisible(false)` 只隐藏标签行，不影响字段和错误；`setRequired()` 只显示标记，不阻止提交。
- 已禁用时标签、必填标记和提示使用禁用色。主题切换后自动更新颜色。

## 可搜索下拉 SearchableComboBox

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
- 严格模式（默认）下，仍无匹配或失焦时恢复原选项并发 `inputRejected`；`setRestoreOnInvalidInput(false)` 保留输入，此时 `inputMatchesSelection()` 为 `false`，由业务自行处理。
- `setEditable(false→true)` 会重建编辑框；组件会重新挂接事件过滤和候选模型，不需要重新创建控件。
- 组件始终以可编辑形式使用；`setClearButtonVisible()` 控制编辑框清除按钮，`setPlaceholderText()` 在 Qt 5.11 上同样可用。
- 弹出候选使用 `ListView`，随主题更新；模型由调用方持有，`setModel()` / `setModelColumn()` 同步候选绑定，进入焦点或打开列表时也会重新检查绑定。

## 双端范围滑块 RangeSlider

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

## 输入与分组留白

NativeStyle 为有边框且未设置文字边距的单行输入框增加水平留白。已设置非零 `textMargins` 的输入框沿用自身边距。下拉框和数值框会为编辑区留白同步增加推荐宽度。带标题的非扁平 GroupBox 将标题放在边框内，勾选区和标题点击区域随布局方向移动。

## 多选下拉框

`MultiSelectComboBox` 是可聚焦的摘要按钮，独立弹层持有搜索编辑器和勾选列表。选项使用唯一文本标识，`setOptions` 合并重复文本、替换选项并清除选择；`setShowSelectAll` 只增删批量入口，保留已有选项数据。内部 model/view/lineEdit 是控件持有的借用对象，不能替换；`lineEdit()` 现在专用于搜索。`text()` 返回摘要，tooltip 和无障碍描述保留所选全文，`selectedOptions()` 返回实际值。

点击整个入口、Space 或 Alt+↓ 展开；开启搜索时输入字符直接查询。点击选项或列表 Space 即时切换，Enter、Escape、外点关闭并清除查询，保留即时选择。Tab 离开弹层；收起时方向键和滚轮不改变选项。`setSelectedOptions` 恢复匹配项（含禁用项），实际变化时发一次 `selectionChanged`。选项替换导致选择变化时也发信号。

`setMaxSelection(0)` 表示不限，已恢复的禁用项计入上限，降低上限不会丢失已选值。只有能一次勾齐全部可选项时才允许全选，取消可选项勾选独立可用；查询时隐藏批量入口。逐项新增超过名额时发一次 `selectionLimitReached`。`setJoinSelectedText(false)` 显示数量，默认显示首项及其余数量。

## 视图与布局

- TableView/ListView/TreeView 保留 Qt model/view 接口；需要表格筛选、分页和勾选时使用 [AdvancedTable](advanced-table.md)。树形聚合使用 TreeTable。
- NavigationList 的 `buttonActivated(id, title, row)` 在单击或 Enter/Space 激活可用项时发送一次。方向键移动当前项以及 `setCurrentButton` 只定位，程序调整不发送激活信号。业务 ID 与行号分别使用，重复显式 ID/空标题被忽略。
- ResponsiveGridLayout 根据逻辑宽度减少列数，支持 height-for-width、隐藏项和 RTL。推荐宽度按可见项计算，只计一次外边距。最小高度取可见项最小高度的最大值并加上下边距，给定宽度的实际排布高度由 `heightForWidth()` 返回，避免宽屏滚动区保留单列高度。极窄窗口可外包 ScrollArea，避免业务最小尺寸强撑主窗口。
- `ResponsiveGridLayout::setStretchRows(true)` 将多出的高度平均分配给可见行。默认关闭，`stretchRows()` 可查询。开启后 `heightForWidth()` 仍返回自然高度。外层 QVBoxLayout 可用 `addWidget(panel, 3)` 和 `addWidget(other, 2)` 分配空间。嵌套网格需分别开启拉伸。`setMinimumColumnWidth(int)` 调整换列阈值，最小为 1 个逻辑像素，可配合[应用界面缩放](../guides/themes-and-resources.md#应用界面缩放)更新。
- ElidedLabel 在绘制时省略长文本，text() 保留全文；tooltip 由调用方配置。
- TabWidget 的标签和页面内容框默认都不画鼠标 hover 强调。`setHoverEffectEnabled(true)` 只启用标签；`setContentHoverEffectEnabled(true)` 单独启用页面外框。选中和键盘焦点保持，内容里的输入框仍有正常反馈。
- GroupBox、Frame 等容器边框默认静态；需要鼠标强调时显式设置 `bwFrameHoverEnabled=true`，不把容器视为输入控件。

## 常用交互与反馈

SegmentedControl、FilterChip、MessageBanner、EmptyState 的接口、键盘操作与业务信号见[常用组件](common-widgets.md)。这些控件在主 demo 的“常用组件”页面展示，配色随主题更新。

## 标准对话框入口

### 大字体与混排文字

登录对话框沿用 `QDialog` 的父级字体比例。调用方在显示前或运行中调用 `setFont()` 时，标题、输入框、选项和按钮会按同一比例重新计算；窗口按当前屏幕工作区限宽限高，空间紧张时收起品牌区、纵向排列选项并滚动表单，焦点变化时自动滚至对应控件。超宽按钮或选项名称可通过 tooltip 和辅助名称读取全文，文本和输入值不丢失。普通字符串始终按纯文本处理，`setLoginTitle()`、`setSubmitText()` 等 setter 不解释 HTML。

分页控件会按最大页码和每页选项的字体度量扩展编辑框与按钮。窗口变窄或字体变大时按实际可用空间减少页码、将入口分行；零页或一页隐藏翻页和跳转。`currentPage` 继续从 0 开始，显示给用户的页码从 1 开始。

消息对话框按正文所需高度布局，短提示的图标与正文在内容区垂直居中，长提示超过可用高度时滚动阅读；输入对话框的提示区同样按文字高度调整。

公共高层入口是 `Dialogs/DialogUtils.h`。文件选择器实现位于 src 内部；不要使用不存在的公开 FilePickerWidget/ColorPickerWidget 示例。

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

最近颜色与颜色历史保留在进程内静态状态，不自动持久化到下一次启动。需要跨启动保存时由应用负责。

色板只响应鼠标左键，也可以用方向键逐步调整饱和度和明度，Shift 加快步进，Home/End 调到饱和度边界，PageUp/PageDown 调到明度边界。色板四角覆盖完整取值范围；RGB 输入及色块布局随可用宽度换行，色块和通道有辅助名称。

文件选择会验证路径、遵循调用方的文件类型过滤器；保存已存在的文件时要求确认覆盖，选择文件夹时可直接确认当前目录。同目录刷新时按路径恢复仍可选的条目、当前项与滚动位置，保存时保留手动输入的文件名；刷新期间切换目录、过滤或选择会使旧恢复请求失效。窗口按屏幕空间调整尺寸，窄屏隐藏侧栏和次要列，优先保留文件列表。路径选择只返回结果，不执行文件解析或保存。

![文件选择窗口](../images/file-picker.png)

## 自建弹窗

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

OK/Cancel 信号允许应用先校验再 accept/reject；内容替换由容器负责隐藏并延迟删除旧内容。标题对齐/图标见[标题栏](title-bar.md)，父屏定位见[多屏工作区](multi-screen.md#普通窗口的位置保存与恢复)。

## 示例

对应 `examples/widgets_demo/pages/InputsPage.cpp`、`CommonWidgetsPage.cpp`、`TextPage.cpp`、`DialogsPage.cpp`。

`LineEdit::setStyleManager()` 保留旧兼容入口，借用管理器指针。调用方负责管理器生命周期，销毁前可设为 `nullptr`。保护函数 `applyStylesheet()` 和旧槽 `onStylesheetChanged()` 保留符号与元对象入口，不写控件 QSS。推荐全应用使用 `StyleManagerAdapter`。
