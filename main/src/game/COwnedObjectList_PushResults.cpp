/**
 * @file COwnedObjectList_PushResults.cpp
 * @brief COwnedObjectList::PushResultsTo (0x58F860): the element walk that hands each result to the target (guessed name)
 */

#include "engine/ExeImage.hpp"
#include "game/COwnedObjectList.hpp"

namespace {
/* the element slot called with the target (slot 4, thiscall, one argument; returns eax) */
constexpr unsigned kElementSlotPush = 4;
/* the target's push (0x58F8A0; the owner list's push: thiscall, the target in ecx, one argument; ret 4). Not rebuilt yet: called by its address. */
const uintptr_t kTargetPushAddr = EXE_ADDRESS(0x0058F8A0u);
} // namespace

namespace game {

/* 0x58F860 (thiscall, one stack argument: the target; ret 4). The end is read again on every step, as the original does. The
 * result of the element call is the full eax, which the original pushes unchanged. */
void COwnedObjectList::PushResultsTo(void *target)
{
    for (void **slot = begin; slot < end; ++slot) {
        void *const element = *slot;
        const uint32_t result = reinterpret_cast<uint32_t(CC_THISCALL *)(void *, void *)>(VFUNC(element, kElementSlotPush))(element, target);
        reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(kTargetPushAddr)(target, result);
    }
}

} /* namespace game */

void CC_THISCALL S4R_COwnedObjectList_PushResultsTo(game::COwnedObjectList *self, void *target)
{
    self->PushResultsTo(target);
    S4R_NO_TAIL_JUMP();
}
