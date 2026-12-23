cmake_minimum_required(VERSION 3.20)

project(ChoiceEvangelion
    VERSION 0.1
    DESCRIPTION "选择困难症患者福音战士 - 一个快速做决定的随机选择工具"
    LANGUAGES CXX)

# 单配置生成器默认使用 Release，避免忘记指定构建类型时得到未优化的程序。
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "构建类型" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(CEV_BUILD_GUI "构建 Windows 桌面界面" ON)
option(CEV_BUILD_TESTS "构建单元测试" ON)

# 所有可执行文件统一输出到 <build>/bin，方便本地打包和 CI 收集产物。
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
foreach(config IN ITEMS Debug Release RelWithDebInfo MinSizeRel)
    set(CMAKE_RUNTIME_OUTPUT_DIRECTORY_${config} "${CMAKE_BINARY_DIR}/bin")
endforeach()

# 静态运行库：生成单文件 exe，不依赖额外的 MSVC/MinGW 运行库 DLL。
if(MSVC)
    set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")
endif()

file(MAKE_DIRECTORY "${CMAKE_BINARY_DIR}/generated/cev")
configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/src/core/version.hpp.in"
    "${CMAKE_BINARY_DIR}/generated/cev/version.hpp"
    @ONLY)

add_library(cev_warnings INTERFACE)
if(MSVC)
    target_compile_options(cev_warnings INTERFACE /W4 /permissive- /utf-8)
else()
    target_compile_options(cev_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

function(cev_common_settings target)
    target_link_libraries(${target} PRIVATE cev_warnings)
    if(MINGW)
        target_link_options(${target} PRIVATE
            -static
            -static-libgcc
            -static-libstdc++
            "$<$<CONFIG:Release>:-s>")
    endif()
endfunction()

# ---------------------------------------------------------------------------
# 可移植核心：范围解析、整数解析、随机数生成。不依赖任何操作系统 API。
# ---------------------------------------------------------------------------
add_library(cev_core STATIC
    src/core/integer.cpp
    src/core/range.cpp
    src/core/random_engine.cpp)
target_include_directories(cev_core PUBLIC
    "${CMAKE_CURRENT_SOURCE_DIR}/src"
    "${CMAKE_BINARY_DIR}/generated")
target_compile_features(cev_core PUBLIC cxx_std_17)
cev_common_settings(cev_core)

# ---------------------------------------------------------------------------
# 命令行前端：参数解析保持可移植，真正的入口只负责输入输出。
# ---------------------------------------------------------------------------
add_library(cev_cli STATIC
    src/cli/command_line.cpp)
target_link_libraries(cev_cli PUBLIC cev_core)
cev_common_settings(cev_cli)

add_executable(cev
    src/cli/main.cpp)
target_link_libraries(cev PRIVATE cev_cli cev_core)
if(WIN32)
    target_sources(cev PRIVATE src/platform/windows/console_utf8.cpp)
    target_compile_definitions(cev PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX)
endif()
cev_common_settings(cev)

install(TARGETS cev RUNTIME DESTINATION bin)

# ---------------------------------------------------------------------------
# Windows 桌面前端：原生 Win32，只依赖上面的可移植核心。
# ---------------------------------------------------------------------------
if(WIN32 AND CEV_BUILD_GUI)
    file(TO_CMAKE_PATH "${CMAKE_CURRENT_SOURCE_DIR}" CEV_RC_DIR)
    configure_file(
        "${CMAKE_CURRENT_SOURCE_DIR}/src/platform/windows/resource.rc.in"
        "${CMAKE_CURRENT_BINARY_DIR}/resource.rc"
        @ONLY)

    add_executable(ChoiceEvangelion WIN32
        src/platform/windows/gui_main.cpp
        src/platform/windows/main_window.cpp
        "${CMAKE_CURRENT_BINARY_DIR}/resource.rc")
    target_compile_definitions(ChoiceEvangelion PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _WIN32_WINNT=0x0A00
        WINVER=0x0A00)
    target_link_libraries(ChoiceEvangelion PRIVATE cev_core user32 gdi32 comctl32)
    cev_common_settings(ChoiceEvangelion)
    install(TARGETS ChoiceEvangelion RUNTIME DESTINATION bin)
elseif(CEV_BUILD_GUI)
    message(STATUS "桌面界面当前仅支持 Windows，跳过 ChoiceEvangelion GUI。")
endif()

# ---------------------------------------------------------------------------
# 测试
# ---------------------------------------------------------------------------
include(CTest)
if(BUILD_TESTING AND CEV_BUILD_TESTS)
    add_executable(cev_tests tests/test_main.cpp)
    target_link_libraries(cev_tests PRIVATE cev_core cev_cli)
    cev_common_settings(cev_tests)

    add_test(NAME cev_unit_tests COMMAND cev_tests)
    add_test(NAME cev_cli_integration
        COMMAND "${CMAKE_COMMAND}"
            -DCEV_EXE=$<TARGET_FILE:cev>
            -P "${CMAKE_CURRENT_SOURCE_DIR}/tests/cli_integration.cmake")
endif()
