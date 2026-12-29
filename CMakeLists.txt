cmake_minimum_required(VERSION 3.16)

project(QtAdvancedUI VERSION 1.0.1 LANGUAGES CXX)

# Global C++ standard and Qt auto tools
set(CMAKE_CXX_STANDARD 14)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

# Options
option(UI_BUILD_EXAMPLES "Build Qt Advanced UI examples" ON)
option(UI_BUILD_TESTS "Build standalone library tests (requires Qt Test)" OFF)
option(UI_DEMO_CHECKS "Enable widgets_demo --verify and --check-layout (requires Qt Test)" OFF)
option(UI_ENABLE_PLUGIN_RELEASE "Enable legacy plugin release workflow" OFF)
option(UI_ENABLE_CPACK "Enable CPack packaging targets" ON)

if(UI_DEMO_CHECKS AND NOT UI_BUILD_EXAMPLES)
    message(FATAL_ERROR "UI_DEMO_CHECKS requires UI_BUILD_EXAMPLES=ON.")
endif()

# MSVC UTF-8 source encoding
add_compile_options($<$<CXX_COMPILER_ID:MSVC>:/utf-8>)

# The public support matrix is Qt >= 5.11 and < 6 on Windows/Linux.
# Svg is a build-time dependency of the theme resource pipeline; consumers only
# need Core/Gui/Widgets/PrintSupport through the exported target.
set(_basewidgets_qt_components Core Gui Widgets PrintSupport Svg)
find_package(Qt5 5.11 REQUIRED COMPONENTS ${_basewidgets_qt_components})
set(QT_VERSION_MAJOR 5)
set(BASEWIDGETS_QT_VERSION "${Qt5Core_VERSION}")
if(NOT BASEWIDGETS_QT_VERSION)
    set(BASEWIDGETS_QT_VERSION "${Qt5Core_VERSION_STRING}")
endif()
if(NOT BASEWIDGETS_QT_VERSION)
    message(FATAL_ERROR "Cannot determine the build-time Qt Core version for the installed package.")
endif()
message(STATUS "BaseWidgets: Using Qt5 ${BASEWIDGETS_QT_VERSION} (${Qt5_DIR})")

list(APPEND CMAKE_MODULE_PATH "${PROJECT_SOURCE_DIR}/cmake")
if(UI_ENABLE_PLUGIN_RELEASE)
    message(STATUS "BaseWidgets: Using LEGACY plugin release workflow (UI_ENABLE_PLUGIN_RELEASE=ON)")
    include(../com.plugin.releases/plugin_framework_release.cmake)
    PF_PUBLISH_FLOW_BEGIN(ENABLE_AUTO_BUILD)
else()
    message(STATUS "BaseWidgets: Using CMake/CPack release workflow (UI_ENABLE_PLUGIN_RELEASE=OFF)")
    include(package/package)
endif()

# Unified output directories (baselib-style): runtime -> bin/<Config>, shared objects -> lib
set(CMAKE_LIBRARY_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/lib)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR}/bin)

# 内部资源生成器不依赖 BaseWidgets，先建立工具→资源→UI 库的单向依赖。
include(resources/resources)

# Subdirectories
add_subdirectory(src)
if(UI_BUILD_TESTS OR UI_DEMO_CHECKS)
    enable_testing()
    add_subdirectory(tests)
endif()
if(UI_BUILD_EXAMPLES)
    add_subdirectory(examples)
endif()


if(UI_ENABLE_PLUGIN_RELEASE)
    PF_PUBLISH_TARGET("BaseWidgets")
endif()

if(UI_BUILD_EXAMPLES AND UI_DEMO_CHECKS)
    enable_testing()
    add_test(NAME widgets_behavior COMMAND widgets_demo --verify)
    set_tests_properties(widgets_behavior PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    function(add_layout_test width height dpr)
        set(name layout_${width}x${height}_dpr${dpr})
        add_test(NAME ${name} COMMAND widgets_demo --check-layout ${width} ${height})
        set_tests_properties(${name} PROPERTIES LABELS "ui-layout"
            ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_FONT_DPI=96;QT_SCALE_FACTOR=${dpr}")
    endfunction()
    foreach(dpr 1 1.25 1.5)
        add_layout_test(2560 1440 ${dpr})
    endforeach()
    foreach(dpr 1 1.25 1.5 1.75 2)
        add_layout_test(3840 2160 ${dpr})
    endforeach()
endif()
if(UI_BUILD_TESTS OR UI_DEMO_CHECKS)
    if(UI_BUILD_EXAMPLES)
        foreach(mode catalog workspace)
            add_test(NAME demo_${mode} COMMAND widgets_demo --${mode} --smoke-test)
            set_tests_properties(demo_${mode} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
        endforeach()
    endif()
    if(NOT UI_ENABLE_PLUGIN_RELEASE AND NOT CMAKE_CROSSCOMPILING)
        add_test(NAME package_consumer
            COMMAND ${CMAKE_COMMAND}
                "-DSOURCE_DIR=${PROJECT_SOURCE_DIR}" "-DBUILD_DIR=${CMAKE_BINARY_DIR}"
                "-DCONFIG=$<CONFIG>" "-DQT_DIR=${Qt5_DIR}"
                "-DPACKAGE_DIR=${BASEWIDGETS_CMAKE_CONFIG_DIR}"
                "-DGENERATOR=${CMAKE_GENERATOR}" "-DPLATFORM=${CMAKE_GENERATOR_PLATFORM}"
                "-DTOOLSET=${CMAKE_GENERATOR_TOOLSET}" "-DCOMPILER=${CMAKE_CXX_COMPILER}"
                -P ${PROJECT_SOURCE_DIR}/cmake/package/check_consumer.cmake)
    endif()
endif()
