cmake_minimum_required(VERSION 3.15)

project(ace-chip8 VERSION 0.0.1 LANGUAGES CXX)

set(EXE_NAME ace-chip8)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

add_compile_definitions(TOML_EXCEPTIONS=0)

set(SOURCE_FILES
    src/main.cpp
    src/app.hpp
    src/app.cpp
    src/args.hpp
    src/args.cpp
    src/interpreter.h
    src/interpreter.cpp
    src/interface.h
    src/interface.cpp
    src/timer.h
    src/timer.cpp
    src/random.h
    src/random.cpp
    src/applog.h
    src/applog.cpp
    src/screen.h
    src/screen.cpp
    src/assembly.h
    src/assembly.cpp
    src/keyboard.h
    src/keyboard.cpp
    src/sound.h
    src/sound.cpp
    src/toml_impl.cpp
)

set(EXPECTED_BUILD_TESTS OFF CACHE BOOL "tl::expected tests" FORCE)
set(ARGPARSE_BUILD_TESTS OFF CACHE BOOL "argparse tsts" FORCE)
set(SPDLOG_USE_STD_FORMAT ON CACHE BOOL "spdlog use std::format" FORCE)

include(cmake/raylib.cmake)
include(cmake/rlimgui.cmake)
include(cmake/imgui_club.cmake)

add_subdirectory(external/spdlog)
add_subdirectory(external/argparse)
add_subdirectory(external/expected)
add_subdirectory(external/magic_enum)
add_subdirectory(external/nativefiledialog-extended)
add_subdirectory(external/tomlplusplus)

add_executable(${EXE_NAME} ${SOURCE_FILES})

target_link_libraries(${EXE_NAME} spdlog)
target_link_libraries(${EXE_NAME} argparse)
target_link_libraries(${EXE_NAME} expected)
target_link_libraries(${EXE_NAME} magic_enum)
target_link_libraries(${EXE_NAME} rlimgui)
target_link_libraries(${EXE_NAME} nfd)
target_link_libraries(${EXE_NAME} tomlplusplus::tomlplusplus)

target_include_directories(${EXE_NAME} PUBLIC external/rlimgui)
