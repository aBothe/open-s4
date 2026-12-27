cmake_minimum_required(VERSION 3.20)
project(S4Rebuild LANGUAGES C CXX)

# Configure with the zig toolchain (cmake/zig-toolchain.cmake), or with the CMakePresets.json preset.
if(NOT ZIG_LIB_DIR)
    message(FATAL_ERROR "Configure with -DCMAKE_TOOLCHAIN_FILE=cmake/zig-toolchain.cmake (or a CMakePresets.json preset).")
endif()

# S4R_TESTS: also build main/test into the DLL, as "build.cmd test" does (the test sources get S4R_TESTS).
option(S4R_TESTS "Build the tests in main/test into the DLL" OFF)

# The flags of build.cmd (CXXFLAGS): the game's MSVC ABI for i686, C++ exceptions on, no RTTI, zig's libc headers.
# Always -O2, as build.cmd: at -O0 the inline assembly of CGameRun.cpp needs more registers than x86 has.
# Debug adds the debug information (-g); Release has none (-g0).
set(S4R_COMPILE_FLAGS
    --target=i686-pc-windows-msvc
    -std=c++17
    -Wall -Wextra -Wno-unused-parameter -Wno-invalid-offsetof -Wno-microsoft-exception-spec
    -fexceptions -fcxx-exceptions -fno-rtti -nostdinc++ -fno-ms-compatibility -fms-extensions -D_X86_
    -resource-dir ${ZIG_LIB_DIR}
    -isystem ${ZIG_LIB_DIR}/libc/include/any-windows-any)
# Older zig releases keep the MinGW headers in generic-mingw as well; zig 0.17 has them in any-windows-any only.
if(EXISTS "${ZIG_LIB_DIR}/libc/include/generic-mingw")
    list(APPEND S4R_COMPILE_FLAGS -isystem ${ZIG_LIB_DIR}/libc/include/generic-mingw)
endif()
set(S4R_OPTIMIZE_FLAGS
    -O2
    $<$<CONFIG:Debug>:-g>
    $<$<NOT:$<CONFIG:Debug>>:-g0>)

# CMake's own per-config flags would add -O3 / -g / -DNDEBUG on top of the above.
set(CMAKE_CXX_FLAGS_DEBUG "")
set(CMAKE_CXX_FLAGS_RELEASE "")
set(CMAKE_CXX_FLAGS_RELWITHDEBINFO "")
set(CMAKE_CXX_FLAGS_MINSIZEREL "")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

# Every .cpp under main/src is part of the DLL; build.cmd does the same (tools/compile.ps1).
file(GLOB_RECURSE S4R_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/main/src/*.cpp)

add_library(S4Rebuild SHARED ${S4R_SOURCES})

# The vendored Lua library (dependencies/lua-3.2.1/README.S4R.md), as build.cmd builds it: its own flags, warnings off,
# lua_state at the game's address.
set(S4R_LUA_DIR ${CMAKE_CURRENT_SOURCE_DIR}/dependencies/lua-3.2.1)
file(GLOB_RECURSE S4R_LUA_SOURCES CONFIGURE_DEPENDS ${S4R_LUA_DIR}/src/*.c)
add_library(S4RLua OBJECT ${S4R_LUA_SOURCES})
target_include_directories(S4RLua PUBLIC ${S4R_LUA_DIR}/include ${S4R_LUA_DIR}/src)
target_compile_definitions(S4RLua PRIVATE LUA_STATE_AT=0x00A340E4)
target_compile_options(S4RLua PRIVATE --target=i686-pc-windows-msvc -w -fno-ms-compatibility -fms-extensions -D_X86_ -resource-dir ${ZIG_LIB_DIR}
    -isystem ${ZIG_LIB_DIR}/libc/include/any-windows-any ${S4R_OPTIMIZE_FLAGS})
if(EXISTS "${ZIG_LIB_DIR}/libc/include/generic-mingw")
    target_compile_options(S4RLua PRIVATE -isystem ${ZIG_LIB_DIR}/libc/include/generic-mingw)
endif()
target_link_libraries(S4Rebuild PRIVATE S4RLua)
# dr_wav and dr_mp3 for the OpenAL sound engine (main/src/engine/openal), built for the GNU ABI as build.cmd does.
# soft_oal.dll is loaded at run time (dependencies/openal-soft/README.S4R.md).
add_library(S4RDecoders OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/main/src/engine/openal/Decoders.c)
target_include_directories(S4RDecoders PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/dependencies/dr_libs)
target_compile_options(S4RDecoders PRIVATE -target x86-windows-gnu -w -O2)
target_link_libraries(S4Rebuild PRIVATE S4RDecoders)
target_include_directories(S4Rebuild PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/main/src)
target_compile_options(S4Rebuild PRIVATE ${S4R_COMPILE_FLAGS} ${S4R_OPTIMIZE_FLAGS})
# The DLL is built for i686 (the game is 32-bit); the link goes through zig's gnu target, as in build.cmd.
target_link_options(S4Rebuild PRIVATE -target x86-windows-gnu)
target_link_libraries(S4Rebuild PRIVATE version winmm advapi32 user32 kernel32 gdi32 opengl32)
set_target_properties(S4Rebuild PROPERTIES PREFIX "" OUTPUT_NAME S4Rebuild)

if(S4R_TESTS)
    file(GLOB_RECURSE S4R_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/main/test/*.cpp)
    target_sources(S4Rebuild PRIVATE ${S4R_TEST_SOURCES})
    # As tools/compile.ps1: only the test sources get the test switch and the test include folder.
    set_source_files_properties(${S4R_TEST_SOURCES} PROPERTIES
        COMPILE_DEFINITIONS S4R_TESTS
        INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR}/main/test)
endif()

# The launcher: starts S4_Main.exe suspended and injects the DLL (build.cmd: S4Rebuild.exe).
add_executable(S4RebuildLauncher launcher/launcher.cpp)
target_include_directories(S4RebuildLauncher PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/main/src)
target_compile_options(S4RebuildLauncher PRIVATE ${S4R_COMPILE_FLAGS} ${S4R_OPTIMIZE_FLAGS})
target_link_options(S4RebuildLauncher PRIVATE -target x86-windows-gnu -Wl,--subsystem,windows)
target_link_libraries(S4RebuildLauncher PRIVATE user32 kernel32)
set_target_properties(S4RebuildLauncher PROPERTIES OUTPUT_NAME S4Rebuild)
# The icon of S4Rebuild.exe (launcher/launcher.rc, s4rebuild.ico), compiled with "zig rc" as in build.cmd.
set(S4R_LAUNCHER_RESOURCE ${CMAKE_CURRENT_BINARY_DIR}/launcher.res)
add_custom_command(OUTPUT ${S4R_LAUNCHER_RESOURCE}
    COMMAND ${ZIG_EXE} rc /:auto-includes none /fo ${S4R_LAUNCHER_RESOURCE} ${CMAKE_CURRENT_SOURCE_DIR}/launcher/launcher.rc
    DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/launcher/launcher.rc ${CMAKE_CURRENT_SOURCE_DIR}/s4rebuild.ico
    VERBATIM)
add_custom_target(S4RebuildLauncherResource DEPENDS ${S4R_LAUNCHER_RESOURCE})
add_dependencies(S4RebuildLauncher S4RebuildLauncherResource)
target_link_libraries(S4RebuildLauncher PRIVATE ${S4R_LAUNCHER_RESOURCE})
set_property(TARGET S4RebuildLauncher APPEND PROPERTY LINK_DEPENDS ${S4R_LAUNCHER_RESOURCE})

# IDE only: lists every file under main/src and main/test (headers such as s4.h, and the tests) so that
# CLion's project tree and IntelliSense see them. Not built; the sources above are still compiled as before.
file(GLOB_RECURSE S4R_IDE_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/main/src/*
    ${CMAKE_CURRENT_SOURCE_DIR}/main/test/*)
add_custom_target(S4RebuildIde SOURCES ${S4R_IDE_FILES})
set_target_properties(S4RebuildIde PROPERTIES EXCLUDE_FROM_ALL TRUE)
