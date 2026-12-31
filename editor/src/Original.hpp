/* Original.hpp - what still lives in S4Editor.exe while the editor is being ported: functions that are not rebuilt and
 * global variables that rebuilt and original code share. Every use goes through these, so grep finds what is left.
 * The zero-initialised part of the exe's .data is moved into the DLL at the start of WinMain (data/MovedData.hpp): an
 * address in that range maps to the copy while it is active; any other address is the exe's own. */
#pragma once

#include <stdint.h>

#include "data/MovedData.hpp"

namespace editor {

/* a function of S4Editor.exe: Original<int (__thiscall *)(CFoo *, int)>(0x401230)(foo, 1) */
template <class Function> inline Function Original(uintptr_t address) { return reinterpret_cast<Function>(address); }

/* the address that a global of S4Editor.exe has now: the copy in the DLL after the switch, else the exe's address */
inline uintptr_t OriginalAddress(uintptr_t address) { return data::MovedData::Map(address); }

/* a global of S4Editor.exe: inline int &ToolSize() { return OriginalGlobal<int>(0x450000); } */
template <class Type> inline Type &OriginalGlobal(uintptr_t address) { return *reinterpret_cast<Type *>(OriginalAddress(address)); }

/* a pointer to a global of S4Editor.exe, for raw addresses: OriginalPointer<uint8_t>(0x48DB18) */
template <class Type> inline Type *OriginalPointer(uintptr_t address) { return reinterpret_cast<Type *>(OriginalAddress(address)); }

} // namespace editor
