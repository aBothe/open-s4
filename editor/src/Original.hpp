/* Original.hpp - what still lives in S4Editor.exe while the editor is being ported: functions that are not rebuilt and
 * global variables that rebuilt and original code share. Every use goes through these two, so grep finds what is left. */
#ifndef S4E_ORIGINAL_HPP
#define S4E_ORIGINAL_HPP

#include <stdint.h>

namespace editor {

/* a function of S4Editor.exe: Original<int (__thiscall *)(CFoo *, int)>(0x401230)(foo, 1) */
template <class Function> inline Function Original(uintptr_t address) { return reinterpret_cast<Function>(address); }

/* a global of S4Editor.exe: inline int &ToolSize() { return OriginalGlobal<int>(0x450000); } */
template <class Type> inline Type &OriginalGlobal(uintptr_t address) { return *reinterpret_cast<Type *>(address); }

} // namespace editor

#endif
