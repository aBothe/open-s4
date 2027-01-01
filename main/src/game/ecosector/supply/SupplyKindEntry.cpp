/**
 * @file SupplyKindEntry.cpp
 * @brief SupplyKindEntry
 * @details
 *   `Construct` (0x48CEE0, hook): the pair<int, int> constructor of the elements of CSupplyKindMap.
 */
#include "msvc6.h"
#include "game/ecosector/supply/SupplyKindEntry.hpp"

namespace game::ecosector::supply {

/* 0x48CEE0 */
SupplyKindEntry *SupplyKindEntry::Construct(const int *kindIn, const int *priorityIn)
{
    kind = *kindIn;
    priority = *priorityIn;
    return this;
}

/* 0x48ED40 (cdecl, two arguments; ret 0): the copy of the element's key and priority */
void SupplyKindEntry::CopyEntry(SupplyKindEntry *dst, const SupplyKindEntry *src)
{
    if (dst != nullptr) {
        dst->kind = src->kind;
        dst->priority = src->priority;
    }
}

}

game::ecosector::supply::SupplyKindEntry *CC_THISCALL S4R_SupplyKindEntry_Construct(game::ecosector::supply::SupplyKindEntry *self,
                                                                            const int *kind, const int *priority)
{
    return self->Construct(kind, priority);
}

void CC_CDECL S4R_SupplyKindEntry_CopyEntry(game::ecosector::supply::SupplyKindEntry *dst, const game::ecosector::supply::SupplyKindEntry *src)
{
    game::ecosector::supply::SupplyKindEntry::CopyEntry(dst, src);
    S4R_NO_TAIL_JUMP();
}
