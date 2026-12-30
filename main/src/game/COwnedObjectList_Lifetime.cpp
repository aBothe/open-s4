/**
 * @file COwnedObjectList_Lifetime.cpp
 * @brief COwnedObjectList: the base constructor (0x58F6E0) and the destructor body (0x58F740) (see COwnedObjectList.hpp)
 */

#include "game/COwnedObjectList.hpp"
#include "msvc6_string.h"

extern "C" int CC_CDECL _purecall(); /* runtime.cpp */

namespace {

/* the vtable this base writes (0x604D18 in the exe; the derived classes overwrite it after their constructor) */
void *const kListVtable[] = {
    reinterpret_cast<void *>(&S4R_COwnedObjectList_DeletingDestructor),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&_purecall),
    reinterpret_cast<void *>(&S4R_COwnedObjectList_CallElementsSlot5),
};
/* the element protocol (see the header): slot 0 is the deleting destructor, called with flag 1 */
constexpr unsigned kElementSlotDelete = 0;
constexpr uint32_t kDeleteFlag = 1u;

} /* namespace */

namespace game {

/* 0x58F6E0 (thiscall, two stack arguments: the owner, the source; ret 8; returns this): the name part (0x58EF50) runs first,
 * then the flag (the low byte of the source argument, stored at +0x18), the vector slots are zeroed and the vtable 0x604D18 is
 * written last. */
COwnedObjectList *COwnedObjectList::Construct(COwnedObjectList *owner, const msvc6::MsvcString *source)
{
    /* the name part (0x58EF50 in the exe): a copy of the source string, then the owner */
    name.InitEmpty();
    name.allocator = source->allocator;
    name.Assign(*source);
    this->owner = owner;
    flag = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(source) & 0xFFu);
    begin = nullptr;
    end = nullptr;
    capacityEnd = nullptr;
    reserved28 = 0;
    vtable = const_cast<void **>(kListVtable);
    return this;
}

/* 0x58F740 (thiscall, no arguments; ret 0): the vtable is written first. Every element is deleted through its slot 0 with flag 1
 * (the end is read again on every step, as the original does), the slot buffer is released (operator delete 0x5AFEF6), the
 * three pointers are cleared, and the name part 0x58F0B0 runs last. */
void COwnedObjectList::DestroyBody()
{
    vtable = const_cast<void **>(kListVtable);
    for (void **slot = begin; slot < end; ++slot) {
        void *const element = *slot;
        if (element != nullptr) {
            reinterpret_cast<void(CC_THISCALL *)(void *, uint32_t)>(VFUNC(element, kElementSlotDelete))(element, kDeleteFlag);
        }
    }
    msvc6::OperatorDelete(begin);
    begin = nullptr;
    end = nullptr;
    capacityEnd = nullptr;
    /* the name part (0x58F0B0 in the exe; its vtable store on the dead object is left out) */
    name.Free();
}

} /* namespace game */

/* hook thunk of 0x58F6E0: thiscall, owner and source as stack arguments (ret 8); returns this in eax */
game::COwnedObjectList *CC_THISCALL S4R_COwnedObjectList_Construct(game::COwnedObjectList *self, game::COwnedObjectList *owner,
                                                                   const msvc6::MsvcString *source)
{
    game::COwnedObjectList *const result = self->Construct(owner, source);
    S4R_NO_TAIL_JUMP();
    return result;
}

/* hook thunk of 0x58F740: thiscall, no arguments (ret 0) */
void CC_THISCALL S4R_COwnedObjectList_DestroyBody(game::COwnedObjectList *self)
{
    self->DestroyBody();
    S4R_NO_TAIL_JUMP();
}
