/* Runtime.cpp - the parts of the C++ runtime the code of common\ needs and the DLL does not link. operator new and delete
 * are on the editor's heap (EditorHeap.cpp points malloc and free at MSVCRT.dll, which the editor's operators use). */
#include <stddef.h>
#include <stdlib.h>

void *operator new(size_t size) { return malloc(size ? size : 1); }
void operator delete(void *block) noexcept { free(block); }
void operator delete(void *block, size_t) noexcept { free(block); }

/* an exception leaving a function that must not throw */
extern "C" void __cdecl __std_terminate() { abort(); }
