cmake_minimum_required(VERSION 3.20)
project(engine_ui C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)

# CI / コマンドラインから -DHAJIMU_INCLUDE_DIR=... で上書き可能
if(NOT HAJIMU_INCLUDE_DIR)
    if(EXISTS "${CMAKE_SOURCE_DIR}/../../jp/include/hajimu_plugin.h")
        set(HAJIMU_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/../../jp/include")
    elseif(EXISTS "/usr/local/include/hajimu/hajimu_plugin.h")
        set(HAJIMU_INCLUDE_DIR "/usr/local/include/hajimu")
    else()
        set(HAJIMU_INCLUDE_DIR "${CMAKE_SOURCE_DIR}/include")
    endif()
endif()
message(STATUS "HAJIMU_INCLUDE_DIR = ${HAJIMU_INCLUDE_DIR}")

add_library(engine_ui SHARED
    src/eng_ui.c
    src/plugin.c
)

target_include_directories(engine_ui PRIVATE
    ${HAJIMU_INCLUDE_DIR}
    ${CMAKE_SOURCE_DIR}/include
)

if(UNIX AND NOT APPLE)
    target_link_libraries(engine_ui PRIVATE m)
endif()

set_target_properties(engine_ui PROPERTIES
    OUTPUT_NAME "engine_ui"
    SUFFIX ".hjp"
    PREFIX ""
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}"
)

include(CTest)
if(BUILD_TESTING)
    add_executable(test_widget_values tests/test_widget_values.c src/eng_ui.c)
    target_include_directories(test_widget_values PRIVATE include vendor)
    if(UNIX AND NOT APPLE)
        target_link_libraries(test_widget_values PRIVATE m dl pthread)
    endif()
    add_test(NAME test_widget_values COMMAND test_widget_values)
endif()

if(BUILD_TESTING)
    add_executable(test_panes tests/test_panes.c src/eng_ui.c)
    target_include_directories(test_panes PRIVATE include)
    if(UNIX AND NOT APPLE)
        target_link_libraries(test_panes PRIVATE m)
    endif()
    add_test(NAME test_panes COMMAND test_panes)
endif()

if(BUILD_TESTING)
    add_executable(test_workspace tests/test_workspace.c src/eng_ui.c)
    target_include_directories(test_workspace PRIVATE include)
    if(UNIX AND NOT APPLE)
        target_link_libraries(test_workspace PRIVATE m)
    endif()
    add_test(NAME test_workspace COMMAND test_workspace)
endif()
