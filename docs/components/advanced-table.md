# 高级表格

[文档首页](../README.md)

模型链保持 `业务模型 → QSortFilterProxyModel → PagedProxyModel → TableView`。控件不拥有业务模型，模型应有明确的应用/页面父对象。

```cpp
#include <basewidgets/Views/AdvancedTable.h>
#include <basewidgets/Views/TableView.h>

using namespace basewidgets;
auto* table = new AdvancedTable(parent);
table->setSourceModel(recordingModel);
table->setPresentationMode(AdvancedTable::PresentationMode::Paged);
table->setPageSize(50);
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

## 固定记录的约定

- 固定的是业务记录及其显示顺序，**不是滚动视口冻结窗格**。同一表格内仍一起滚动。
- 顶部/底部顺序按调用者传入顺序保持；升序、降序和源模型插入不把固定状态转给另一条记录。
- 固定记录遵守筛选；被过滤的记录暂时隐藏，清空筛选后重新出现。
- 固定记录在每页重复，`pageSize` 只计算普通记录。例如每页 50 条普通记录加 3 条固定记录，视图显示 53 条。
- 最多固定 64 条，越界、重复或不同模型的索引使原子设置返回 `false`，保留原配置。
- 删除固定记录后自动移除其显示；源模型 `reset` / 替换会失去持久索引，调用者应按自己的稳定业务 ID 重新查找并设置固定行。库不猜测哪列是主键。
- `pinRows(selectedSourceRows(), Top/Bottom)` 可增量固定；`unpinRows` / `clearPinnedRows` 解除。行头的 ↑ / ↓ 表示固定位置；`PagedProxyModel::PinPositionRole` 便于自定义委托识别。
- 无普通记录但存在固定记录时仍有一页；完全空结果为 0 页；删行导致页码越界时自动收敛。

## 多选勾选与当前页全选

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

## 显示列与恢复

工具栏列菜单和右键“显示列”共用动作。只剩一列可见时，两个入口及“隐藏此列”都禁止隐藏最后一列。“恢复显示已隐藏的列”只处理通过菜单隐藏的列。应用预先用 `view()->hideColumn()` 隐藏的列在菜单中禁用。列显隐不提供数据访问控制，敏感列应由源模型或业务代理排除。

更换模型、重置或变更列结构时关闭旧菜单，释放本轮用户隐藏状态后按新列重建。应用若在运行中接管同一列的显隐，应先恢复用户隐藏状态，再设置应用范围。未定义持久化列 ID，重复标题按当前逻辑列区分。过滤、分页、勾选、固定和导出仍按各自接口执行。

无匹配时可叠放[结果状态](common-widgets.md#结果状态)，将清除动作接回当前表格，无需更换模型。

```cpp
#include <basewidgets/Containers/ResultState.h>

QObject::connect(result, &basewidgets::ResultState::clearFilterRequested,
                 table, [table] { table->setFilterText(QString()); });
```

## 排序、选择、委托与菜单

数值排序应给源模型存数值类型，或通过 `setSortRole` 指定一个数值 role；录音 ID 等字符串不自动强制转数值。`view()`、`header()`、`sortFilterProxy()` 支持 Qt 既有委托、表头调整、排序 role、单元格编辑等扩展。纯单元格数据更新只转发 `dataChanged`，不再整表 reset；结构/排序变化后恢复仍在当前页的源记录选择。

内置右键菜单提供复制单元格/选中行 CSV、选择当前页、升降序、顶部/底部固定、解除固定、列宽自适应、显隐列与清空筛选。空白处也能打开菜单。`setDefaultContextMenuEnabled(false)` 可只保留业务菜单。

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

输入筛选文本后等待 250 ms 自动应用。在筛选框中按 Return 或小键盘 Enter 会立即应用筛选并取消待发操作，保留 `returnPressed` 信号，且不会触发外层对话框的默认按钮。无效正则通过 `filterRejected` 报错，表格保留上次有效的表达式和列。工具栏下方提示待应用、非法筛选、无数据及无匹配四种状态，辅助描述同步更新。待应用或无效筛选期间，导出按钮不可用，`exportCsv()` 也返回 `false`。CSV 的选区导出支持单元格选择，以所属行去重；过滤结果导出每条记录仅一次，当前页导出包含该页固定记录。使用 `QSaveFile` 提交，写入/提交失败返回 `false`，避免留下半个目标文件。

`AdvancedTable` 是可组合的平面表格入口，树表用 `TreeTable`。`setModel()` 借用源模型、`sourceModel()` 返回该模型，`model()` 返回展示代理。通过 `QAbstractProxyModel::mapToSource()` / `mapFromSource()` 转换索引；汇总行没有源索引，不参与选中、编辑或业务记录操作。`clearColumnAggregations()` 或 `setGroupSummaryEnabled(false)` 隐藏汇总，源数据与角色保持原样；数据库服务端排序/分页、千万级虚拟数据、Excel 公式引擎不由这个 UI 类隐式实现，应用仍应提供适合业务的数据模型。

## 示例

示例：`examples/widgets_demo/pages/PagedTablePage.cpp`。

## 分页交互

底栏由公开的 Pagination 控件提供（见下节）：摘要靠左，每页条数、首页、上一页、页码、下一页、尾页、跳转作为一组靠右，导出按钮与最后一行对齐。当前页使用主色实心按钮并保持选中语义，普通页码为静默按钮，悬停、按下、禁用和键盘焦点沿用 NativeStyle；只有一页或没有数据时不显示页码与跳页。跳转框内容居中，在 Enter 或失焦时提交，编辑多个数字不会逐位翻页；翻页后保留可用的键盘焦点。摘要使用次要文字色，悬停显示当前页条数和固定记录说明；宽度不足 560 逻辑像素时摘要自动缩短为“N 条”，完整信息仍保留在悬停说明中。

页码布局按当前可用宽度和字体重新测量：

- 页码按钮至少按三位数预留宽度，页码较大时自动扩展；页码导航和编辑框按实际内容所需宽度分组。
- 优先保留连续页码窗口；空间受限时减少相邻页数量，必要时仅保留当前页。摘要、每页条数、跳转和页码导航按空间分行，仍可使用翻页按钮和跳转。
- `windowSize` 与 `sideCount` 决定可显示的最大页码数和当前页附近的范围。页码按钮复用时保留可见的原焦点页，原页消失时转到当前页。零页或单页时整组翻页、跳转隐藏。

`AdvancedTable::setPaginationConfig()` 调整页码窗口大小和当前页两侧数量，`setPageSizeSelectorVisible()` / `setJumpControlVisible()` 单独控制次要入口。

![窄屏分页](../images/pagination.png)

## 独立分页 Pagination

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
- `setSummaryVisible`、`setPageSizeVisible`、`setJumpVisible`、`setFirstLastVisible` 分别控制入口；窄宽度下页码窗口收缩为当前页，布局折行，均不影响已经配置的显隐。
- `setSummaryText` 接受单行纯文本。摘要过长时只在绘制时省略，`summaryText()` 与辅助名称保留原文。悬停默认显示完整摘要，`setSummaryToolTip` 可单独指定说明，传空字符串恢复默认提示。
- 运行时切换语言会刷新分页自带的标签、按钮提示与辅助名称，业务摘要由调用方翻译。切换语言、字号或更新摘要时，跳页框保留正在输入的页码，按 Enter 或移开焦点后才跳页。
- 摘要与字段标签使用主题次要文字色；主题切换时自动更新调色板，页码和当前页保持主对比度。
- 页码按钮支持鼠标和键盘；焦点优先保留对应页码按钮，原页码不可见时回到当前页。控件在用户切换页码时立即发信号，不启动动画或定时器。

Demo 高级表格将次要操作收进“更多”，通过既有公开接口接线。固定操作使用 `selectedSourceRows()`，跨页批量操作使用 `checkedSourceRows()`，两者独立。界面布局调整不改变代理映射、CSV 默认筛选范围、页码或固定记录上限。
