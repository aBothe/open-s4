/**
 * @file CEcoSector_Dtor.cpp
 * @brief CEcoSector
 * @details
 *   `src/game/ecosector/CEcoSector_Dtor.cpp` (with `CEcoSector_Dtor.hpp`)
 *   `~CEcoSector` (0x497EA0): the sector's arrays freed in the original's order, and the calls of the parts' destructors (0x49E120 is CSupplyKindTable::Destroy; 0x49E210 stays original; the list at +0x188 is EcoVector::DestroyQueueRecords (0x476D10); 0x49E780, 0x49E770, 0x49E760 are the no-op EcoRangeDestroy)
 */

/*
 * game/CEcoSector_Dtor.cpp - ~CEcoSector (0x497EA0, thiscall, no arguments; ret 0), the body of the destructor
 * of CEcoSector (CEcoSector.hpp). It releases the game's arrays of the sector and
 * calls the destructors of the parts it owns, in the original's order.
 *
 * The original runs under an SEH frame (handler 0x5B5E56) whose unwind states name the members; the rebuild does
 * not reproduce it, since nothing in the destructor throws (and the rebuilt code is compiled without exceptions).
 *
 * The table at +0x230 is destroyed by the destructor of the CBuildingSupplyPriority at +0x22C. Not rebuilt (called at
 * their original addresses, see the boundary below): the release of the array at +0x198 (0x49E210). The array at +0x188 is
 * released by EcoVector::DestroyQueueRecords (0x476D10, rebuilt). The semantics of 0x49E210 are not verified.
 */
#include "msvc6.h"
#include "msvc6_heap.h"
#include "game/ecosector/CEcoSector_Dtor.hpp"
#include "game/ecosector/EcoRangeDestroy.hpp"
#include "game/ecosector/EcoVector.hpp"
#include "game/ecosector/CEcoSector.hpp"

namespace game::ecosector {

namespace {

/* release the array's storage (game_delete at 0x5AFEF6) and clear its three pointers */
void S4R_EcoVectorFree(EcoVector &v)
{
    game_delete((void *)(uintptr_t)v.begin);
    v.begin    = 0;
    v.end      = 0;
    v.capacity = 0;
}

} // namespace

/* 0x497EA0 (thiscall, no arguments; ret 0): ~CEcoSector */
CEcoSector::~CEcoSector()
{
    aiEventData = -1; /* set first; meaning not verified */

    S4R_EcoVectorFree(storedDwordBytes);
    S4R_EcoVectorFree(roundRobinKeysType16);
    S4R_EcoVectorFree(roundRobinAmountsType16);
    S4R_EcoVectorFree(roundRobinKeysType15);
    S4R_EcoVectorFree(roundRobinAmountsType15);

    supplyPriority.~CBuildingSupplyPriority(); /* the original calls 0x49E120 on its map */

    EcoRangeDestroy(&ownerKeyPairs, ownerKeyPairs.begin, ownerKeyPairs.end); /* 0x49E780: no-op */
    S4R_EcoVectorFree(ownerKeyPairs);

    EcoRangeDestroy(&ownerIdValueRecords, ownerIdValueRecords.begin, ownerIdValueRecords.end); /* 0x49E770: no-op */
    S4R_EcoVectorFree(ownerIdValueRecords);

    EcoRangeDestroy(&ownerIdPairs, ownerIdPairs.begin, ownerIdPairs.end); /* 0x49E760: no-op */
    S4R_EcoVectorFree(ownerIdPairs);

    /* 0x49E210: CEcoSector::ReleaseV198Entries, called with the address of the wordArrayRecords field as its this (as the original does) */
    S4R_CEcoSector_ReleaseV198Entries(&wordArrayRecords);
    kindQueues.DestroyQueueRecords(); /* 0x476D10 */
}

} // namespace game::ecosector

void CC_THISCALL S4R_CEcoSector_Destruct(void *self)
{
    static_cast<game::ecosector::CEcoSector *>(self)->~CEcoSector();
    S4R_NO_TAIL_JUMP(); /* keeps the last call in this function: the original's ret 0 is not a tail jump */
}
