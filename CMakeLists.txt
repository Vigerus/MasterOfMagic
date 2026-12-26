cmake_minimum_required(VERSION 3.25)

set(REMOM_VERSION "0.0.0-dev" CACHE STRING "Version shown in the window title")

project(Magic DESCRIPTION "Master of Magic" LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set_property(GLOBAL PROPERTY USE_FOLDERS ON)

configure_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/remom_version.h.in"
    "${CMAKE_BINARY_DIR}/generated/remom_version.h"
    @ONLY
)
include_directories("${CMAKE_BINARY_DIR}/generated")

# read_props_dir(<library> <out>)   the folder of a library, from <<library>Dir> in props/<library>.props, absolute or relative to the repository. For Windows.
function(read_props_dir library out)
    set(props "${CMAKE_SOURCE_DIR}/props/${library}.props")
    set_property(DIRECTORY "${CMAKE_SOURCE_DIR}" APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS "${props}")
    file(READ "${props}" content)
    if(NOT content MATCHES "<${library}Dir>([^<]+)</${library}Dir>")
        message(FATAL_ERROR "props/${library}.props has no <${library}Dir>")
    endif()
    file(TO_CMAKE_PATH "${CMAKE_MATCH_1}" dir)
    cmake_path(ABSOLUTE_PATH dir BASE_DIRECTORY "${CMAKE_SOURCE_DIR}" NORMALIZE)
    set(${out} "${dir}" PARENT_SCOPE)
endfunction()

# SDL3 does the graphics, input and audio. On Windows its location comes from props/SDL3.props, elsewhere it is the installed one.
if(WIN32)
    read_props_dir(SDL3 _sdl3_dir)
    if(NOT EXISTS "${_sdl3_dir}/cmake/SDL3Config.cmake")
        message(FATAL_ERROR "SDL3 is not in ${_sdl3_dir} -- set SDL3Dir in props/SDL3.props to the unpacked SDL3-devel-<version>-VC.zip")
    endif()
    set(SDL3_DIR "${_sdl3_dir}/cmake" CACHE PATH "Set by props/SDL3.props" FORCE)
endif()
find_package(SDL3 REQUIRED CONFIG)

# GoogleTest is only needed for the tests. Added before the compile options below, so they do not apply to it.
if(WIN32)
    read_props_dir(GoogleTest GOOGLETEST_DIR)
else()
    set(GOOGLETEST_DIR "" CACHE PATH "Folder with the source of GoogleTest, for the tests")
endif()
set(MAGIC_TESTS OFF)
if(GOOGLETEST_DIR AND EXISTS "${GOOGLETEST_DIR}/googletest/CMakeLists.txt")
    set(MAGIC_TESTS ON)
    set(gtest_force_shared_crt ON CACHE BOOL "Same runtime as Magic" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
    add_subdirectory("${GOOGLETEST_DIR}" "${CMAKE_BINARY_DIR}/generated/GoogleTest" EXCLUDE_FROM_ALL SYSTEM)
    set_target_properties(gtest gtest_main PROPERTIES FOLDER "Third party")
    enable_testing()
elseif(WIN32)
    message(STATUS "No tests: GoogleTest is not in ${GOOGLETEST_DIR} -- set GoogleTestDir in props/GoogleTest.props")
else()
    message(STATUS "No tests: GoogleTest not found -- set GOOGLETEST_DIR to the folder with its source")
endif()

# All executables and DLLs go to one directory (per-config on multi-config generators).
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_SOURCE_DIR}/bin/$<CONFIG>")

# Visual Studio: F5 runs the game instead of ALL_BUILD.
set_property(DIRECTORY ${CMAKE_SOURCE_DIR} PROPERTY VS_STARTUP_PROJECT Magic)

# Magic.ini next to the executable, it says where Original and Data are. An existing one is kept, it can have local changes.
add_custom_target(copy_config
    COMMAND "${CMAKE_COMMAND}"
        "-DSRC=${PROJECT_SOURCE_DIR}/config/Magic.ini"
        "-DDST=${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
        -P "${PROJECT_SOURCE_DIR}/cmake/copy_config.cmake"
    VERBATIM
)

# SDL3.dll next to the executables.
add_custom_target(copy_sdl3)
if(WIN32)
    add_custom_command(TARGET copy_sdl3 POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different "$<TARGET_FILE:SDL3::SDL3>" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
        VERBATIM
    )
endif()

add_compile_definitions($<$<CONFIG:Debug>:STU_DEBUG>)

# Release builds compile LOG_TRACE and LOG_DEBUG out.
add_compile_definitions($<$<NOT:$<CONFIG:Debug>>:STU_LOG_MIN_SEVERITY=LOG_SEV_INFO>)

option(REMOM_CALL_TRACE "Build the CALL_TRACE [FN-ENTER]/[FN-EXIT] stream into every config, Release included (Debug has it regardless)" OFF)
if(REMOM_CALL_TRACE)
    add_compile_definitions(STU_CALL_TRACE=1)
    message(STATUS "REMOM_CALL_TRACE: CALL_TRACE built into every config")
endif()

option(REMOM_GD_CAPTURE "Build the [GD] game-data capture (STU_GD_CAPTURE) into every config, Release included (Debug has it regardless); still needs REMOM_GD_CAPTURE=1 at run time" OFF)
if(REMOM_GD_CAPTURE)
    add_compile_definitions(STU_GD_CAPTURE=1)
    message(STATUS "REMOM_GD_CAPTURE: [GD] capture built into every config")
endif()

option(REMOM_CLOG "Build the STU_CLOG catalog logging into every config, Release included (Debug has it regardless)" OFF)
if(REMOM_CLOG)
    add_compile_definitions(STU_CLOG=1)
    message(STATUS "REMOM_CLOG: catalog logging built into every config")
endif()

option(PERF_INSTRUMENT "Compile in PERF_ZONE/PERF_CALL performance zones (capture still needs REMOM_PERF=1 at runtime)" OFF)
if(PERF_INSTRUMENT)
    add_compile_definitions(PERF_INSTRUMENT)
    message(STATUS "PERF_INSTRUMENT=ON -- perf zones compiled in; set REMOM_PERF=1 to capture")
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "MSVC")
    # A .pdb for Release too, so crash reports show function names. /DEBUG turns /OPT:REF and /OPT:ICF off, so they are set again.
    set(CMAKE_MSVC_DEBUG_INFORMATION_FORMAT "ProgramDatabase")
    add_link_options(
        "$<$<NOT:$<CONFIG:Debug>>:/DEBUG>"
        "$<$<NOT:$<CONFIG:Debug>>:/OPT:REF>"
        "$<$<NOT:$<CONFIG:Debug>>:/OPT:ICF>"
    )

    # add_compile_options(/wd4068)
    add_compile_options(
        "/W4"
        "/WX"
        # DONT  "/wd4013"  # 'stu_strcat' undefined; assuming extern returning int
        # DONT  "/wd4057"  # '=': 'uint8_t *' differs in indirection to slightly different base types from 'int8_t *'
        "/wd4100"  # unreferenced parameter
        "/wd4101"  # unreferenced local variable
        "/wd4127"  # conditional expression is constant
        "/wd4189"  # local variable is initialized but not referenced
        "/wd4201"  # nonstandard extension used: nameless struct/union
        "/wd4206"  # nonstandard extension used: translation unit is empty
        "/wd4244"  # integer type is converted to a smaller integer type, possible loss of data
        "/wd4245"  # '=': conversion from 'type1' to 'type2', signed/unsigned mismatch
        "/wd4309"  # truncation of constant value
        "/wd4310"  # cast truncates constant value
        "/wd4389"  # '!=': signed/unsigned mismatch
        # DONT  "/wd4456"  # declaration of 'identifier' hides previous local declaration
        # DONT  "/wd4457"  # declaration of 'identifier' hides function parameter
        "/wd4459"  # declaration of 'identifier' hides global declaration
        "/wd4505"  # unreferenced function with internal linkage has been removed
        "/wd4701"  # potentially uninitialized local variable
        "/wd4702"  # unreachable code
        "/wd4996"  # 'strcat': This function or variable may be unsafe. Consider using strcat_s instead. To disable deprecation, use _CRT_SECURE_NO_WARNINGS. See online help for details.
        # "/wd4068"
        # "/wd4365"
        # "/wd4820"
    )
endif()

# The game code passes string literals as char *.
if(MSVC)
    add_compile_options("/Zc:strictStrings-")
elseif(CMAKE_CXX_COMPILER_ID MATCHES "Clang")
    add_compile_options("-Wno-writable-strings")
else()
    add_compile_options("-Wno-write-strings")
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(-g -O0 -fno-limit-debug-info)
endif()

if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    add_compile_options(
        "-Wno-unsequenced"
    )
endif()
if(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
    add_compile_options(
        "-Wno-array-bounds"
        "-Wno-maybe-uninitialized"
        "-Wno-missing-braces"
        "-Wno-sequence-point"
        "-Wno-unknown-pragmas"
        "-Wno-unused-label"
        "-Wno-unused-but-set-variable"
        "-Wno-unsequenced"
    )
endif()

add_subdirectory(Source)

add_dependencies(Magic copy_config copy_sdl3)
set_target_properties(copy_config copy_sdl3 PROPERTIES FOLDER "Build steps")
