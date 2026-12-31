/* Runtime.cpp - the parts of the C++ runtime the code of common\ needs and the DLL does not link. operator new and delete
 * are on the editor's heap (EditorHeap.cpp points malloc and free at MSVCRT.dll, which the editor's operators use). */
#include <stddef.h>
#include <stdlib.h>

void *operator new(size_t size) { return malloc(size ? size : 1); }
void operator delete(void *block) noexcept { free(block); }
void operator delete(void *block, size_t) noexcept { free(block); }

/* an exception leaving a function that must not throw */
extern "C" void __cdecl __std_terminate() { abort(); }

/* type_info's vtable: the compiler's records of a typed catch refer to it; the handler matches types by their names only
 * (as main\src\runtime.cpp). Stays asm: it defines the raw symbol "??_7type_info@@6B@" (no leading underscore, in .rdata),
 * which C++ can name only with an asm label, and no computation is involved. */
__asm__(".section .rdata,\"dr\"\n"
        ".globl \"??_7type_info@@6B@\"\n"
        "\"??_7type_info@@6B@\":\n"
        "  .long 0\n"
        ".text\n");

/* __chkstk: eax = frame size. Probe every page from the current stack pointer down, then move
 * esp down by eax and return (the return address is taken from the old stack top). Stays asm: the compiler calls it with
 * a private convention (size in eax) and it moves esp and the return address itself, which C++ cannot express. */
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
