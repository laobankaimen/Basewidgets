#include <basewidgets/Inputs/DashboardActionButton.h>
#include <basewidgets/Containers/FilterBar.h>
#include <basewidgets/Inputs/DashboardNavButton.h>
#include <basewidgets/Core/DashboardTitleBar.h>
#include <basewidgets/Containers/DashboardUsage.h>
#include <basewidgets/Containers/DashboardStatusBar.h>
#include <basewidgets/Containers/DashboardPanel.h>
#include <QLineEdit>
#include <QHBoxLayout>
#include <basewidgets/Containers/DashboardRows.h>
#include <basewidgets/Gauges/DashboardMetrics.h>
#include <basewidgets/Views/DashboardNavigation.h>
#include <basewidgets/Views/TableCellFactory.h>
#include <basewidgets/Charts/RateHistoryPlot.h>
#include <QTableView>
#include <basewidgets/Core/UiScaleManager.h>
#include <basewidgets/Core/UiLayout.h>
#include <basewidgets/Core/PopupPlacement.h>
#include <basewidgets/Core/ResponsiveBreakpoint.h>
#include <basewidgets/Core/WindowPlacement.h>
#include <basewidgets/Containers/ResponsiveGridLayout.h>
#include <basewidgets/Containers/Frame.h>
#include <QApplication>
#include <basewidgets/Inputs/TextActionButton.h>
#include <basewidgets/Inputs/FormField.h>
#include <basewidgets/Containers/ValidationSummary.h>
#include <basewidgets/Containers/ResultState.h>
#include <basewidgets/Charts/StyledPlot.h>
#include <basewidgets/Dialogs/DialogUtils.h>
#include <basewidgets/Core/NativeStyle.h>
#include <QVBoxLayout>
#include <QWidget>
#include <basewidgets/Core/StyleManagerAdapter.h>
#include <basewidgets/Inputs/Label.h>
#include <basewidgets/Inputs/PushButton.h>
#include <basewidgets/Inputs/RangeSlider.h>
#include <basewidgets/Inputs/SearchableComboBox.h>
#include <basewidgets/Inputs/MultiSelectComboBox.h>
#include <basewidgets/Views/TreeTable.h>
#include <basewidgets/Views/AdvancedTable.h>
#include <QStandardItemModel>
#include <QAbstractProxyModel>
#include <basewidgets/Dialogs/LoginDialog.h>
#include <basewidgets/Containers/Toast.h>

int main(int argc, char* argv[])
{
    basewidgets::StyleManagerAdapter::EnableHighDpi();

    QApplication app(argc, argv);
    app.setStyle(new basewidgets::NativeStyle(basewidgets::StyleMetrics::Density::Compact));
    basewidgets::StyleManagerAdapter::initialize();
    auto* style = qobject_cast<basewidgets::NativeStyle*>(app.style());
    if (!style || style->metrics().density != basewidgets::StyleMetrics::Density::Compact) return 6;

    if (app.arguments().contains(QStringLiteral("--verify"))) {
        auto* scale = basewidgets::UiScaleManager::instance();
        if (!scale->setScaleFactor(1.25) || basewidgets::UiMetrics::dp(16)!=20 || !scale->setScaleFactor(1.0)) return 20;
        basewidgets::DashboardPanel panel("Filter");
        auto* filters=new basewidgets::FilterBar;
        filters->addField("Name",new QLineEdit(filters));
        filters->actions()->addWidget(new basewidgets::PushButton("Apply"));
        panel.contentLayout()->addWidget(filters);
        panel.headerActions()->addWidget(new basewidgets::Label("Demo"));
        basewidgets::DashboardTitleBar heading;
        basewidgets::DashboardActionButton start;
        start.setText("Start");
        basewidgets::DashboardNavButton entry;
        entry.setKind(basewidgets::DashboardNavButton::Kind::Group);
        basewidgets::DashboardSidebarHandle handle;
        basewidgets::DashboardUsage usage;
        usage.setUsage("CPU",30);
        basewidgets::DashboardStatusBar dashboardStatus;
        dashboardStatus.setUtilization("Memory",50);
        basewidgets::DashboardNavigation nav;
        nav.setSidebarWidth(193);
        nav.setCollapsed(true);
        nav.setCollapsed(false);
        nav.addSection("Metrics");
        nav.addEntry("Overview",42);
        nav.selectEntry(42);
        if(nav.getCurrentButton()!=42) return 81;
        basewidgets::MetricCard card;
        card.setMetric("Count","12","","Today",basewidgets::MetricCard::Symbol::Layers);
        basewidgets::ActionSummary action;
        action.setSummary("Tasks","2","1","Open",{});
        basewidgets::ShareRow share;
        basewidgets::DistributionRing ring;
        if(!ring.setDistribution(20,{{"A",2}},"GB","Used") ||
           !share.setShare("A","2 GB",ring.percent())) return 82;
        QStandardItemModel rows(1,1);
        QTableView view;
        view.setModel(&rows);
        basewidgets::TableCellFactory::install(&view,0,[](const QPersistentModelIndex&){ return new QWidget; });
        if(!view.indexWidget(rows.index(0,0))) return 83;
        basewidgets::RateHistoryPlot history;
        history.addSeries("Rate");
        if(!history.setVisibleSeconds(30) || !history.setAreaFill(0,true)) return 84;
        QWidget host;
        scale->resetScale(&host);
        if (!scale->isAutoScaleEnabled(&host) || basewidgets::UiScaleManager::recommendedScale({3840,2160})!=1.5) return 21;
        {
            basewidgets::Frame page;
            auto* grid = new basewidgets::ResponsiveGridLayout(&page, {180, 8}, 2);
            basewidgets::UiLayout::bindMargins(grid, 6);
            basewidgets::WindowPlacement::resizeToDesign(&page, {240, 150});
            basewidgets::ResponsiveBreakpoint threshold(&page, 320);
            if (!threshold.isCompact() || grid->spacing() != basewidgets::UiMetrics::dp(&page, 8)) return 23;
            const QRect area(0, 0, 400, 300);
            if (!area.contains(basewidgets::PopupPlacement::geometry({360,250,30,30}, area, {180,90}))) return 24;
        }
        auto* manager = basewidgets::StyleManagerAdapter::instance();
        for (const QString& theme : {QStringLiteral("light"), QStringLiteral("dark"), QStringLiteral("sg-blue")})
            if (!manager->setCurrentTheme(theme) || !manager->updateTheme()) return 1;
        basewidgets::RangeSlider range;
        range.setRange(10, 50); range.setMaximum(5);
        if (range.minimum() != 5 || range.maximum() != 5) return 2;
        basewidgets::SearchableComboBox combo;
        combo.addItem(QStringLiteral("Station"), 42);
        if (combo.currentData().toInt() != 42) return 3;
        basewidgets::MultiSelectComboBox multiple;
        multiple.setOptions({QStringLiteral("Station A"),QStringLiteral("Station B")});
        multiple.setSelectedOptions({QStringLiteral("Station B")});
        if (multiple.selectedOptions()!=QStringList{QStringLiteral("Station B")}) return 7;
        QStandardItemModel records;
        basewidgets::AdvancedTable table;
        // 空模型应直接通知失败，不进入模态选择。
        int failures=0;
        QObject::connect(&table,&basewidgets::AdvancedTable::exportFailed,[&failures] { ++failures; });
        table.exportFilteredCsv();
        if (failures!=1) return 23;
        records.setColumnCount(1);
        table.setSourceModel(&records);
        if (!table.setStretchColumn(0) || table.stretchColumn()!=0) return 22;
        auto* group=new QStandardItem(QStringLiteral("Group"));
        records.appendRow(group); group->appendRow(new QStandardItem(QStringLiteral("5")));
        basewidgets::TreeTable tree; tree.setModel(&records); tree.setColumnAggregation(0,basewidgets::TreeTable::Sum);
        auto* proxy=qobject_cast<QAbstractProxyModel*>(tree.model());
        if (!proxy || tree.sourceModel()!=&records || group->rowCount()!=1 || proxy->rowCount(proxy->mapFromSource(group->index()))!=2) return 8;
        basewidgets::LoginDialog login;
        int refreshes = 0;
        QObject::connect(&login, &basewidgets::LoginDialog::captchaRefreshRequested, &login, [&] { ++refreshes; });
        login.setCaptchaVisible(true); login.refreshCaptcha();
        if (refreshes != 2) return 4;
        host.resize(400, 240); host.show();
        auto* toast = basewidgets::Toast::show(&host, QStringLiteral("Installed API"));
        if (!toast || !toast->isVisible()) return 5;
        toast->dismiss();
        basewidgets::FormField field(&host);
        basewidgets::ValidationSummary summary(&host);
        summary.setFields({&field,&field});
        field.setError("Required");
        int activated=0;
        QObject::connect(&summary,&basewidgets::ValidationSummary::fieldActivated,&host,
                         [&](basewidgets::FormField* f){ if (f==&field) ++activated; });
        auto* link=summary.findChild<basewidgets::TextActionButton*>();
        if (!link || summary.errorCount()!=1) return 9;
        link->click(); if (activated!=1) return 10;
        basewidgets::ResultState status(&host);
        status.setState(basewidgets::ResultState::State::Failed);
        status.setDescription("Offline");
        QObject::connect(&status,&basewidgets::ResultState::retryRequested,&host,[&]{ ++activated; });
        auto* retry=status.findChild<QPushButton*>("EmptyStateAction");
        if (!retry || status.description()!="Offline") return 11;
        retry->click(); if (activated!=2) return 12;
        basewidgets::StyledPlot plot; plot.setWheelZoomModifiers(Qt::ControlModifier);
        if (plot.wheelZoomModifiers()!=Qt::ControlModifier) return 13;
        if (!basewidgets::DialogUtils::saveFileWithSuffix(nullptr,{},{},{},"/").isEmpty()) return 14;
        return 0;
    }

    QWidget window;
    window.setWindowTitle("BaseWidgets Package Consumer");

    auto* layout = new QVBoxLayout(&window);
    auto* label = new basewidgets::Label("Loaded from find_package(BaseWidgets)");
    auto* button = new basewidgets::PushButton("Package consumer demo");

    layout->addWidget(label);
    layout->addWidget(button);

    window.resize(420, 160);
    window.show();
    return app.exec();
}
