/**
 * @file COwnedObjectList_CallElements.cpp
 * @brief COwnedObjectList::CallElementsSlot5 (0x5A1A50): the element walk that gives each element the argument through its slot 5
 */

#include "game/COwnedObjectList.hpp"

namespace {
/* the element slot called with the argument (slot 5, thiscall, one stack argument; the result is not used) */
constexpr unsigned kElementSlotWrite = 5;
} // namespace

namespace game {

/* 0x5A1A50 (thiscall, one stack argument: the argument; ret 4; returns eax). The end is read again after every element call,
 * as the original does, and the loop stops when the next slot reaches that end. The returned eax is the end read last (also
 * when the list is empty), which the original leaves in eax. */
void **COwnedObjectList::CallElementsSlot5(void *argument)
{
    void **slot = begin;
    void **currentEnd = end;
    if (slot < currentEnd) {
        do {
            void *const element = *slot;
            reinterpret_cast<void(CC_THISCALL *)(void *, void *)>(VFUNC(element, kElementSlotWrite))(element, argument);
            currentEnd = end;
            ++slot;
        } while (slot < currentEnd);
    }
    return currentEnd;
}

} /* namespace game */

void **CC_THISCALL S4R_COwnedObjectList_CallElementsSlot5(game::COwnedObjectList *self, void *argument)
{
    void **const result = self->CallElementsSlot5(argument);
    S4R_NO_TAIL_JUMP();
    return result;
}
