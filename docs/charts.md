# 图表交互与水声分析

[返回项目首页](../README.md)

| 章节 | 快速定位 |
|---|---|
| [图表通用交互](#图表通用交互) | [导航、复位与流式跟随](#导航复位与流式跟随) · [菜单](#扩展右键菜单) · [图片导出](#导出图像) · [选区与联动](#选区与联动) · [通用曲线与主题](#通用曲线与主题) · [大数据绘制与刷新调度](#大数据绘制与刷新调度) · [业务图表入口](#业务图表入口) · [主题序列色与业务颜色](#主题序列色与业务颜色) |
| [波形与频谱](#波形与频谱) | [波形与频谱的控件与计算工具](#波形与频谱的控件与计算工具) · [单位与校准](#单位与校准) · [频谱与统计约定](#频谱与统计约定) · [流式数据与内存](#流式数据与内存) · [时频图](#时频图) · [录音时间线](#录音时间线) · [接入示例](#接入示例) · [波形与频谱示例](#波形与频谱示例) |
| [测向与解调](#测向与解调) | [测向与解调的控件与计算工具](#测向与解调的控件与计算工具) · [多波束与测向历程](#多波束与测向历程) · [LOFAR 与 DEMON](#lofar-与-demon) · [示例、线程与验证](#示例线程与验证) |

## 图表通用交互

公共头文件：`Charts/StyledPlot.h`。所有业务图表共用此交互基础，在 GUI 线程调用。

[应用界面缩放](design.md#应用界面缩放)变化时，StyledPlot 更新与原默认字体相同的坐标轴标题、刻度、图表标题和图例字体。与原默认字体不同的单独设置会保留。缩放界面不改变数据和当前坐标范围。

### 导航、复位与流式跟随

默认左键平移、滚轮缩放；Shift+左键拖拽临时框选放大，双击或 Home 恢复。
右键可切换平移、框选缩放、框选区域、坐标拾取。Esc 取消当前框选。

- `setWheelZoomModifiers(Qt::ControlModifier)` 让普通滚轮交给外层页面，按住 Ctrl 后才缩放。`wheelZoomModifiers()` 返回所需的修饰键组合，默认 `Qt::NoModifier`，保留原有滚轮行为。
- `setNavigationAxes(Qt::Horizontal | Qt::Vertical)` 指定平移、滚轮和框选缩放的轴。
- 波形默认只导航时间轴，其他图表默认双轴；业务可自行修改。
- `setResetRanges(x,y)` 只更新复位基准，不改变当前视口；通用 StyledPlot 在设置初始数据后也可 `captureResetView()`。
- `setViewRanges(x,y)` 用于外部联动，不修改复位基准。若联动来自人工导航，可先 `notifyUserNavigation()` 暂停目标图跟随。
- `coordinateClicked / coordinateHovered` 给出轴坐标；`selectionMade` 返回排序后的选区上下界。
- `viewRangesChanged` 支持同步视口；不同物理单位的横轴不要直接连在一起。
- `userNavigationStarted / viewReset / interactionModeChanged` 可用于同步工具栏和业务控制状态。
- 拖动、框选放大或滚轮实际改变视口后，单次手势发一次 `userNavigationStarted`；流式图表暂停跟随，新数据不会抢回视口。单击拾取、仅选区、过小框选、Esc 取消均保留跟随。双击/Home 复位回到最新缓存并恢复跟随。
- 无垂直滚轮增量、禁用缩放、没有可缩放轴或滚轮未改变视口时，事件继续传给 Qt 父容器。
- 暂停跟随不停止数据接收，也不永久保留超过容量的旧数据。长历史回放应由业务数据源重新加载。

#### 扩展右键菜单

```cpp
connect(plot, &basewidgets::StyledPlot::prepareContextMenu, this,
        [this](QMenu* menu, const QPointF& at) {
    auto* action = menu->addAction(tr("处理此位置"));
    // at 是值，可安全复制；menu 只在本次弹出期间有效，不要缓存它。
    connect(action, &QAction::triggered, this, [this, at] {
        requestBusinessProcessing(at.x(), at.y());
    });
}, Qt::DirectConnection);
```

`prepareContextMenu` 必须在 GUI 线程直接连接。菜单非阻塞弹出，关闭时销毁，图表被删除时也会安全关闭。
子类可覆写 `extendContextMenu` 增加固定功能。`createContextMenu` 返回的菜单由调用者管理。若扩展回调同步销毁图表或菜单，创建过程取消并返回 `nullptr`，调用者应先判空。多个扩展槽共享同一个菜单，建议只增删菜单项，把销毁控件的操作延迟到信号分发结束后。
`saveSnapshot(path,width,height,scale)` 先同步待绘制历史，再同步导出 PNG，返回保存是否成功。

#### 导出图像

右键“导出当前图像 PNG…”使用库内[保存选择器](widgets.md#标准对话框入口)。先补齐 `.png`，再检查最终路径是否已存在。取消不会写文件。目录消失或写入失败时，提示文件名和检查建议，可重新选择位置。选择期间关闭图表会取消本次导出。

程序导出可直接调用 `bool ok = plot->saveSnapshot(path, 1200, 600, 1.0);`。它同步返回结果，文件名、覆盖保护和失败提示由应用处理。该接口在图表滚出视口时也可使用。

#### 选区与联动

```cpp
plot->setInteractionMode(basewidgets::StyledPlot::InteractionMode::RectangleSelect);
connect(plot, &basewidgets::StyledPlot::selectionMade, this,
        [this](double x0, double x1, double y0, double y1) {
    // 对 LOFAR：x 为 Hz，y 为秒；对测向历程：x 为度，y 为秒。
    requestAnalysisForRegion(x0, x1, y0, y1);
});
```

轴范围互相连接时请加业务侧重入保护，并确保时间基准一致。这里只发出选择/定位信号，不自动启动分析、读取文件或控制设备。

### 通用曲线与主题

通用曲线使用 `StyledPlot::addGraph()`，柱状图直接使用 `QCPBars`。StyledPlot 统一处理标题、坐标轴、图例与色标的主题，默认按 30 FPS 合并流式数据更新和绘图区内的滚轮/拖动重绘。
业务图表中的内部 graph/item 由控件持有，不要用继承的 removeGraph/removeItem 替换它们；需要完全自定义画布时使用 StyledPlot。

### 大数据绘制与刷新调度

`StyledPlot::addGraph()` 创建公开的 `SampledGraph`（兼容 QCPGraph 接口）。波形、频谱、DEMON 谱、波束和速率曲线统一使用它，不需要各页面重新抽样。`data()` 仍持有容量内原始数据，显示抽样不改变 FFT、峰值保持、频带积分或原始数据导出。

- 只抽取当前可见区和两侧邻点，按横轴像素分桶；线性、对数、反向轴适用。每像素最多一个桶，总桶数最多 4096。
- 每桶保留首、尾、最小、最大样点，并按原始时间排序。使用极值保留冲击峰，不用均值抹平尖峰。
- NaN/非有限值作为断线处理；极密缺口保守断开，不跨缺口制造连接。每桶最多四个有限点和五个断线标记，输出量受像素宽度限制。
- 放大后重新从原始数据取样，恢复局部细节。散点同样抽样；`scatterSkip` 在抽样后进一步稀疏显示。`SampledGraph::displaySamples()` 可查看显示样点；它不是业务计算的输入。此类始终启用像素抽样，不依赖 QCPGraph 的 `adaptiveSampling` 开关。
- 启用 QCustomPlot 的快速线段路径，避免密集、非整数线宽折线进入 Qt 的昂贵整段描边路径。不改变用户设置的颜色与线宽，也不修改内置 QCustomPlot 源码。

```cpp
#include <basewidgets/Charts/StyledPlot.h>
#include <basewidgets/Charts/SampledGraph.h>

plot->setMaximumFrameRate(30); // 默认 30，允许 1..120；非法值返回 false
// 多通道/多窗口可以按实际预算设为 20；不影响输入的数据采样率。
plot->replot();               // 合并到下一显示帧，不为每次更新排队重绘
plot->replot(basewidgets::QCustomPlot::rpImmediateRefresh); // 仅同步截图/检查等需要立即完成时使用
```

常规更新应使用 `StyledPlot*` 接口；直接经 `QCustomPlot*` 调用其非虚 `replot`、自行创建普通 QCPGraph，或强制立即绘制，会绕过相应优化。轴刻度区、色标等 QCustomPlot 原有交互与窗口 resize/DPI 刷新仍可能触发立即绘制，`maximumFrameRate` 是常规数据/导航调度上限，不是所有 Qt 绘制事件的硬上限。

图表完全滚出视口时，Qt 仍可能报告 `isVisible() == true`。此时若 `visibleRegion()` 为空，排队刷新只记录一次待绘制状态。数据、历史和坐标轴继续更新。即使数据源已暂停，图表重新露出时也会按最新数据补绘。部分露出的图表正常刷新。不要用 `afterReplot` 计数推断接收帧数。需要立即访问最新显示网格或导出图像时，使用 `rpImmediateRefresh` 或 `saveSnapshot()`。

抽样仍需遍历可见的原始样点，数据输入量、通道数及可见图表数量应与设备预算匹配。大块 FFT/文件读取放工作线程，通过批量 queued 信号传到 GUI；不要逐样点发送 GUI 信号。绘制层节流不承担 DSP 或采集队列背压。

声谱/LOFAR/DEMON/测向历程采用有界显示网格和最大值聚合，见[时频图](#时频图)。

### 业务图表入口

- [波形、频谱、时频与录音时间线](#波形与频谱)
- [波束、测向、LOFAR 与 DEMON](#测向与解调)
- [容量、速率与数据管理仪表](data.md#数据管理与采集监控)

### 主题序列色与业务颜色

波形、频谱、测向波束和速率历程的默认曲线使用主题 `seriesColor1` 至 `seriesColor6`，亮暗切换时实时更新。API 中显式传入有效 QColor 时保持业务颜色。

```cpp
// 将本图的 QCPGraph 绑定到第 1 个主题色，保留线型、线宽与已有数据。
plot->setSeriesColor(graph, 0);
// 固定为业务颜色；第三参数传 QColor() 可恢复主题跟随。
plot->setSeriesColor(graph, 0, QColor("#A84874"));
```

`paletteIndex` 从 0 开始，超出 5 循环取色；负数、空指针和其他图的曲线返回 false。直接 setPen 设置其他颜色会退出跟随。删除曲线后主题回调不会继续访问该对象。热力图色标由数据含义决定，保持现有 ColorPreset/门限 API。完整配置步骤见[主题指南](design.md#新增配色模式只改配置)。

## 波形与频谱

图表基于仓库内的 QCustomPlot 2.1.1；统计与频谱计算放在独立的 `Acoustics` 模块。控件不读取采集卡、数据库或录音文件，输入单位和时间基准由业务提供。共用导航、菜单和选区接口见[图表通用交互](#图表通用交互)。

### 波形与频谱的控件与计算工具

| 公开类 | 用途 | 主要 API |
|---|---|---|
| AcousticWaveformPlot | 多通道波形、缺口、双游标 | configure / addChannel / appendSamples / setCursors / setFollowLatest |
| AcousticSpectrumPlot | 单边频谱或 PSD、峰值保持、频带积分 | setFrame / setLogFrequency / setPeakHoldEnabled / bandPowerDb |
| AcousticSpectrogramPlot | 有界滚动时频图、缺帧空行、固定色标 | configure / appendFrame / setLevelRange / cellSelected |
| RecordingTimelinePlot | 多通道录音片段、状态、选中记录 | setRecords / setUtcTimeAxis / selectRecord / recordSelected |
| SignalQualityMeter | ADC RMS/Peak、DC、峰均比、削波、缺样 | setSamples / setStatistics / setDisplayRange |
| AcquisitionStatusPanel | 采集状态、样点丢失、存储余量、预计可录时长 | setStatus / lossPercent / remainingSeconds |
| AcousticAnalysis | 单帧 FFT、统计、线性校准及 PSD 积分 | spectrum / statistics / scaleToMicroPascals / bandPowerDb |

### 单位与校准

- `AcousticUnit::FullScale`：归一化采集值，参考幅值为 1。这里的 RMS dBFS 定义为 `20 log10(rms/1)`；满幅正弦为 -3.0103 dBFS，绝不将它自动标记为水声 SPL。
- `AcousticUnit::Volt`：样本实际单位为 V。功率谱参考 1 V²，PSD 参考 1 V²/Hz。
- `AcousticUnit::RelativeEnvelope`：归一化包络单位，用于 [DEMON](#测向与解调)，不解释为原始声压或 dBFS。
- `AcousticUnit::MicroPascal`：样本实际单位为 μPa。功率谱读数等价于该频点 RMS 相对 1 μPa；PSD 参考 1 μPa²/Hz。**声明单位不执行校准。**
- `scaleToMicroPascals` 只应用调用方给定的正线性倍率（μPa/输入单位）；不猜测水听器灵敏度、前置增益、频响或 ADC 位宽。
- 需要频率相关校准时，应在业务 DSP 层处理，再把正确单位的数据或频谱交给控件。
- `SignalQualityMeter` 专用于归一化 ADC 数据。整数 ADC 正负满幅端点不同的情况，可用自定义 `clippingLevel` 调用 `statistics`，再传入 `setStatistics`。

参考定义与实现对照（未引入这些库为运行依赖）：

- NOAA 海洋声学资料中的水下声压参考值：
  [Understanding Sound in the Ocean](https://www.fisheries.noaa.gov/new-england-mid-atlantic/science-data/understanding-sound-ocean)
- SciPy 官方 `periodogram` 中 spectrum/density 与单边谱定义：
  [periodogram](https://docs.scipy.org/doc/scipy/reference/generated/scipy.signal.periodogram.html)

### 频谱与统计约定

`AcousticAnalysis::spectrum` 使用迭代 radix-2 FFT，输入长度为 16–65536 内的 2 次幂。
支持 rectangular / 周期 Hann，可选去均值。不会隐式重采样、截断、填零或自动补缺样。

令窗后 FFT 为 X，采样率为 fs：

- PSD = `c × |X[k]|² / (fs × Σw²)`。
- Power = `c × |X[k]|² / (Σw)²`。
- DC/Nyquist 的 c=1，其余单边频点 c=2；频率为 `k × fs/N`。
- Power 适合读取对齐频点的正弦均方量；不能把 Hann 窗的 Power 各频点简单相加当作总均方。
- 时域统计 RMS 包含 DC，默认频谱先去均值。Hann 的全频带积分对应窗加权均方；非平稳短记录不应期待它严格等于未加窗时域 RMS²。
- `linearPower` 不施加显示下限；`levelsDb = max(floorDb, 10 log10(linearPower))`。
- `bandPowerDb` **只接受 PSD**，按频点中心落在闭区间内进行 `ΣPSD × Δf` 后再取 dB。
  这是离散频带积分，不是带部分 bin 加权的精确滤波器响应。
- `AcousticSpectrumFrame` 保存 fs、N、窗、去均值、单位和 scaling。接收端验证频率网格、数组长度和线性/dB 数据一致性。
- 频谱输入含 NaN/Inf 时返回 false，不改写已有 output。统计允许忽略这些值，并明确计入 invalidCount。
- 零信号统计的 RMS/Peak 是 -Inf，全部无效时为 NaN；只有图上显示时才采用下限/“—”等表示。
- 当前辅助计算不是 Welch、多窗、波束形成或滤波后 SNR 算法。已有算法可直接提供合法的 frame。

### 流式数据与内存

#### 波形

- `configure(fs, capacity, unit)` 原子配置并清空历史，最多 16 通道，每通道容量 16–1048576 点。
- `appendSamples(channel, startSeconds, samples)` 显式提供块首时间，时间基准由应用统一。
- 重叠/倒序块、Inf、时间精度不足或超容量块被拒绝；NaN 样本保留为断线。
- 跨块时间缺口插入 NaN 断线点；容量包含这些断线点。不会将长缺口画成一条连接线。
- 跟随模式只调整横轴；滚轮/拖动停止跟随。游标模式左键依次放 A/B，关闭平移保留缩放。
- 曲线使用 SampledGraph 按像素保首尾/峰谷抽样，只优化绘制，容量内原始样点与 fitAmplitude/游标测量保持不变。默认按 30 FPS 合并显示更新，详见[大数据绘制](#大数据绘制与刷新调度)。

#### 时频图

- `configure(prototype, historyFrames, framePeriod)` 固定时间间隔和谱配置，容量 2–2048 帧，总单元格不超过 2097152。
- `appendFrame(centerTime, frame)` 时间是窗中心时间，频谱设置必须一致；换通道也应清空/重新配置，避免混合不同来源。
- 非整数 hop 时间戳、重复/倒序帧被拒绝；整 hop 缺帧用透明空行表达。长时间间隙只保留容量内历史，不遍历无限空帧。
- 环形队列在 append 时只保存新行；`afterLayout` 按真实视口和导出尺寸合并更新色图，多帧输入共用一次显示帧。
- 仅处理可见源网格，显示最多 1024×512 单元格，每个显示桶取有限值最大值，避免线谱/目标峰被平均抹除。全缺样桶透明，混合桶显示有效最大值；缩小后不能用显示像素推断每个原始格的有效性。
- `levelAt/binCount/historyCapacity` 始终表示原始历史；`colorMap()->data()` 是显示聚合层，尺寸可随缩放改变，禁止以它的行列号替代原始数据索引。`displayGridSize()` 返回最近重绘的显示尺寸，移出全部数据时返回空尺寸。
- 放大重建局部网格，点击取值仍通过原始坐标定位。显示门限只隐藏显示格，不改原始值。
- 频率横轴为线性 Hz，纵轴为帧中心秒，最新帧在上方。色标固定，不按每一帧自动拉伸。
- 默认关闭插值，避免对缺口和离散频点制造平滑的假象。空行与低电平有明确区分。

#### 录音时间线

- 时间线最多 10000 段/64 通道；记录 ID 唯一，区间严格递增。显示的空白就是没有记录。
- 可选择相对秒或 UTC epoch 秒；UTC 只改变刻度格式，不转换输入数据本身。
- 点击发出记录 ID，业务可据此关联文件、元数据列表或播放器；控件不会自动读文件或播放。记录重叠时命中最后绘制的一条。
- `setRecords` 保留仍存在的选中 ID，按新快照刷新高亮、提示和辅助描述；ID 已删除时清空选择。悬停提示使用实际命中的记录，空白区无提示。程序替换和 `selectRecord` 不发用户选择信号。

采集丢样率与存储余量的分母/未知状态规则见[数据管理仪表](data.md#采集状态与剩余时长)。

### 接入示例

以下为 API 示例，48000、FFT 长度等应改为真实数据元信息；`samples` 是业务提供的数据。

```cpp
#include <basewidgets/Acoustics/AcousticAnalysis.h>
#include <basewidgets/Charts/AcousticWaveformPlot.h>

using namespace basewidgets;
auto* wave = new AcousticWaveformPlot(parent);
wave->configure(48000, 96000, AcousticUnit::FullScale);
int ch = wave->addChannel("Hydrophone 1");
wave->appendSamples(ch, blockStartSeconds, samples);

// 建议在工作线程计算；函数不访问 QWidget/QApplication。
AcousticSpectrumFrame frame;
QString error;
if (AcousticAnalysis::spectrum(fftWindow, 48000, &frame,
        AcousticUnit::FullScale, SpectrumScaling::PowerSpectralDensity,
        AcousticWindow::Hann, true, -160, &error)) {
    // 以下所有图表更新必须在 GUI 线程执行。
    spectrumPlot->setFrame(frame);
    // 只在首次输入或处理参数/通道改变时 configure，不能每帧都清空历史。
    if (spectrogramPlot->historyCapacity() == 0) {
        spectrogramPlot->configure(frame, 128, double(hopSamples)/48000);
        spectrogramPlot->setLevelRange(-120, -20);
    }
    spectrogramPlot->appendFrame(windowCenterSeconds, frame);
}
```

跨线程信号在启动前注册：

```cpp
qRegisterMetaType<basewidgets::AcousticSpectrumFrame>();
qRegisterMetaType<basewidgets::SignalStatistics>();
// 将业务 worker 的信号以 Qt::QueuedConnection 连接到图表/面板的更新 lambda。
// 不要从音频回调或 DSP 工作线程直接调用 QWidget/QCustomPlot。
```

如需压力单位：

```cpp
QVector<double> pressure;
// microPaPerUnit 必须来自你的校准资料，不在控件中设置假定的默认灵敏度。
if (AcousticAnalysis::scaleToMicroPascals(rawSamples, microPaPerUnit, &pressure)) {
    AcousticAnalysis::spectrum(pressure, sampleRate, &frame, AcousticUnit::MicroPascal);
    // PSD 单位为 dB re 1 μPa²/Hz；积分结果才是相应频带的均方声压级。
}
```

### 波形与频谱示例

`examples/widgets_demo/pages/AcousticPage.cpp` 使用 24 kHz 两通道合成信号，包含 750 Hz 线谱、扫频、削波、PSD、缺帧与录音元数据。采样时间来自样点索引，定时器只控制演示速度；自动模拟默认关闭，隐藏时暂停。

## 测向与解调

公共头文件：`Charts/BeamPlots.h`、`Charts/LofarDemonPlots.h`、`Charts/HistoryHeatmapPlot.h` 与 `Acoustics/DemonAnalysis.h`。先阅读[单位与校准约定](#单位与校准)；菜单、选区和视口联动共用[图表交互接口](#图表通用交互)。

### 测向与解调的控件与计算工具

| 类 | 作用 |
|---|---|
| `BeamPatternPlot` | 多束方位响应，按 ID 更新/移除/显隐，游标与拾取 |
| `BearingHistoryPlot` | 方位–时间–响应历程，固定色标和显示门限 |
| `LofarPlot` | 原始声学 PSD 的窄带频率历程 |
| `DemonSpectrumPlot` | 归一化包络调制谱及峰值保持 |
| `DemonHistoryPlot` | 与载频带/抽取参数绑定的调制频率历程 |
| `HistoryHeatmapPlot` | 上述历程共用的均匀横轴、有界环形历史与缺帧显示基础 |
| `DemonAnalysis` | 可在工作线程运行的有限块参考计算 |

### 多波束与测向历程

`BeamPatternPlot` 接收业务已经算好的响应，不实现阵列波束形成：

```cpp
beamPlot->setBearingRange(0, 360);
beamPlot->setLevelRange(-60, 0);
beamPlot->setLevelUnit("归一化波束响应 (dB)");
beamPlot->setBeam("array-A", "阵列 A", angles, responseA);
beamPlot->setBeam("array-B", "阵列 B", angles, responseB);
```

最多 32 束，每束 2–16384 点；角度严格递增，NaN 响应断线。默认角度文字为北=0°、顺时针，
若业务采用正侧视等约定，应修改 `xAxis->setLabel(...)` 并保持所有曲线一致，控件不暗中旋转数据。
修改角度范围前先清空已有曲线，避免旧数据被重新解释。

```cpp
history->configure(0, 360, 361, 256, 0.2, "波束响应 (dB)");
history->setLevelRange(-55, -5);        // 颜色映射上下限
history->setDisplayThreshold(-30);     // 隐藏低于 -30 的值
history->appendFrame(frameCenterTime, angularResponse);
```

色标和门限均可通过右键菜单或外部 UI 调整。`levelAt` 保持原始值；门限不是检测判决，也不做目标跟踪。
`cellSelected/bearingSelected` 的 available 表示原始单元格有数据，不表示它一定通过显示门限。
缺帧/NaN 与被门限隐藏的数据都透明，但可通过原始数据和门限状态区分。

### LOFAR 与 DEMON

#### LOFAR

接受未解调的声学 PSD 帧，显示指定窄带频率范围。与普通 STFT 共用频谱计算，但有明确的 PSD 和原始声学单位约束；不接受归一化包络帧。
颜色、门限、时间缓存与交互来自 HistoryHeatmapPlot。

#### DEMON

参考实现执行：

1. 对有限样本块 FFT，保留指定正频载频带并加倍，负频置零，逆变换得到解析信号。
2. 取包络幅度 `abs(analytic)`，按块均值归一化后减 1。
3. 对归一化包络低通，去除超过 maximumModulationHz 的分量，然后按 decimation 抽取。
4. 对抽取后的包络波动计算窗归一化单边 PSD。

输出单位是 **包络 PSD（dB re 1/Hz）**，不是 dBFS、声压级或载频谱。
归一化去掉了载频带整体增益，不能再用这个结果推断原始声压幅值。

```cpp
basewidgets::DemonSettings settings;
settings.carrierLowerHz = 1500;
settings.carrierUpperHz = 2600;
settings.maximumModulationHz = 100;
settings.decimation = 16;
basewidgets::DemonResult result;
QString error;
// samples 示例长度 4096，fs 示例 8192 Hz；设备参数由业务实际提供。
if (basewidgets::DemonAnalysis::analyze(samples, fs, settings, &result, &error)) {
    // 切回 GUI 线程后更新显示。
    spectrum->setResult(result);
    // 第一次/参数改变时才 configure，不能每帧清历史。
    if (!history->historyCapacity()) history->configure(result, 128, hopSeconds);
    history->appendResult(centerTime, result);
}
```

限制和语义：

- 输入块 256–65536 点、长度为 2 的幂；抽取率也是 2 的幂（1–256），输出至少 16 点。
- 调制上限至少覆盖一个可分辨频点，且不高于输出 Nyquist 的 80%；先低通再抽取，避免高频包络折叠。
- 带内无能量或只剩相对输入 RMS 低于 1e-12 的数值残差时拒绝归一化；这个保护不是业务检测阈值。
- 当前是有限块周期延拓的频域带通/低通，端点可能产生边缘效应，**不是有状态的流式 FIR/IIR**。
- 生产环境可用已有滤波/包络/平均后端提供合法 DemonResult；必须保持单位、频率网格和设置元信息一致。只提供谱时 normalizedEnvelope 可留空，meanEnvelope 未知时保持 NaN，不填造假的均值。
- 载频带、抽取率、调制上限、输入采样率/块长改变时，历程需要重新 configure；不会混合不同处理条件。
- 不自动推断轴频、叶片数、转速、目标类别或跟踪关联。

解析包络的定义可对照 SciPy 官方 Hilbert 文档：
[hilbert](https://docs.scipy.org/doc/scipy/reference/generated/scipy.signal.hilbert.html)
实现没有依赖 SciPy，使用 Qt 容器与 C++ FFT。

### 示例、线程与验证

`examples/widgets_demo/pages/DirectionAnalysisPage.cpp` 演示三束响应、方位历程、窄带 LOFAR、32/64 Hz AM 调制，提供色标、门限与业务菜单扩展。所有数值是合成数据，页面隐藏时暂停模拟。色标上限小于或等于下限时，保留上次有效范围并在结果区提示错误。修正输入或通过图表更新为有效范围后，恢复显示最近的标记或选区信息。

本页普通滚轮浏览页面，Ctrl 加滚轮缩放指针处图表。只有有效导航才暂停跟随。隐藏或最小化后暂停模拟，恢复时尊重原来的运行开关。独立图表的默认滚轮行为见[图表交互](#导航复位与流式跟随)。

模拟定时器每 150 ms 推进一帧。合成信号采样率为 8192 Hz，4096 点分析窗每帧前移 1024 点，信号时间前进 0.125 s。首帧后复用重叠的 3072 点，每帧仍用整个窗口计算 PSD 和 DEMON。完全滚出视口的图表保留数据并[推迟排队绘制](#大数据绘制与刷新调度)，滚回后能看到最新结果和真实缺帧。

整窗测量可使用[可选基准命令](integration.md#测向整窗基准)。验证时在同一台机器上固定编译模式、主题、窗口大小与缩放。打开测向解调页，依次记录暂停、启动后停在顶部、滚到底部、再次暂停四段的进程 CPU 时间与墙钟时间，按二者之比计算单核占用。每段至少观察 20 个定时周期，排除首次加载和滚动过程。对比相同模拟帧数下的 CPU 时间与 `afterReplot` 次数，避免把降低采样频率误判为性能改善。完全滚出视口的图表在稳态下应无排队重绘，停播后滚回仍应显示最新帧、32 Hz 主峰及缺帧间隙。自动化覆盖见 `basewidgets.Charts` 与 `widgets_demo --verify` 中的 `directionSimulationKeepsOffscreenHistory`。

DemonAnalysis 可在工作线程计算，图表更新必须切回 GUI 线程。Qt5 queued 信号接线前按实际传输类型注册 `DemonSettings`、`DemonResult`、`AcousticSpectrumFrame`；菜单扩展必须在 GUI 线程直接连接。
