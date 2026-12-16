/* game/ecosector/supply/SupplyKindTableEntry.hpp - SupplyKindTableEntry: the element of CSupplyKindTable,
   a pair<const int, map<int, int>> (name is a guess) */
#ifndef S4R_GAME_ECOSECTOR_SUPPLYKINDTABLEENTRY_HPP
#define S4R_GAME_ECOSECTOR_SUPPLYKINDTABLEENTRY_HPP

#include "msvc6.h"
#include "game/ecosector/supply/CSupplyKindMap.hpp"

namespace game::ecosector::supply {

struct SupplyKindTableEntry {
    int            kind;         /* +0x00: the key, compared signed */
    CSupplyKindMap priorities;   /* +0x04: the mapped map */

    /* 0x48C9C0 (thiscall, ret 8): pair(const int &, const map &), with the map's copy constructor inlined; returns this */
    SupplyKindTableEntry *Construct(const int *kindIn, const CSupplyKindMap *source);
};

static_assert(sizeof(SupplyKindTableEntry) == 0x14, "SupplyKindTableEntry is 0x14 bytes");
static_assert(offsetof(SupplyKindTableEntry, priorities) == 0x04, "SupplyKindTableEntry::priorities");

}

/* 0x48C9C0 hook entry */
game::ecosector::supply::SupplyKindTableEntry *CC_THISCALL S4R_SupplyKindTableEntry_Construct(game::ecosector::supply::SupplyKindTableEntry *self,
                                                                                      const int *kind,
                                                                                      const game::ecosector::supply::CSupplyKindMap *source);

#endif
