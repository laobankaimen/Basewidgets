# Exercise the installed public API with and without the optional external RCC.
cmake_minimum_required(VERSION 3.16)

function(run_checked)
    execute_process(COMMAND ${ARGV} RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE error)
    if(NOT result EQUAL 0)
        message(FATAL_ERROR "Package consumer check failed (${result}):\n${output}\n${error}")
    endif()
endfunction()

string(RANDOM LENGTH 10 ALPHABET 0123456789abcdef run_id)
set(work "${BUILD_DIR}/package-consumer-check/${run_id}")
set(prefix "${work}/sdk")
set(config_args)
set(ctest_args)
if(CONFIG)
    list(APPEND config_args --config "${CONFIG}")
    list(APPEND ctest_args -C "${CONFIG}")
endif()
foreach(component Development Runtime)
    run_checked("${CMAKE_COMMAND}" --install "${BUILD_DIR}" --prefix "${prefix}"
        --component "${component}" ${config_args})
endforeach()

file(GLOB_RECURSE private_headers "${prefix}/interface/*_p.h")
if(private_headers)
    message(FATAL_ERROR "Installed private headers: ${private_headers}")
endif()
set(generator_args -G "${GENERATOR}")
if(PLATFORM)
    list(APPEND generator_args -A "${PLATFORM}")
endif()
if(TOOLSET)
    list(APPEND generator_args -T "${TOOLSET}")
endif()
foreach(assets OFF ON)
    if(assets)
        run_checked("${CMAKE_COMMAND}" --install "${BUILD_DIR}" --prefix "${prefix}"
            --component Assets ${config_args})
    endif()
    set(consumer "${work}/consumer-${assets}")
    run_checked("${CMAKE_COMMAND}" -S "${SOURCE_DIR}/examples/package_consumer" -B "${consumer}"
        ${generator_args} "-DCMAKE_CXX_COMPILER=${COMPILER}" "-DCMAKE_BUILD_TYPE=${CONFIG}"
        "-DBaseWidgets_DIR=${prefix}/${PACKAGE_DIR}" "-DQt5_DIR=${QT_DIR}"
        "-DBASEWIDGETS_EXPECT_ASSETS=${assets}")
    run_checked("${CMAKE_COMMAND}" --build "${consumer}" ${config_args})
    run_checked("${CMAKE_COMMAND}" -E chdir "${consumer}" "${CMAKE_CTEST_COMMAND}" ${ctest_args} --output-on-failure)
    message(STATUS "Installed consumer passed: Assets=${assets}")
endforeach()
