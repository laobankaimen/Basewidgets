find_package(Qt5 5.11 REQUIRED COMPONENTS Test)
add_library(basewidgets_test_suites STATIC
    TestSuites.cpp
    Typography/TestTypography.cpp
    Core/TestCore.cpp
    Inputs/TestInputs.cpp
    Containers/TestContainers.cpp
    Dialogs/TestDialogs.cpp
    Views/TestViews.cpp
    Charts/TestCharts.cpp
    Gauges/TestGauges.cpp
    Acoustics/TestAcoustics.cpp
)
target_link_libraries(basewidgets_test_suites PUBLIC BaseWidgets Qt5::Test)
target_compile_definitions(basewidgets_test_suites PRIVATE BASEWIDGETS_SOURCE_DIR="${QtAdvancedUI_SOURCE_DIR}" BASEWIDGETS_GENERATED_RCC="${BASEWIDGETS_GENERATED_RCC}")
if(UI_BUILD_TESTS)
    add_executable(basewidgets_tests TestMain.cpp)
    target_link_libraries(basewidgets_tests PRIVATE basewidgets_test_suites)
    if(WIN32)
        add_custom_command(TARGET basewidgets_tests POST_BUILD COMMAND ${CMAKE_COMMAND} -E copy_if_different $<TARGET_FILE:BaseWidgets> $<TARGET_FILE_DIR:basewidgets_tests>)
    endif()
    foreach(suite Typography Core Inputs Containers Dialogs Views Charts Gauges Acoustics)
        add_test(NAME basewidgets.${suite} COMMAND basewidgets_tests ${suite})
        set_tests_properties(basewidgets.${suite} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
    endforeach()
endif()

option(UI_TEST_TRANSLATIONS "Extract and verify a real Qt Linguist translation fixture" OFF)
if(UI_TEST_TRANSLATIONS)
    get_target_property(_qmake Qt5::qmake IMPORTED_LOCATION)
    get_filename_component(_qt_bin "${_qmake}" DIRECTORY)
    find_program(BW_LUPDATE lupdate HINTS "${_qt_bin}")
    find_program(BW_LRELEASE lrelease HINTS "${_qt_bin}")
    if(NOT BW_LUPDATE OR NOT BW_LRELEASE)
        message(FATAL_ERROR "UI_TEST_TRANSLATIONS requires Qt 5 lupdate and lrelease")
    endif()
    set(_qm "${CMAKE_CURRENT_BINARY_DIR}/desktop_en.qm")
    set(_ts "${CMAKE_CURRENT_BINARY_DIR}/desktop_en.ts")
    file(GLOB_RECURSE _translation_sources CONFIGURE_DEPENDS
        "${PROJECT_SOURCE_DIR}/src/*.cpp" "${PROJECT_SOURCE_DIR}/src/*.h"
        "${PROJECT_SOURCE_DIR}/interface/basewidgets/*.h")
    add_custom_command(OUTPUT "${_qm}"
        COMMAND ${CMAKE_COMMAND} -E copy "${CMAKE_CURRENT_SOURCE_DIR}/Typography/desktop_en.ts" "${_ts}"
        COMMAND "${BW_LUPDATE}" -I interface src interface/basewidgets -no-obsolete -locations none -ts "${_ts}"
        COMMAND "${BW_LRELEASE}" -nounfinished "${_ts}" -qm "${_qm}"
        WORKING_DIRECTORY "${PROJECT_SOURCE_DIR}"
        DEPENDS ${_translation_sources} "${CMAKE_CURRENT_SOURCE_DIR}/Typography/desktop_en.ts" VERBATIM)
    add_custom_target(basewidgets_translation_fixture DEPENDS "${_qm}")
    add_dependencies(basewidgets_test_suites basewidgets_translation_fixture)
    target_compile_definitions(basewidgets_test_suites PRIVATE BW_TEST_QM="${_qm}")
endif()
