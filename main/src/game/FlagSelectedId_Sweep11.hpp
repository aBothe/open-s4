/* game/FlagSelectedId_Sweep11.hpp - the id of a flag pair: a base id, plus a delta when the flag byte is nonzero. The five
   functions of FlagSelectedIds_Sweep11.cpp (0x570B80, 0x570CD0, 0x571110, 0x571140, 0x5712C0) differ in base and delta only.
   The owner of these ids is not known. */
#ifndef S4R_GAME_FLAGSELECTEDID_SWEEP11_HPP
#define S4R_GAME_FLAGSELECTEDID_SWEEP11_HPP

#include "msvc6.h"

namespace game {
/* the original's neg, sbb, and, add sequence: whenClear when flag is zero, whenClear + deltaWhenSet otherwise */
inline uint32_t FlagSelectedId(uint32_t whenClear, uint32_t deltaWhenSet, uint8_t flag)
{
    return flag != 0 ? whenClear + deltaWhenSet : whenClear;
}
}

/* the hook entries (cdecl, three stack arguments: two unused dwords and the flag byte; in FlagSelectedIds_Sweep11.cpp) */
uint32_t CC_CDECL S4R_FlagSelectedId_570B80(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag); /* 0x570B80 */
uint32_t CC_CDECL S4R_FlagSelectedId_570CD0(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag); /* 0x570CD0 */
uint32_t CC_CDECL S4R_FlagSelectedId_571110(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag); /* 0x571110 */
uint32_t CC_CDECL S4R_FlagSelectedId_571140(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag); /* 0x571140 */
uint32_t CC_CDECL S4R_FlagSelectedId_5712C0(uint32_t unusedFirst, uint32_t unusedSecond, uint8_t flag); /* 0x5712C0 */

#endif
