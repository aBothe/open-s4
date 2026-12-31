/* EditorHeap.hpp - makes the DLL allocate on the editor's heap (EditorHeap.cpp). */
#pragma once

#include <windows.h>

/* false when a slot could not be patched; no hook must be installed then */
bool S4E_UseEditorHeap(HMODULE module);
