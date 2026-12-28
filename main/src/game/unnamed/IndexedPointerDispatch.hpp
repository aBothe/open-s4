/* game/unnamed/IndexedPointerDispatch.hpp - looks up a pointer in a global table by index and calls a method of it with three values
 * (no class is known; the name describes the code). The original 0x4A1890 (cdecl, four stack arguments; plain ret). The table is at
 * 0x7798A4 (dword pointers, indexed by the third argument). When the entry is null the function returns the index and calls nothing.
 * Otherwise it calls 0x49CC90 (thiscall with the entry in ecx, three stack arguments: first, second, fourth; ret 0xc) and returns its eax. */
#ifndef S4R_GAME_UNNAMED_INDEXEDPOINTERDISPATCH_HPP
#define S4R_GAME_UNNAMED_INDEXEDPOINTERDISPATCH_HPP

#include "msvc6.h"

/* hook entry (cdecl, four stack arguments; plain ret; eax as described above) */
uint32_t CC_CDECL S4R_IndexedPointerDispatch_4A1890(uint32_t firstArgument, uint32_t secondArgument, uint32_t index, uint32_t fourthArgument); /* 0x4A1890 */

#endif
