/**
 * @file SupplyKindEntry.cpp
 * @brief SupplyKindEntry
 * @details
 *   `Construct` (0x48CEE0, hook): the pair<int, int> constructor of the elements of CSupplyKindMap.
 */
#include "s4.h"
#include "game/ecosector/supply/SupplyKindEntry.hpp"

namespace game::ecosector::supply {

/* 0x48CEE0 */
SupplyKindEntry *SupplyKindEntry::Construct(const int *kindIn, const int *priorityIn)
{
    kind = *kindIn;
    priority = *priorityIn;
    return this;
}

}

game::ecosector::supply::SupplyKindEntry *CC_THISCALL S4R_SupplyKindEntry_Construct(game::ecosector::supply::SupplyKindEntry *self,
                                                                            const int *kind, const int *priority)
{
    return self->Construct(kind, priority);
}
