/**
 * @file COwnedObjectList_PushResults.cpp
 * @brief COwnedObjectList::PushResultsTo (0x58F860): the element walk that hands each result to the target (guessed name)
 */

#include "game/COwnedObjectList.hpp"
#include "msvc6_vector.h"

namespace {
/* the element slot called with the target (slot 4, thiscall, one argument; returns eax) */
constexpr unsigned kElementSlotPush = 4;
} // namespace

namespace game {

/* 0x58F860 (thiscall, one stack argument: the target; ret 4). The end is read again on every step, as the original does. The
 * result of the element call is the full eax, which the original pushes unchanged. */
void COwnedObjectList::PushResultsTo(void *target)
{
    for (void **slot = begin; slot < end; ++slot) {
        void *const element = *slot;
        const uint32_t result = reinterpret_cast<uint32_t(CC_THISCALL *)(void *, void *)>(VFUNC(element, kElementSlotPush))(element, target);
        static_cast<COwnedObjectList *>(target)->Append(reinterpret_cast<void *>(result));
    }
}

void COwnedObjectList::Append(void *element)
{
    reinterpret_cast<msvc6::Vector<void *> *>(&flag)->PushBack(element);
    if (!reinterpret_cast<bool(CC_THISCALL *)(void *, int32_t)>(VFUNC(element, 3))(element, 3))
        reserved28 = 0;
}

uint32_t COwnedObjectList::NamedElement(const char *name, int32_t index, void *argument)
{
    const uint32_t &none = *reinterpret_cast<const uint32_t *>(0x00A32A60u);
    void **position = begin;
    for (int32_t i = 0; i < index; ++i) {
        if (!S4R_COwnedObjectList_FindNamedCopy(this, name, argument, &position))
            return none;
        ++position;
    }
    if (!S4R_COwnedObjectList_FindNamedCopy(this, name, argument, &position))
        return none;
    return reinterpret_cast<uint32_t>(*position);
}

} /* namespace game */

void CC_THISCALL S4R_COwnedObjectList_PushResultsTo(game::COwnedObjectList *self, void *target)
{
    self->PushResultsTo(target);
    S4R_NO_TAIL_JUMP();
}
