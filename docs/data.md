# 表格、仪表与监控

[返回项目首页](../README.md)

| 章节 | 快速定位 |
|---|---|
| [高级表格](#高级表格) | [固定记录的约定](#固定记录的约定) · [多选勾选与当前页全选](#多选勾选与当前页全选) · [显示列与恢复](#显示列与恢复) · [排序、选择、委托与菜单](#排序选择委托与菜单) · [分页交互](#分页交互) · [独立分页 Pagination](#独立分页-pagination) |
| [通用仪表](#通用仪表) | [数据及绘制约定](#数据及绘制约定) · [转速仪表示例](#转速仪表示例) · [设计与示例](#设计与示例) |
| [数据管理与采集监控](#数据管理与采集监控) | [数据管理首页与面板](#数据管理首页与面板) · [StorageDonutMeter](#storagedonutmeter) · [StorageCapacityMeter](#storagecapacitymeter) · [TransferRateMeter](#transferratemeter) · [RateHistoryPlot](#ratehistoryplot) · [TaskQueueDashboard](#taskqueuedashboard) · [DataQualityDashboard](#dataqualitydashboard) · [采集状态与剩余时长](#采集状态与剩余时长) · [数据管理与采集监控示例](#数据管理与采集监控示例) |

## 高级表格

模型链保持 `业务模型 → QSortFilterProxyModel → PagedProxyModel → TableView`。控件不拥有业务模型，模型应有明确的应用/页面父对象。

```cpp
#include <basewidgets/Views/AdvancedTable.h>
#include <basewidgets/Views/TableView.h>

using namespace basewidgets;
auto* table = new AdvancedTable(parent);
table->setSourceModel(recordingModel);
table->setPresentationMode(AdvancedTable::PresentationMode::Paged);
table->setPageSize(50);
table->setStretchColumn(1); // 示例中第 1 列是录音文件名，优先使用宽屏余量
table->setSelectionMode(QAbstractItemView::ExtendedSelection);
table->setSelectionBehavior(QAbstractItemView::SelectRows);
table->setEditTriggers(QAbstractItemView::NoEditTriggers);
table->view()->sortByColumn(0, Qt::AscendingOrder);
// 源模型第 0、3 行放顶部，第 10 行放底部；不是当前页面行号。
table->setPinnedRows({0, 3}, {10});
```

三种预设：

| 模式 | 工具区 | 分页 |
|---|---|---|
| `Basic` | 仅表格 | 关闭，显示全部筛选结果 |
| `Standard` | 筛选、列管理、统计、导出 | 关闭 |
| `Paged`（默认） | 完整工具区 | 开启 |

预设不会清除现有排序、筛选和固定记录；需要完全不排序时另调用 `setSortingEnabled(false)`。单独的可见性 setter 只改变显示，不改变模型行为。`setPageSize` 拒绝非正数，自定义有效页大小自动出现在选择器中。

### 固定记录的约定

- 固定的是业务记录及其显示顺序，**不是滚动视口冻结窗格**。同一表格内仍一起滚动。
- 顶部/底部顺序按调用者传入顺序保持；升序、降序和源模型插入不把固定状态转给另一条记录。
- 固定记录遵守筛选；被过滤的记录暂时隐藏，清空筛选后重新出现。
- 固定记录在每页重复，`pageSize` 只计算普通记录。例如每页 50 条普通记录加 3 条固定记录，视图显示 53 条。
- 最多固定 64 条，越界、重复或不同模型的索引使原子设置返回 `false`，保留原配置。
- 插入、移动或删除部分列时，固定和勾选仍跟随源记录。删除记录导致集合变化时，`pinnedRowsChanged()` 和 `checkedRowsChanged()` 分别只通知一次。源模型 `reset` / 替换会失去持久索引，调用者应按自己的稳定业务 ID 重新查找并设置固定行。库不猜测哪列是主键。
- `pinRows(selectedSourceRows(), Top/Bottom)` 可增量固定；`unpinRows` / `clearPinnedRows` 解除。行头的 ↑ / ↓ 表示固定位置；`PagedProxyModel::PinPositionRole` 便于自定义委托识别。
- 无普通记录但存在固定记录时仍有一页；完全空结果为 0 页；删行导致页码越界时自动收敛。

### 多选勾选与当前页全选

行头默认显示复选框，左上角复选框全选/取消**当前页的可用记录**；部分勾选时显示半选，空页禁用全选。无分页模式对应全部当前筛选结果。固定记录在多页重复出现，但只计为一条勾选记录。

Ctrl+Space 切换当前可用记录，长按自动重复不重复改变勾选。按下复选框后移出、排序导致命中记录失效时取消操作；RTL 下行头复选框位置镜像。勾选状态与 Qt 高亮选择独立，按源记录保留；翻页、排序或筛选不会清空，删行会移除对应勾选，模型 reset/替换清空。不会改变源模型的 `CheckStateRole`、列号、编辑委托或 CSV 内容。业务批量操作请使用勾选接口，不要读取 `selectedSourceRows()`：

```cpp
table->setRowCheckBoxesVisible(true); // 默认 true；false 隐藏，不清空
connect(table, &AdvancedTable::checkedRowsChanged, table, [table] {
    const QModelIndexList records = table->checkedSourceRows(); // 跨页、包括筛选隐藏项
    // 按业务 ID 批量导出/归档/索引；异步保留时转 QPersistentModelIndex 或业务主键。
});
table->setRowChecked(sourceModel->index(5, 0), true);
table->setCurrentPageChecked(true);
table->clearCheckedRows();
```

行复选框点击切换，聚焦单元格后 `Ctrl+Space` 切换该记录；表头全选框可 Tab 聚焦并用 Space 操作。批量全选/清空只发送一次 `checkedRowsChanged`。Demo 显示跨页勾选数量并提供“清空勾选”。现有高亮选择、固定选中与 CSV Selection 的语义不变。

### 显示列与恢复

默认沿用 Qt 的末列拉伸。需要突出文件名等长文本时，在设置模型和分页大小后调用 `setStretchColumn(逻辑列号)`。表格按表头和当前视图的数据样本估宽，使用 Qt 的 32 行测量精度。余量充足时，指定列分两份，其他自动调整的列各分一份。宽度不足时指定列可以收缩，建议模型用 `Qt::ToolTipRole` 提供完整文本。

`stretchColumn()` 返回当前逻辑列号。传入越界列号返回 `false` 并保持原状，`setStretchColumn(-1)` 恢复默认末列拉伸。调整窗口或改变字体后，其他列中已手动调整的宽度保留。翻页和筛选不会逐行重新估宽。更换模型、重置模型或改变列结构后，按新的字段顺序重新指定拉伸列。

工具栏列菜单和右键“显示列”共用动作。只剩一列可见时，两个入口及“隐藏此列”都禁止隐藏最后一列。“恢复显示已隐藏的列”只处理通过菜单隐藏的列。应用预先用 `view()->hideColumn()` 隐藏的列在菜单中禁用。列显隐不提供数据访问控制，敏感列应由源模型或业务代理排除。

更换模型、重置或变更列结构时关闭旧菜单，释放本轮用户隐藏状态后按新列重建。应用若在运行中接管同一列的显隐，应先恢复用户隐藏状态，再设置应用范围。未定义持久化列 ID，重复标题按当前逻辑列区分。过滤、分页、勾选、固定和导出仍按各自接口执行。

无匹配时可叠放[结果状态](widgets.md#结果状态)，将清除动作接回当前表格，无需更换模型。

```cpp
#include <basewidgets/Containers/ResultState.h>

QObject::connect(result, &basewidgets::ResultState::clearFilterRequested,
                 table, [table] { table->setFilterText(QString()); });
```

### 排序、选择、委托与菜单

数值排序应给源模型存数值类型，或通过 `setSortRole` 指定一个数值 role；录音 ID 等字符串不自动强制转数值。`view()`、`header()`、`sortFilterProxy()` 支持 Qt 既有委托、表头调整、排序 role、单元格编辑等扩展。纯单元格数据更新只转发 `dataChanged`，不再整表 reset；结构/排序变化后恢复仍在当前页的源记录选择。

禁选模式下右键不更改选区。单选和禁选模式下“选择当前页”不可用，这些限制不影响独立的跨页勾选。内置右键菜单提供复制单元格/选中行 CSV、选择当前页、升降序、顶部/底部固定、解除固定、列宽自适应、显隐列与清空筛选。空白处也能打开菜单。`setDefaultContextMenuEnabled(false)` 可只保留业务菜单。

```cpp
#include <QMenu>
#include <QPersistentModelIndex>

connect(table, &AdvancedTable::prepareContextMenu, table,
        [table](QMenu* menu, const QModelIndexList& sourceRows) {
    // sourceRows 属于 setSourceModel 传入的模型，单元格选中也能得到所属源记录。
    const QPersistentModelIndex record = sourceRows.size() == 1
        ? sourceRows.first() : QModelIndex();
    auto* action = menu->addAction("查看录音详情");
    action->setEnabled(record.isValid());
    QObject::connect(action, &QAction::triggered, table, [record] {
        if (!record.isValid()) return; // 菜单打开期间可能发生删行/重置
        // 用 record 对应的业务 ID 打开详情。
    });
});
```

菜单回调中的索引属于源模型，不要再进行分页映射。

菜单非阻塞，关闭后销毁。请在 `prepareContextMenu` 的同步槽中添加动作，不保留裸 `QMenu*`。如果 `contextMenuRequested` 或 `prepareContextMenu` 的同步槽销毁了表格或菜单，本次弹出流程立即结束。`contextMenuRequested` / `sourceActivated` 输出源索引，`mapToSource` / `mapFromSource` 显式跨两层代理映射。普通记录不在当前页或已过滤时，`mapFromSource` 返回无效索引。

输入筛选文本后等待 250 ms 自动应用。在筛选框中按 Return 或小键盘 Enter 会立即应用筛选并取消待发操作，保留 `returnPressed` 信号，且不会触发外层对话框的默认按钮。无效正则通过 `filterRejected` 报错，表格保留上次有效的表达式和列。等待期间筛选栏显示“待应用”，表头位置保持不变。工具栏下方显示非法筛选、无数据和无匹配提示，辅助描述同步更新。源模型插入或移动列时筛选跟随原字段，删除目标列时清空筛选并恢复全部列。待应用或无效筛选期间，导出按钮不可用，`exportCsv()` 也返回 `false`。CSV 的选区导出支持单元格选择，以所属行去重；过滤结果导出每条记录仅一次，当前页导出包含该页固定记录。使用 `QSaveFile` 提交，写入/提交失败返回 `false`，避免留下半个目标文件。

平面表格用 `AdvancedTable::setSourceModel()` 接入数据。树表使用 `TreeTable`，其中 `setModel()` 借用源模型、`sourceModel()` 返回该模型，`model()` 返回展示代理。通过 `QAbstractProxyModel::mapToSource()` / `mapFromSource()` 转换索引；汇总行没有源索引，不参与选中、编辑或业务记录操作。`clearColumnAggregations()` 或 `setGroupSummaryEnabled(false)` 隐藏汇总，源数据与角色保持原样；数据库服务端排序/分页、千万级虚拟数据、Excel 公式引擎不由这个 UI 类隐式实现，应用仍应提供适合业务的数据模型。

表格接入示例位于 `examples/widgets_demo/pages/PagedTablePage.cpp`。

### 分页交互

跳页和单元格激活会消费已处理的 Return 或小键盘 Enter，不触发外层对话框的默认按钮。

底栏由公开的 Pagination 控件提供（见下节）：摘要靠左，每页条数、首页、上一页、页码、下一页、尾页、跳转作为一组靠右，导出按钮与最后一行对齐。当前页使用主色实心按钮并保持选中语义，普通页码为静默按钮，悬停、按下、禁用和键盘焦点沿用 NativeStyle；只有一页或没有数据时不显示页码与跳页。跳转框内容居中，在 Enter 或失焦时提交，编辑多个数字不会逐位翻页；翻页后保留可用的键盘焦点。摘要使用次要文字色，悬停显示当前页条数和固定记录说明；宽度不足 560 逻辑像素时摘要自动缩短为“N 条”，完整信息仍保留在悬停说明中。

页码布局按当前可用宽度和字体重新测量：

- 页码按钮至少按三位数预留宽度，页码较大时自动扩展；页码导航和编辑框按实际内容所需宽度分组。
- 优先保留连续页码窗口；空间受限时减少相邻页数量，必要时仅保留当前页。摘要、每页条数、跳转和页码导航按空间分行，仍可使用翻页按钮和跳转。
- `windowSize` 与 `sideCount` 决定可显示的最大页码数和当前页附近的范围。页码按钮复用时保留可见的原焦点页，原页消失时转到当前页。零页或单页时整组翻页、跳转隐藏。

`AdvancedTable::setPaginationConfig()` 调整页码窗口大小和当前页两侧数量，`setPageSizeSelectorVisible()` / `setJumpControlVisible()` 单独控制次要入口。

![窄屏分页](images/pagination.png)

用户管理示例通过 `table->setPaginationConfig({6, 2, true})` 启用详细分页。独立分页使用 `pager->setConfig({6, 2, true})`。第三个字段 `detailed` 默认关闭。开启时，每页条数放在左侧，摘要、页码、跳页框和 GO 在右侧。首尾页由数字按钮表示。页码随真实记录数计算，窄窗可折行。关闭网格后可调用 `table->view()->setRowSeparatorsVisible(true)` 单独显示横线。

### 独立分页 Pagination

缩小总页数时，控件先将当前页调整至合法范围，再发送 `pageCountChanged`。若页码被调整且回调未另行切换页码，随后发送 `currentPageChanged`。回调中主动改页会直接通知新页码，外层不会重复发送。

表格之外也可单独使用分页控件，例如卡片列表或自建模型视图。控件不访问模型，只发出页码和每页条数变化；`currentPage` 从 0 开始，与 `PagedProxyModel` 一致。

```cpp
#include <basewidgets/Views/Pagination.h>

auto* pager = new basewidgets::Pagination(parent);
pager->setPageCount(totalRows / pageSize + (totalRows % pageSize ? 1 : 0));
pager->setPageSize(50);
pager->setSummaryText(QString("共 %1 条 · 第 %2/%3 页").arg(total).arg(page + 1).arg(pages));
connect(pager, &basewidgets::Pagination::currentPageChanged, receiver, [](int page) {
    // page 从 0 开始；按业务重新查询或翻页。
});
connect(pager, &basewidgets::Pagination::pageSizeChanged, receiver, [](int size) {
    // 更新每页条数并回到第一页。
});
```

- `setCurrentPage` 越界时夹取到 `[0, pageCount-1]`；`setPageCount(0)` 收敛到第 0 页并禁用跳转。只有一页时自动隐藏页码和跳页，避免一排禁用按钮。
- `setPageSize` 拒绝非正数；`setPageSizeOptions` 忽略非法和重复值，全部非法时返回 `false` 并保留旧选项。每页条数、跳转框和页码按钮按当前字体及最大数值动态留白，页码区的槽位数取实际可用宽度。大字体或长数字无法排成一行时，摘要、每页条数、跳转和翻页自动分行。
- `setSummaryVisible`、`setPageSizeVisible`、`setJumpVisible`、`setFirstLastVisible` 分别控制入口。窄窗口先分行、减少相邻页码。仍放不下时暂时收起首页和尾页，保留上一页、当前页和下一页。窗口变宽后按原配置恢复。未打开的标签页在首次分配宽度前按单行估高。
- `setSummaryText` 接受单行纯文本。摘要过长时只在绘制时省略，`summaryText()` 与辅助名称保留原文。悬停默认显示完整摘要，`setSummaryToolTip` 可单独指定说明，传空字符串恢复默认提示。
- 运行时切换语言会刷新分页自带的标签、按钮提示与辅助名称，业务摘要由调用方翻译。切换语言、字号或更新摘要时，跳页框保留正在输入的页码，按 Enter 或移开焦点后才跳页。
- 摘要与字段标签使用主题次要文字色；主题切换时自动更新调色板，页码和当前页保持主对比度。
- 页码按钮支持鼠标和键盘；焦点优先保留对应页码按钮，原页码不可见时回到当前页。控件在用户切换页码时立即发信号，不启动动画或定时器。

### 导出筛选结果

`exportFilteredCsv()` 与内置导出按钮共用路径选择和写入流程。选择文件时先补齐 `.csv`，再确认最终覆盖路径。用户取消不发信号。若选择期间源模型被替换或重置、原有结果变为空、列结构或生效筛选改变，控件保留原文件并发出一次 `exportFailed(path, error)`。成功时 `exportCompleted(path, rows)` 给出最终路径和筛选后的总行数。直接调用 `exportCsv()` 或 `exportCsvToFile()` 使用传入路径，不追加后缀。没有源模型或有效列时返回 `false`，有列且零行时仍可导出表头。

```cpp
// 工具栏保留一个入口，导出所有筛选结果，与高亮、勾选及分页无关。
table->setExportButtonVisible(false);
QObject::connect(exportAction, &QAction::triggered, table, &basewidgets::AdvancedTable::exportFilteredCsv);
```

Demo 高级表格将次要操作收进“更多”，通过既有公开接口接线。固定操作使用 `selectedSourceRows()`，跨页批量操作使用 `checkedSourceRows()`，两者独立。界面布局调整不改变代理映射、CSV 默认筛选范围、页码或固定记录上限。

## 通用仪表

`CircularGauge`、`CompassGauge`、`AttitudeMeter` 直接使用 QPainter，统一由 ThemeTokens 适配明暗主题。它们只展示调用方数值，不创建内部采样/动画定时器。

仪表按[应用界面缩放](design.md#应用界面缩放)调整绘制和建议尺寸。外层布局应使用当前 `minimumSizeHint()`，给仪表预留足够空间。设置固定高度时需随比例更新。

### 数据及绘制约定

#### CircularGauge

- `setRange(min,max)`：有限且严格递增，跨度必须可表示。无效设置返回 false 并保持原状态。
- `setValue`：有限值夹取到量程；NaN/Inf 切为无数据，最后有限值保留但不绘制读数指示。
- `setValueAvailable(false)`：显示“— / 无数据”，不伪装成 0；正常值更新恢复可用。
- `GaugeRange` 使用实际业务值；按起点排序、裁剪到量程。重叠或非有限区间整组拒绝；最多 64 段。
- 区间为 `[start,end)`，量程最大值属于最后一段。改变量程会重新裁剪已有区间。
- 阈值带在外圈，当前值轨道在内圈，两者不互相覆盖。状态用文字补充，不仅依赖颜色。
- 目标值为独立标记和“目标”文字；有限输入夹取，非有限输入清除。
- 数值从默认 225° 顺时针到 -45°，针、弧、刻度、目标共用 `angleForValue`。
- `setAngles(start,end)` 为原子设置，扫角为 30–330°；不能用闭合的 360° 混淆最小与最大。
- 小尺寸下采用数值/弧/量程摘要；正常尺寸保留主刻度并避免标签与中央读数碰撞。
- 刻度循环有上限；0 个次刻度合法。过密步长自动退化为均分，避免渲染线程卡死。
- 默认色来自 ThemeTokens，显式颜色传 QColor() 可恢复主题。字体使用逻辑像素，按空间拟合并省略过长文字。
- 不创建内部计时器，不对业务数据做平滑或预测；`valueChanged` 仅在真实有限值变化时发出。

#### CompassGauge

- 北=0°、东=90°、顺时针增加；有限角度按 360° 归一化。
- 方位刻度固定，指针表示航向。数字按最近整数显示为 000°–359°，accessibleDescription 保留一位小数。
- `setValue(int)` 保留为 `setHeading(double)` 的兼容入口。无数据隐藏指针并显示“—”。

#### AttitudeMeter

- pitch 正值抬头，地平线向下；限制为 [-90°,90°]。
- roll 正值右倾，归一化到 [-180°,180°)。`setAttitude` 原子更新两轴。
- 仅地平线/俯仰梯旋转，机体参考符号和外围刻度固定；蓝/棕为天空/地面语义色。
- 无数据不保留伪造的水平地平线。控件只显示输入姿态，不提供传感器融合。

### 转速仪表示例

```cpp
#include <basewidgets/Gauges/CircularGauge.h>
auto* gauge = new basewidgets::CircularGauge(parent);
gauge->setDisplayMode(basewidgets::CircularGauge::DisplayMode::Needle);
gauge->setTitle("电机转速");
gauge->setUnit("rpm");
gauge->setRange(0, 8000);
gauge->setTickCount(4);
gauge->setRanges({
    {0, 6000, QColor("#67C23A"), 5, "工作区间"},
    {6000, 7200, QColor("#E6A23C"), 5, "高转速"},
    {7200, 8000, QColor("#F56C6C"), 5, "超限"}
});
gauge->setTargetValue(6000);
gauge->setValue(3200);
```

### 设计与示例

弧形适合完成量/单指标概览，指针适合量程内读数。阈值由业务显式提供；完成量默认使用主色，高完成率不自动表示危险。目标、阈值和当前值分别绘制，避免相互覆盖。

信息层级参考资料（没有引入对应运行库）：

- [Grafana Gauge](https://grafana.com/docs/grafana/latest/panels-visualizations/visualizations/gauge/)
- [Highcharts Solid Gauge](https://www.highcharts.com/demo/gauges/solid)
- [Highcharts 示例源](https://github.com/highcharts/highcharts/blob/master/samples/highcharts/demo/gauge-solid/demo.js)

`examples/widgets_demo/pages/GaugesPage.cpp` 展示完成量/目标、温度阈值、转速、航向、姿态、无数据与禁用状态。自动演示默认关闭，隐藏时停计时器，显示时遵从用户开关。

容量、网速和业务进度类仪表见[数据管理仪表](#数据管理与采集监控)。

## 数据管理与采集监控

下列代码为接线片段，假定已创建控件，并由业务提供 parent、时间戳与快照变量。

这些控件展示业务提供的容量、速率、任务和核验快照，不访问本机磁盘、网卡或数据库，也不自动执行任务。仪表使用 QPainter/ThemeTokens，历程图使用 QCustomPlot。所有 QWidget 更新在 GUI 线程调用。

| 类 | 公开头文件 | 业务含义 |
|---|---|---|
| DashboardPanel | `Containers/DashboardPanel.h` | 居中标题色带及内容布局 |
| MetricCard / DistributionRing | `Gauges/DashboardMetrics.h` | 指标卡、分段环图和图例 |
| ShareRow / ActionSummary | `Containers/DashboardRows.h` | 占比进度行、带操作的双行摘要 |
| StorageDonutMeter | `Gauges/StorageDonutMeter.h` | 已用 / 总量的整环容量占比，IEC 或 SI 单位 |
| StorageCapacityMeter | `Gauges/StorageCapacityMeter.h` | 容量分类、可用量与警戒线 |
| TransferRateMeter | `Gauges/TransferRateMeter.h` | 接收/发送速率与累计计数基准 |
| RateHistoryPlot | `Charts/RateHistoryPlot.h` | 网络、磁盘、索引等指标历程 |
| TaskQueueDashboard | `Gauges/DataManagementDashboards.h` | 各处理阶段的任务状态 |
| DataQualityDashboard | `Gauges/DataManagementDashboards.h` | 核验覆盖率与通过率 |
| AcquisitionStatusPanel | `Gauges/AcquisitionStatusPanel.h` | 采集状态、丢样率与剩余可录时长 |

### 数据管理首页与面板

`widgets_demo --theme sg-blue --dashboard` 打开“总览”页，展示四张指标卡、丢包率图、双存储集群、数据类型分布及任务/最近操作分区；顶层页面切换由 demo 外壳的左侧目录统一提供。[响应式网格](widgets.md#视图与布局)按宽度调整列数。中间图表和底部面板的纵向拉伸权重分别为 3 和 2，高度不足时滚动查看。

`widgets_demo --dashboard` 默认选用 sg-blue。展开「状态监控 → 存储状态」查看双集群示例，展开「权限管理 → 用户管理」查看筛选和分页操作。可用 `--theme light` 等参数指定另一套配色。数据仅用于演示，账号编辑、启停与删除保存在内存中，重置密码只展示反馈。219 条记录按每页 16 条计算共 14 页。

`DashboardPanel` 使用居中纯文本标题和细边框。用 `headerActions()->addWidget(widget)` 在标题右侧添加汇总标签或操作按钮，布局指针归面板持有。新控件在 GUI 线程创建，构造参数为可选的父控件。通过布局接管子控件，切换主题保留快照。

```cpp
#include <basewidgets/Gauges/DashboardMetrics.h>
#include <basewidgets/Containers/DashboardRows.h>
using namespace basewidgets;

auto* card = new MetricCard(parent);
card->setMetric("峰值带宽", "77.0", "MB/s", "最近10分钟", MetricCard::Symbol::Pulse);
auto* ring = new DistributionRing(parent);
ring->setDistribution(2000, {{"原始数据", 140}, {"索引", 60}}, "TB", "已用容量");
auto* share = new ShareRow(parent);
share->setShare("原始数据", "140 TB", 70);
```

- `MetricCard` 的值和单位独立排版，图形可选 Documents、Pie、Pulse、Layers。图形是装饰，数值由调用方提供。完整文字保留在提示和无障碍名称中。
- `DistributionRing` 初始空白，`percent()` 初值为 0。总量须为有限正数，分类值须有限且非负，合计不得超过总量。环段按分类占已用量的比例绘制，中心和图例百分比以总容量为分母。空列表表示零使用量。单位只作文本后缀。
- `ShareRow::setShare` 接收有限的 0～100 百分数。两种数值接口拒绝非法快照时返回 false 并保留原值。
- `ActionSummary::setSummary(title, first, second, action, icon)` 设置标题、两行摘要、按钮文字及图标。借用 `button()` 连接 `QPushButton::clicked`，导航和业务处理由调用方负责。

```cpp
#include <basewidgets/Containers/DashboardPanel.h>
#include <basewidgets/Gauges/StorageDonutMeter.h>
#include <QVBoxLayout>

// parent 由调用者提供。布局拥有加入的子控件，contentLayout() 返回借用指针。
auto* panel = new basewidgets::DashboardPanel("实时存储集群", parent);
auto* ring = new basewidgets::StorageDonutMeter;
ring->setUnitSystem(basewidgets::StorageDonutMeter::UnitSystem::SI);
ring->setCapacity(200000000000000ULL, 2000000000000000ULL); // 200 TB / 2 PB = 10%
panel->contentLayout()->addWidget(ring);
```

### StorageDonutMeter

当主题主色与轨道色相同时，容量环保留主色表示已用容量，剩余部分使用主色与背景的混合色。指标卡饼图在同色时使用第二组图表色突出扇区，叠层图标采用分级明暗和轮廓线。

- `setCapacity(usedBytes, totalBytes)` 输入字节，先已用、后总量；与分类条形表的接口顺序不同。`used > total` 返回 false，完整保留上一快照。
- `(0,0)` 表示未知，显示破折号；`capacityAvailable()` 为 false，`percent()` 返回 NaN。`(0,正数)` 是有效的 0%。
- 默认 IEC（1024，KiB/MiB/TiB）；SI 使用 1000（kB/MB/TB）。单位切换只改变格式，不修改原始字节值；`usedText()/totalText()` 可供外部标签复用。
- 最大支持 `quint64`，比值先转换再计算，不做可能溢出的整数乘法。控件没有隐式报警、动画、轮询或业务写入。
- 首页“数据类型分布”的百分比以现有数据总量为分母，三类合计 100% 不表示存储空间已满；磁盘容量占比由上方容量环单独表达。

### StorageCapacityMeter

输入总容量和具名分类字节数，最多 16 类，名称唯一；超总量或累加溢出被拒绝。
剩余量按 total-used 计算；`total=0` 且分类为空表示未知；`total>0` 且分类为空表示全部容量可用。
默认警戒线 90%，可修改。色块和图例都可以选择，鼠标在同一有效目标按下并释放，或使用方向键后 Enter/Space，发出 `segmentSelected(index,name,bytes)`。空闲区 index=-1，容量未知不可选。分类较多、窗口窄或大字体时，图例按可用宽度换列并提供滚动条，键盘选中项自动滚入视口；极小和零字节分类也可从图例选取。长名称保留完整悬停提示和辅助描述。快照更换、按下后移出或禁用会取消尚未释放的点击。

```cpp
meter->setCapacity(totalBytes, {{"原始录音", rawBytes, {}},
                               {"处理结果", resultBytes, {}},
                               {"索引", indexBytes, {}}});
```

### TransferRateMeter

累计计数接口接受字节数和同一基准的秒时间戳：

```cpp
meter->setLinkCapacity(1e9); // 每方向 1 Gbit/s，仅为显式配置，不是自动测得的链路能力
meter->addCounters(t0, rx0, tx0); // 首帧基准，没有速率
meter->addCounters(t1, rx1, tx1); // (counter1-counter0)/(t1-t0)
```

- 首帧、计数器下降/回绕和超过 maximumSampleGap（默认 30 秒）都会重建基准，不显示负值或尖峰。
- 不猜测计数器位宽；重新建立基准后需下一帧才能得到有效速率。
- 数据源只有直接速率时可 `setRates(time,rxBytesPerSecond,txBytesPerSecond)`；切换回计数模式会重新取基准。
- `ratesUpdated` 始终输出 bytes/s。Mbps = bytes/s × 8 / 1e6；MiB/s = bytes/s / 1048576。
- 配置链路容量为每方向容量，接收/发送分别显示占用比例，不将全双工两个方向相加。
- 计时和过期判定由业务负责；没有新数据时可 `setStale(true)`，控件不隐式读取系统时钟/网卡。

### RateHistoryPlot

`setVisibleSeconds(seconds)` 在不清空历史点的情况下调整跟随和复位窗口，范围为大于 0 且不超过 30 天的有效坐标跨度。手动浏览期间保留当前视口。`setAreaFill(index, true)` 为已添加的序列开启跟随曲线颜色的渐变填充，默认关闭。索引从 0 开始，关闭时恢复无填充。两者参数非法均返回 false。

适合网络吞吐、磁盘读写、索引文件数/s 等不等间隔指标。一个图内所有曲线使用同一单位。
时间戳严格递增、容量 2–8192 点/曲线、最多 16 曲线；NaN 或超 gapSeconds 的间隔显示断线。
曲线单位不会自动随速率仪表的显示单位改变，业务接线时需显式换算。

```cpp
plot->configure(300, 60, "吞吐 (MiB/s)");
plot->addSeries("接收"); plot->addSeries("发送");
connect(meter, &basewidgets::TransferRateMeter::ratesUpdated, plot,
        [plot](double t,double rx,double tx) {
    plot->appendValues(t, {rx/1048576., tx/1048576.});
});
```

### TaskQueueDashboard

```cpp
#include <basewidgets/Gauges/DataManagementDashboards.h>
using namespace basewidgets;

auto* tasks = new TaskQueueDashboard(parent);
tasks->setQueues({
    {"import", "录音导入", 12, 3, 280, 5},
    {"index", "索引构建", 24, 4, 240, 2},
    {"archive", "归档迁移", 60, 2, 120, 0}
});
// 状态顺序：排队、运行、成功、失败。id 用于业务联动，不用标题作为主键。
connect(tasks, &TaskQueueDashboard::stateActivated, receiver,
        [](const QString& id, TaskQueueDashboard::State state) { /* 筛选任务列表 */ });
```

最多 12 个队列，ID 必须非空、唯一，队列名非空，四种计数求和不得溢出。更新失败保留原快照。每队列完成率为 `(成功 + 失败) / 总任务数`，失败单列红色显示。不同处理阶段可能涉及同一录音，因此不把多个队列相加虚构全局进度。空队列显示“暂无任务”，不显示 100%。

支持鼠标在同一有效状态目标按下并释放、左右/上下方向键、Enter/Space 激活，焦点在快照重排后仍按稳定 ID 保留。移出目标、禁用、删除目标或重排后释放位置对应其他 ID 均取消点击。内置复制快照菜单，`prepareContextMenu` 可追加重试、详情等业务动作；库不自动重试/删除真实任务。

### DataQualityDashboard

```cpp
auto* quality = new DataQualityDashboard(parent);
DataQualitySnapshot snapshot;
snapshot.total = 10000;
snapshot.valid = 7800;
snapshot.missing = 12;
snapshot.corrupt = 5;
snapshot.duplicate = 80;
snapshot.observedAt = backendSnapshotTime; // 不填则明确显示“未提供采样时间”
quality->setSnapshot(snapshot);
```

类别互斥：有效、缺失、损坏、重复；未核验量由总量扣除这些类别得到。业务后端需要先定义分类优先级，不能把同一条记录同时算入有效和重复。

- 覆盖率 = 已核验 / 总量。
- 通过率 = 有效 / 已核验。
- 质量分类鼠标按下并释放同一有效类别后才发出 `categoryActivated`；移出、禁用或清除时取消。
- 无总量、未开始核验等场景返回 NaN、显示“—”；`clear()` 是“尚未采样”，合法全零快照是“空数据集”。
- 拒绝类别和超总量及整数溢出；支持计数点击/键盘分类选择和 `prepareContextMenu`，可联动文件列表或校验任务。
- 完整快照可通过 tooltip、无障碍描述及复制菜单读取；窄宽度绘制省略过长文本，保持比例和分类准确。

### 采集状态与剩余时长

`AcquisitionStatusPanel::setStatus` 接收 AcquisitionStatus，状态为 Idle/Recording/Paused/Disconnected。无效快照整体拒绝。

- `receivedSamples` 不包含 `lostSamples`，丢样率为 `lost / (received + lost)`；没有计数时返回 NaN。
- 累计计数的统计口径由业务统一，例如所有通道样点总数，不混用帧数和样点数。
- `totalBytes=0` 表示容量未知；预计剩余时间为 `freeBytes / writeBytesPerSecond`，输入实际写入 B/s，不按采样率猜测压缩码率。
- 容量或速率未知时返回 NaN，不显示无穷或伪造可录时间；额外预留空间策略由业务提供。

ADC RMS/Peak、DC、峰均比和削波使用 `SignalQualityMeter`，详见[水声数据约定](charts.md#波形与频谱)。

### 数据管理与采集监控示例

`examples/widgets_demo/pages/DataManagementPage.cpp` 演示容量/网速、任务队列、数据质量和三类速率历程；`AcousticPage.cpp` 演示采集状态。示例均为模拟快照。

跨线程按需注册 StorageSegment、AcquisitionStatus、DataQualitySnapshot 等值类型，不从工作线程调用仪表。
