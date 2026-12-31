/* EngineRuntime.cpp - the array forms of operator new and delete for the copied engine (gfxengine). The editor's Runtime.cpp
 * has the single-object forms on the editor's heap; the array forms take the same heap here. */
#include <stddef.h>
#include <stdlib.h>

void *operator new[](size_t size) { return malloc(size ? size : 1); }
void operator delete[](void *block) noexcept { free(block); }
void operator delete[](void *block, size_t) noexcept { free(block); }
