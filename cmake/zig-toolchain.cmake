# CMake toolchain for S4Rebuild: compiles with zig's clang, as build.cmd does (no Visual Studio or Windows SDK).
#
#   cmake -G Ninja -DCMAKE_TOOLCHAIN_FILE=cmake/zig-toolchain.cmake ...
#
# ZIG_EXE   the zig executable. Found on PATH when not given.
# The compile and link flags (the i686 MSVC ABI, the zig libc headers, the DLL target) are in CMakeLists.txt;
# this file only says which compiler to run and where zig's lib folder is.

if(NOT ZIG_EXE)
    find_program(ZIG_EXE NAMES zig zig.exe)
endif()
if(NOT ZIG_EXE)
    message(FATAL_ERROR "zig not found: put zig.exe on PATH or pass -DZIG_EXE=<path to zig.exe>")
endif()

# zig's lib folder holds the libc headers (lib/libc/include); it sits next to zig.exe in both the zig download
# and the ziglang Python package.
get_filename_component(_s4r_zig_dir "${ZIG_EXE}" DIRECTORY)
set(ZIG_LIB_DIR "${_s4r_zig_dir}/lib" CACHE PATH "zig's lib folder")
if(NOT EXISTS "${ZIG_LIB_DIR}/libc/include/any-windows-any")
    message(FATAL_ERROR "zig's lib folder not found at ${ZIG_LIB_DIR}; set -DZIG_LIB_DIR=<zig lib folder>")
endif()

# Two zig drivers, as in build.cmd: "zig cc" links (it is the only one that links the gnu target), and the objects
# are compiled by "zig clang" (it accepts the i686 MSVC triple that "zig cc" rejects). CMake's compile rule is
# replaced below, so the compile line does not use CMAKE_CXX_COMPILER_ARG1.
set(CMAKE_CXX_COMPILER "${ZIG_EXE}")
set(CMAKE_CXX_COMPILER_ARG1 "cc")
set(CMAKE_CXX_COMPILE_OBJECT
    "\"${ZIG_EXE}\" clang <DEFINES> <INCLUDES> <FLAGS> -MD -MT <DEP_TARGET> -MF <DEP_FILE> -o <OBJECT> -c <SOURCE>")

# CMake's compiler probe would build a static library, which needs an archiver (none is on PATH with zig).
# The ABI detection above already ran the compiler on a test file, so the probe is skipped; the project
# builds only a DLL and executables.
set(CMAKE_CXX_COMPILER_WORKS 1)

# The same for C (the vendored Lua library, dependencies/).
set(CMAKE_C_COMPILER "${ZIG_EXE}")
set(CMAKE_C_COMPILER_ARG1 "cc")
set(CMAKE_C_COMPILE_OBJECT
    "\"${ZIG_EXE}\" clang <DEFINES> <INCLUDES> <FLAGS> -MD -MT <DEP_TARGET> -MF <DEP_FILE> -o <OBJECT> -c <SOURCE>")
set(CMAKE_C_COMPILER_WORKS 1)
