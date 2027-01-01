/**
 * @file runtime.cpp
 * @brief -
 * @details
 *   the few run-time pieces the MSVC C++ ABI expects from a C++ runtime
 */

/*
 * runtime.cpp - the few run-time pieces the MSVC C++ ABI expects from a C++ runtime
 *
 * The rebuild is compiled for the MSVC ABI but linked against MinGW's C startup
 * code, and without a C++ standard library. What the compiler needs is here:
 *   - operator new / delete: the game's own (0x5B0242 / 0x5AFEF6), on the UCRT's
 *     heap like every allocation of the program;
 *   - _purecall: for pure virtual slots of abstract classes;
 *   - __chkstk: called for stack frames over 4 KB to touch each new stack page;
 *   - _fltused.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "msvc6_crt.h"
#include "util/Log.hpp"


void *operator new(size_t size) { return game_new(size); }
void *operator new[](size_t size) { return game_new(size); }
void  operator delete(void *p) noexcept { game_delete(p); }
void  operator delete[](void *p) noexcept { game_delete(p); }
void  operator delete(void *p, size_t) noexcept { game_delete(p); }
void  operator delete[](void *p, size_t) noexcept { game_delete(p); }

/* a pure virtual slot was called: MSVCRT reported R6025 and aborted */
extern "C" int CC_CDECL _purecall(void)
{
    S4R_Log("pure virtual function call");
    abort();
}

/* the MSVC ABI marks objects that use floating point with a reference to _fltused (CSoundManager.cpp) */
extern "C" int _fltused = 0;

/* __chkstk: eax = frame size. Probe every page from the current stack pointer down, then move
 * esp down by eax and return (the return address is taken from the old stack top). */
__asm__(".text\n"
        ".globl __chkstk\n"
        "__chkstk:\n"
        "  pushl %ecx\n"
        "  leal  8(%esp), %ecx\n"
        "1:\n"
        "  cmpl  $0x1000, %eax\n"
        "  jb    2f\n"
        "  subl  $0x1000, %ecx\n"
        "  testl %ecx, (%ecx)\n"
        "  subl  $0x1000, %eax\n"
        "  jmp   1b\n"
        "2:\n"
        "  subl  %eax, %ecx\n"
        "  testl %ecx, (%ecx)\n"
        "  movl  %esp, %eax\n"
        "  movl  %ecx, %esp\n"
        "  movl  (%eax), %ecx\n"
        "  pushl 4(%eax)\n"
        "  ret\n");

/* C++ exception support (build.cmd: -fexceptions). type_info's vtable: the compiler's catch records refer to it; the handler
 * (__CxxFrameHandler3 of the UCRT) matches types by their names only. */
__asm__(".section .rdata,\"dr\"\n"
        ".globl \"??_7type_info@@6B@\"\n"
        "\"??_7type_info@@6B@\":\n"
        "  .long 0\n"
        ".text\n");

/* called when an exception leaves a noexcept function or a destructor */
extern "C" void __std_terminate() { __builtin_trap(); }
