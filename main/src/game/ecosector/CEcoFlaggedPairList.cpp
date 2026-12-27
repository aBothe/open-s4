/* game/ecosector/CEcoFlaggedPairList.cpp - CEcoFlaggedPairList (new, provisional name): the 16-byte tail of CEcoRecord
   (flag byte at +0, CEcoPairList at +4), built by CEcoManager slot 6. CopyFrom (0x4FBF50, copies the flag and the items into fresh
   storage) and ClearItems (0x4FBFC0, frees the items) are rebuilt as members, with their thunks. */
#include "game/ecosector/CEcoFlaggedPairList.hpp"

namespace game::ecosector {

/* 0x4FBF50 */
CEcoFlaggedPairList *CEcoFlaggedPairList::CopyFrom(const CEcoFlaggedPairList *src)
{
    flag = src->flag;

    /* the count of src items; 0 for a null begin. The allocation is never negative. */
    const int32_t srcCount = src->items.begin != 0
        ? static_cast<int32_t>(reinterpret_cast<uintptr_t>(src->items.end) - reinterpret_cast<uintptr_t>(src->items.begin)) >> 3
        : 0;
    const uint32_t bytes = srcCount < 0 ? 0u : static_cast<uint32_t>(srcCount) * 8u;
    uint32_t *storage = reinterpret_cast<uint32_t *>(msvc6::OperatorNew(bytes));

    items.begin = storage;
    uint32_t *out = storage;
    for (const uint32_t *from = src->items.begin; from != 0 && from != src->items.end; from += 2, out += 2) {
        out[0] = from[0];
        out[1] = from[1];
    }
    items.end = out;
    items.storageEnd = out;
    return this;
}

/* 0x4FBFC0 */
void CEcoFlaggedPairList::ClearItems()
{
    msvc6::OperatorDelete(items.begin);
    items.begin = 0;
    items.end = 0;
    items.storageEnd = 0;
}

/* 0x4FE0C0 (thiscall, no arguments; plain ret; returns this): the original's first stores (a flag byte from ecx's top byte, then
   the dwords at +4, +8, +0xC) are all overwritten by the second block, so the result is 16 zero bytes. */
CEcoFlaggedPairList *CEcoFlaggedPairList::InitZero()
{
    flag = 0;
    items.begin = 0;
    items.end = 0;
    items.storageEnd = 0;
    return this;
}

} /* namespace game::ecosector */

game::ecosector::CEcoFlaggedPairList *CC_THISCALL S4R_CEcoFlaggedPairList_Assign(game::ecosector::CEcoFlaggedPairList *self, const game::ecosector::CEcoFlaggedPairList *src)
{
    self->items.Assign(src->items);
    return self;
}

game::ecosector::CEcoFlaggedPairList *CC_THISCALL S4R_CEcoFlaggedPairList_CopyFrom(game::ecosector::CEcoFlaggedPairList *self, const game::ecosector::CEcoFlaggedPairList *src)
{
    return self->CopyFrom(src);
}

void CC_THISCALL S4R_CEcoFlaggedPairList_ClearItems(game::ecosector::CEcoFlaggedPairList *self)
{
    self->ClearItems();
}

game::ecosector::CEcoFlaggedPairList *CC_THISCALL S4R_CEcoFlaggedPairList_InitZero(game::ecosector::CEcoFlaggedPairList *self)
{
    return self->InitZero();
}
