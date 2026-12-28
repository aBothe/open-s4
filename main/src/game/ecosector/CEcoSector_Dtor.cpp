/**
 * @file CEcoSector_Dtor.cpp
 * @brief CEcoSector
 * @details
 *   `src/game/ecosector/CEcoSector_Dtor.cpp` (with `CEcoSector_Dtor.hpp`)
 *   `~CEcoSector` (0x497EA0): the vtable, the sector's arrays freed in the original's order, and the calls of the parts' destructors (0x49E120 is CSupplyKindTable::Destroy; 0x49E210 stays original; the list at +0x188 is EcoVector::DestroyQueueRecords (0x476D10); 0x49E780, 0x49E770, 0x49E760 are the no-op EcoRangeDestroy)
 */

/*
 * game/CEcoSector_Dtor.cpp - ~CEcoSector (0x497EA0, thiscall, no arguments; ret 0), the body of the destructor
 * of CEcoSector (CEcoSector.hpp). It sets the CEcoSector vtable, releases the game's arrays of the sector and
 * calls the destructors of the parts it owns, in the original's order.
 *
 * The original runs under an SEH frame (handler 0x5B5E56) whose unwind states name the members; the rebuild does
 * not reproduce it, since nothing in the destructor throws (and the rebuilt code is compiled without exceptions).
 *
 * The table at +0x230 (sub+4, a CSupplyKindTable) is destroyed by CSupplyKindTable::Destroy (0x49E120). Not rebuilt (called at
 * their original addresses, see the boundary below): the release of the array at +0x198 (0x49E210). The array at +0x188 is
 * released by EcoVector::DestroyQueueRecords (0x476D10, rebuilt). The semantics of 0x49E210 are not verified.
 */
#include "engine/ExeImage.hpp"
#include "s4.h"
#include "game/ecosector/CEcoSector_Dtor.hpp"
#include "game/ecosector/EcoRangeDestroy.hpp"
#include "game/ecosector/EcoVector.hpp"
#include "game/ecosector/supply/CSupplyKindTable.hpp"
#include "game/ecosector/CEcoSector.hpp"

namespace game::ecosector {

/* One of the sector's arrays: a tag byte, then begin, end and capacity. The element size and the tag's meaning
   are not verified; the destructor only reads and clears begin, end and capacity. */
struct S4R_EcoVector {
    uint8_t  tag;      /* +0 */
    uint8_t  pad1[3];
    uint32_t begin;    /* +4 */
    uint32_t end;      /* +8 */
    uint32_t capacity; /* +0xC */
};
static_assert(sizeof(S4R_EcoVector) == 0x10, "S4R_EcoVector size");
static_assert(offsetof(S4R_EcoVector, begin) == 0x4, "S4R_EcoVector layout");
static_assert(offsetof(S4R_EcoVector, end) == 0x8, "S4R_EcoVector layout");
static_assert(offsetof(S4R_EcoVector, capacity) == 0xC, "S4R_EcoVector layout");

/* The fields of CEcoSector that the destructor touches, at their original offsets (0x497EA0). */
struct S4R_EcoSectorDtorLayout {
    uint32_t      vtbl;                    /* +0x000: CEcoSector (0x5D6BBC) */
    uint8_t       pad004[0x00C - 0x004];
    uint32_t      dtorMarker;              /* +0x00C: set to -1 first; meaning not verified */
    uint8_t       pad010[0x188 - 0x010];
    EcoVector     kindQueues;                    /* +0x188: 43 EcoSectorQueue records, released by 0x476D10 */
    S4R_EcoVector wordArrayRecords;                    /* +0x198: released by 0x49E210 */
    S4R_EcoVector ownerIdPairs;                    /* +0x1A8: elements by 0x49E760, then freed */
    S4R_EcoVector ownerIdValueRecords;                    /* +0x1B8: elements by 0x49E770, then freed */
    S4R_EcoVector ownerKeyPairs;                    /* +0x1C8: elements by 0x49E780, then freed */
    /* +0x22C: the CBuildingSupplyPriority sub-object (0x488090, 0x14 bytes). +0x230 is its member at sub+4: the
     * destructor passes this+0x230 in ecx (0x497F73, lea ecx,[esi+0x230]) to 0x49E120, so there is no separate
     * sub-object at +0x230 (see CEcoSector_Ctor.cpp). */
    uint8_t       pad1D8[0x364 - 0x1D8];
    S4R_EcoVector roundRobinAmountsType15;                    /* +0x364 */
    S4R_EcoVector roundRobinKeysType15;                    /* +0x374 */
    uint8_t       pad384[0x388 - 0x384];
    S4R_EcoVector roundRobinAmountsType16;                    /* +0x388 */
    S4R_EcoVector roundRobinKeysType16;                    /* +0x398 */
    S4R_EcoVector storedDwordBytes;                    /* +0x3A8 */
};
static_assert(offsetof(S4R_EcoSectorDtorLayout, vtbl) == 0x000, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, dtorMarker) == 0x00C, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, kindQueues) == 0x188, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, wordArrayRecords) == 0x198, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, ownerIdPairs) == 0x1A8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, ownerIdValueRecords) == 0x1B8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, ownerKeyPairs) == 0x1C8, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, roundRobinAmountsType15) == 0x364, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, roundRobinKeysType15) == 0x374, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, roundRobinAmountsType16) == 0x388, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, roundRobinKeysType16) == 0x398, "CEcoSector layout");
static_assert(offsetof(S4R_EcoSectorDtorLayout, storedDwordBytes) == 0x3A8, "CEcoSector layout");

/* the CEcoSector vtable (RTTI) */
#define S4R_CEcoSector_VTBL EXE_ADDRESS(0x005D6BBCu)

/* release the array's storage (game_delete at 0x5AFEF6) and clear its three pointers */
static void S4R_EcoVectorFree(S4R_EcoVector *v)
{
    game_delete((void *)(uintptr_t)v->begin);
    v->begin    = 0;
    v->end      = 0;
    v->capacity = 0;
}

} /* namespace game */

/* 0x497EA0 (thiscall, no arguments; ret 0): ~CEcoSector */
void CC_THISCALL S4R_CEcoSector_Destruct(void *self)
{
    using game::ecosector::S4R_EcoSectorDtorLayout;
    using game::ecosector::S4R_EcoVectorFree;
    S4R_EcoSectorDtorLayout *s = (S4R_EcoSectorDtorLayout *)self;

    s->vtbl       = S4R_CEcoSector_VTBL;
    s->dtorMarker = 0xFFFFFFFFu;

    S4R_EcoVectorFree(&s->storedDwordBytes);
    S4R_EcoVectorFree(&s->roundRobinKeysType16);
    S4R_EcoVectorFree(&s->roundRobinAmountsType16);
    S4R_EcoVectorFree(&s->roundRobinKeysType15);
    S4R_EcoVectorFree(&s->roundRobinAmountsType15);

    reinterpret_cast<game::ecosector::supply::CSupplyKindTable *>((uint8_t *)self + 0x230)->Destroy(); /* 0x49E120 */

    game::ecosector::EcoRangeDestroy(&s->ownerKeyPairs, s->ownerKeyPairs.begin, s->ownerKeyPairs.end); /* 0x49E780: no-op */
    S4R_EcoVectorFree(&s->ownerKeyPairs);

    game::ecosector::EcoRangeDestroy(&s->ownerIdValueRecords, s->ownerIdValueRecords.begin, s->ownerIdValueRecords.end); /* 0x49E770: no-op */
    S4R_EcoVectorFree(&s->ownerIdValueRecords);

    game::ecosector::EcoRangeDestroy(&s->ownerIdPairs, s->ownerIdPairs.begin, s->ownerIdPairs.end); /* 0x49E760: no-op */
    S4R_EcoVectorFree(&s->ownerIdPairs);

    /* 0x49E210: CEcoSector::ReleaseV198Entries, called with the address of the wordArrayRecords field as its this (as the original does) */
    S4R_CEcoSector_ReleaseV198Entries(reinterpret_cast<game::ecosector::EcoVector *>(&s->wordArrayRecords));
    s->kindQueues.DestroyQueueRecords(); /* 0x476D10 */
    S4R_NO_TAIL_JUMP(); /* keeps the last call in this function: the original's ret 0 is not a tail jump */
}
