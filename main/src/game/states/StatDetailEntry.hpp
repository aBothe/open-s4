/* game/states/StatDetailEntry.hpp - one entry of the details table of the end statistic (dialog 0x15) of S4_Main.exe.
 * The table is at 0xA0AD78: 100 entries of 0x24 bytes, built by the static initializer 0x535A00. The element constructor
 * is 0x535A60 (Construct: it zeroes both strings and sets their allocator bytes from the top byte of ecx) and the
 * destructor is 0x535A90 (rebuilt: ReleaseStrings, StatDetailEntry.cpp). The entry after the last one is the scroll
 * position of the details list (0xA0BB88, CStateEndStatistic::DetailScroll). */
#ifndef S4R_STATDETAILENTRY_HPP
#define S4R_STATDETAILENTRY_HPP

#include "engine/ExeImage.hpp"
#include "msvc6_string.h"

namespace game::states::menus {

struct StatDetailEntry {
    msvc6::MsvcString first;  /* +0x00: the first text of the row: the buffer pointer is shown, or the empty text when null */
    msvc6::MsvcString second; /* +0x10: the second text of the row, the same way */
    int32_t font;             /* +0x20: the font template of the row (given to SetFontTemplate) */

    /* the table itself (100 entries; index = absolute row index, the scroll position is the first index shown) */
    static StatDetailEntry *Table() { return reinterpret_cast<StatDetailEntry *>(static_cast<uintptr_t>(EXE_ADDRESS(0x00A0AD78u))); }

    /* 0x535A90 (thiscall, no arguments; ret 0): the element destructor body: releases second, then first (both buffers
       are freed when their count is 0 or 0xFF, see MsvcString::ReleaseShared) */
    void ReleaseStrings();

    /* 0x535A60 (thiscall, no arguments; ret 0): the element constructor of the table (the static initializer 0x535A00, not
       rebuilt, calls it per entry): both strings get the allocator byte of the object's address (the top byte of ecx), with
       ptr, len and res zero. The font is not written. */
    void Construct();
};

static_assert(sizeof(StatDetailEntry) == 0x24, "details entry is 0x24 bytes");
static_assert(offsetof(StatDetailEntry, first) == 0x00, "details entry: first");
static_assert(offsetof(StatDetailEntry, second) == 0x10, "details entry: second");
static_assert(offsetof(StatDetailEntry, font) == 0x20, "details entry: font");

} /* namespace game::states::menus */

void CC_THISCALL S4R_StatDetailEntry_ReleaseStrings(game::states::menus::StatDetailEntry *self); /* 0x535A90 (ret 0) */
void CC_THISCALL S4R_StatDetailEntry_Construct(game::states::menus::StatDetailEntry *self); /* 0x535A60 (ret 0) */

#endif
