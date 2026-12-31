/* EditorHeap.hpp - makes the DLL allocate on the editor's heap (EditorHeap.cpp). */
#ifndef S4E_EDITORHEAP_HPP
#define S4E_EDITORHEAP_HPP

#include <windows.h>

/* false when a slot could not be patched; no hook must be installed then */
bool S4E_UseEditorHeap(HMODULE module);

#endif
