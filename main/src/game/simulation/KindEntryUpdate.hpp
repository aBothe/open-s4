/*
 * KindEntryUpdate.hpp - the update of a kind entry of 0x4A5590 (the owning class is not named)
 */
#ifndef S4R_KINDENTRYUPDATE_HPP
#define S4R_KINDENTRYUPDATE_HPP

#include "msvc6.h"

/* 0x4A5590 (thiscall, no stack arguments; ret 0; the object in ecx; it is called through a table of function pointers at 0x6501E0,
   and its callers are not read): when the kind's object (0x738A4C + 4 * word +2) is type 1, its icon cell (the tile of its position
   at +0x18, the map width 0x6829A8) holds the kind, and its flag word +0x14 has 0x100 set and 0x8000 clear, the flag bit 0x100 is
   cleared, the CMapObjectMgr release of the kind runs, and a settler is added (CSettlers::AddSettler). Returns the eax the original
   leaves at its ret. Hook entry point. */
uint32_t CC_THISCALL S4R_KindEntryUpdate_4A5590(void *self);

#endif
