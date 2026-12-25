/**
 * @file COwnedObjectList.cpp
 * @brief COwnedObjectList (game/COwnedObjectList.hpp): the slot search (0x590300), the erase (0x590050), the remove (0x590090),
 *        the virtual-predicate search (0x5901F0, copy 0x590340) and the named search (0x590290, copy 0x5903E0).
 */

#include "game/COwnedObjectList.hpp"

namespace {

/* the element protocol (see the header): slot 0 is the deleting destructor, slot 3 is the match predicate */
constexpr unsigned kElementSlotDelete = 0;
constexpr unsigned kElementSlotMatch = 3;
constexpr unsigned kDeleteFlag = 1;
/* the element's name (MsvcString) follows its vtable */
constexpr unsigned kElementNameOffset = 4;

typedef void(CC_THISCALL *ElementDeleteFn)(void *, uint32_t);
typedef uint8_t(CC_THISCALL *ElementMatchFn)(void *, void *);

const msvc6::MsvcString *ElementName(void *element)
{
    return reinterpret_cast<const msvc6::MsvcString *>(static_cast<uint8_t *>(element) + kElementNameOffset);
}

} /* namespace */

namespace game {

/* 0x58F720 (thiscall, one stack argument; ret 4): push esi; mov esi, ecx; call 0x58F740 (the destructor body, original);
   if bit 0 of the flags is set, operator delete (0x5AFEF6) of the object; return the object in eax. The body is called
   through its original address, so its unwind frame still runs there. */
COwnedObjectList *COwnedObjectList::DeletingDestructor(uint32_t flags)
{
    ((void(CC_THISCALL *)(COwnedObjectList *))0x0058F740)(this);
    if ((flags & kDeleteFlag) != 0) {
        msvc6::OperatorDelete(this);
    }
    return this;
}

/* 0x590300: the original compares the dword at each slot with the value (cmp [eax], esi) and writes the advanced position back
   through the argument on every step. The loop ends when the position reaches the end, and then the position is the end. */
bool COwnedObjectList::FindValue(void *value, void ***position)
{
    while (*position < end) {
        if (**position == value) {
            return true;
        }
        ++*position;
    }
    return false;
}

/* 0x590050: the element is deleted before the slots move (its slot 0 with flags 1, not for a null slot). The moves copy
   each following slot one step back (the original keeps the difference in edx = -4 and reads the next slot into esi).
   The end is read after the delete call, as the original does. */
void COwnedObjectList::EraseAt(void **slot)
{
    void *const element = *slot;
    if (element != nullptr) {
        reinterpret_cast<ElementDeleteFn>(VFUNC(element, kElementSlotDelete))(element, kDeleteFlag);
    }
    for (void **next = slot + 1; next != end; ++next) {
        next[-1] = *next;
    }
    end = end - 1;
}

/* 0x590090: the position starts at begin; when FindValue finds the object, EraseAt removes that slot. The original's eax
   after the call is not read by any caller (the only caller, 0x58F110, returns nothing). */
void COwnedObjectList::Remove(void *object)
{
    void **position = begin;
    if (FindValue(object, &position)) {
        EraseAt(position);
    }
}

/* 0x5901F0 and 0x590340 (identical code): each element's slot 3 is called with the argument (thiscall on the element) and
   the walk stops at the first true answer; the position is written back on every step. */
bool COwnedObjectList::FindVirtual(void *argument, void ***position)
{
    while (*position < end) {
        void *const element = **position;
        if (reinterpret_cast<ElementMatchFn>(VFUNC(element, kElementSlotMatch))(element, argument) != 0) {
            return true;
        }
        ++*position;
    }
    return false;
}

/* 0x590290 and 0x5903E0 (identical code): an element matches when its name equals the C string (operator==(string, char *),
   cdecl import 0x5C1430) and its slot 3 answers true for the argument. The name is compared first, so slot 3 is not called
   for a different name. */
bool COwnedObjectList::FindNamed(const char *name, void *argument, void ***position)
{
    while (*position < end) {
        void *const element = **position;
        if (msvcp_string_equals_cstr(ElementName(element), name)) {
            if (reinterpret_cast<ElementMatchFn>(VFUNC(element, kElementSlotMatch))(element, argument) != 0) {
                return true;
            }
        }
        ++*position;
    }
    return false;
}

} /* namespace game */

game::COwnedObjectList *CC_THISCALL S4R_COwnedObjectList_DeletingDestructor(game::COwnedObjectList *self, uint32_t flags) /* 0x58F720 */
{
    return self->DeletingDestructor(flags);
}

bool CC_THISCALL S4R_COwnedObjectList_FindValue(game::COwnedObjectList *self, void *value, void ***position) /* 0x590300 */
{
    return self->FindValue(value, position);
}

void CC_THISCALL S4R_COwnedObjectList_EraseAt(game::COwnedObjectList *self, void **slot) /* 0x590050 */
{
    self->EraseAt(slot);
}

void CC_THISCALL S4R_COwnedObjectList_Remove(game::COwnedObjectList *self, void *object) /* 0x590090 */
{
    self->Remove(object);
}

bool CC_THISCALL S4R_COwnedObjectList_FindVirtual(game::COwnedObjectList *self, void *argument, void ***position) /* 0x5901F0 */
{
    return self->FindVirtual(argument, position);
}

bool CC_THISCALL S4R_COwnedObjectList_FindVirtualCopy(game::COwnedObjectList *self, void *argument, void ***position) /* 0x590340 */
{
    return self->FindVirtual(argument, position);
}

bool CC_THISCALL S4R_COwnedObjectList_FindNamed(game::COwnedObjectList *self, const char *name, void *argument,
                                                void ***position) /* 0x590290 */
{
    return self->FindNamed(name, argument, position);
}

bool CC_THISCALL S4R_COwnedObjectList_FindNamedCopy(game::COwnedObjectList *self, const char *name, void *argument,
                                                    void ***position) /* 0x5903E0 */
{
    return self->FindNamed(name, argument, position);
}
