/* Runtime.cpp - the parts of the C++ runtime the code of common\ needs and the DLL does not link. operator new and delete
 * are on the editor's heap (EditorHeap.cpp points malloc and free at MSVCRT.dll, which the editor's operators use). */
#include <stddef.h>
#include <stdint.h>
#include <stdlib.h>

void *operator new(size_t size) { return malloc(size ? size : 1); }
void operator delete(void *block) noexcept { free(block); }
void operator delete(void *block, size_t) noexcept { free(block); }

/* an exception leaving a function that must not throw */
extern "C" void __cdecl __std_terminate() { abort(); }

/* type_info's vtable: the compiler's records of a typed catch refer to it; the handler matches types by their names only
 * (as main\src\runtime.cpp). The raw symbol "??_7type_info@@6B@" (no leading underscore, in .rdata) is named by an asm label
 * on the declaration, not by inline assembly; the value is one zero dword, as in the game. */
extern "C" const uint32_t typeInfoVtableSymbol __asm__("??_7type_info@@6B@") __attribute__((used, section(".rdata"))) = 0;

/* __chkstk: eax = frame size. Probe every page from the current stack pointer down, then move
 * esp down by eax and return (the return address is taken from the old stack top). Still asm, and it must stay until
 * no object calls it: clang calls it for every frame over 4 KB, and four files of the editor have such frames
 * (RandomMapCommands.cpp HandleRandomMapCommand 4300 bytes, EditorStartup.cpp EditorWinMain 7036, MapSaveFlow.cpp
 * MapSaveFlow::Save 4220, common\io\archive\CLibraryArchive_BuildLibrary.cpp 7324). zig's own __chkstk (compiler_rt) is
 * not linked for these MSVC-target objects (lld-link: undefined symbol), and -mno-stack-arg-probe would leave big frames
 * unprobed, which Windows' guard page needs. */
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
