/*
 * runtime.cpp - the few run-time pieces the MSVC C++ ABI expects from a C++ runtime
 *
 * The rebuild is compiled for the MSVC ABI but linked against MinGW's C startup
 * code, and without a C++ standard library. What the compiler needs is here:
 *   - operator new / delete: the game's own (0x5B0242 / 0x5AFEF6, MSVCRT through
 *     the game's IAT), so objects can be freed by either side;
 *   - _purecall: the game's (0x5B037A), for pure virtual slots of abstract classes;
 *   - __chkstk: called for stack frames over 4 KB to touch each new stack page.
 */
#include "s4.h"

void *operator new(size_t size) { return game_new(size); }
void *operator new[](size_t size) { return game_new(size); }
void  operator delete(void *p) noexcept { game_delete(p); }
void  operator delete[](void *p) noexcept { game_delete(p); }
void  operator delete(void *p, size_t) noexcept { game_delete(p); }
void  operator delete[](void *p, size_t) noexcept { game_delete(p); }

extern "C" int CC_CDECL _purecall() { return game_purecall(); }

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
