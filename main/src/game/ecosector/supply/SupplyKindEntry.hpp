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
};

static_assert(sizeof(SupplyKindEntry) == 8, "SupplyKindEntry is 8 bytes");
static_assert(offsetof(SupplyKindEntry, priority) == 0x04, "SupplyKindEntry::priority");

}

/* 0x48CEE0 hook entry */
game::ecosector::supply::SupplyKindEntry *CC_THISCALL S4R_SupplyKindEntry_Construct(game::ecosector::supply::SupplyKindEntry *self,
                                                                            const int *kind, const int *priority);

#endif
