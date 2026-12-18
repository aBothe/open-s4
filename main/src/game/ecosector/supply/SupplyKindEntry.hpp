/* game/ecosector/supply/SupplyKindEntry.hpp - SupplyKindEntry: the element of CSupplyKindMap, a pair<const int, int> (name is a guess) */
#ifndef S4R_GAME_ECOSECTOR_SUPPLYKINDENTRY_HPP
#define S4R_GAME_ECOSECTOR_SUPPLYKINDENTRY_HPP

#include "msvc6.h"

namespace game::ecosector::supply {

struct SupplyKindEntry {
    int kind;       /* +0x00: the key, compared signed */
    int priority;   /* +0x04: the mapped value */

    /* 0x48CEE0 (thiscall, ret 8): pair(const int &, const int &); returns this */
    SupplyKindEntry *Construct(const int *kindIn, const int *priorityIn);

    /* 0x48ED40 (cdecl, two arguments: the destination and the source; ret 0): static, copies the key and the priority of
       the source into the destination; a null destination is skipped. Used by CopyElements (CSupplyKindMap.cpp) */
    static void CopyEntry(SupplyKindEntry *dst, const SupplyKindEntry *src);
};

static_assert(sizeof(SupplyKindEntry) == 8, "SupplyKindEntry is 8 bytes");
static_assert(offsetof(SupplyKindEntry, priority) == 0x04, "SupplyKindEntry::priority");

}

/* 0x48CEE0 hook entry */
game::ecosector::supply::SupplyKindEntry *CC_THISCALL S4R_SupplyKindEntry_Construct(game::ecosector::supply::SupplyKindEntry *self,
                                                                            const int *kind, const int *priority);

/* 0x48ED40 hook entry (cdecl) */
void CC_CDECL S4R_SupplyKindEntry_CopyEntry(game::ecosector::supply::SupplyKindEntry *dst, const game::ecosector::supply::SupplyKindEntry *src);

#endif
