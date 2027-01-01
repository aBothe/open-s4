cmake_minimum_required(VERSION 3.20)
project(S4Rebuild LANGUAGES C CXX)

# Configure with the zig toolchain (cmake/zig-toolchain.cmake), or with the CMakePresets.json preset.
if(NOT ZIG_LIB_DIR)
    message(FATAL_ERROR "Configure with -DCMAKE_TOOLCHAIN_FILE=cmake/zig-toolchain.cmake (or a CMakePresets.json preset).")
endif()

# S4R_TESTS: also build main/test into the program, as "build.cmd test" does (the test sources get S4R_TESTS).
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

# Every .cpp under main/src and common is part of S4Rebuild.exe; build.cmd does the same (tools/compile.ps1).
file(GLOB_RECURSE S4R_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/main/src/*.cpp
    ${CMAKE_CURRENT_SOURCE_DIR}/common/*.cpp)

add_executable(S4Rebuild ${S4R_SOURCES})

# The vendored Lua library (dependencies/lua-3.2.1/README.S4R.md), as build.cmd builds it: its own flags, warnings off.
set(S4R_LUA_DIR ${CMAKE_CURRENT_SOURCE_DIR}/dependencies/lua-3.2.1)
file(GLOB_RECURSE S4R_LUA_SOURCES CONFIGURE_DEPENDS ${S4R_LUA_DIR}/src/*.c)
add_library(S4RLua OBJECT ${S4R_LUA_SOURCES})
target_include_directories(S4RLua PUBLIC ${S4R_LUA_DIR}/include ${S4R_LUA_DIR}/src)
target_compile_options(S4RLua PRIVATE --target=i686-pc-windows-msvc -w -fno-ms-compatibility -fms-extensions -D_X86_ -resource-dir ${ZIG_LIB_DIR}
    -isystem ${ZIG_LIB_DIR}/libc/include/any-windows-any ${S4R_OPTIMIZE_FLAGS})
if(EXISTS "${ZIG_LIB_DIR}/libc/include/generic-mingw")
    target_compile_options(S4RLua PRIVATE -isystem ${ZIG_LIB_DIR}/libc/include/generic-mingw)
endif()
target_link_libraries(S4Rebuild PRIVATE S4RLua)
# The commit of this build (tools/gen_build_info.ps1), checked on every build; the header only changes with the commit.
set(S4R_GENERATED_DIR ${CMAKE_CURRENT_BINARY_DIR}/generated)
add_custom_target(S4RebuildBuildInfo
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File ${CMAKE_CURRENT_SOURCE_DIR}/tools/gen_build_info.ps1
        -OutDir ${S4R_GENERATED_DIR}
    BYPRODUCTS ${S4R_GENERATED_DIR}/BuildInfo.generated.hpp
    VERBATIM)
add_dependencies(S4Rebuild S4RebuildBuildInfo)
target_include_directories(S4Rebuild PRIVATE ${S4R_GENERATED_DIR})
# miniaudio, the sound output of main/src/engine/audio, built for the GNU ABI as build.cmd does.
add_library(S4RMixer OBJECT ${CMAKE_CURRENT_SOURCE_DIR}/main/src/engine/audio/Mixer.c)
target_include_directories(S4RMixer PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/dependencies/miniaudio)
target_compile_options(S4RMixer PRIVATE -target x86-windows.win7-gnu -w -O2)
target_link_libraries(S4Rebuild PRIVATE S4RMixer ole32)
target_include_directories(S4Rebuild PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/common ${CMAKE_CURRENT_SOURCE_DIR}/main/src)
target_compile_options(S4Rebuild PRIVATE ${S4R_COMPILE_FLAGS} ${S4R_OPTIMIZE_FLAGS})
# the unbounded C string functions are compile errors (common/util/BannedFunctions.hpp)
target_compile_options(S4Rebuild PRIVATE "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/common/util/BannedFunctions.hpp")
# Built for i686 (the game is 32-bit); the link goes through zig's gnu target, with the base of build.cmd.
target_link_options(S4Rebuild PRIVATE -target x86-windows.win7-gnu -Wl,--subsystem,windows -Wl,--image-base=0x10000000)
target_link_libraries(S4Rebuild PRIVATE version winmm advapi32 user32 kernel32 gdi32 opengl32)
set_target_properties(S4Rebuild PROPERTIES OUTPUT_NAME S4Rebuild)
# The header fields of S4_Main.exe that the linker does not set (tools/patch_pe.ps1), as in build.cmd.
add_custom_command(TARGET S4Rebuild POST_BUILD
    COMMAND powershell -NoProfile -ExecutionPolicy Bypass -File ${CMAKE_CURRENT_SOURCE_DIR}/tools/patch_pe.ps1
        -Path $<TARGET_FILE:S4Rebuild>
    VERBATIM)

if(S4R_TESTS)
    file(GLOB_RECURSE S4R_TEST_SOURCES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/main/test/*.cpp)
    target_sources(S4Rebuild PRIVATE ${S4R_TEST_SOURCES})
    # As tools/compile.ps1: only the test sources get the test switch and the test include folder.
    set_source_files_properties(${S4R_TEST_SOURCES} PROPERTIES
        COMPILE_DEFINITIONS S4R_TESTS
        INCLUDE_DIRECTORIES ${CMAKE_CURRENT_SOURCE_DIR}/main/test)
endif()

# The icon and version resource (launcher/launcher.rc) holds the commit, compiled with "zig rc" as in build.cmd.
function(s4r_compile_resource source output)
    add_custom_command(OUTPUT ${output}
        COMMAND ${ZIG_EXE} rc /:auto-includes none /i ${S4R_GENERATED_DIR} /fo ${output} ${source}
        DEPENDS ${source} ${CMAKE_CURRENT_SOURCE_DIR}/launcher/version_info.rc
            ${S4R_GENERATED_DIR}/BuildInfo.generated.hpp ${ARGN}
        VERBATIM)
endfunction()
set(S4R_RESOURCE ${CMAKE_CURRENT_BINARY_DIR}/launcher.res)
s4r_compile_resource(${CMAKE_CURRENT_SOURCE_DIR}/launcher/launcher.rc ${S4R_RESOURCE}
    ${CMAKE_CURRENT_SOURCE_DIR}/art/s4rebuild.ico)
add_custom_target(S4RebuildResource DEPENDS ${S4R_RESOURCE})
add_dependencies(S4RebuildResource S4RebuildBuildInfo)
add_dependencies(S4Rebuild S4RebuildResource)
target_link_libraries(S4Rebuild PRIVATE ${S4R_RESOURCE})
set_property(TARGET S4Rebuild APPEND PROPERTY LINK_DEPENDS ${S4R_RESOURCE})

# IDE only: lists every file under main/src and main/test (headers and the tests) so that
# CLion's project tree and IntelliSense see them. Not built; the sources above are still compiled as before.
file(GLOB_RECURSE S4R_IDE_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/main/src/*
    ${CMAKE_CURRENT_SOURCE_DIR}/common/*
    ${CMAKE_CURRENT_SOURCE_DIR}/main/test/*)
add_custom_target(S4RebuildIde SOURCES ${S4R_IDE_FILES})
set_target_properties(S4RebuildIde PROPERTIES EXCLUDE_FROM_ALL TRUE)
