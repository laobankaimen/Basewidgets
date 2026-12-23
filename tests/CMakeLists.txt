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
