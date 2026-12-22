#pragma once
#include <basewidgets/Dialogs/ColorPicker.h>
#include <basewidgets/Inputs/MultiSelectComboBox.h>
#include <QListView>
#include <QDoubleSpinBox>
#include <basewidgets/Containers/LoginWidget.h>
#include <basewidgets/Dialogs/LoginDialog.h>
#include <basewidgets/Core/CustomTitleBar.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/ThemeTokens.h>
// 库级测试共用依赖与渲染辅助。

#include <QtTest>
#include <QGraphicsOpacityEffect>
#include <QMouseEvent>
#include <QApplication>
#include <basewidgets/Gauges/CircularGauge.h>
#include <basewidgets/Gauges/CompassGauge.h>
#include <basewidgets/Gauges/AttitudeMeter.h>
#include <basewidgets/Containers/DashboardPanel.h>
#include <basewidgets/Gauges/StorageDonutMeter.h>
#include <basewidgets/Acoustics/DemonAnalysis.h>
#include <basewidgets/Charts/BeamPlots.h>
#include <basewidgets/Charts/LofarDemonPlots.h>
#include <basewidgets/Charts/RateHistoryPlot.h>
#include <basewidgets/Charts/SampledGraph.h>
#include <basewidgets/Gauges/StorageCapacityMeter.h>
#include <basewidgets/Gauges/DataManagementDashboards.h>
#include <QContextMenuEvent>
#include <QShortcut>
#include <basewidgets/Gauges/TransferRateMeter.h>
#include <QScopedPointer>
#include <basewidgets/Acoustics/AcousticAnalysis.h>
#include <basewidgets/Charts/AcousticWaveformPlot.h>
#include <basewidgets/Charts/AcousticSpectrumPlot.h>
#include <basewidgets/Charts/AcousticSpectrogramPlot.h>
#include <basewidgets/Charts/RecordingTimelinePlot.h>
#include <basewidgets/Gauges/SignalQualityMeter.h>
#include <basewidgets/Gauges/AcquisitionStatusPanel.h>
#include <cmath>
#include <QComboBox>
#include <QDirIterator>
#include <QGridLayout>
#include <QGroupBox>
#include <QFile>
#include <QLabel>
#include <QLineEdit>
#include <QMenu>
#include <QPainter>
#include <QScrollBar>
#include <QSignalSpy>
#include <QSpinBox>
#include <QStyleOption>
#include <QTabWidget>
#include <QTabBar>
#include <basewidgets/Containers/TabWidget.h>
#include <basewidgets/Dialogs/DialogUtils.h>
#include <QTemporaryDir>
#include <QTextEdit>
#include <QToolButton>
#include <QTreeWidget>
#include <QPointer>
#include <QResource>
#include <QScrollArea>
#include <QToolBar>
#include <QStatusBar>
#include <QWindow>
#include <QFileSystemModel>
#include <QDialogButtonBox>
#include <QTreeView>
#include <basewidgets/Containers/StatusBar.h>
#include <basewidgets/Core/FramelessWidgetWindow.h>
#include <basewidgets/Core/WindowPlacement.h>
#include <basewidgets/Core/ScreenWindow.h>
#include <basewidgets/Core/MultiScreenWorkspace.h>
#include <QScreen>
#include <QJsonDocument>
#include <QJsonObject>
#include <QJsonArray>
#include <basewidgets/Core/FramelessDialog.h>
#include <basewidgets/Core/CustomTitleBar.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Inputs/ElidedLabel.h>
#include <basewidgets/Inputs/DateRangePicker.h>
#include <basewidgets/Views/NavigationList.h>
#include <basewidgets/Views/AdvancedTable.h>
#include <QStandardItemModel>
#include <QAbstractItemModelTester>
#include <QSortFilterProxyModel>
#include <QClipboard>
#include <basewidgets/Views/TableView.h>
#include <limits>
#include <basewidgets/Core/NativeStyle.h>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Core/ThemeTokens.h>
#include <basewidgets/Inputs/CheckBox.h>
#include <basewidgets/Inputs/LineEdit.h>
#include <basewidgets/Inputs/BusyIndicator.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/ToolButton.h>
#include <basewidgets/Inputs/RadioButton.h>
#include <basewidgets/Inputs/Slider.h>
#include <basewidgets/Inputs/ProgressBar.h>
#include <basewidgets/Inputs/ToggleSwitch.h>
#include <basewidgets/Inputs/SegmentedControl.h>
#include <basewidgets/Inputs/FilterChip.h>
#include <basewidgets/Containers/MessageBanner.h>
#include <basewidgets/Containers/Toast.h>
#include <basewidgets/Containers/EmptyState.h>
#include <basewidgets/Inputs/FormField.h>
#include <basewidgets/Inputs/SearchableComboBox.h>
#include <basewidgets/Inputs/RangeSlider.h>
#include <basewidgets/Views/Pagination.h>
#include <QCompleter>
#include <basewidgets/Inputs/StatusBadge.h>
#include <basewidgets/Inputs/NotificationBell.h>
#include <basewidgets/Views/NotificationModel.h>
#include <basewidgets/Containers/NotificationPanel.h>
#include <basewidgets/Containers/AboutWidget.h>
#include <basewidgets/Dialogs/NotificationPopup.h>
#include <basewidgets/Dialogs/AboutDialog.h>
#include <basewidgets/Inputs/SearchEdit.h>
#include <basewidgets/Inputs/CopyField.h>
#include <basewidgets/Containers/CollapsibleSection.h>
#include <QIntValidator>
#include <QInputMethodEvent>
#include <basewidgets/Views/ListView.h>
#include <basewidgets/Views/TreeTable.h>

using namespace basewidgets;

namespace {
class TestSlider : public Slider {
public:
    using Slider::Slider;
    QStyleOptionSlider option() const { QStyleOptionSlider o; initStyleOption(&o); return o; }
};
class TestToolButton : public ToolButton {
public:
    QStyleOptionToolButton option() const { QStyleOptionToolButton option; initStyleOption(&option); return option; }
};

class TestProgress : public ProgressBar {
public:
    QStyleOptionProgressBar option() const { QStyleOptionProgressBar o; initStyleOption(&o); return o; }
};

static QImage render(QWidget& widget)
{
    QImage image(widget.size(), QImage::Format_ARGB32_Premultiplied);
    image.fill(Qt::transparent);
    widget.render(&image);
    return image;
}

// Validate rendered theme combinations, not just individual RGB constants.
static double contrastRatio(const QColor& first, const QColor& second)
{
    auto luminance = [](const QColor& color) {
        auto linear = [](double value) {
            return value <= .04045 ? value / 12.92 : std::pow((value + .055) / 1.055, 2.4);
        };
        return .2126 * linear(color.redF()) + .7152 * linear(color.greenF()) + .0722 * linear(color.blueF());
    };
    const double a = luminance(first), b = luminance(second);
    return (qMax(a, b) + .05) / (qMin(a, b) + .05);
}

static bool writeThemeFixture(const QString& fileName, const QByteArray& data)
{
    if (!QDir().mkpath(QFileInfo(fileName).absolutePath())) return false;
    QFile file(fileName);
    return file.open(QIODevice::WriteOnly) && file.write(data) == data.size();
}

}
