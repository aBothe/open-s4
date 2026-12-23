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

    /* 0x48C7D0 (thiscall, no arguments; ret 0): the destructor body, which destroys the inner map (priorities). It is
       CSupplyKindMap::Destroy (0x48C6F0) step for step; the original's extra call of the begin helper 0x48CE00 writes only a
       dead local and is left out. */
    void DestroyBody();

    /* 0x48ED60 (thiscall, one stack argument: the flags; ret 4; eax = this): the entry's destructor (DestroyBody), then
       operator delete of the entry when bit 0 of flags is set */
    SupplyKindTableEntry *DeletingDestructor(uint32_t flags);

    /* 0x48EB80 (cdecl, two arguments: the destination and the source; ret 0): static, a copy of the entry: the key, the inner
       map's compare, alloc and multi bytes, a new header and the elements. A null destination is skipped. */
    static void CopyEntry(SupplyKindTableEntry *dst, const SupplyKindTableEntry *src);
};

static_assert(sizeof(SupplyKindTableEntry) == 0x14, "SupplyKindTableEntry is 0x14 bytes");
static_assert(offsetof(SupplyKindTableEntry, priorities) == 0x04, "SupplyKindTableEntry::priorities");

}

/* 0x48C9C0 hook entry */
game::ecosector::supply::SupplyKindTableEntry *CC_THISCALL S4R_SupplyKindTableEntry_Construct(game::ecosector::supply::SupplyKindTableEntry *self,
                                                                                      const int *kind,
                                                                                      const game::ecosector::supply::CSupplyKindMap *source);

/* 0x48C7D0 hook entry (thiscall, ret 0) */
void CC_THISCALL S4R_SupplyKindTableEntry_DestroyBody(game::ecosector::supply::SupplyKindTableEntry *self);
/* 0x48ED60 hook entry (thiscall, one stack argument) */
game::ecosector::supply::SupplyKindTableEntry *CC_THISCALL S4R_SupplyKindTableEntry_DeletingDestructor(
    game::ecosector::supply::SupplyKindTableEntry *self, uint32_t flags);
/* 0x48EB80 hook entry (cdecl) */
void CC_CDECL S4R_SupplyKindTableEntry_CopyEntry(game::ecosector::supply::SupplyKindTableEntry *dst,
                                                 const game::ecosector::supply::SupplyKindTableEntry *src);

#endif
