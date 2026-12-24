# 常用交互、状态与反馈组件

[文档首页](../README.md)

本页控件由 BaseWidgets 库公开提供，展示页位于 `examples/widgets_demo/pages/CommonWidgetsPage.cpp`。沿用 Qt Widgets 的事件和布局体系，使用 QPainter/NativeStyle 与 ThemeTokens，不注入 QSS；支持 dark、light、ocean、sg-blue 和外部主题。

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

## 常用组件页布局

“常用组件”按任务分组，包括：登录弹框、复制、状态徽标、参数收纳、浮层提示、视图与筛选、消息反馈、空状态；另有消息中心与可配置关于窗口示例。搜索、导航、列表、基础表格和树形汇总移到同级“数据视图”页签，两个页面各自只保留一个页面级滚动区。宽窗口三列，宽度不足时自动减少为两列或单列。视图内仍可滚动浏览更多记录，保留模型所有权、导航业务 ID 和分组求和示例。

减少页边距、标题留白与控件间距，不缩小正文；所有分组默认不增加鼠标悬停效果。

## 状态徽标 StatusBadge

只读胶囊标签，不抢焦点，不作为可选按钮。语义圆点与浅底色跟随主题，文字始终用于表达状态；没有整块 hover 高亮。长文字省略显示，`text()`、tooltip、无障碍名称保留全文。

```cpp
#include <basewidgets/Inputs/StatusBadge.h>

auto* state = new basewidgets::StatusBadge("设备在线", parent);
state->setTone(basewidgets::FeedbackTone::Success);
state->setDotVisible(true); // 默认 true；可关闭圆点，仅保留文字
```

默认 `Neutral`；也可选择 Info/Success/Warning/Danger。状态由业务更新，不包含动画或设备轮询。

## 延迟搜索 SearchEdit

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

空字符串可用于清空筛选，不隐式 trim。输入法预编辑不提交；有 validator 时只提交可接受值。Escape 清空可编辑内容，沿用延迟提交规则。禁用会取消待发请求，重新启用不会自动补发；`cancelPendingSearch()` 只取消控件尚未发出的请求，已经发起的异步查询由业务取消/处理乱序结果。`requestSearch()` 可显式提交一次。

## 一键复制 CopyField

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

## 折叠分组 CollapsibleSection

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

## 分段切换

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

## 筛选标签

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

Space/Enter 切换，Delete 请求移除。右侧 × 可独立 Tab 聚焦，Enter/Space 发出一次移除请求，辅助名称包含条件全文。removeRequested 只通知业务，不自动隐藏或删除，也不切换选中状态；接收者可以立即删除对象。启用/隐藏/移除后，业务可把焦点移到适当的相邻条件或筛选入口。

`setTone(FeedbackTone::Success)` 等语义色来自主题。正文保持可读颜色，选中线、勾与浅底色表达状态；不靠大面积实色区分条件。

## 行内消息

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

## 浮层提示 Toast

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

## 空状态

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

## 结果状态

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

## 多字段错误摘要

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

## 消息铃铛与关于页

铃铛、消息模型/面板与关于页面的完整接入说明见[消息中心与关于页](notifications-and-about.md)。常用组件页提供模拟消息、共享未读数、名称/版本编辑和关于弹窗预览。

## 登录与状态栏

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

### 登录弹框 LoginDialog

`LoginDialog` 是无标题栏的 `QDialog`，只做必填校验，通过 `loginRequested(Credentials)` 交给应用认证。控件不访问网络。

- 左侧显示 Logo、产品名和插画，右侧显示登录标题、说明、输入框和操作。使用 `setLogo()`、`setProductName()`、`setLoginTitle()`、`setTagline()` 和 `setFooterText()` 替换内容，文字传空字符串可隐藏对应标签。默认 Logo 为 BaseWidgets 程序图标。
- “修改密码”是居中的文字按钮。点击、Tab 聚焦后按空格或回车均只发一次 `passwordChangeRequested()`，不校验账号、不提交登录、不关闭对话框。悬停显示下划线，键盘焦点有独立轮廓，登录始终是默认操作。忙碌时改密入口禁用，`setChangePasswordVisible(false)` 可隐藏它。
- `LanguageChange` 刷新内置文案和可访问名称。调用方通过上述文案接口指定的文字（含空串）、已有输入、验证码图片、记住选项及等待状态均保留。业务错误由调用方提供翻译。字号支持点和像素单位，连续英文标识可折行，过长的按钮文字在提示和辅助名称中保留全文。
- 账号、密码和可选的验证码按 Tab 顺序排列。账号框按 Enter 移至密码框；密码或验证码框按 Enter 触发一次校验，有效提交即使同步返回错误也不会重复请求。输入框内的图标不占用焦点，账号和密码保留关联标签及可访问名称。通过各 `set*Placeholder()`、`setRememberText()`、`setRevealText()`、`setCaptchaButtonText()`、`setSubmitText()`、`setBusyText()` 和 `setChangePasswordText()` 自定义提示与操作文字。
- 默认全幅 SVG 插画随主题切换深浅色。启用验证码或显示多行标题时，窗口在可用高度内增高。高度不足时可滚动，Tab 跟随输入焦点。`setBannerPixmap()` 可替换整幅背景，建议在左上角和右侧为品牌与表单留白。传入空图恢复默认插画，`setBannerVisible(false)` 切换到主题渐变背景。
- 按住鼠标左键拖动插画、展示文字或表单留白可移动弹窗。输入框内拖动仍用于选字。窗口边缘不提供缩放，双击不触发最大化。X11（xcb）下使用 `Qt::Window` 窗口类型，避免窗口管理器把模态弹窗固定到父窗口；`open()` 仍保留父窗口关联和窗口模态。

此版本将登录弹窗的公共继承关系调整为 `QDialog`，保留登录业务信号、文本配置和状态接口；依赖旧 `FramelessDialog` 专有接口（如 `titleBar()`、`showWithModality()`）的调用方需要迁移到 Qt 对应 API 并重新编译。

Qt 中的对应关系：配置 setter 相当于 props；`loginRequested` / `passwordChangeRequested` / `captchaRefreshRequested` 相当于事件；`setBusy()` / `setError()` / `loginSucceeded()` 是业务完成后的回调。显隐直接使用 QDialog 的 `show()` / `hide()` / `open()` / `exec()` / `setVisible()`，控件不另设可见属性。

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

离线内网与在线版的差异：

| 在线版常见做法 | 本控件处理 |
|---|---|
| OAuth/第三方账号、社交登录入口 | 不提供；账号体系与认证地址由应用配置 |
| 在线人机校验、短信验证码 | 不请求在线服务；可选验证码图片由应用本地生成后 `setCaptchaPixmap()` 传入 |
| 网络字体、CDN 图片、远程头像 | 不使用；默认插画和 Logo 随库内嵌，也可以传入本地图片 |
| 前端直接请求登录接口 | 控件只发 `loginRequested`；接口地址、超时、重试和令牌都由应用持有 |

```cpp
#include <basewidgets/Containers/StatusBar.h>
#include <basewidgets/Inputs/StatusBadge.h>

auto* status = new basewidgets::StatusBar(parent);
auto* connection = status->addIndicator(QObject::tr("未连接设备"));
status->setVersionText("v1.0.1");
status->setClockVisible(true);
// 业务连接成功时更新 connection->setText()/setTone()。
```

所有控件操作在 GUI 线程调用，耗时认证放到应用的异步服务中。控件不验证账号、不保存密码、不模拟成功；应用决定成功导航、超时和取消行为。不要把这个组件当作安全认证实现。

`StatusBar::addIndicator` 返回由状态栏拥有的 `StatusBadge`，业务负责更新文字和语义状态。版本号为空时隐藏，时钟关闭时停止计时器；时钟显示本机时间，不能表示数据新鲜度。数据采集业务应另设“最后接收时间/连接状态”，未知状态不要用绿色“在线”掩盖。

示例接入位于常用组件页：登录弹框使用本地验证码和 admin/123456 的模拟校验，不访问网络或真实认证服务。主状态栏使用“演示·未连接设备”，不把本机时间或示例数据当作设备在线状态。
