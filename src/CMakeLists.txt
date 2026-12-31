# Qt Advanced UI - Widgets library

# Sources
# Public headers are globbed so adding a header cannot silently drift from the
# target source list. CMake 3.16 supports CONFIGURE_DEPENDS.
file(GLOB_RECURSE UI_PUBLIC_HEADERS CONFIGURE_DEPENDS
    "${PROJECT_SOURCE_DIR}/interface/basewidgets/*.h")

set(UI_SOURCES
    # Core
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/NativeStyleMetrics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/UiScaleManager.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/UiLayout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/ResponsiveBreakpoint.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/PopupPlacement.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/StyleManagerAdapter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/NativeStyle.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/ThemeTokens.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/StyledWidget.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/FramelessDialog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/DashboardTitleBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/DashboardNavButton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/CustomTitleBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/ScreenWindow.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/MultiScreenWorkspace.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/WindowPlacement.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Core/FramelessWidgetWindow.cpp
    # Styles
    ${CMAKE_CURRENT_SOURCE_DIR}/Styles/SvgIconEngine.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Styles/QtAdvancedStylesheet.cpp
    # Inputs
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/TextActionButton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/NotificationBell.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/StatusBadge.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/SearchEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/CopyField.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/FilterChip.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/SegmentedControl.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/PushButton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/LineEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/CheckBox.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/RadioButton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/ComboBox.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/Slider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/ElidedLabel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/Label.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/SpinBox.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/ToolButton.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/TextEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/PlainTextEdit.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/DatePicker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/TimePicker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/DateTimePicker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/DateRangePicker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/ProgressBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/ToggleSwitch.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/FormField.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/SearchableComboBox.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/RangeSlider.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/BusyIndicator.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Inputs/MultiSelectComboBox.cpp
    # Containers
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/ValidationSummary.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/ResultState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/LoginWidget.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/NotificationPanel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/AboutWidget.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/CollapsibleSection.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/DashboardPanel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/FilterBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/DashboardNavigation.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/TableCellFactory.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/DashboardRows.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/DashboardMetrics.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/EmptyState.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/MessageBanner.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/GroupBox.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/ResponsiveGridLayout.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/Frame.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/TabWidget.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/ScrollArea.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/MenuBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/ToolBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/StatusBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/DashboardStatusBar.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/ToolBox.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Containers/Toast.cpp
    # Dialogs
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/ColorPickerControls_p.h
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/NotificationPopup.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/LoginDialog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/AboutDialog.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/DialogUtils.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/DialogUtilsFont.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/DialogUtilsInput.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/DialogUtilsMessage.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/ColorPicker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/FontPicker.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Dialogs/FilePicker.cpp
    # Views
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/AdvancedTableUi.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/NotificationModel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/TreeWidget.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/NavigationList.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/ListView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/TreeView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/TableView.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/PagedProxyModel.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/AdvancedTable.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/TreeTable.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Views/Pagination.cpp
    # Charts include acoustic-analysis adapters. Keep these in the full shared
    # library until a separate module's dependency closure is established.
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/SampledGraph.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/BeamPlots.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/RateHistoryPlot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/LofarDemonPlots.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/AcousticWaveformPlot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/AcousticSpectrumPlot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/HistoryHeatmapPlot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/AcousticSpectrogramPlot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/RecordingTimelinePlot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/QCustomplot.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Charts/StyledPlot.cpp
    # Gauges include SignalQualityMeter, which consumes Acoustics.
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/StorageDonutMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/CircularGauge.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/CompassGauge.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/AttitudeMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/DataManagementDashboards.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/StorageCapacityMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/TransferRateMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/SignalQualityMeter.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Gauges/AcquisitionStatusPanel.cpp
    # Acoustics
    ${CMAKE_CURRENT_SOURCE_DIR}/Acoustics/AcousticAnalysis.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/Acoustics/DemonAnalysis.cpp
)

# CMake 3.16 scopes GENERATED per directory; mark the source in the consumer scope too.
set_source_files_properties("${BASEWIDGETS_GENERATED_RESOURCE_CPP}" PROPERTIES GENERATED TRUE)
add_library(BaseWidgets SHARED
    ${UI_PUBLIC_HEADERS}
    ${UI_SOURCES}
    "${BASEWIDGETS_GENERATED_RESOURCE_CPP}"
)
add_library(BaseWidgets::BaseWidgets ALIAS BaseWidgets)
add_dependencies(BaseWidgets basewidgets_resources)

# Export macro
target_compile_definitions(BaseWidgets PRIVATE QTADVANCED_UI_BUILD)

# Include dirs
target_include_directories(BaseWidgets
    PUBLIC
        $<BUILD_INTERFACE:${PROJECT_SOURCE_DIR}/interface>
        $<INSTALL_INTERFACE:interface>
)

# Link deps
target_link_libraries(BaseWidgets
        PUBLIC
        Qt${QT_VERSION_MAJOR}::Core
        Qt${QT_VERSION_MAJOR}::Gui
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::PrintSupport
    PRIVATE
        # Svg is only used by the theme/SVG manager implementation; public headers
        # do not include QtSvg, so consumers do not need this module.
        Qt${QT_VERSION_MAJOR}::Svg
)

# Public headers require C++14, including installed consumers.
target_compile_features(BaseWidgets PUBLIC cxx_std_14)

# C++ standard
set_target_properties(BaseWidgets PROPERTIES
    CXX_STANDARD 14
    CXX_STANDARD_REQUIRED YES
    # QCustomPlot classes are vendored without export annotations. MSVC only
    # exports ACSS_UI_EXPORT symbols by default, so a Windows DLL would hide the
    # QCP API that the public chart classes derive from.
    WINDOWS_EXPORT_ALL_SYMBOLS ON
)

if(MSVC)
    target_compile_options(BaseWidgets PRIVATE /FS)
endif()

# The generated resource source embeds all themes into the shared UI library.
# The optional external RCC is installed for applications that want an override bundle.

# Install rules
if(NOT UI_ENABLE_PLUGIN_RELEASE)
    # Building an install-tree target from a fresh directory must first build the
    # library and its embedded/external resource outputs.
    foreach(_package_target package_dir package_runtime_dir package_development_dir package_assets_dir)
        if(TARGET ${_package_target})
            add_dependencies(${_package_target} BaseWidgets)
        endif()
    endforeach()
    install(FILES "${BASEWIDGETS_GENERATED_RCC}"
        DESTINATION assets COMPONENT ${BASEWIDGETS_COMPONENT_ASSETS})
    install(TARGETS BaseWidgets
        EXPORT BaseWidgetsTargets
        RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR} COMPONENT ${BASEWIDGETS_COMPONENT_RUNTIME}
        LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT ${BASEWIDGETS_COMPONENT_RUNTIME}
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR} COMPONENT ${BASEWIDGETS_COMPONENT_DEVELOPMENT}
    )
    install(DIRECTORY ${PROJECT_SOURCE_DIR}/interface/basewidgets
        DESTINATION interface
        COMPONENT ${BASEWIDGETS_COMPONENT_DEVELOPMENT}
    )
    install(EXPORT BaseWidgetsTargets
        FILE BaseWidgetsTargets.cmake
        NAMESPACE BaseWidgets::
        DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/BaseWidgets
        COMPONENT ${BASEWIDGETS_COMPONENT_DEVELOPMENT}
    )
endif()
