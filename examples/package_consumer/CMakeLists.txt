cmake_minimum_required(VERSION 3.16)

project(basewidgets_package_consumer LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC ON)

find_package(BaseWidgets CONFIG REQUIRED)

if(DEFINED BASEWIDGETS_EXPECT_ASSETS)
    if(BASEWIDGETS_EXPECT_ASSETS AND NOT IS_DIRECTORY "${BaseWidgets_ASSETS_DIR}")
        message(FATAL_ERROR "Installed Assets must expose their directory")
    elseif(NOT BASEWIDGETS_EXPECT_ASSETS AND NOT "${BaseWidgets_ASSETS_DIR}" STREQUAL "")
        message(FATAL_ERROR "An SDK without Assets must expose an empty assets directory")
    endif()
endif()

add_executable(package_consumer_demo
    main.cpp
)

target_link_libraries(package_consumer_demo PRIVATE BaseWidgets::BaseWidgets)

if(WIN32)
    add_custom_command(TARGET package_consumer_demo POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            $<TARGET_FILE:BaseWidgets::BaseWidgets> $<TARGET_FILE_DIR:package_consumer_demo>)
endif()

enable_testing()
add_test(NAME installed_api COMMAND package_consumer_demo --verify)
set_tests_properties(installed_api PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
